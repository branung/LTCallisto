// d3dmeshrendobj_skel.cpp
#include "precompile.h"

#include "d3dmeshrendobj_skel.h"
#include "renderstruct.h"
#include "ltb.h"
#include "d3d_device.h"
#include "d3d_texture.h"
#include "d3d_renderstatemgr.h"
#include "d3d_draw.h"
#include "ltvertexshadermgr.h"
#include "ltpixelshadermgr.h"
#include "de_objects.h"
#include "LTShaderDeviceStateImp.h"
#include "rendererconsolevars.h"
#include "lt2modellightrender.h"
#include "LTEffectImpl.h"
#include "lteffectshadermgr.h"
#include <set>
#include <vector>



//IClientShell game client shell object.
#include "iclientshell.h"
static IClientShell *i_client_shell;
define_holder(IClientShell, i_client_shell);



CD3DSkelMesh::CD3DSkelMesh()
{
	Reset();
}

CD3DSkelMesh::~CD3DSkelMesh()
{
	FreeAll();
}

// ------------------------------------------------------------------------
// CalcUsedNodes()
// specifically find the nodes that are used by the mesh AND are the most
// distal nodes in the set. We don't need interior nodes since the xform evaulation
// paths start at the leaves.
// NOTE : t.f fix
// This algorithm is actually in the packer, its here for models that are
// version 21 or less. This should be removed once all models are version 22.
// ------------------------------------------------------------------------
void CD3DSkelMesh::CalcUsedNodes( Model *pModel )
{
	// Bone sets exist only on the direct path. Load_MP reads none, so the loop below would replace
	// the file's used node list with an empty one, no node would be evaluated, and every palette
	// entry would be an unevaluated matrix. With nothing to compute from, keep the file's list
	if (m_iBoneSetCount == 0)
		return;

	std::set<uint32> node_set ;
	std::vector<uint32> node_list ;

	for( uint32 iBoneSet = 0 ; iBoneSet < m_iBoneSetCount  ; iBoneSet++ )
	{
		for( uint32 iBoneCnt = 0 ; iBoneCnt < 4 ; iBoneCnt++ )
		{
			node_set.insert( (uint32)m_pBoneSetArray[iBoneSet].BoneSetArray[iBoneCnt]);
		}
	}

	std::set<uint32>::iterator set_it = node_set.begin();
	// create set of terminal nodes for finding paths.
	for( ; set_it != node_set.end() ; set_it++ )
	{
		uint32 iNode  = *set_it ;
		if( iNode == 255 ) continue ;
		ModelNode *pModelNode = pModel->GetNode(iNode);

		// check if children are in the set.
		// if none of the children are in the set, add the node to the final list.
		uint32 nChildren = pModelNode->m_Children.GetSize();
		uint32 iChild ;
		bool   IsTerminalNode = true ;
		for( iChild = 0 ; iChild < nChildren ; iChild++ )
		{
			// if we find a child that is in the set, quit the search.
			if( node_set.find( pModelNode->m_Children[iChild]->m_NodeIndex ) != node_set.end() )
			{
				IsTerminalNode = false  ;
				continue ;
			}
		}

		// if all the children didn't have a parent in the mesh's bone list, add this node
		// as a terminal node.
		if(IsTerminalNode)
		{
			node_list.push_back(*set_it);
		}
	}

	// transfer the new information from here to the renderobject.
	CreateUsedNodeList((uint32)(node_list.size()));
	for( uint32 iNodeCnt =0 ; iNodeCnt < node_list.size() ; iNodeCnt++ )
	{
		m_pUsedNodeList[iNodeCnt] = node_list[iNodeCnt];
	}
}


// The highest D3DTS_WORLDMATRIX slot a hardware draw may address. dxvk reports 8 on a hardware device but uploads
// only slots 0 to 7, so a vertex naming slot 8 is blended with a matrix nobody wrote. Native D3D9 drivers address slot 8
static inline uint32 UsableBlendMatrixIndex()
{
	uint32 nCap = (uint32)g_Device.GetDeviceCaps()->MaxVertexBlendMatrixIndex;
#ifdef USE_DXVK
	if (nCap > 0)
		--nCap;
#endif
	return nCap;
}

// Splits a mesh across several palette-sized draws so it stays on hardware vertex processing.
// D3D9's indexed vertex blending addresses D3DTS_WORLDMATRIX(i) with a per-vertex byte, and
// MaxVertexBlendMatrixIndex bounds i. A piece naming a node past it falls to software vertex
// processing, which cost NOLF 35.9ms of a 36.2ms frame. Shipped LTB models were partitioned at
// export, but model_abc.cpp emits one render object per ABC piece, skinned against as many nodes
// as the artist used.
// So triangles are gathered into groups whose union of nodes fits the palette, the vertex data is
// rebuilt de-indexed per group with node bytes rewritten to slot numbers, and Render walks the
// groups. A mesh that already fits is left exactly as it was, and one triangle naming more nodes
// than the palette holds leaves the mesh on software.
bool CD3DSkelMesh::PartitionBonePalette()
{
	if (!g_CV_BonePalettePartition)
		return false;
	if (m_eRenderMethod != eD3DRenderMatrixPalettes)
		return false;
	if (m_bNonFixPipeData)			// A vertex shader addresses its own constants
		return false;
	if (!m_pVertData[0] || !m_pIndexData || !m_iPolyCount)
		return false;

	// Only the single-stream case. Nothing that reaches here has a second one
	if (m_VertStreamFlags[1] || m_VertStreamFlags[2] || m_VertStreamFlags[3])
		return false;

	const uint32 nCap = UsableBlendMatrixIndex();

	// Already inside the cap, BeginRender's own test. m_iMaxBone is the highest slot addressed
	// whether or not the file re-indexed its bones, so shipped re-indexed meshes are left alone
	if (m_iMaxBone <= nCap)
		return false;

	uint32 nSlots = nCap + 1;
	if (nSlots > kMaxPaletteSlots)
		nSlots = kMaxPaletteSlots;	// Using fewer slots than offered is always safe
	if (nSlots < 2)
		return false;

	// De-indexing costs three vertices per triangle, and the index buffer is 16-bit
	const uint32 nNewVerts = m_iPolyCount * 3;
	if (nNewVerts > 65535)
		return false;

	uint32 iVertFlags = 0, iVertexSize = 0, iUVSets = 0;
	bool bNonFix = false;
	GetVertexFlags_and_Size(m_VertType, m_VertStreamFlags[0], iVertFlags, iVertexSize, iUVSets, bNonFix);
	if (!iVertexSize)
		return false;

	// The node bytes sit in the last beta slot: position, (m_iMaxBonesPerVert - 1) float weights,
	// then four bytes (D3DFVF_LASTBETA_UBYTE4)
	const uint32 iIndexOffset = sizeof(float) * 3 + sizeof(float) * (m_iMaxBonesPerVert - 1);
	if (iIndexOffset + 4 > iVertexSize)
		return false;

	const uint8*  pSrcVerts = m_pVertData[0];
	const uint16* pSrcIdx   = (const uint16*)m_pIndexData;

	// Pass one: which nodes each triangle names, held for the whole mesh so the grouping sweep
	// doesn't recompute it
	uint8* pTriBones = NULL;			// kMaxBonesPerTri per triangle
	uint8* pTriBoneCount = NULL;
	uint16* pTriGroup = NULL;			// Group id, 0xFFFF until assigned
	LT_MEM_TRACK_ALLOC(pTriBones = new uint8[m_iPolyCount * kMaxBonesPerTri], LT_MEM_TYPE_RENDERER);
	LT_MEM_TRACK_ALLOC(pTriBoneCount = new uint8[m_iPolyCount], LT_MEM_TYPE_RENDERER);
	LT_MEM_TRACK_ALLOC(pTriGroup = new uint16[m_iPolyCount], LT_MEM_TYPE_RENDERER);
	if (!pTriBones || !pTriBoneCount || !pTriGroup)
	{
		delete[] pTriBones; delete[] pTriBoneCount; delete[] pTriGroup;
		return false;
	}

	bool bOK = true;
	for (uint32 iTri = 0; iTri < m_iPolyCount && bOK; ++iTri)
	{
		uint8* pBones = pTriBones + iTri * kMaxBonesPerTri;
		uint32 nTriBones = 0;
		pTriGroup[iTri] = 0xFFFF;

		for (uint32 c = 0; c < 3 && bOK; ++c)
		{
			const uint32 iVert = pSrcIdx[iTri * 3 + c];
			if (iVert >= m_iVertCount)
			{
				bOK = false;
				break;
			}
			const uint8* pIdx = pSrcVerts + iVert * iVertexSize + iIndexOffset;
			for (uint32 k = 0; k < m_iMaxBonesPerVert && k < 4; ++k)
			{
				const uint8 nBone = m_bReIndexedBones
					? (uint8)m_pReIndexedBoneList[pIdx[k]]
					: pIdx[k];
				uint32 j = 0;
				for (; j < nTriBones; ++j)
				{
					if (pBones[j] == nBone)
						break;
				}
				if (j == nTriBones)
				{
					if (nTriBones == kMaxBonesPerTri)
					{
						bOK = false;			// Can't happen: 3 verts x 4 nodes
						break;
					}
					pBones[nTriBones++] = nBone;
				}
			}
		}

		// A triangle that alone exceeds the palette can't be drawn under any grouping
		if (nTriBones > nSlots)
			bOK = false;

		pTriBoneCount[iTri] = (uint8)nTriBones;
	}

	if (!bOK)
	{
		delete[] pTriBones; delete[] pTriBoneCount; delete[] pTriGroup;
		return false;
	}

	// Pass two: fill each group before opening the next. Not in triangle order, because an ABC
	// piece's triangles are not bone-coherent: taking them in order made 88 groups for a
	// 1,000-triangle body, and sweeping every remaining triangle makes 9
	uint32 nGroups = 0;
	uint32 nGroupCap = 8;
	PaletteGroup* pGroups = NULL;
	LT_MEM_TRACK_ALLOC(pGroups = new PaletteGroup[nGroupCap], LT_MEM_TYPE_RENDERER);
	if (!pGroups)
	{
		delete[] pTriBones; delete[] pTriBoneCount; delete[] pTriGroup;
		return false;
	}

	uint32 nAssigned = 0;
	uint32 iScanFrom = 0;
	while (nAssigned < m_iPolyCount)
	{
		if (nGroups == nGroupCap)
		{
			PaletteGroup* pBigger = NULL;
			LT_MEM_TRACK_ALLOC(pBigger = new PaletteGroup[nGroupCap * 2], LT_MEM_TYPE_RENDERER);
			if (!pBigger)
			{
				delete[] pGroups; delete[] pTriBones; delete[] pTriBoneCount; delete[] pTriGroup;
				return false;
			}
			memcpy(pBigger, pGroups, sizeof(PaletteGroup) * nGroups);
			delete[] pGroups;
			pGroups = pBigger;
			nGroupCap *= 2;
		}

		PaletteGroup& grp = pGroups[nGroups];
		memset(&grp, 0, sizeof(PaletteGroup));

		// Everything before iScanFrom is assigned
		while (iScanFrom < m_iPolyCount && pTriGroup[iScanFrom] != 0xFFFF)
			++iScanFrom;

		for (uint32 iTri = iScanFrom; iTri < m_iPolyCount; ++iTri)
		{
			if (pTriGroup[iTri] != 0xFFFF)
				continue;

			const uint8* pBones = pTriBones + iTri * kMaxBonesPerTri;
			const uint32 nTriBones = pTriBoneCount[iTri];

			uint32 nWould = grp.nBones;
			for (uint32 t = 0; t < nTriBones; ++t)
			{
				uint32 j = 0;
				for (; j < grp.nBones; ++j)
				{
					if (grp.aBone[j] == pBones[t])
						break;
				}
				if (j == grp.nBones)
					++nWould;
			}
			if (nWould > nSlots)
				continue;

			for (uint32 t = 0; t < nTriBones; ++t)
			{
				uint32 j = 0;
				for (; j < grp.nBones; ++j)
				{
					if (grp.aBone[j] == pBones[t])
						break;
				}
				if (j == grp.nBones)
					grp.aBone[grp.nBones++] = pBones[t];
			}

			pTriGroup[iTri] = (uint16)nGroups;
			grp.iPolyCount++;
			grp.iVertCount += 3;
			++nAssigned;
		}

		// The seed triangle always fits an empty group, so this can't happen
		if (grp.iPolyCount == 0)
		{
			delete[] pGroups; delete[] pTriBones; delete[] pTriBoneCount; delete[] pTriGroup;
			return false;
		}
		++nGroups;

		// 0xFFFF is the unassigned marker
		if (nGroups >= 0xFFFF)
		{
			delete[] pGroups; delete[] pTriBones; delete[] pTriBoneCount; delete[] pTriGroup;
			return false;
		}
	}

	delete[] pTriBones;
	delete[] pTriBoneCount;

	if (nGroups == 0)
	{
		delete[] pGroups; delete[] pTriGroup;
		return false;
	}

	// Rebuild the vertex data de-indexed, in group order, with each vertex's node bytes rewritten
	// to its group's slots. Built in fresh buffers, so every refusal above leaves the mesh untouched
	uint8* pNewVerts = NULL;
	LT_MEM_TRACK_ALLOC(pNewVerts = new uint8[iVertexSize * nNewVerts], LT_MEM_TYPE_RENDERER);
	uint8* pNewIdx = NULL;
	LT_MEM_TRACK_ALLOC(pNewIdx = new uint8[sizeof(uint16) * nNewVerts], LT_MEM_TYPE_RENDERER);
	if (!pNewVerts || !pNewIdx)
	{
		delete[] pGroups;
		delete[] pTriGroup;
		delete[] pNewVerts;
		delete[] pNewIdx;
		return false;
	}

	uint16* pNewIdx16 = (uint16*)pNewIdx;
	uint32 iOut = 0;
	for (uint32 g = 0; g < nGroups; ++g)
	{
		PaletteGroup& grp = pGroups[g];
		grp.iFirstVert  = iOut;
		grp.iStartIndex = iOut;

		for (uint32 iTri = 0; iTri < m_iPolyCount; ++iTri)
		{
			if (pTriGroup[iTri] != g)
				continue;
			for (uint32 c = 0; c < 3; ++c)
			{
				const uint32 iSrcVert = pSrcIdx[iTri * 3 + c];
				uint8* pDst = pNewVerts + iOut * iVertexSize;
				memcpy(pDst, pSrcVerts + iSrcVert * iVertexSize, iVertexSize);

				uint8* pIdx = pDst + iIndexOffset;
				for (uint32 k = 0; k < 4; ++k)
				{
					// Slots past this vertex's own count get slot 0, a real matrix at zero weight
					if (k >= m_iMaxBonesPerVert)
					{
						pIdx[k] = 0;
						continue;
					}
					const uint8 nBone = m_bReIndexedBones
						? (uint8)m_pReIndexedBoneList[pIdx[k]]
						: pIdx[k];
					uint8 nSlot = 0;
					for (uint32 j = 0; j < grp.nBones; ++j)
					{
						if (grp.aBone[j] == nBone)
						{
							nSlot = (uint8)j;
							break;
						}
					}
					pIdx[k] = nSlot;
				}

				pNewIdx16[iOut] = (uint16)iOut;
				++iOut;
			}
		}
	}
	delete[] pTriGroup;

	delete[] m_pVertData[0];
	delete[] m_pIndexData;
	m_pVertData[0] = pNewVerts;
	m_pIndexData   = pNewIdx;
	m_iVertCount   = nNewVerts;

	// The groups carry real node indices, so the file's re-index list must not apply again
	if (m_pReIndexedBoneList)
	{
		delete[] m_pReIndexedBoneList;
		m_pReIndexedBoneList = NULL;
	}
	m_bReIndexedBones = false;

	// Kept in step for anything that reads them, including BeginRender's cap test
	m_iMinBone = 0;
	m_iMaxBone = 0;
	for (uint32 g = 0; g < nGroups; ++g)
	{
		if (pGroups[g].nBones > 0 && (pGroups[g].nBones - 1) > m_iMaxBone)
			m_iMaxBone = pGroups[g].nBones - 1;
	}

	m_pPaletteGroups = pGroups;
	m_nPaletteGroups = nGroups;

	return true;
}

void CD3DSkelMesh::Reset()
{
	m_VBController.Reset();
	m_iMaxBonesPerVert	= 0;
	m_iMaxBonesPerTri	= 0;
	m_iVertCount		= 0;
	m_iPolyCount		= 0;
	m_eRenderMethod		= eD3DRenderDirect;
	m_iBoneSetCount		= 0;
	m_pBoneSetArray		= NULL;
	m_VertType			= eNO_WORLD_BLENDS;
	m_bSWVertProcessing	= ((g_Device.GetDeviceCaps()->DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) == 0) ? true : false;


	m_bSWVSBuffers = false;

	// Use software processing for shaders ? 
	if ( g_Device.GetDeviceCaps()->VertexShaderVersion < D3DVS_VERSION(1,1) )
		m_bSWVSBuffers = true;

	// in case software has been forced 
	if ( g_CV_ForceSWVertProcess )
		m_bSWVertProcessing = true;

	m_pIndexData		= NULL;
	m_bNonFixPipeData	= false;
	m_bReIndexedBones	= false;
	m_pReIndexedBoneList= NULL;
	m_nPaletteGroups	= 0;
	m_pPaletteGroups	= NULL;

	for (uint32 i = 0; i < 4; ++i)
		m_pVertData[i] = NULL;

	m_pDrawVB			= &m_VBController;
}

void CD3DSkelMesh::FreeAll()
{
	m_VBController.FreeAll();
	m_LT1Warble.Free();
	if (m_pBoneSetArray)
	{
		delete[] m_pBoneSetArray;
		m_pBoneSetArray = NULL;
	}
	if (m_pIndexData)
	{
		delete[] m_pIndexData;
		m_pIndexData = NULL;
	}
	if (m_pReIndexedBoneList)
	{
		delete[] m_pReIndexedBoneList;
		m_pReIndexedBoneList = NULL;
	}
	if (m_pPaletteGroups)
	{
		delete[] m_pPaletteGroups;
		m_pPaletteGroups = NULL;
	}
	m_nPaletteGroups = 0;
	for (uint32 i = 0; i < 4; ++i)
	{
		if (m_pVertData[i])
		{
			delete[] m_pVertData[i];
			m_pVertData[i] = NULL;
		}
	}

	Reset();
}

bool CD3DSkelMesh::Load(ILTStream& File, LTB_Header& LTBHeader)
{
	if (LTBHeader.m_iFileType != LTB_D3D_MODEL_FILE)
	{
		OutputDebugString("Error: Wrong file type in CD3DSkelMesh::Load\n");
		return false;
	}
	if (LTBHeader.m_iVersion  != CD3D_LTB_LOAD_VERSION)
	{
		OutputDebugString("Error: Wrong file version in CD3DSkelMesh::Load\n");
		return false;
	}

	// Read in the basics...
	uint32 iObjSize; File.Read(&iObjSize,sizeof(iObjSize));
	uint32 iObjStart = 0; File.GetPos(&iObjStart);
	File.Read(&m_iVertCount,sizeof(m_iVertCount));
	File.Read(&m_iPolyCount,sizeof(m_iPolyCount));
	File.Read(&m_iMaxBonesPerTri,sizeof(m_iMaxBonesPerTri));
	File.Read(&m_iMaxBonesPerVert,sizeof(m_iMaxBonesPerVert));
	File.Read(&m_bReIndexedBones,sizeof(m_bReIndexedBones));
	File.Read(&m_VertStreamFlags[0],sizeof(uint32)*4);

	// Are we using Matrix Palettes...
	bool bUseMatrixPalettes;
	File.Read(&bUseMatrixPalettes,sizeof(bUseMatrixPalettes));

	if (bUseMatrixPalettes)
	{
		m_eRenderMethod = eD3DRenderMatrixPalettes;
		return Load_MP(File);
	}
	else
	{
		m_eRenderMethod = eD3DRenderDirect;
		if (!Load_RD(File))
			return false;

		// A mesh converted from ABC v6 carries its LT1 warble data after the bone sets. Nothing else writes it,
		// and a mesh without it is left as read. The warble rewrites stream 0, the only one the converter emits
		if (!m_VertStreamFlags[1] && !m_VertStreamFlags[2] && !m_VertStreamFlags[3] &&
			m_LT1Warble.LoadOptional(File, iObjStart + iObjSize))
		{
			m_LT1Warble.BindSets(m_pBoneSetArray, m_iBoneSetCount, m_iVertCount);
		}
		return true;
	}
}

bool CD3DSkelMesh::Load_RD(ILTStream& File)
{
	// What type of Vert do we need?
	switch (m_iMaxBonesPerTri)
	{
	case 1  : m_VertType = eNO_WORLD_BLENDS; break;
	case 2  : m_VertType = eNONINDEXED_B1; break;
	case 3  : m_VertType = eNONINDEXED_B2; break;
	case 4  : m_VertType = eNONINDEXED_B3; break;
	default : assert(0); return false;
	}

	// Read in our Verts...
	for (uint32 i=0;i<4;++i)
	{
		if (!m_VertStreamFlags[i]) continue;

		uint32 iVertexSize	= 0;									// Figure out the vertex size...
		uint32 iVertFlags	= 0;
		uint32 iUVSets		= 0;
		GetVertexFlags_and_Size(m_VertType,m_VertStreamFlags[i],iVertFlags,iVertexSize,iUVSets,m_bNonFixPipeData);

		uint32 iSize = iVertexSize * m_iVertCount;					// Alloc the VertData...
		LT_MEM_TRACK_ALLOC(m_pVertData[i] = new uint8[iSize],LT_MEM_TYPE_RENDERER);
		File.Read(m_pVertData[i],iSize);
	}

	// Read in pIndexList...
	LT_MEM_TRACK_ALLOC(m_pIndexData = new uint8[sizeof(uint16) * m_iPolyCount * 3],LT_MEM_TYPE_RENDERER);
	File.Read(m_pIndexData,sizeof(uint16) * m_iPolyCount * 3);

	// Allocate and read in the BoneSets...
	File.Read(&m_iBoneSetCount,sizeof(m_iBoneSetCount));
	LT_MEM_TRACK_ALLOC(m_pBoneSetArray = new BoneSetListItem[m_iBoneSetCount],LT_MEM_TYPE_RENDERER);
	if (!m_pBoneSetArray)
		return false;
	File.Read(m_pBoneSetArray,sizeof(BoneSetListItem)*m_iBoneSetCount);

	// Create the VBs and stuff...
	ReCreateObject();

	return true;
}

bool CD3DSkelMesh::Load_MP(ILTStream& File)
{
	// Read in out Min/Max Bones (effecting this guy)...
	File.Read(&m_iMinBone,sizeof(m_iMinBone));
	File.Read(&m_iMaxBone,sizeof(m_iMaxBone));

	// What type of Vert do we need?
	switch (m_iMaxBonesPerVert)
	{
	case 2  : m_VertType = eINDEXED_B1; break;
	case 3  : m_VertType = eINDEXED_B2; break;
	case 4  : m_VertType = eINDEXED_B3; break;
	default : assert(0); return false;
	}

	// If we are using re-indexed bones, read them in...
	if (m_bReIndexedBones)
	{
		uint32 iBoneCount = 0;
		File.Read(&iBoneCount,sizeof(iBoneCount));
		assert(iBoneCount < 10000 && "Crazy bone count, checked your packed model format.");
		LT_MEM_TRACK_ALLOC(m_pReIndexedBoneList = new uint32[iBoneCount],LT_MEM_TYPE_RENDERER);
		File.Read(m_pReIndexedBoneList,sizeof(uint32)*iBoneCount);
	}

	// Read in our Verts...
	for (uint32 i=0;i<4;++i)
	{
		if (!m_VertStreamFlags[i])
			continue;

		uint32 iVertexSize	= 0;									// Figure out the vertex size...
		uint32 iVertFlags	= 0;
		uint32 iUVSets		= 0;
		GetVertexFlags_and_Size(m_VertType,m_VertStreamFlags[i],iVertFlags,iVertexSize,iUVSets,m_bNonFixPipeData);

		uint32 iSize = iVertexSize * m_iVertCount;					// Alloc the VertData...
		LT_MEM_TRACK_ALLOC(m_pVertData[i] = new uint8[iSize],LT_MEM_TYPE_RENDERER);
		File.Read(m_pVertData[i],iSize);
	}

	// Read in pIndexList...
	LT_MEM_TRACK_ALLOC(m_pIndexData = new uint8[sizeof(uint16) * m_iPolyCount * 3],LT_MEM_TYPE_RENDERER);
	File.Read(m_pIndexData,sizeof(uint16) * m_iPolyCount * 3);

	// Before the buffers are built, because this may rewrite the copies ReCreateObject uploads
	PartitionBonePalette();

	// Create the VBs and stuff...
	ReCreateObject();

	return true;
}

// Create the VBs and stuff from our sys mem copies...
void CD3DSkelMesh::ReCreateObject()
{
	// Create our VB...
	for (uint32 i=0;i<4;++i)
	{
		if (!m_VertStreamFlags[i])
			continue;

		if (!m_VBController.CreateStream(i, m_iVertCount, m_VertStreamFlags[i], m_VertType, false, true, m_bSWVertProcessing))
		{
			FreeAll();
			return;
		}
	}

	if (!m_VBController.CreateIndexBuffer(m_iPolyCount*3,false,true,m_bSWVertProcessing))
	{
		FreeAll();
		return;
	}

	// Read in our Verts...
	for (int i=0;i<4;++i)
	{
		if (!m_VertStreamFlags[i])
			continue;

		m_VBController.Lock((VertexBufferController::VB_TYPE)(VertexBufferController::eVERTSTREAM0 + i),false);

		uint8* pVertData = (uint8*)m_VBController.getVertexData(i);
		uint32 iSize = m_VBController.getVertexSize(i) * m_iVertCount;
		memcpy(pVertData,m_pVertData[i],iSize);

		m_VBController.UnLock((VertexBufferController::VB_TYPE)(VertexBufferController::eVERTSTREAM0 + i));
	}

	// Read in pIndexList...
	m_VBController.Lock(VertexBufferController::eINDEX,false);
	memcpy(m_VBController.getIndexData(),m_pIndexData,sizeof(uint16) * m_iPolyCount * 3);
	m_VBController.UnLock(VertexBufferController::eINDEX);
}

// We're loosing focus, free the stuff...
void CD3DSkelMesh::FreeDeviceObjects()
{
	m_VBController.FreeAll();										// Free our VB...
	m_LT1Warble.FreeDeviceObjects();
}

// Skinned from the system memory copies, each bone set by its first bone
uint32 CD3DSkelMesh::GetLT1ShadowVerts(DDMatrix* pTransforms, LTVector* pOut, uint32 nMaxVerts) const
{
	if (!m_pVertData[0] || !m_pIndexData || !m_pBoneSetArray || !pTransforms)
		return 0;

	uint32 iVertexSize = 0, iVertFlags = 0, iUVSets = 0;
	bool bNonFixPipe = false;
	GetVertexFlags_and_Size(m_VertType, m_VertStreamFlags[0], iVertFlags, iVertexSize, iUVSets, bNonFixPipe);
	if (iVertexSize < 12)
		return 0;

	const uint16* pIdx = (const uint16*)m_pIndexData;
	uint32 nOut = 0;
	uint32 iCurrentPolyIndex = 0;
	for (uint32 iBoneSet = 0; iBoneSet < m_iBoneSetCount; ++iBoneSet)
	{
		const BoneSetListItem& set = m_pBoneSetArray[iBoneSet];
		const DDMatrix& m = pTransforms[set.BoneSetArray[0]];
		for (uint32 i = iCurrentPolyIndex; i + 2 < set.iIndexIntoIndexBuff; i += 3)
		{
			if (nOut + 3 > nMaxVerts)
				return nOut;
			for (uint32 c = 0; c < 3; ++c)
			{
				uint32 iv = pIdx[i + c];
				if (iv >= m_iVertCount) { pOut[nOut++].Init(); continue; }
				const float* p = (const float*)(m_pVertData[0] + iv * iVertexSize);
				pOut[nOut++].Init(p[0] * m._11 + p[1] * m._21 + p[2] * m._31 + m._41,
								  p[0] * m._12 + p[1] * m._22 + p[2] * m._32 + m._42,
								  p[0] * m._13 + p[1] * m._23 + p[2] * m._33 + m._43);
			}
		}
		iCurrentPolyIndex = set.iIndexIntoIndexBuff;
	}
	return nOut;
}

inline int32 CD3DSkelMesh::SetTransformsToBoneSet(BoneSetListItem* pBoneSet,DDMatrix* pTransforms, int32 nNumMatrices)
{
	int32 iCurrBone;
	for (iCurrBone=0; iCurrBone < 4; ++iCurrBone) 
	{
		if (pBoneSet->BoneSetArray[iCurrBone] == 0xFF)
		{
			/*
			D3DXMATRIX mMat;
			//D3DXMatrixIdentity(&mMat);
			ZeroMemory(&mMat, sizeof(D3DXMATRIX));
			g_RenderStateMgr.SetTransform(D3DTS_WORLDMATRIX(iCurrBone),&mMat);
			continue;
			*/
			
			break;
		}

		g_RenderStateMgr.SetTransform(D3DTS_WORLDMATRIX(iCurrBone),&pTransforms[pBoneSet->BoneSetArray[iCurrBone]]);
	}



	if(nNumMatrices != iCurrBone)
	{
		if( g_CV_Use0WeightsForDisable )
		{
			// ATI requires 0 weights instead of disable
			switch (iCurrBone) 
			{
				case 1: 
					PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_0WEIGHTS); 
					break;
				case 2: 
					PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_1WEIGHTS); 
					break;
				case 3: 
					PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_2WEIGHTS); 
					break;
				case 4: 
					PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_3WEIGHTS); 
					break;
				default: 
					PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_DISABLE); 
					ASSERT(0);
					break;
			}
		}
		else
		{
			// but NVIDIA uses disable instead of 0 weights (only on 440MX)
			switch (iCurrBone)
			{
				case 2: 
					PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_1WEIGHTS); 
					break;
				case 3: 
					PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_2WEIGHTS); 
					break;
				case 4: 
					PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_3WEIGHTS); 
					break;
				default: 
					PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_DISABLE);
					break;
			}
		}
	}

	return (iCurrBone-1);
}

// The palette for one partition group: slot j takes the group's j'th node
inline void CD3DSkelMesh::SetMatrixPaletteFromList(const uint8* pBones, uint32 nBones, DDMatrix* pTransforms)
{
	for (uint32 i = 0; i < nBones; ++i)
		g_RenderStateMgr.SetTransform(D3DTS_WORLDMATRIX(i), &pTransforms[pBones[i]]);

	SetVertexBlendForBonesPerVert();
}

inline void CD3DSkelMesh::SetVertexBlendForBonesPerVert()
{
	switch (m_iMaxBonesPerVert)
	{
		case 2 : PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_1WEIGHTS); break;
		case 3 : PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_2WEIGHTS); break;
		case 4 : PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_3WEIGHTS); break;
		default: PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_DISABLE);  break;
	}
}

inline uint32 CD3DSkelMesh::SetMatrixPalette(uint32 MinBone,uint32 MaxBone,DDMatrix* pTransforms)
{
	for (uint32 i=MinBone;i<=MaxBone;++i)
	{
		if (m_bReIndexedBones)
		{
			g_RenderStateMgr.SetTransform(D3DTS_WORLDMATRIX(i),&pTransforms[m_pReIndexedBoneList[i]]);
		}
		else
		{
			g_RenderStateMgr.SetTransform(D3DTS_WORLDMATRIX(i),&pTransforms[i]);
		}
	}

	switch (m_iMaxBonesPerVert)
	{
		case 2 : 
			{
				PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_1WEIGHTS); 
				break;
			}
		case 3 :
			{
				PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_2WEIGHTS); 
				break;
			}
		case 4 : 
			{
				PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_3WEIGHTS); 
				break;
			}
		default: 
			{
				PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_DISABLE);
			}
	}

	return (MaxBone-MinBone);
}

// THIS Function should be removed when we go to the full render object implementation - it's
//	temporary on the path to full render objects. The D3D pipe render model path call this guy to do
//	the transform and lighting stuff.
void CD3DSkelMesh::Render(ModelInstance *pInstance, DDMatrix* pD3DTransforms, CD3DRenderStyle* pRenderStyle, uint32 iRenderPass)
{
	switch (m_eRenderMethod)
	{
		case eD3DRenderDirect :
		{	// We need to do the bone walk, but we can render direct (they've been pre-processed into triangle group/bone group order)...
			uint32 iCurrentPolyIndex = 0;
			int32 nNumActiveBones = -1;
			for( int32 iBoneSet = 0; (iBoneSet < (int32)m_iBoneSetCount) ; ++iBoneSet )
			{
				BoneSetListItem* pBoneSet = &m_pBoneSetArray[iBoneSet];

				// LT1 models get one bone set per skeleton node, so hiding a node skips its set.
				// iCurrentPolyIndex still advances, as the next set's draw count is taken from it
				if (pInstance && pInstance->IsNodeHidden(pBoneSet->BoneSetArray[0]))
				{
					iCurrentPolyIndex = pBoneSet->iIndexIntoIndexBuff;
					continue;
				}

				nNumActiveBones = SetTransformsToBoneSet(pBoneSet,pD3DTransforms, nNumActiveBones);

				// Set the vertex shader constants.
				if (m_pVertexShader != NULL)
				{
					// Let the client set some constants.
					if (NULL != i_client_shell)
					{
						i_client_shell->OnVertexShaderSetConstants(m_pVertexShader, iRenderPass, pRenderStyle, pInstance,
																   LTShaderDeviceStateImp::GetSingleton());
					}

					// Send the constants to the video card.
					LTVertexShaderMgr::GetSingleton().SetVertexShaderConstants(m_pVertexShader);
				}

				// Set the pixel shader constants.
				if (m_pPixelShader != NULL)
				{
					// Let the client set some constants.
					if (NULL != i_client_shell)
					{
						i_client_shell->OnPixelShaderSetConstants(m_pPixelShader, iRenderPass, pRenderStyle, pInstance,
																  LTShaderDeviceStateImp::GetSingleton());
					}

					// Send the constants to the video card.
					LTPixelShaderMgr::GetSingleton().SetPixelShaderConstants(m_pPixelShader);
				}

				RSD3DOptions rsD3DOptions;
				pRenderStyle->GetDirect3D_Options(&rsD3DOptions);
#ifdef USE_ID3DXEFFECT
				if(rsD3DOptions.bUseEffectShader)
				{
					LTEffectImpl* _pEffect = (LTEffectImpl*)LTEffectShaderMgr::GetSingleton().GetEffectShader(rsD3DOptions.EffectShaderID);

					ID3DXEffect* pEffect = _pEffect->GetEffect();
				
					if(pEffect)
					{
						i_client_shell->OnEffectShaderSetParams((LTEffectShader*)_pEffect, pRenderStyle, pInstance, LTShaderDeviceStateImp::GetSingleton());
						pEffect->SetInt("BoneCount", nNumActiveBones);
						pEffect->CommitChanges();
					}
				}
#endif
				m_pDrawVB->Render(	pBoneSet->iFirstVertIndex,
										iCurrentPolyIndex,
										pBoneSet->iVertCount,
										(pBoneSet->iIndexIntoIndexBuff - iCurrentPolyIndex)/3);



				iCurrentPolyIndex = pBoneSet->iIndexIntoIndexBuff;

				IncFrameStat(eFS_ModelRender_NumSkeletalRenderObjects, 1);
			}

			break;
		}
		case eD3DRenderMatrixPalettes :
		{
			// LT2ModelLights: the same palette and draws, with the skinning and LT2's per-vertex lighting done by a shader.
			// Only for the plain fixed-function mesh on hardware vertex processing, and LT2ModelLight_Begin declines any
			// pass or instance it cannot draw exactly.
			bool bLT2 = false;
			if (!m_bSWVertProcessing && !m_pVertexShader && !m_bNonFixPipeData &&
				!m_VertStreamFlags[1] && !m_VertStreamFlags[2] && !m_VertStreamFlags[3])
			{
				uint32 iVertFlags = 0, iVertexSize = 0, iUVSets = 0;
				bool bNonFix = false;
				GetVertexFlags_and_Size(m_VertType, m_VertStreamFlags[0], iVertFlags, iVertexSize, iUVSets, bNonFix);
				uint32 nSlots = m_iMaxBone + 1;
				if (m_nPaletteGroups)
				{
					nSlots = 0;
					for (uint32 g = 0; g < m_nPaletteGroups; ++g)
						nSlots = LTMAX(nSlots, m_pPaletteGroups[g].nBones);
				}
				bLT2 = LT2ModelLight_Begin(pInstance, pRenderStyle, iRenderPass, m_iMaxBonesPerVert,
										   iVertexSize, iUVSets, nSlots);
			}

			// A partitioned mesh is several palette-sized draws. PartitionBonePalette refuses a mesh with non-fixed-function data,
			// so no shader constants apply here.
			if (m_nPaletteGroups)
			{
				for (uint32 g = 0; g < m_nPaletteGroups; ++g)
				{
					const PaletteGroup& grp = m_pPaletteGroups[g];
					if (bLT2)
						LT2ModelLight_SetPaletteSlots(pD3DTransforms, grp.aBone, grp.nBones);
					else
						SetMatrixPaletteFromList(grp.aBone, grp.nBones, pD3DTransforms);
					m_VBController.Render(grp.iFirstVert, grp.iStartIndex,
					                      grp.iVertCount, grp.iPolyCount);
					IncFrameStat(eFS_ModelRender_NumSkeletalRenderObjects, 1);
				}
				if (bLT2)
					LT2ModelLight_End(m_VBController.getVertexFormat(0));
				break;
			}

			if (bLT2)
			{
				LT2ModelLight_SetPaletteRange(pD3DTransforms, m_iMinBone, m_iMaxBone,
											  m_bReIndexedBones ? m_pReIndexedBoneList : NULL);
				m_VBController.Render(0, 0, m_iVertCount, m_iPolyCount);
				LT2ModelLight_End(m_VBController.getVertexFormat(0));
				break;
			}

			uint32 nNumActiveBones = SetMatrixPalette(m_iMinBone,m_iMaxBone,pD3DTransforms);

			// Set the vertex shader constants.
			if (m_pVertexShader != NULL)
			{
				// Let the client set some constants.
				if (NULL != i_client_shell)
				{
					i_client_shell->OnVertexShaderSetConstants(m_pVertexShader, iRenderPass, pRenderStyle, pInstance,
															   LTShaderDeviceStateImp::GetSingleton());
				}

				// Send the constants to the video card.
				LTVertexShaderMgr::GetSingleton().SetVertexShaderConstants(m_pVertexShader);
			}

			// Set the pixel shader constants.
			if (m_pPixelShader != NULL)
			{
				// Let the client set some constants.
				if (NULL != i_client_shell)
				{
					i_client_shell->OnPixelShaderSetConstants(m_pPixelShader, iRenderPass, pRenderStyle, pInstance,
															  LTShaderDeviceStateImp::GetSingleton());
				}

				// Send the constants to the video card.
				LTPixelShaderMgr::GetSingleton().SetPixelShaderConstants(m_pPixelShader);
			}

			RSD3DOptions rsD3DOptions;
			pRenderStyle->GetDirect3D_Options(&rsD3DOptions);
#ifdef USE_ID3DXEFFECT
			if(rsD3DOptions.bUseEffectShader)
			{
				LTEffectImpl* _pEffect = (LTEffectImpl*)LTEffectShaderMgr::GetSingleton().GetEffectShader(rsD3DOptions.EffectShaderID);

				ID3DXEffect* pEffect = _pEffect->GetEffect();

				if(pEffect)
				{
					i_client_shell->OnEffectShaderSetParams((LTEffectShader*)_pEffect, pRenderStyle, pInstance, LTShaderDeviceStateImp::GetSingleton());
					pEffect->SetInt("BoneCount", nNumActiveBones);
					pEffect->CommitChanges();
				}
			}
#endif
			m_VBController.Render(0,0,m_iVertCount,m_iPolyCount);

			break;
		}
	}
}

void CD3DSkelMesh::BeginRender(DDMatrix* pD3DTransforms, CD3DRenderStyle* pRenderStyle, uint32 iRenderPass)
{

// [dlj] remove this because DX9 doesn't have this bug

	// DX8 has bug with table fog with blended meshes...
//	PD3DDEVICE->GetRenderState(D3DRS_FOGTABLEMODE, &m_nPrevFogTableMode);
//	PD3DDEVICE->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
//	PD3DDEVICE->GetRenderState(D3DRS_FOGVERTEXMODE, &m_nPrevFogVertexMode);
//	PD3DDEVICE->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);

	// Do we need to do software vert processing...
	bool bSoftwareProcessing = m_bSWVertProcessing;

	// Check if we need to do software processing...
	switch (m_eRenderMethod)
	{
	case eD3DRenderDirect			:
		if (m_iMaxBonesPerTri > g_Device.GetDeviceCaps()->MaxVertexBlendMatrices)
		{
			bSoftwareProcessing = true;
		}
		break;
	case eD3DRenderMatrixPalettes	:
		// The cap limits the highest index, and these indices are absolute node indices.
		// The old test used the span, so a piece with few but high bones drew nothing.
		// The spec's halving for normals isn't applied: index 8 against a cap of 8 draws.
		// Only converted ABC models take this path. A partitioned mesh addresses only its group slots.
		if (!m_nPaletteGroups &&
		    m_iMaxBone > UsableBlendMatrixIndex())
		{
			bSoftwareProcessing = true;
		}
		break;
	}

	// If not already software vertex processing then set 
	if (!m_bSWVertProcessing && bSoftwareProcessing)
	{
		m_bSWVertProcessing = true;
		FreeDeviceObjects();
		ReCreateObject();
	}


	// If this pass has a vertex shader, use it.
	RSD3DRenderPass *pPass = pRenderStyle->GetRenderPass_D3DOptions(iRenderPass);
	if (NULL != pPass &&
	    pPass->bUseVertexShader &&
		pPass->VertexShaderID != LTVertexShader::VERTEXSHADER_INVALID)
	{
		if ( m_bSWVSBuffers && !m_bSWVertProcessing )
		{
			m_bSWVertProcessing = true;
			FreeDeviceObjects();
			ReCreateObject();
		}

		// Store the pointer to the actual shader during rendering.
		m_pVertexShader = LTVertexShaderMgr::GetSingleton().GetVertexShader(pPass->VertexShaderID);
		if (m_pVertexShader != NULL)
		{
			// Install the shader.
			if (!LTVertexShaderMgr::GetSingleton().InstallVertexShader(m_pVertexShader))
			{
				m_pVertexShader = NULL;
				return;
			}
		}
	}
	else if (!m_VBController.getVertexFormat(0) || m_bNonFixPipeData)
	{

		RSD3DOptions rsD3DOptions;
		pRenderStyle->GetDirect3D_Options(&rsD3DOptions);
		if(!rsD3DOptions.bUseEffectShader)
		{
			return; // This is a non fixed function pipe VB - bail out...
		}

		//return;				// This is a non fixed function pipe VB - bail out...
	}
	else if (FAILED(g_RenderStateMgr.SetVertexShader(m_VBController.getVertexFormat(0))))
	{
		return;
	}

	// If this pass has a pixel shader, use it.
	if (NULL != pPass &&
	    pPass->bUsePixelShader &&
		pPass->PixelShaderID != LTPixelShader::PIXELSHADER_INVALID)
	{
		// Store the pointer to the actual shader during rendering.
		m_pPixelShader = LTPixelShaderMgr::GetSingleton().GetPixelShader(pPass->PixelShaderID);
		if (m_pPixelShader != NULL)
		{
			// Install the shader.
			if (!LTPixelShaderMgr::GetSingleton().InstallPixelShader(m_pPixelShader))
			{
				m_pPixelShader = NULL;
				return;
			}
		}
	}


	// We need software processing 
	if(m_bSWVertProcessing)
	{
		PD3DDEVICE->SetSoftwareVertexProcessing(1);
	}


	// LT1's model warble draws from a copy whose positions are scaled about each bone set's node origin.
	// Only the positions differ, so every draw below is unchanged
	m_pDrawVB = &m_VBController;
	if (lt1warble_On() && m_LT1Warble.Has() && m_eRenderMethod == eD3DRenderDirect)
	{
		VertexBufferController* pCopy = m_LT1Warble.GetCopy(m_pVertData[0], m_iVertCount,
			m_VertStreamFlags[0], m_VertType, m_bSWVertProcessing, m_pIndexData, m_iPolyCount * 3);
		if (pCopy)
			m_pDrawVB = pCopy;
	}
	m_pDrawVB->SetStreamSources();

	if(m_eRenderMethod == eD3DRenderMatrixPalettes)
	{
		PD3DDEVICE->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, 1);
	}
}

void CD3DSkelMesh::EndRender()
{
	if(m_eRenderMethod == eD3DRenderMatrixPalettes)
	{
		PD3DDEVICE->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, 0);
	}

	if ( m_bSWVertProcessing )
	{
		// If we are running with hardware then turn back on hardware processing
		if ( (g_Device.GetDeviceCaps()->DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) )
		{
		
			PD3DDEVICE->SetSoftwareVertexProcessing(0);
		}
	}

	PD3DDEVICE->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_DISABLE);

// [dlj] remove this because DX9 doesn't have this bug
//	PD3DDEVICE->SetRenderState(D3DRS_FOGTABLEMODE, m_nPrevFogTableMode);
//	PD3DDEVICE->SetRenderState(D3DRS_FOGVERTEXMODE, m_nPrevFogVertexMode);

	PD3DDEVICE->SetStreamSource(0, 0, 0, 0);
	PD3DDEVICE->SetIndices(0);

	// Uninstall the vertex shader.
	if (NULL != m_pVertexShader)
	{
		LTVertexShaderMgr::GetSingleton().UninstallVertexShader();
		m_pVertexShader = NULL;
	}

	// Uninstall the pixel shader.
	if (NULL != m_pPixelShader)
	{
		LTPixelShaderMgr::GetSingleton().UninstallPixelShader();
		m_pPixelShader = NULL;
	}


}

