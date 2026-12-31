//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//

#include "bdefs.h"

#include "de_mainworld.h"
#include "iltstream.h"
#include "conparse.h"
#include "dutil.h"
#include "ltbasedefs.h"
#include "ltserverobj.h"
#include "syscounter.h"
#include "parse_world_info.h"
#include "lightmap_planes.h"
#include "geomroutines.h"
#include "de_objects.h"
#include "packetdefs.h"
#include "s_client.h"
#include "servermgr.h"
#include "world_convert.h"

#ifndef __LINUX
     #include "renderstruct.h"
#endif

//------------------------------------------------------------------
//------------------------------------------------------------------
// Holders and their headers.
//------------------------------------------------------------------
//------------------------------------------------------------------

//IWorldSharedBSP holder
#include "world_shared_bsp.h"
#include "era_vars.h"
static IWorldSharedBSP *world_bsp_shared;
define_holder(IWorldSharedBSP, world_bsp_shared);

#define WORLDPOLY_SIZE(n) 	sizeof(WorldPoly) + (((uint32)(n - 1))*sizeof(SPolyVertex))
#define ALIGNMENT_SIZE      4
#define ALIGN_MEMORY(n)     ((n%ALIGNMENT_SIZE) == 0) ? n : (n + ALIGNMENT_SIZE - (n % ALIGNMENT_SIZE))

#define PLANE_EP 			0.99999f

// Tracks how much memory is taken up for world geometry.
uint32 g_WorldGeometryMemory=0;

extern int32 g_DebugLevel;

// -------------------------------------------------------------- //
// Helpers.
// -------------------------------------------------------------- //

Node* w_NodeForIndex(Node *pList, uint32 listSize, int index)
{
    if (index == -1)
    {
        return NODE_IN;
    }
    else if (index == -2)
    {
        return NODE_OUT;
    }
    else if (index >= (int)listSize)
    {
        return NULL;
    }
    else
    {
        return &pList[index];
    }
}

void w_SetPlaneTypes(Node *pNodes, uint32 nNodes, bool bUsePlaneTypes)
{
    uint32 i;
    Node *pNode;

    for (i=0; i < nNodes; i++)
    {
        pNode = &pNodes[i];

        pNode->m_PlaneType = PLANE_GENERIC;
        if (bUsePlaneTypes)
        {
            if (pNode->GetPlane()->m_Normal.x > PLANE_EP)
                pNode->m_PlaneType = PLANE_POSX;
            else if (pNode->GetPlane()->m_Normal.x < -PLANE_EP)
                pNode->m_PlaneType = PLANE_NEGX;
            else if (pNode->GetPlane()->m_Normal.y > PLANE_EP)
                pNode->m_PlaneType = PLANE_POSY;
            else if (pNode->GetPlane()->m_Normal.y < -PLANE_EP)
                pNode->m_PlaneType = PLANE_NEGY;
            else if (pNode->GetPlane()->m_Normal.z > PLANE_EP)
                pNode->m_PlaneType = PLANE_POSZ;
            else if (pNode->GetPlane()->m_Normal.z < -PLANE_EP)
                pNode->m_PlaneType = PLANE_NEGZ;
        }
    }
}



// -------------------------------------------------------------- //
// Interface functions.
// -------------------------------------------------------------- //

void w_TransformWorldModel(WorldModelInstance *pInst, LTMatrix *pMat, bool bPartial)
{
    uint32 i;
    LTVector planePt;
    WorldBsp *pSrc, *pDest;
    WorldPoly *pPoly;

    pSrc = (WorldBsp*)pInst->m_pOriginalBsp;
    pDest = (WorldBsp*)pInst->m_pWorldBsp;
    if (!pSrc || !pDest)
        return;

    
    // Only do the root node center so DObject::GetCenter works.
    if (bPartial)
    {
        return;
    }


    // Transform the points.
    for (i=0; i < pDest->m_nPoints; i++)
    {
        MatVMul(&pDest->m_Points[i].m_Vec, pMat, &pSrc->m_Points[i].m_Vec);
    }

    // Transform the planes!
    for (i=0; i < pDest->m_nPlanes; i++)
    {
        planePt = pSrc->m_Planes[i].m_Normal * pSrc->m_Planes[i].m_Dist;
        MatVMul_InPlace(pMat, &planePt);

        MatVMul_3x3(&pDest->m_Planes[i].m_Normal, pMat, &pSrc->m_Planes[i].m_Normal);
        pDest->m_Planes[i].m_Dist = pDest->m_Planes[i].m_Normal.Dot(planePt);
    }

    // Transform the polies...
    for (i=0; i < pDest->m_nPolies; i++)
    {
        pPoly = pDest->m_Polies[i];

        MatVMul(&pDest->m_Polies[i]->GetCenter(), pMat, &pSrc->m_Polies[i]->GetCenter());
    }
}


// ----------------------------------------------------------------------------- //
// WorldData.
// ----------------------------------------------------------------------------- //

WorldData::WorldData()
{
    Clear();
}


WorldData::~WorldData()
{
    Term();
}


void WorldData::Clear()
{
    m_Flags = 0;
    m_pOriginalBsp = NULL;
    m_pWorldBsp = NULL;
    m_pValidBsp = NULL;
}

void WorldData::TermInherited()
{
    //check if we allocated our bsp.
    if ((m_Flags & WD_ORIGINALBSPALLOCED) != 0) 
	{
		// delete the original bsp (this was alloced with new and needs to be freed)
		DeleteOriginalBsp();
    }

    //clear our remaining data, so when we delete we wont try to delete the 
    //data we inherited.
    Clear();
}

void WorldData::Term()
{
    if (m_Flags & WD_ORIGINALBSPALLOCED && m_pOriginalBsp)
        delete m_pOriginalBsp;

    if (m_Flags & WD_WORLDBSPALLOCED && m_pWorldBsp)
        delete m_pWorldBsp;

    Clear();

	//NOTE:  Do not delete collision data.
	//CollisionMgr takes care of it.
}

void WorldData::DeleteOriginalBsp()
{
	// this WorldBsp was created using new and needs to be freed
	if((m_Flags & WD_ORIGINALBSPALLOCED) && m_pOriginalBsp)
	{
		delete m_pOriginalBsp;
		m_pOriginalBsp = NULL;
		m_Flags &= ~(WD_ORIGINALBSPALLOCED);
	}
}

bool WorldData::InheritTo(WorldData *dest_model) 
{
    //make the dest model point at our bsp.
    dest_model->SetOriginalBSP(OriginalBSP());
    dest_model->m_pWorldBsp = m_pWorldBsp;

    //flag the dest model as not having allocated it's bsp.
    dest_model->m_Flags &= ~(WD_ORIGINALBSPALLOCED | WD_WORLDBSPALLOCED);

    //success
    return true;
}

// ----------------------------------------------------------------------------- //
// WorldBsp.
// ----------------------------------------------------------------------------- //

WorldBsp::WorldBsp()
{
    Clear();
}


WorldBsp::~WorldBsp()
{
    Term();
}


void WorldBsp::Clear()
{
    m_MemoryUse = 0;
    
    m_Planes = NULL;
    m_nPlanes = 0;

    m_Nodes = NULL;
    m_nNodes = 0;

    m_Surfaces = NULL;
    m_nSurfaces = 0;

    m_RootNode = NULL;

    m_Polies = NULL;
    m_nPolies = 0;

    m_Points = NULL;
    m_nPoints = 0;

    m_TextureNameData = NULL;
    m_TextureNames = NULL;

    m_MinBox.Init();
    m_MaxBox.Init();

    m_WorldTranslation.Init();

    m_Index = 0;

    m_PolyData = NULL;
    m_PolyDataSize = 0;

    m_pVisData = NULL;
    m_nVisDataSize = 0;
    m_pVisLists = NULL;
    m_nVisLists = 0;
    m_pVisLeaves = NULL;
    m_nVisLeaves = 0;
    m_pVisNodes = NULL;
    m_nVisNodes = 0;
    m_nVisRoot = -1;
    m_pUserPortals = NULL;
    m_nUserPortals = 0;
    m_pNodeLeaf = NULL;
    m_pPBlockNodes = NULL;
    m_pPBlockRoots = NULL;
    m_nPBlockDims[0] = m_nPBlockDims[1] = m_nPBlockDims[2] = 0;
    m_vPBlockSize.Init();
    m_vPBlockOrigin.Init();

    m_WorldInfoFlags = 0;

    m_WorldName[0] = 0;
}


void WorldBsp::Term()
{
	//free up all of our allocations
    dfree(m_PolyData);
    dfree(m_Polies);
    dfree(m_Points);
    dfree(m_Planes);
    delete [] m_Surfaces;
    delete [] m_Nodes;
    
    dfree(m_TextureNames);
    dfree(m_TextureNameData);

    dfree(m_pVisData);
    dfree(m_pVisLists);
    dfree(m_pVisLeaves);
    dfree(m_pVisNodes);
    dfree(m_pUserPortals);
    dfree(m_pNodeLeaf);
    delete [] m_pPBlockNodes;
    delete [] m_pPBlockRoots;

    g_WorldGeometryMemory -= m_MemoryUse;

    Clear();
}

// Reads one vis list, a bit at a time from the low end of each byte
namespace
{
    struct SPVSCursor
    {
        const uint8 *m_pData;
        uint32       m_nBits;
        uint32       m_nBit;

        bool NextBit()
        {
            if (m_nBit >= m_nBits)
            {
                // Past the end everything is visible, so bad data never hides anything
                ++m_nBit;
                return true;
            }
            uint32 i = m_nBit++;
            return ((m_pData[i >> 3] >> (i & 7)) & 1) != 0;
        }
    };
}

static void pvs_WalkNode(const SVisNode *pNodes, uint32 nNodeCount, int32 nIdx,
                         SPVSCursor &cur, uint8 *pBits, uint32 nBytes,
                         uint32 &nMarked)
{
    if (nIdx < 0 || (uint32)nIdx >= nNodeCount)
        return;

    const SVisNode &v = pNodes[nIdx];

    if (v.m_nLeaf != 0xFFFF && cur.NextBit())
    {
        uint32 nByte = (uint32)v.m_nLeaf >> 3;
        if (nByte < nBytes)
        {
            uint8 nMask = (uint8)(1 << (v.m_nLeaf & 7));
            if (!(pBits[nByte] & nMask))
            {
                pBits[nByte] |= nMask;
                ++nMarked;
            }
        }
    }

    if (v.m_Slot0 >= 0 && cur.NextBit())
        pvs_WalkNode(pNodes, nNodeCount, v.m_Slot0, cur, pBits, nBytes, nMarked);

    if (v.m_Slot1 >= 0 && cur.NextBit())
        pvs_WalkNode(pNodes, nNodeCount, v.m_Slot1, cur, pBits, nBytes, nMarked);
}

// The same walk, marking nodes. Returns true when a leaf at or below this node is visible
static bool pvs_WalkNodeMarking(const SVisNode *pNodes, uint32 nNodeCount, int32 nIdx,
                                SPVSCursor &cur, uint8 *pBits, uint32 nBytes,
                                uint32 &nMarked)
{
    if (nIdx < 0 || (uint32)nIdx >= nNodeCount)
        return false;

    const SVisNode &v = pNodes[nIdx];
    bool bAny = false;

    if (v.m_nLeaf != 0xFFFF && cur.NextBit())
        bAny = true;

    if (v.m_Slot0 >= 0 && cur.NextBit())
    {
        if (pvs_WalkNodeMarking(pNodes, nNodeCount, v.m_Slot0, cur, pBits, nBytes, nMarked))
            bAny = true;
    }

    if (v.m_Slot1 >= 0 && cur.NextBit())
    {
        if (pvs_WalkNodeMarking(pNodes, nNodeCount, v.m_Slot1, cur, pBits, nBytes, nMarked))
            bAny = true;
    }

    if (bAny)
    {
        uint32 nByte = (uint32)nIdx >> 3;
        if (nByte < nBytes)
        {
            uint8 nMask = (uint8)(1 << (nIdx & 7));
            if (!(pBits[nByte] & nMask))
            {
                pBits[nByte] |= nMask;
                ++nMarked;
            }
        }
    }
    return bAny;
}

uint32 WorldBsp::PVSMarkVisibleNodes(uint32 nLeaf, uint8 *pBits, uint32 nBytes) const
{
    if (!HasPVS() || !pBits || nLeaf >= m_nVisLeaves)
        return 0;

    const SVisLeaf &lf = m_pVisLeaves[nLeaf];
    uint32 nMarked = 0;

    for (uint32 k = 0; k < lf.m_nNumLists; ++k)
    {
        uint32 nList = lf.m_nFirstList + k;
        if (nList >= m_nVisLists)
            break;

        const SVisList &entry = m_pVisLists[nList];
        if ((uint32)entry.m_nOffset + entry.m_nSize > m_nVisDataSize)
            continue;

        SPVSCursor cur;
        cur.m_pData = &m_pVisData[entry.m_nOffset];
        cur.m_nBits = (uint32)entry.m_nSize * 8;
        cur.m_nBit  = 0;
        pvs_WalkNodeMarking(m_pVisNodes, m_nVisNodes, m_nVisRoot, cur, pBits, nBytes, nMarked);
    }

    return nMarked;
}

// LT1's descent to a point's leaf
uint32 WorldBsp::PVSFindLeaf(const LTVector &vPos) const
{
    if (!HasPVS() || !m_pNodeLeaf || !m_RootNode || !m_Nodes)
        return kPVSNoLeaf;

    const float kEpsilon = -0.0001f;

    const Node *pNode = m_RootNode;
    uint32 nBest = kPVSNoLeaf;

    // A malformed tree ends rather than endlessly loops
    for (uint32 nGuard = 0; nGuard < 4096; ++nGuard)
    {
        if (pNode == NODE_IN || pNode == NODE_OUT || !pNode)
            break;

        uint32 nIdx = (uint32)(pNode - m_Nodes);
        if (nIdx >= m_nNodes)
            break;

        uint16 nLeaf = m_pNodeLeaf[nIdx];
        if (nLeaf != 0xFFFF)
            nBest = nLeaf;

        const WorldPoly *pPoly = pNode->GetPoly();
        if (!pPoly)
            break;
        const LTPlane *pPlane = pPoly->GetPlane();
        if (!pPlane)
            break;

        // m_Sides[1] is the front (empty) side and m_Sides[0] the back (solid) one
        pNode = pNode->m_Sides[(pPlane->DistTo(vPos) >= kEpsilon) ? 1 : 0];
    }

    return nBest;
}

// LT2 carries each object down the tree, into every child its sphere touches, and draws it at the first node whose leaf is visible
static bool pvs_SphereReachesLeafRec(const WorldBsp &bsp, const uint8 *pLeafBits,
                                     const uint8 *pNodeBits, int32 nIdx,
                                     const LTVector &vPos, float fRadius, uint32 nDepth)
{
    if (nIdx < 0 || (uint32)nIdx >= bsp.m_nVisNodes)
        return false;
    if (nDepth > 4096)
        return true;
    if (!(pNodeBits[nIdx >> 3] & (1 << (nIdx & 7))))
        return false;

    const SVisNode &v = bsp.m_pVisNodes[nIdx];
    if (v.m_nLeaf < bsp.m_nVisLeaves && (pLeafBits[v.m_nLeaf >> 3] & (1 << (v.m_nLeaf & 7))))
        return true;
    if (v.m_nBspNode >= bsp.m_nNodes)
        return true;
    const WorldPoly *pPoly = bsp.m_Nodes[v.m_nBspNode].GetPoly();
    if (!pPoly || !pPoly->GetPlane())
        return true;

    const float fDist = pPoly->GetPlane()->DistTo(vPos);
    return (fDist < fRadius && pvs_SphereReachesLeafRec(bsp, pLeafBits, pNodeBits, v.m_Slot0,
                                                        vPos, fRadius, nDepth + 1)) ||
           (fDist > -fRadius && pvs_SphereReachesLeafRec(bsp, pLeafBits, pNodeBits, v.m_Slot1,
                                                         vPos, fRadius, nDepth + 1));
}

bool WorldBsp::PVSSphereReachesLeaf(const LTVector &vPos, float fRadius,
                                    const uint8 *pLeafBits, const uint8 *pNodeBits) const
{
    if (!HasPVS() || !pLeafBits || !pNodeBits)
        return true;
    return pvs_SphereReachesLeafRec(*this, pLeafBits, pNodeBits, m_nVisRoot, vPos,
                                    fRadius + 0.1f, 0);
}

uint32 WorldBsp::PVSMarkVisibleLeaves(uint32 nLeaf, uint8 *pBits, uint32 nBytes) const
{
    if (!HasPVS() || !pBits || nLeaf >= m_nVisLeaves)
        return 0;

    const SVisLeaf &lf = m_pVisLeaves[nLeaf];
    uint32 nMarked = 0;

    // Every list, although LT2 reads the later ones only while their portal is open. An extra list only adds leaves
    for (uint32 k = 0; k < lf.m_nNumLists; ++k)
    {
        uint32 nList = lf.m_nFirstList + k;
        if (nList >= m_nVisLists)
            break;

        const SVisList &entry = m_pVisLists[nList];
        if ((uint32)entry.m_nOffset + entry.m_nSize > m_nVisDataSize)
            continue;

        SPVSCursor cur;
        cur.m_pData = &m_pVisData[entry.m_nOffset];
        cur.m_nBits = (uint32)entry.m_nSize * 8;
        cur.m_nBit  = 0;
        pvs_WalkNode(m_pVisNodes, m_nVisNodes, m_nVisRoot, cur, pBits, nBytes, nMarked);
    }

    return nMarked;
}

HPOLY WorldBsp::MakeHPoly(const Node *pNode) const {
    uint32 polyIndex;
    HPOLY hRet;

    if (pNode->m_pPoly >= (WorldPoly*)m_PolyData && 
        pNode->m_pPoly < (WorldPoly*)(m_PolyData + m_PolyDataSize))
    {   
        polyIndex = pNode->m_pPoly->GetIndex();
        SET_HPOLY_INDICES(hRet, m_Index, polyIndex);
        return hRet;
    }
    else
    {
        return INVALID_HPOLY;
    }
}


WorldPoly* WorldBsp::GetPolyFromHPoly(HPOLY hPoly)
{
    uint32 worldIndex, polyIndex;

    GET_HPOLY_INDICES(hPoly, worldIndex, polyIndex);
    ASSERT(worldIndex == m_Index);

    if (polyIndex < m_nPolies)
        return m_Polies[polyIndex];
    else
        return NULL;
}


// ----------------------------------------------------------------------------- //
// Surface.
// ----------------------------------------------------------------------------- //

void w_DoLightLookup(CLightTable& pTable, const LTVector *pPos, LTRGBColor *pRGB) 
{
    LTRGB RGB;
    pTable.GetLightVal((const LTVector3f)*pPos,true,&RGB);
    pRGB->rgb.r = RGB.r; pRGB->rgb.g = RGB.g; pRGB->rgb.b = RGB.b; pRGB->rgb.a = RGB.a;
}

//LOADING STRUCTURES
// These structures are in the form that commonly read elements are in on disk. Therefore
// an element can be loaded in a single read and then converted over to the internal
// format, instead of having to do a large number of read operations

struct SDiskSurface
{
	uint32	m_nFlags;
	uint16	m_nTexture;
	uint16	m_nTextureFlags;
};

struct SDiskPoly
{
	//this will calculate the disk size of a polygon with the specified number of vertices
	static uint32 CalcPolyReadSize(uint32 nNumVerts)	{	return sizeof(uint32) * (2 + nNumVerts); }

	uint32	m_nSurface;
	uint32	m_nPlane;
	uint32	m_nVerts[MAX_WORLDPOLY_VERTS];
};

ELoadWorldStatus WorldBsp::Load(ILTStream *pStream, bool bUsePlaneTypes) 
{
    uint32 i, k;
    uint16 wLeaf;

    uint32 curVert, nLeafs;
    uint32 nPoints, nPolies, nVerts, totalVisListSize;
    uint32 poliesStartPos;
    uint32 poliesSize;
    
    uint32 curPos;
    WorldPoly *pPoly;
    uint32 nPlanes, nSurfaces;
    uint32 iPoly;

    Node *pNode;
    int j, nodeIndex;
    uint16 tempWord;
    ConParse conParse;
    uint32 nSections;
    uint8 nVertices;
	uint32 nUserPortals;
	uint32 nLeafLists;
      
	uint32 nDWordWorldInfoFlags;
    STREAM_READ(nDWordWorldInfoFlags);

	//make sure we aren't truncating anything
	assert((nDWordWorldInfoFlags & 0xFFFF0000) == 0);
	m_WorldInfoFlags = nDWordWorldInfoFlags;

    pStream->ReadString(m_WorldName, MAX_WORLDNAME_LEN);

    STREAM_READ(nPoints);
    STREAM_READ(nPlanes);
    STREAM_READ(nSurfaces);

    STREAM_READ(nUserPortals);
    STREAM_READ(nPolies);
    STREAM_READ(nLeafs);
    STREAM_READ(nVerts);
    STREAM_READ(totalVisListSize);
    STREAM_READ(nLeafLists);
    STREAM_READ(m_nNodes);

    STREAM_READ(m_MinBox);
    STREAM_READ(m_MaxBox);
    STREAM_READ(m_WorldTranslation);

	// A converted LT1 world's user portals. Each keeps its name, with flags that start closed as LT1's do,
	// and doors open them by name. A Jupiter world has none, so nothing here is read
	if (nUserPortals)
	{
		LT_MEM_TRACK_ALLOC(m_pUserPortals = (SUserPortal*)dalloc_z(sizeof(SUserPortal) * nUserPortals), LT_MEM_TYPE_WORLD);
		if (!m_pUserPortals)
			return LoadWorld_InvalidFile;
		m_nUserPortals = nUserPortals;
	}
	for (uint32 nPortal = 0; nPortal < nUserPortals; ++nPortal)
	{
		uint16 nNameLen;
		STREAM_READ(nNameLen);
		SUserPortal &portal = m_pUserPortals[nPortal];
		const uint32 nKeep = LTMIN((uint32)nNameLen, (uint32)sizeof(portal.m_Name) - 1);
		pStream->Read(portal.m_Name, nKeep);
		portal.m_Name[nKeep] = 0;
		pStream->SeekTo(pStream->GetPos() + (nNameLen - nKeep));

		uint32 nUnused32;
		uint16 nUnused16;
		STREAM_READ(nUnused32);
		STREAM_READ(nUnused16);

		LTVector vCentre, vDims;
		STREAM_READ(vCentre);
		STREAM_READ(vDims);

		if (pStream->ErrorStatus() != LT_OK)
			return LoadWorld_InvalidFile;
	}

    // Read the texture list.
	uint32 nNamesLen;
	uint32 nTextures;

    STREAM_READ(nNamesLen);
    STREAM_READ(nTextures);

    LT_MEM_TRACK_ALLOC(m_TextureNameData = (char*)dalloc_z(nNamesLen),LT_MEM_TYPE_WORLD);
    LT_MEM_TRACK_ALLOC(m_TextureNames = (char**)dalloc_z(sizeof(char*) * nTextures),LT_MEM_TYPE_WORLD);

    curPos = 0;
    for (i=0; i < nTextures; i++)
    {
        m_TextureNames[i] = &m_TextureNameData[curPos];
        for (;;)
        {
            STREAM_READ(m_TextureNameData[curPos]);
            curPos++;
            if (m_TextureNameData[curPos-1] == 0)
                break;
        }
    }
	
    // Figure out how much space to allocate for the polygon buffers.
    poliesSize = 0;
    pStream->GetPos(&poliesStartPos);

    // Read in the initial structure sizes so it can do structure alignment.    
	for (i=0; i < nPolies; i++) 
	{
		STREAM_READ(nVertices);

		poliesSize += WORLDPOLY_SIZE(nVertices);
		poliesSize = ALIGN_MEMORY(poliesSize); 
	}

    pStream->SeekTo(poliesStartPos);

    // (Try to) allocate all the data.
    m_PolyDataSize = poliesSize;

    LT_MEM_TRACK_ALLOC(m_PolyData = (char*)dalloc_z(poliesSize),LT_MEM_TYPE_WORLD);
    LT_MEM_TRACK_ALLOC(m_Points = (Vertex*)dalloc_z(sizeof(Vertex) * nPoints),LT_MEM_TYPE_WORLD);
    LT_MEM_TRACK_ALLOC(m_Polies = (WorldPoly**)dalloc_z(sizeof(WorldPoly*) * nPolies),LT_MEM_TYPE_WORLD);
    LT_MEM_TRACK_ALLOC(m_Planes = (LTPlane*)dalloc_z(sizeof(LTPlane) * nPlanes),LT_MEM_TYPE_WORLD);
  
	LT_MEM_TRACK_ALLOC(m_Surfaces = new Surface[nSurfaces],LT_MEM_TYPE_WORLD);
    LT_MEM_TRACK_ALLOC(m_Nodes = new Node[m_nNodes],LT_MEM_TYPE_WORLD);

    m_MemoryUse = poliesSize + 
                  sizeof(Vertex) * nPoints + 
                  sizeof(Node) * m_nNodes + 
                  sizeof(WorldPoly *) * nPolies + 
                  sizeof(LTPlane) * nPlanes + 
                  sizeof(Surface) * nSurfaces + 
                  nNamesLen + 
                  sizeof(char *) * nTextures + 
                  sizeof(WorldBsp);

    m_nPoints = nPoints;
    m_nPolies = nPolies;

    m_nPlanes = nPlanes;
    m_nSurfaces = nSurfaces;

    // Construct all the polygons.
    curVert = 0;
    curPos = 0;
    for (i=0; i < nPolies; i++) 
	{
        STREAM_READ(nVertices);

        pPoly = (WorldPoly*)(&m_PolyData[curPos]);
        pPoly->SetIndex(i);
        m_Polies[i] = pPoly;
        pPoly->SetNumVertices(nVertices);

        curVert += nVertices;
		curPos  += WORLDPOLY_SIZE(nVertices);
        curPos  = ALIGN_MEMORY(curPos); 
	}

	// The leaf lists, kept when the world has LT1 vis data. 
    // totalVisListSize is both the flag and the size, how LT1 had it
	if (totalVisListSize > 0 && nLeafs > 0)
	{
		LT_MEM_TRACK_ALLOC(m_pVisData = (uint8*)dalloc_z(totalVisListSize), LT_MEM_TYPE_WORLD);
		LT_MEM_TRACK_ALLOC(m_pVisLeaves = (SVisLeaf*)dalloc_z(sizeof(SVisLeaf) * nLeafs), LT_MEM_TYPE_WORLD);
		if (nLeafLists > 0)
		{
			LT_MEM_TRACK_ALLOC(m_pVisLists = (SVisList*)dalloc_z(sizeof(SVisList) * nLeafLists), LT_MEM_TYPE_WORLD);
		}
		if (m_pVisData && m_pVisLeaves && (nLeafLists == 0 || m_pVisLists))
		{
			m_nVisDataSize = totalVisListSize;
			m_nVisLeaves = nLeafs;
			m_nVisLists = nLeafLists;
			m_MemoryUse += totalVisListSize + sizeof(SVisLeaf) * nLeafs + sizeof(SVisList) * nLeafLists;

			// Filled in the node loop below
			LT_MEM_TRACK_ALLOC(m_pNodeLeaf = (uint16*)dalloc_z(sizeof(uint16) * m_nNodes), LT_MEM_TYPE_WORLD);
			if (m_pNodeLeaf)
				m_MemoryUse += sizeof(uint16) * m_nNodes;
		}
	}

	uint32 nVisCursor = 0;	// Running offset into m_pVisData
	uint32 nListCursor = 0;	// Running index into m_pVisLists

    for (i=0; i < nLeafs; i++)
    {
		uint16 nNumLeafLists;
        STREAM_READ(nNumLeafLists);
        
        if (nNumLeafLists == 0xFFFF)
        {
            // This leaf uses the lists from another leaf.
            STREAM_READ(tempWord);

			// Takes that leaf's run as LT1 does. Range is checked as an earlier leaf isn't guaranteed
			if (m_nVisLeaves && tempWord < i)
				m_pVisLeaves[i] = m_pVisLeaves[tempWord];
        }
        else
        {
			if (m_nVisLeaves)
			{
				m_pVisLeaves[i].m_nFirstList = nListCursor;
				m_pVisLeaves[i].m_nNumLists = nNumLeafLists;
			}

            // This leaf has its own lists.
            for (k=0; k < nNumLeafLists; k++)
            {
				//portal ID
                STREAM_READ(tempWord);

				//list size
				uint16 nListSize;
                STREAM_READ(nListSize);

				if (m_nVisLists && nListCursor < m_nVisLists && (nVisCursor + nListSize) <= m_nVisDataSize)
				{
					m_pVisLists[nListCursor].m_nPortalId = tempWord;
					m_pVisLists[nListCursor].m_nSize = nListSize;
					m_pVisLists[nListCursor].m_nOffset = nVisCursor;
					pStream->Read(&m_pVisData[nVisCursor], nListSize);
					nVisCursor += nListSize;
					++nListCursor;
				}
				else
				{
					//skip over the list
					pStream->SeekTo(pStream->GetPos() + nListSize);
				}
            }
        }
    }

	// The vis tree
	if (totalVisListSize > 0)
	{
		int32 nVisRoot;
		uint32 nVisNodes;
		STREAM_READ(nVisRoot);
		STREAM_READ(nVisNodes);
		if (nVisNodes > 0)
		{
			LT_MEM_TRACK_ALLOC(m_pVisNodes = (SVisNode*)dalloc_z(sizeof(SVisNode) * nVisNodes), LT_MEM_TYPE_WORLD);
			if (m_pVisNodes)
			{
				pStream->Read(m_pVisNodes, sizeof(SVisNode) * nVisNodes);
				m_nVisNodes = nVisNodes;
				m_nVisRoot = (nVisRoot >= 0 && (uint32)nVisRoot < nVisNodes) ? nVisRoot : -1;
				m_MemoryUse += sizeof(SVisNode) * nVisNodes;
			}
			else
			{
				pStream->SeekTo(pStream->GetPos() + sizeof(SVisNode) * nVisNodes);
			}
		}
	}

    // Read in the planes.
	pStream->Read(m_Planes, sizeof(LTPlane) * nPlanes);

    // Read in the surfaces.
	SDiskSurface DiskSurface;
	const uint32 nSurfacePos = pStream->GetPos();
	const uint16 *pSurfaceGroups = world_v56_StreamSurfaceGroups(pStream, nSurfacePos, nSurfaces);
    for (i=0; i < nSurfaces; i++)
    {
		pStream->Read(&DiskSurface, sizeof(DiskSurface));

		m_Surfaces[i].m_pTexture		= NULL;
        m_Surfaces[i].m_Flags			= DiskSurface.m_nFlags;
        m_Surfaces[i].m_iTexture		= DiskSurface.m_nTexture;
        m_Surfaces[i].m_TextureFlags	= DiskSurface.m_nTextureFlags;
        m_Surfaces[i].m_nGroup			= pSurfaceGroups ? pSurfaceGroups[i] : 0xFFFF;
    }

    // Read in all the polies.
	SDiskPoly DiskPoly;
    for (i=0; i < nPolies; i++)
    {
        pPoly = m_Polies[i];

		//read in our polygon from disk
		pStream->Read(&DiskPoly, SDiskPoly::CalcPolyReadSize(pPoly->GetNumVertices()));

        if (DiskPoly.m_nSurface >= m_nSurfaces) 
            return LoadWorld_InvalidFile; 

		//Get the plane of this polygon
		if(DiskPoly.m_nPlane >= m_nPlanes)
			return LoadWorld_InvalidFile;

        pPoly->SetSurface(&m_Surfaces[DiskPoly.m_nSurface]);
		pPoly->SetPlane(&m_Planes[DiskPoly.m_nPlane]);
        
        // Read in the list of indices.
		for (k=0; k < pPoly->GetNumVertices(); k++) 
		{
			if (DiskPoly.m_nVerts[k] >= m_nPoints) 
				return LoadWorld_InvalidFile; 

			pPoly->GetVertices()[k].m_Vertex = &m_Points[DiskPoly.m_nVerts[k]]; 
		} 
	}

    // Read nodes.
	uint32 nNodeIndices[2];

    for (i=0; i < m_nNodes; i++)
    {
        pNode = &m_Nodes[i];
        
        STREAM_READ(iPoly);
        if (iPoly >= m_nPolies)
        {
            return LoadWorld_InvalidFile;
        }

        pNode->m_pPoly		= m_Polies[iPoly];
		pNode->m_Flags		= 0;
		pNode->m_PlaneType	= 0;

        STREAM_READ(wLeaf);

        // Kept when the world has vis data, which is keyed by leaf
        if (m_pNodeLeaf)
            m_pNodeLeaf[i] = wLeaf;

        STREAM_READ(nNodeIndices);

        for (j=0; j < 2; j++)
        {
            pNode->m_Sides[j] = w_NodeForIndex(m_Nodes, m_nNodes, nNodeIndices[j]);
            if (!pNode->m_Sides[j])
            {
                return LoadWorld_InvalidFile;
            }
        }
    }

    // Classify its plane.
    w_SetPlaneTypes(m_Nodes, m_nNodes, bUsePlaneTypes);

    if (g_bLT2_5PBlockCollide)
    {
        const WorldV66PBlocks *pPBlocks = world_v66_StreamPBlocks(pStream, nSurfacePos);
        if (pPBlocks && !BuildPBlocks(*pPBlocks))
            dsi_ConsolePrint("World %s: unreadable PBlocks, movement walks the whole BSP", m_WorldName);
    }

    // Read m_Points.
	pStream->Read(m_Points, (nPoints * sizeof(LTVector3f)));

    // Root poly index..
    STREAM_READ(nodeIndex);
    m_RootNode = w_NodeForIndex(m_Nodes, m_nNodes, nodeIndex);
    if (!m_RootNode) 
	{
        return LoadWorld_InvalidFile; 
	}
    
    // Sections.
    STREAM_READ(nSections);

	//Note that this should always be 0, this should be removed later when the level
	//version is updated
	if(nSections > 0)
		return LoadWorld_InvalidFile;

    // See if there were any errors.
    if (pStream->ErrorStatus() != LT_OK)
    {
        return LoadWorld_InvalidFile;
    }

    g_WorldGeometryMemory += m_MemoryUse;

    return LoadWorld_Ok;
}

// Each entry becomes a Node holding its world node's polygon and plane type,
// so a walk, MakeHPoly and a standing node work on it as on the world's own
bool WorldBsp::BuildPBlocks(const WorldV66PBlocks &pb)
{
    const uint32 nCells = (uint32)pb.m_Roots.size();
    const uint32 nEntries = (uint32)(pb.m_Entries.size() / 3);
    if (!nCells || pb.m_First.size() != nCells || nCells != pb.m_Dims[0] * pb.m_Dims[1] * pb.m_Dims[2])
        return false;

    Node *pNodes = new Node[nEntries ? nEntries : 1];
    const Node **pRoots = new const Node*[nCells];
    if (!pNodes || !pRoots)
    {
        delete [] pNodes;
        delete [] pRoots;
        return false;
    }

    bool bGood = true;
    for (uint32 iCell = 0; iCell < nCells && bGood; iCell++)
    {
        const uint32 nFirst = pb.m_First[iCell];
        const uint32 nCount = ((iCell + 1 < nCells) ? pb.m_First[iCell + 1] : nEntries) - nFirst;

        // 0xFFFF is inside and 0xFFFE outside, as -1 and -2 are in the BSP
        const uint32 nRoot = pb.m_Roots[iCell];
        pRoots[iCell] = w_NodeForIndex(&pNodes[nFirst], nCount, (nRoot >= 0xFFFE) ? (int)nRoot - 0x10000 : (int)nRoot);
        bGood = (pRoots[iCell] != NULL);

        for (uint32 i = 0; i < nCount && bGood; i++)
        {
            const uint16 *pEntry = &pb.m_Entries[(size_t)(nFirst + i) * 3];
            Node &node = pNodes[nFirst + i];
            if (pEntry[0] >= m_nNodes)
            {
                bGood = false;
                break;
            }
            node.m_pPoly     = m_Nodes[pEntry[0]].m_pPoly;
            node.m_Flags     = m_Nodes[pEntry[0]].m_Flags;
            node.m_PlaneType = m_Nodes[pEntry[0]].m_PlaneType;
            for (uint32 s = 0; s < 2; s++)
            {
                const uint32 nSide = pEntry[1 + s];
                node.m_Sides[s] = w_NodeForIndex(&pNodes[nFirst], nCount, (nSide >= 0xFFFE) ? (int)nSide - 0x10000 : (int)nSide);
                bGood = bGood && (node.m_Sides[s] != NULL);
            }
        }
    }

    if (!bGood)
    {
        delete [] pNodes;
        delete [] pRoots;
        return false;
    }

    m_pPBlockNodes = pNodes;
    m_pPBlockRoots = pRoots;
    for (uint32 a = 0; a < 3; a++)
        m_nPBlockDims[a] = pb.m_Dims[a];
    m_vPBlockSize.Init(pb.m_CellSize[0], pb.m_CellSize[1], pb.m_CellSize[2]);
    m_vPBlockOrigin.Init(pb.m_Origin[0], pb.m_Origin[1], pb.m_Origin[2]);
    m_MemoryUse += sizeof(Node) * nEntries + sizeof(Node*) * nCells;
    return true;
}

// PBlockTable::GetBlock as Die Hard has it: the cell is truncated with no bias, and clamped to the grid
const Node* WorldBsp::GetCollideRoot(const LTVector &vStart) const
{
    if (!g_bLT2_5PBlockCollide || !m_pPBlockRoots)
        return m_RootNode;

    int32 nCell[3];
    for (uint32 a = 0; a < 3; a++)
    {
        nCell[a] = (int32)((vStart[a] - m_vPBlockOrigin[a]) / m_vPBlockSize[a]);
        nCell[a] = LTCLAMP(nCell[a], 0, (int32)m_nPBlockDims[a] - 1);
    }
    return m_pPBlockRoots[nCell[0] + (nCell[1] + nCell[2] * m_nPBlockDims[1]) * m_nPBlockDims[0]];
}

void WorldBsp::CalcBoundingSpheres() 
{
    uint32 i, j;
    WorldPoly *pPoly;
    float dist;

	LTVector vMin;
	LTVector vMax;
	
    for (i=0; i < m_nPolies; i++) 
	{
        pPoly = m_Polies[i];

		vMin = pPoly->GetVertex(0);
		vMax = vMin;

        for (j=1; j < pPoly->GetNumVertices(); j++) 
		{
			VEC_MIN(vMin, vMin, pPoly->GetVertex(j));
			VEC_MAX(vMax, vMax, pPoly->GetVertex(j));
        }
		pPoly->SetCenter((vMin + vMax) * 0.5f);

		float fRadiusSqr = 0.0f;
        for (j=0; j < pPoly->GetNumVertices(); j++)
		{
            dist = pPoly->GetCenter().DistSqr(pPoly->GetVertex(j));
			fRadiusSqr = LTMAX(fRadiusSqr, dist);
        }
        pPoly->SetRadius(sqrtf(fRadiusSqr) + 0.2f);
    }
}










