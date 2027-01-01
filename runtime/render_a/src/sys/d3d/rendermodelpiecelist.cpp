#include "precompile.h"

//IClientShell game client shell object.
#include "iclientshell.h"
static IClientShell *i_client_shell;
define_holder(IClientShell, i_client_shell);

#include "setupmodel.h"
#include "d3dmeshrendobj_rigid.h"
#include "d3dmeshrendobj_skel.h"
#include "d3dmeshrendobj_vertanim.h"
#include "d3d_renderstatemgr.h"
#include "iltdrawprim.h"
#include "d3d_texture.h"
#include "rendermodelpiecelist.h"
#include "devicelightlist.h"
#include "renderstylemap.h"
#include "rendererframestats.h"
#include "LTEffectImpl.h"
#include "lteffectshadermgr.h"
#include "LTShaderDeviceStateImp.h"
#include "rendererconsolevars.h"
#include "renderstruct.h"		// SceneDesc, for the level's environment map
#include <algorithm>
#include "era_vars.h"



//---------------------------------------------------------------------------------
// Utility functions
//---------------------------------------------------------------------------------

//given a renderable model piece, this will look at the type and determine the appropriate
//means of starting its rendering block
static void BeginRenderableModelPiece(CDIModelDrawable* pRPiece, DDMatrix* pTransforms, CD3DRenderStyle* pRenderStyle, uint32 nCurrPass, bool bEffect=false)
{
	//we shouldn't ever have a NULL piece in here
	assert(pRPiece);

	//see what type it is
	switch (pRPiece->GetType())
	{
	case CRenderObject::eSkelMesh :
		((CD3DSkelMesh*)pRPiece)->BeginRender(pTransforms, pRenderStyle, nCurrPass);		
		break;
	case CRenderObject::eRigidMesh :
		{		
			if(bEffect)
			{
				((CD3DRigidMesh*)pRPiece)->BeginRenderWithEffect(pTransforms[((CD3DRigidMesh*)pRPiece)->GetBoneEffector()], pRenderStyle, nCurrPass);
			}else
			{
				((CD3DRigidMesh*)pRPiece)->BeginRender(pTransforms[((CD3DRigidMesh*)pRPiece)->GetBoneEffector()], pRenderStyle, nCurrPass);
			}
		}
		break;
	case CRenderObject::eVAMesh :
		break;
	default: break;
	}
}

//given a renderable model piece, this will render it. This assumes that the begin has already
//been called for this piece and any other pieces prior have been ended
static void RenderModelPiece( CDIModelDrawable* pRPiece,
							  ModelInstance*    pInstance,
							  DDMatrix*			pTransforms,
							  CD3DRenderStyle*  pRenderStyle,
							  uint32            nCurrPass,
							  bool				bEffect=false)
{
	//all parameters should be valid
	assert(pRPiece);
	assert(pInstance);
	assert(pRenderStyle);

	//see what type it is
	switch (pRPiece->GetType())
	{
	case CRenderObject::eSkelMesh :
		{
			((CD3DSkelMesh*)pRPiece)->Render(pInstance, pTransforms, pRenderStyle, nCurrPass);
			IncFrameStat(eFS_ModelRender_NumSkeletalPieces, 1);
		}
		break;
	case CRenderObject::eRigidMesh :
		{
			if(bEffect)
			{
				((CD3DRigidMesh*)pRPiece)->RenderWithEffect(pInstance, pTransforms[((CD3DRigidMesh*)pRPiece)->GetBoneEffector()], pRenderStyle, nCurrPass);
			}
			else
			{
				((CD3DRigidMesh*)pRPiece)->Render(pInstance, pTransforms[((CD3DRigidMesh*)pRPiece)->GetBoneEffector()], pRenderStyle, nCurrPass);
			}
			IncFrameStat(eFS_ModelRender_NumRigidPieces, 1);
		}
		break;
	case CRenderObject::eVAMesh :
		{
			((CD3DVAMesh*)pRPiece)->UpdateVA(pInstance->GetModelDB(), &pInstance->m_AnimTracker.m_TimeRef);
			// needs global pos.
			LTMatrix mTrans;
			if(pInstance->GetCachedTransform(((CD3DVAMesh*)pRPiece)->GetBoneEffector(), mTrans))
			{
				DDMatrix mD3DTrans;
				Convert_DItoDD(mTrans, mD3DTrans);
				((CD3DVAMesh*)pRPiece)->Render(pInstance, mD3DTrans, pRenderStyle, nCurrPass);
				IncFrameStat(eFS_ModelRender_NumVertexAnimatedPieces, 1);
			}
		}
		break;
	default: break;
	}

	//update our model polygon counts for information reporting
	IncFrameStat(eFS_ModelTriangles, pRPiece->GetPolyCount());
}

//given a renderable model piece, this will look at the type and determine the appropriate
//means of ending its rendering block
static void EndRenderableModelPiece(CDIModelDrawable* pRPiece)
{
	//bail if it is a null piece, this is actually valid in the end call
	if(!pRPiece)
		return;

	//see what type it is
	switch (pRPiece->GetType())
	{
	case CRenderObject::eSkelMesh :
		((CD3DSkelMesh*)pRPiece)->EndRender();
		break;
	case CRenderObject::eRigidMesh :
		((CD3DRigidMesh*)pRPiece)->EndRender();
		break;
	case CRenderObject::eVAMesh :
		break;
	default: break;
	}
}


// Switches the really close projection when this piece's model has another field of view than the last one's
static void UpdateReallyCloseFOV(ModelInstance* pInstance, bool bInReallyClose, const Model*& pPrevFovModel)
{
	if(!bInReallyClose || !g_CV_LT2ModelFovOffset.m_Val)
		return;

	const Model* pModel = pInstance->GetModelDB();
	if(pModel && !pModel->m_bFovOffset)
		pModel = NULL;

	if(pModel != pPrevFovModel)
	{
		d3d_SetReallyCloseFOV(pModel);
		pPrevFovModel = pModel;
	}
}

//handles checking the to be installed render style and determining if it should be updated to accomodate
//for environment map panning. Note that I am fully aware that this is probably the worst way possible
//to handle this, but I just pulled this from the original model rendering pipeline. Returns if it was
//modified or not
static bool HandleReallyCloseEnvMapPanning(ModelInstance* pInstance, CD3DRenderStyle* pRenderStyle, uint32 nRenderPass, bool bPrevWasSet)
{
	// Modify the texture transform based on the viewer position
	// for player view models.
	// check to see that the r/s has a second stage that's an env map.
	// if so, change the texture matrix based on the current view x-form.
	if(pRenderStyle->GetRenderPassCount() > 0 )
	{
		RenderPassOp RenderPass;

		if(pRenderStyle->GetRenderPass(nRenderPass, &RenderPass))
		{
			// set uv transform.
			if(RenderPass.TextureStages[1].UVTransform_Enable == true)
			{
				if( (pInstance->m_Flags & FLAG_REALLYCLOSE) != 0 )
				{
					//early out if it is already set
					if(bPrevWasSet)
						return true;

					LTMatrix mat;
					mat.Identity();

					const LTMatrix & view = g_ViewParams.m_mInvView;

					// remember somethings.
					static LTVector vLastPos(view.m[0][3], view.m[1][3], view.m[2][3]);
					static bool bInitCamOfs = true;
					static LTMatrix mCamOfs;
					if (bInitCamOfs)
					{
						mCamOfs.Identity();
						bInitCamOfs = false;
					}

					// transform based camera pos and orientation (forwardvec);

					// set x/z UV-rotation based on forward vector of camera.
					LTVector v1,v2,v3;
					view.GetBasisVectors(&v1,&v2,&v3);

					// change in pos
					LTVector vOffset(view.m[0][3] - vLastPos.x, view.m[1][3] - vLastPos.y, view.m[2][3] - vLastPos.z);
					vOffset /= g_CV_PVModelEnvmapVelocity.m_Val;
					LTVector vCamRelOfs(vOffset.Dot(v1), vOffset.Dot(v2), vOffset.Dot(v3));

					LTMatrix mRotateAboutY;
					mRotateAboutY.SetupRot(LTVector(0.0f, 1.0f, 0.0f), vCamRelOfs.x);
					mCamOfs = mRotateAboutY * mCamOfs;
					LTMatrix mRotateAboutX;
					mRotateAboutX.SetupRot(LTVector(1.0f, 0.0f, 0.0f), -(vCamRelOfs.y + vCamRelOfs.z));
					mCamOfs = mRotateAboutX * mCamOfs;

					mCamOfs.Normalize();

					mat = mCamOfs * g_ViewParams.m_mView;
					vLastPos.x = view.m[0][3];
					vLastPos.y = view.m[1][3];
					vLastPos.z = view.m[2][3];

					// set the matrix.
					g_RenderStateMgr.SetTransform(D3DTS_TEXTURE1, (D3DMATRIX*)&mat);

					return true;
				}
				else if(bPrevWasSet)
				{
					g_RenderStateMgr.SetTransform(D3DTS_TEXTURE1, (D3DMATRIX*)&RenderPass.TextureStages[1].UVTransform_Matrix);
				}
			}
		}
	}
	return false;
}

//---------------------------------------------------------------------------------
// SQueuedPiece
//---------------------------------------------------------------------------------

// LT2's chrome frame. LT2 samples the chrome with LT1's scale and pan, but takes the normal as the
// camera's rotation applied to the model's own normal, so the chrome holds still as the object turns.
// D3D's normal has been turned by the object, so its rotation R is undone:
//     ordinary      L = V R^T V^T
//     really close  L = V R^T
// A model with a NormalRef follows its mesh instead, L = I. The matrix is laid out for D3D's row
// vectors, 3x3 only because the view carries the camera's translation.
static void SetLT2EnvMapTextureTransform(ModelInstance* pInstance, bool bReallyClose, bool bNormalRef)
{
	const float fEnvScale = (g_CV_EnvScale.m_Val != 0.0f) ? (float)g_CV_EnvScale.m_Val : 1.0f;
	const float S  = 0.5f / fEnvScale;
	const float Ou = 0.5f + (float)g_CV_EnvPanSpeed.m_Val * g_ViewParams.m_Pos.x;
	const float Ov = 0.5f + (float)g_CV_EnvPanSpeed.m_Val * g_ViewParams.m_Pos.z;

	float L[3][3] = { {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f} };
	if (!bNormalRef)
	{
		LTMatrix mRot;
		pInstance->m_Rotation.ConvertToMatrix(mRot);
		const LTMatrix& V = g_ViewParams.m_mView;

		float VRt[3][3];		// V * R^T
		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j)
				VRt[i][j] = V.m[i][0] * mRot.m[j][0] + V.m[i][1] * mRot.m[j][1] + V.m[i][2] * mRot.m[j][2];

		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j)
				L[i][j] = bReallyClose
					? VRt[i][j]
					: VRt[i][0] * V.m[j][0] + VRt[i][1] * V.m[j][1] + VRt[i][2] * V.m[j][2];		// * V^T
	}

	D3DMATRIX M;
	memset(&M, 0, sizeof(M));
	float* m = (float*)&M;
	for (int i = 0; i < 3; ++i)
	{
		m[i * 4 + 0] = L[0][i] * S;
		m[i * 4 + 1] = L[1][i] * S;
	}
	m[12] = Ou;
	m[13] = Ov;
	m[15] = 1.0f;
	PD3DDEVICE->SetTransform(D3DTS_TEXTURE0, &M);
}

CRenderModelPieceList::SQueuedPiece::SQueuedPiece()
{
	//nothing really needs to be initialized...so don't for performance
}

CRenderModelPieceList::SQueuedPiece::SQueuedPiece(const SQueuedPiece& rhs)
{
	//copy everything over
	*this = rhs;
}

CRenderModelPieceList::SQueuedPiece::~SQueuedPiece()
{
	//nothing to clean up
}

//singleton access
CRenderModelPieceList& CRenderModelPieceList::GetSingleton()
{
	static CRenderModelPieceList sSingleton;
	return sSingleton;
}

CRenderModelPieceList::SQueuedPiece& CRenderModelPieceList::SQueuedPiece::operator=(const SQueuedPiece& rhs)
{
	//just copy
	memcpy((void*)this, &rhs, sizeof(rhs));
	return *this;
}

bool CRenderModelPieceList::SQueuedPiece::operator==(const SQueuedPiece& rhs) const
{
	return memcmp(this, &rhs, sizeof(rhs)) == 0;
}

bool CRenderModelPieceList::SQueuedPiece::operator<(const SQueuedPiece& rhs) const
{
	//here is where it gets tricky, we need to sort based upon the following criteria:
	//1 - Really Close
	//2 - Render Priority
	//3 - Render Style
	//4 - Textures
	//5 - Render object
	//6 - Lights
	
	//really close needs to come last
	if(m_bReallyClose != rhs.m_bReallyClose)
		return rhs.m_bReallyClose;

	//now we need to render lowest priority first, then higher, and so on
	if(m_nRenderPriority != rhs.m_nRenderPriority)
		return m_nRenderPriority < rhs.m_nRenderPriority;

	//now the render style, just sort based upon address
	if(m_pRenderStyle != rhs.m_pRenderStyle)
		return m_pRenderStyle < rhs.m_pRenderStyle;

	//now sort based upon the textures
	int nTexDiff = memcmp(m_TextureList, rhs.m_TextureList, sizeof(m_TextureList));
	if(nTexDiff)
		return nTexDiff < 0;

	//now upon the render object
	if(m_pRenderPiece != rhs.m_pRenderPiece)
		return m_pRenderPiece < rhs.m_pRenderPiece;

	//now upon the lights
	if(!m_pLightList->IsSameAs(rhs.m_pLightList))
		return m_pLightList < rhs.m_pLightList;

	//they are equal
	return false;
}


//---------------------------------------------------------------------------------
// CRenderModelPieceList
//---------------------------------------------------------------------------------

CRenderModelPieceList::CRenderModelPieceList()
{
}

CRenderModelPieceList::CRenderModelPieceList(const CRenderModelPieceList&)
{
}


//adds a piece to be rendered
void CRenderModelPieceList::QueuePiece(ModelInstance* pInstance, ModelPiece* pPiece, CDIModelDrawable* pLOD, DDMatrix* pTransforms, CDeviceLightList* pLightList, bool bTexture, const ModelHookData* pHookData)
{
	//make sure that the items they passed are valid
	assert(pInstance);
	assert(pPiece);
	assert(pLOD);
	assert(pLightList);

	//we need to extract all the relevant information, fill out a piece structure, and add it
	//to the list to be rendered
	SQueuedPiece Info;
	Info.m_bReallyClose			= (pInstance->m_Flags & FLAG_REALLYCLOSE) != 0;
	Info.m_nRenderPriority		= pPiece->m_nRenderPriority;
	Info.m_pLightList			= pLightList;
	Info.m_pRenderPiece			= pLOD;
	Info.m_pInstance			= pInstance;
	Info.m_pTransforms			= pTransforms;
	Info.m_pHookData			= pHookData;
	Info.m_bLT2EnvFrame			= false;
	Info.m_bNormalRef			= false;

	//get the appropriate render style (or the backup one if none exists)
	Info.m_pRenderStyle			= NULL;
	if (!pInstance->GetRenderStyle(pPiece->m_iRenderStyle,(CRenderStyle**)(&Info.m_pRenderStyle)) || !Info.m_pRenderStyle) 
	{
		//failed to get the associated render style, get the default
		Info.m_pRenderStyle = g_RenderStateMgr.GetBackupRenderStyle(); 
	}

	// LT2_5PieceMaterial: a piece with its own material, on the backup style, is lit with that material
	Info.m_pLT2_5Material = (g_bLT2_5PieceMaterial && pPiece->m_bLT2_5Material &&
		Info.m_pRenderStyle == g_RenderStateMgr.GetBackupRenderStyle())
		? pPiece->m_LT2_5Material : NULL;

	uint32 nCurrTexture = 0;
	if(bTexture)
	{
		for(; nCurrTexture < pPiece->m_nNumTextures; nCurrTexture++)
		{
			if (pInstance->m_pSkins[pPiece->m_iTextures[nCurrTexture]] && 
				pInstance->m_pSkins[pPiece->m_iTextures[nCurrTexture]]->m_pRenderData) 
			{
				Info.m_TextureList[nCurrTexture] = pInstance->m_pSkins[pPiece->m_iTextures[nCurrTexture]]; 
			}
			else 
			{ 
				Info.m_TextureList[nCurrTexture] = NULL; 
			}
		}
	}

	//fill up any leftover slots with NULL pointers
	for (; nCurrTexture < MAX_PIECE_TEXTURES; ++nCurrTexture) 
	{
		Info.m_TextureList[nCurrTexture] = NULL;
	}

	// LT1's model environment map, with LT1's gate: EnvMapAll or the model's FLAG2_ENVMAP, EnvMapEnable, and a loaded texture.
	// LT2's gate is the same with the flag in its first flags word's bit 5, which Jupiter names FLAG_ENVIRONMENTMAPONLY
	// and reads nowhere else, so under LT2ModelEnvMap that bit means chrome too.
	if ((g_CV_EnvMapAll.m_Val || (pInstance->m_Flags2 & FLAG2_ENVMAP) ||
	     (g_bLT2ModelEnvMap && (pInstance->m_Flags & FLAG_ENVIRONMENTMAPONLY))) &&
	    g_CV_EnvMapEnable.m_Val &&
	    bTexture &&
	    (pPiece->m_nNumTextures < MAX_PIECE_TEXTURES) &&
	    g_pSceneDesc &&
	    g_pSceneDesc->m_pEnvMapTexture &&
	    g_pSceneDesc->m_pEnvMapTexture->m_pRenderData &&
	    Info.m_TextureList[0])
	{
		Info.m_TextureList[MAX_PIECE_TEXTURES - 1] = g_pSceneDesc->m_pEnvMapTexture;
		Info.m_pRenderStyle = g_RenderStateMgr.GetEnvMapRenderStyle(Info.m_bReallyClose);

		// LT2's frame, set per piece at draw time. The style's own matrix stays LT1's.
		Info.m_bLT2EnvFrame	= g_bLT2ModelEnvMap != 0;
		Info.m_bNormalRef	= pInstance->GetModelDB() && pInstance->GetModelDB()->m_bNormalRef;
	}

	//alright, the info is complete, put it on the list
	LT_MEM_TRACK_ALLOC(m_cPieceList.push_back(Info), LT_MEM_TYPE_RENDERER);
}

// LT1ModelFullbrite: LT1's second pass over a model whose skin is fullbright (DTX iflags bit 0),
// drawing the masked texels unlit over the lit piece. The mask is the skin's alpha, which dtxmgr_lt1.cpp fills from palette entries 246-255.

static bool LT1PieceIsFullbrite(SharedTexture *pTexture)
{
	if (!pTexture || !pTexture->m_pRenderData)
		return false;
	return ((RTexture*)pTexture->m_pRenderData)->IsFullbrite();
}

static void LT1RenderModelFullbrite(CDIModelDrawable* pRPiece, ModelInstance* pInstance,
                                    DDMatrix* pTransforms, CD3DRenderStyle* pRenderStyle, uint32 nCurrPass)
{
	static const D3DRENDERSTATETYPE aRS[] = { D3DRS_LIGHTING, D3DRS_ALPHABLENDENABLE, D3DRS_SRCBLEND,
		D3DRS_DESTBLEND, D3DRS_ZFUNC, D3DRS_ALPHATESTENABLE };
	static const D3DTEXTURESTAGESTATETYPE aTS[] = { D3DTSS_COLOROP, D3DTSS_COLORARG1,
		D3DTSS_ALPHAOP, D3DTSS_ALPHAARG1 };
	DWORD aRSSave[sizeof(aRS) / sizeof(aRS[0])], aTSSave[sizeof(aTS) / sizeof(aTS[0])], dwStage1Op;
	for (uint32 i = 0; i < sizeof(aRS) / sizeof(aRS[0]); ++i)
		PD3DDEVICE->GetRenderState(aRS[i], &aRSSave[i]);
	for (uint32 i = 0; i < sizeof(aTS) / sizeof(aTS[0]); ++i)
		PD3DDEVICE->GetTextureStageState(0, aTS[i], &aTSSave[i]);
	PD3DDEVICE->GetTextureStageState(1, D3DTSS_COLOROP, &dwStage1Op);

	PD3DDEVICE->SetRenderState(D3DRS_LIGHTING, FALSE);
	PD3DDEVICE->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
	PD3DDEVICE->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	PD3DDEVICE->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	PD3DDEVICE->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	PD3DDEVICE->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
	PD3DDEVICE->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	PD3DDEVICE->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	PD3DDEVICE->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
	PD3DDEVICE->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	PD3DDEVICE->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);

	{
		LT1FullbriteFogOff fogOff;
		RenderModelPiece(pRPiece, pInstance, pTransforms, pRenderStyle, nCurrPass);
	}

	for (uint32 i = 0; i < sizeof(aRS) / sizeof(aRS[0]); ++i)
		PD3DDEVICE->SetRenderState(aRS[i], aRSSave[i]);
	for (uint32 i = 0; i < sizeof(aTS) / sizeof(aTS[0]); ++i)
		PD3DDEVICE->SetTextureStageState(0, aTS[i], aTSSave[i]);
	PD3DDEVICE->SetTextureStageState(1, D3DTSS_COLOROP, dwStage1Op);
}

//Renders all the queued pieces and flushes the list
void CRenderModelPieceList::RenderPieceList(float fAlpha)
{
	// Oh my god!  STL-Port let us down!  We have to use stable_sort, because
	// sort appears to have a problem sorting this list sometimes.
	//we need to sort the list first
	//std::sort(m_cPieceList.begin(), m_cPieceList.end());
	stable_sort(m_cPieceList.begin(), m_cPieceList.end());

	//make sure some stuff is setup
	StateSet ssLightEnable(D3DRS_LIGHTING, 1);
	PD3DDEVICE->SetRenderState(D3DRS_NORMALIZENORMALS, 0);

	//now that the list is sorted, we can run through and render

	//flag to keep track of when we are in really close and not
	bool bInReallyClose = false;
	CReallyCloseData ReallyCloseData;

	//the model whose own field of view the really close projection is set to, NULL for the scene's
	const Model* pPrevFovModel = NULL;

	//the previous object's settings
	CDIModelDrawable*		pPrevRPiece			= NULL;
	CDeviceLightList*		pPrevLightList		= NULL;
	bool					bPrevPieceScaled	= false;

	LPDIRECT3DBASETEXTURE9	PrevTextureList[MAX_PIECE_TEXTURES];

	//save the depth bias so we can restore it later
	DWORD					nOldDepthBias;
	PD3DDEVICE->GetRenderState(D3DRS_DEPTHBIAS, &nOldDepthBias);

	//clear out the texture list
	memset((void*)PrevTextureList, 0, sizeof(PrevTextureList));

	for(uint32 nCurrPiece = 0; nCurrPiece < m_cPieceList.size();)
	{
		//we now have our starting, we now need to expand out and see where this render style ends
		//(being careful to observe the really close switch)
		uint32 nStartPiece = nCurrPiece;

		CD3DRenderStyle* pCurrRenderStyle = m_cPieceList[nStartPiece].m_pRenderStyle;

		for(; nCurrPiece < m_cPieceList.size(); nCurrPiece++)
		{
			//see if we need to bail
			if( (m_cPieceList[nCurrPiece].m_pRenderStyle != pCurrRenderStyle) ||
				(m_cPieceList[nCurrPiece].m_bReallyClose != m_cPieceList[nStartPiece].m_bReallyClose))
			{
				break;
			}
		}

		//we may need to modify the render style to apply the alpha of the piece
		LightingMaterial OriginalLightMaterial;

		// Over-ride the color if the model requests it...
		if (fAlpha < 0.99f) 
		{
			if (pCurrRenderStyle->GetLightingMaterial(&OriginalLightMaterial)) 
			{
				LightingMaterial OverrideLightMaterial	= OriginalLightMaterial; 
				OverrideLightMaterial					= OriginalLightMaterial;
				OverrideLightMaterial.Ambient.a			= fAlpha * OriginalLightMaterial.Ambient.a;
				OverrideLightMaterial.Diffuse.a			= fAlpha * OriginalLightMaterial.Diffuse.a;
				OverrideLightMaterial.Specular.a		= fAlpha * OriginalLightMaterial.Specular.a;

				pCurrRenderStyle->SetLightingMaterial(OverrideLightMaterial); 
			}
		}

		// The alpha above only shows if the style blends.
		// In LT1, alpha alone made a model translucent,
		// so under LT1ObjectColor a non-blending, single pass render style blends and skips Z writes for this object.
		// LT2 has the same rule, and LT2ModelBlend applies it without LT1's object color.
		RenderPassOp OriginalRenderPass;
		bool bOverrodeBlend = false;
		bool bOverrodeFogColor = false;
		uint32 nOldFogColor = 0;
		// LT2_5ModelBlend: LT 2.5 blends an additive or multiply model at full alpha too, and below full alpha or with
		// its blend or fade flag it draws SRCALPHA/INVSRCALPHA, additive or not. A fading corpse keeps writing z.
		const uint32 nPieceFlags2 = m_cPieceList[nStartPiece].m_pInstance->m_Flags2;
		const bool bLT2_5SrcAlpha = g_bLT2_5ModelBlend &&
			(fAlpha < 0.99f || (nPieceFlags2 & (FLAG2_LT2_5BLEND | FLAG2_LT2_5FADE)));
		const bool bLT2_5Blend = bLT2_5SrcAlpha || (g_bLT2_5ModelBlend &&
			(nPieceFlags2 & (FLAG2_ADDITIVE | FLAG2_MULTIPLY)));
		// An additive or multiply model blends at any stored alpha but 255. An Alpha of 0.999 is stored as 254
		const bool bLT2FlagBlend = g_bLT2ModelBlend && fAlpha * 255.0f < 254.5f &&
			(nPieceFlags2 & (FLAG2_ADDITIVE | FLAG2_MULTIPLY));
		// LT2ModelAdditiveFull blends an additive model at full alpha as well
		const bool bLT2AdditiveFull = g_bLT2ModelAdditiveFull && (nPieceFlags2 & FLAG2_ADDITIVE);
		// So does LT2FadeSprite for its models, by the skin's alpha. The translucent pass draws them, one object at a time
		const Model *pPieceModel = g_bLT2FadeSprite ? m_cPieceList[nStartPiece].m_pInstance->GetModelDB() : NULL;
		const bool bLT2FadeSprite = pPieceModel && pPieceModel->m_bLT2FadeSprite;
		if ((((g_bLT1ObjectColor || g_bLT2ModelBlend) && fAlpha < 0.99f) || bLT2FlagBlend || bLT2_5Blend ||
			 bLT2AdditiveFull || bLT2FadeSprite) &&
			pCurrRenderStyle->GetRenderPassCount() == 1 &&
			pCurrRenderStyle->GetRenderPass(0, &OriginalRenderPass) &&
			OriginalRenderPass.BlendMode == RENDERSTYLE_NOBLEND)
		{

			const uint32 nFlags2 = m_cPieceList[nStartPiece].m_pInstance->m_Flags2;
			RenderPassOp OverrideRenderPass = OriginalRenderPass;

			if (bLT2_5SrcAlpha)
				OverrideRenderPass.BlendMode = RENDERSTYLE_BLEND_MOD_SRCALPHA;
			else if (nFlags2 & FLAG2_ADDITIVE)
				OverrideRenderPass.BlendMode = RENDERSTYLE_BLEND_ADD;
			else if (nFlags2 & FLAG2_MULTIPLY)
				OverrideRenderPass.BlendMode = RENDERSTYLE_BLEND_MUL_DSTCOL_ZERO;
			else
				OverrideRenderPass.BlendMode = RENDERSTYLE_BLEND_MOD_SRCALPHA;

			OverrideRenderPass.ZBufferMode = (g_bLT2_5ModelBlend && (nFlags2 & FLAG2_LT2_5FADE))
				? RENDERSTYLE_ZRW : RENDERSTYLE_ZRO;

			// LT 2.5 sends the object's alpha as the texture factor, never through a piece's own material. A fading
			// corpse takes the factor alone, anything else the texture's alpha times it.
			if (bLT2_5SrcAlpha && m_cPieceList[nStartPiece].m_pLT2_5Material)
			{
				const uint32 nAlpha = m_cPieceList[nStartPiece].m_pInstance->m_ColorA;
				OverrideRenderPass.TextureFactor = (nAlpha << 24) | 0x00FFFFFF;
				OverrideRenderPass.TextureStages[0].AlphaOp = (nFlags2 & FLAG2_LT2_5FADE)
					? RENDERSTYLE_ALPHAOP_SELECTARG2 : RENDERSTYLE_ALPHAOP_MODULATE;
				OverrideRenderPass.TextureStages[0].AlphaArg1 = RENDERSTYLE_ALPHAARG_TEXTURE;
				OverrideRenderPass.TextureStages[0].AlphaArg2 = RENDERSTYLE_ALPHAARG_TFACTOR;
			}
			bOverrodeBlend = pCurrRenderStyle->SetRenderPass(0, OverrideRenderPass);

			// LT2 also forces the fog color, black for an additive object and white for a multiply one,
			// so a distant additive beam does not brighten. It is put back after this object's pieces.
			if (bOverrodeBlend && g_bLT2ModelBlend && !bLT2_5SrcAlpha &&
				(nFlags2 & (FLAG2_ADDITIVE | FLAG2_MULTIPLY)))
			{
				PD3DDEVICE->GetRenderState(D3DRS_FOGCOLOR, (DWORD *)&nOldFogColor);
				PD3DDEVICE->SetRenderState(D3DRS_FOGCOLOR,
					(nFlags2 & FLAG2_ADDITIVE) ? 0u : 0xFFFFFFFFu);
				bOverrodeFogColor = true;
			}
		}

		RSD3DOptions rsD3DOptions;
		pCurrRenderStyle->GetDirect3D_Options(&rsD3DOptions);
		if(rsD3DOptions.bUseEffectShader)
		{
			//TODO
			bool bModifiedReallyCloseEnvMap = false;

			//setup all the texture and render style information
			//g_RenderStateMgr.SetRenderStyleStates(pCurrRenderStyle, nCurrPass);
			//g_RenderStateMgr.SetRenderStyleTextures(pCurrRenderStyle, nCurrPass, m_cPieceList[nStartPiece].m_TextureList);

			//keep track of stats
			IncFrameStat(eFS_ModelRender_RenderStyleSets, 1);
			IncFrameStat(eFS_ModelRender_TextureSets, 1);

			//update our texture list information since the render style set them
			memcpy((void*)PrevTextureList, m_cPieceList[nStartPiece].m_TextureList, sizeof(PrevTextureList));

			//now we need to render each piece of this pass
			for(uint32 nRSPiece = nStartPiece; nRSPiece < nCurrPiece; nRSPiece++)
			{
				//cache the current piece
				SQueuedPiece& Piece = m_cPieceList[nRSPiece];

				//handle environment mapping on the PV
				bModifiedReallyCloseEnvMap = HandleReallyCloseEnvMapPanning(Piece.m_pInstance, pCurrRenderStyle, 0, bModifiedReallyCloseEnvMap);

				//see if we have crossed any boundaries. If we have we need to change the appropriate part				
				if(memcmp(PrevTextureList, Piece.m_TextureList, sizeof(PrevTextureList)))
				{
					//need to swap textures
					g_RenderStateMgr.SetRenderStyleTextures(pCurrRenderStyle, 0, Piece.m_TextureList);
					memcpy((void*)PrevTextureList, Piece.m_TextureList, sizeof(PrevTextureList));
					IncFrameStat(eFS_ModelRender_TextureSets, 1);
				}

				if(!pPrevLightList || !pPrevLightList->IsSameAs(Piece.m_pLightList))
				{
					Piece.m_pLightList->InstallLightList();
					pPrevLightList = Piece.m_pLightList;
					IncFrameStat(eFS_ModelRender_LightingSets, 1);
				}

				if(bInReallyClose != Piece.m_bReallyClose)
				{
					d3d_SetReallyClose(&ReallyCloseData);
					bInReallyClose = Piece.m_bReallyClose;
					IncFrameStat(eFS_ModelRender_ReallyCloseSets, 1);
				}
				UpdateReallyCloseFOV(Piece.m_pInstance, bInReallyClose, pPrevFovModel);

				if(pPrevRPiece != Piece.m_pRenderPiece)
				{
					//end the old one
					EndRenderableModelPiece(pPrevRPiece);

					for (uint32 iTexStage = 0; iTexStage < 4; ++iTexStage)
					{
						d3d_SetTexture(NULL, iTexStage, eFS_ModelTexMemory);
					}

					//begin the new one
					BeginRenderableModelPiece(Piece.m_pRenderPiece, Piece.m_pTransforms, pCurrRenderStyle, -1, true);

					//save the new one
					pPrevRPiece = Piece.m_pRenderPiece;
				}

				//we also need to determine whether or not we need to scale the normals of this piece
				bool bPieceScaled = Piece.m_pInstance->IsScaled();
				if(bPieceScaled != bPrevPieceScaled)
				{
					PD3DDEVICE->SetRenderState(D3DRS_NORMALIZENORMALS, bPieceScaled ? 1 : 0);
					bPrevPieceScaled = bPieceScaled;

					IncFrameStat(eFS_ModelRender_ScaleSets, 1);
				}
#ifdef USE_ID3DXEFFECT
				LTEffectImpl* _pEffect = (LTEffectImpl*)LTEffectShaderMgr::GetSingleton().GetEffectShader(rsD3DOptions.EffectShaderID);

				ID3DXEffect* pEffect = _pEffect->GetEffect();

				if(pEffect)
				{	
					// Send our vertex declaration to DirectX.
					_pEffect->UploadVertexDeclaration();

					// Set our textures!
					for (uint32 iTexStage = 0; iTexStage < 4; ++iTexStage)
					{
						if(Piece.m_TextureList[iTexStage])
						{		
							d3d_SetTexture(Piece.m_TextureList[iTexStage], iTexStage, eFS_ModelTexMemory);

							RTexture* pRTexture = (RTexture*)(Piece.m_TextureList[iTexStage])->m_pRenderData;
							if(pRTexture)
							{
								char szBuf[16];
								sprintf(szBuf, "texture%d", iTexStage);
								HRESULT hr = pEffect->SetTexture(szBuf, pRTexture->m_pD3DTexture); 
								if(FAILED(hr))
								{
									dsi_ConsolePrint("Failed to set texture (%s)", szBuf);
								}
							}
						}
					}
					IncFrameStat(eFS_ModelRender_TextureSets, 1);

					//Ask the game for variables...
					i_client_shell->OnEffectShaderSetParams((LTEffectShader*)_pEffect, pCurrRenderStyle, Piece.m_pInstance, LTShaderDeviceStateImp::GetSingleton());

					UINT cPasses;
					pEffect->Begin(&cPasses, 0);
					for(UINT iPass = 0; iPass < cPasses; iPass++)
					{	
						pEffect->BeginPass(iPass);

						//					BeginRenderableModelPiece(Piece.m_pRenderPiece, Piece.m_pTransforms, pCurrRenderStyle, -1);

						//ok, we can finally render our piece
						RenderModelPiece(Piece.m_pRenderPiece, Piece.m_pInstance, Piece.m_pTransforms, pCurrRenderStyle, -1, true);

						//					EndRenderableModelPiece(Piece.m_pRenderPiece);

						pEffect->EndPass();
					}
					pEffect->End();
					//ok, we can finally render our piece
					//RenderModelPiece(Piece.m_pRenderPiece, Piece.m_pInstance, Piece.m_pTransforms, pCurrRenderStyle, nCurrPass, true);
				}
#endif
			}

			//we should end any outstanding pieces being rendered so the changing of the pass won't mess them up
			EndRenderableModelPiece(pPrevRPiece);

			for (uint32 iTexStage = 0; iTexStage < 4; ++iTexStage)
			{
				d3d_SetTexture(NULL, iTexStage, eFS_ModelTexMemory);
			}

			pPrevRPiece = NULL;	
		}
		else
		{		
			//run through each pass of the current render style
			for(uint32 nCurrPass = 0; nCurrPass < pCurrRenderStyle->GetRenderPassCount(); nCurrPass++)
			{
				/*			if(g_CV_ZBiasModelRSPasses.m_Val)
				{
				if (nCurrPass != 0)
				{
				PD3DDEVICE->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, F2DW(1.0f));
				}
				else
				{
				PD3DDEVICE->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, F2DW(0.0f));
				}

				PD3DDEVICE->SetRenderState(D3DRS_DEPTHBIAS, F2DW(1.0f));
				}*/

				bool bModifiedReallyCloseEnvMap = false;

				//setup all the texture and render style information
				g_RenderStateMgr.SetRenderStyleStates(pCurrRenderStyle, nCurrPass);
				g_RenderStateMgr.SetRenderStyleTextures(pCurrRenderStyle, nCurrPass, m_cPieceList[nStartPiece].m_TextureList);

				// LT2_5PieceMaterial: the style's states just set its own material, and only a lit pass takes a piece's
				const float* pPrevLT2_5Material = NULL;
				bool bLT2_5MaterialPass = false;
				{
					RenderPassOp PassOp;
					if (pCurrRenderStyle->GetRenderPass(nCurrPass, &PassOp))
						bLT2_5MaterialPass = PassOp.DynamicLight;
				}

				//keep track of stats
				IncFrameStat(eFS_ModelRender_RenderStyleSets, 1);
				IncFrameStat(eFS_ModelRender_TextureSets, 1);

				//update our texture list information since the render style set them
				memcpy((void*)PrevTextureList, m_cPieceList[nStartPiece].m_TextureList, sizeof(PrevTextureList));

				//now we need to render each piece of this pass
				for(uint32 nRSPiece = nStartPiece; nRSPiece < nCurrPiece; nRSPiece++)
				{
					//cache the current piece
					SQueuedPiece& Piece = m_cPieceList[nRSPiece];

					//handle environment mapping on the PV
					bModifiedReallyCloseEnvMap = HandleReallyCloseEnvMapPanning(Piece.m_pInstance, pCurrRenderStyle, nCurrPass, bModifiedReallyCloseEnvMap);

					//see if we have crossed any boundaries. If we have we need to change the appropriate part
					if(memcmp(PrevTextureList, Piece.m_TextureList, sizeof(PrevTextureList)))
					{
						//need to swap textures
						g_RenderStateMgr.SetRenderStyleTextures(pCurrRenderStyle, nCurrPass, Piece.m_TextureList);
						memcpy((void*)PrevTextureList, Piece.m_TextureList, sizeof(PrevTextureList));
						IncFrameStat(eFS_ModelRender_TextureSets, 1);
					}

					if(!pPrevLightList || !pPrevLightList->IsSameAs(Piece.m_pLightList))
					{
						Piece.m_pLightList->InstallLightList();
						pPrevLightList = Piece.m_pLightList;
						IncFrameStat(eFS_ModelRender_LightingSets, 1);
					}

					if(bInReallyClose != Piece.m_bReallyClose)
					{
						d3d_SetReallyClose(&ReallyCloseData);
						bInReallyClose = Piece.m_bReallyClose;
						IncFrameStat(eFS_ModelRender_ReallyCloseSets, 1);
					}
					UpdateReallyCloseFOV(Piece.m_pInstance, bInReallyClose, pPrevFovModel);

					if(pPrevRPiece != Piece.m_pRenderPiece)
					{
						//end the old one
						EndRenderableModelPiece(pPrevRPiece);
						//begin the new one
						BeginRenderableModelPiece(Piece.m_pRenderPiece, NULL, pCurrRenderStyle, nCurrPass);

						//save the new one
						pPrevRPiece = Piece.m_pRenderPiece;
					}

					//we also need to determine whether or not we need to scale the normals of this piece
					bool bPieceScaled = Piece.m_pInstance->IsScaled();
					if(bPieceScaled != bPrevPieceScaled)
					{
						PD3DDEVICE->SetRenderState(D3DRS_NORMALIZENORMALS, bPieceScaled ? 1 : 0);
						bPrevPieceScaled = bPieceScaled;

						IncFrameStat(eFS_ModelRender_ScaleSets, 1);
					}

					// LT2's chrome frame replaces the shared style's matrix for pass 0, the chrome.
					// It is set last so nothing before the draw can put the style's matrix back.
					if (nCurrPass == 0 && Piece.m_bLT2EnvFrame)
						SetLT2EnvMapTextureTransform(Piece.m_pInstance, Piece.m_bReallyClose, Piece.m_bNormalRef);

					// The piece's own material, as LT 2.5 sets it per piece. A piece without one gets the style's back.
					if (bLT2_5MaterialPass && Piece.m_pLT2_5Material != pPrevLT2_5Material)
					{
						D3DMATERIAL9 Mat;
						if (Piece.m_pLT2_5Material)
						{
							const float* m = Piece.m_pLT2_5Material;
							Mat.Diffuse.r  = m[0];  Mat.Diffuse.g  = m[1];  Mat.Diffuse.b  = m[2];  Mat.Diffuse.a  = m[3];
							Mat.Ambient.r  = m[4];  Mat.Ambient.g  = m[5];  Mat.Ambient.b  = m[6];  Mat.Ambient.a  = m[7];
							Mat.Emissive.r = m[8];  Mat.Emissive.g = m[9];  Mat.Emissive.b = m[10]; Mat.Emissive.a = m[11];
							Mat.Specular.r = m[12]; Mat.Specular.g = m[13]; Mat.Specular.b = m[14]; Mat.Specular.a = m[15];
							Mat.Power = m[16];
						}
						else
						{
							LightingMaterial L;
							pCurrRenderStyle->GetLightingMaterial(&L);
							Mat.Diffuse.r  = L.Diffuse.r;  Mat.Diffuse.g  = L.Diffuse.g;  Mat.Diffuse.b  = L.Diffuse.b;  Mat.Diffuse.a  = L.Diffuse.a;
							Mat.Ambient.r  = L.Ambient.r;  Mat.Ambient.g  = L.Ambient.g;  Mat.Ambient.b  = L.Ambient.b;  Mat.Ambient.a  = L.Ambient.a;
							Mat.Emissive.r = L.Emissive.r; Mat.Emissive.g = L.Emissive.g; Mat.Emissive.b = L.Emissive.b; Mat.Emissive.a = L.Emissive.a;
							Mat.Specular.r = L.Specular.r; Mat.Specular.g = L.Specular.g; Mat.Specular.b = L.Specular.b; Mat.Specular.a = L.Specular.a;
							Mat.Power = L.SpecularPower;
						}
						// Specular is on above power 0.01, as LT 2.5 tests it
						PD3DDEVICE->SetRenderState(D3DRS_SPECULARENABLE, (Mat.Power > 0.01f) ? TRUE : FALSE);
						PD3DDEVICE->SetMaterial(&Mat);
						pPrevLT2_5Material = Piece.m_pLT2_5Material;
					}

					//ok, we can finally render our piece
					RenderModelPiece(Piece.m_pRenderPiece, Piece.m_pInstance, Piece.m_pTransforms, pCurrRenderStyle, nCurrPass);

					// LT1's fullbright pass
					if (g_bLT1ModelFullbrite && nCurrPass + 1 == pCurrRenderStyle->GetRenderPassCount() &&
						LT1PieceIsFullbrite(Piece.m_TextureList[0]))
					{
						DWORD dwBlend = 0;
						PD3DDEVICE->GetRenderState(D3DRS_ALPHABLENDENABLE, &dwBlend);
						if (!dwBlend)
							LT1RenderModelFullbrite(Piece.m_pRenderPiece, Piece.m_pInstance, Piece.m_pTransforms,
							                        pCurrRenderStyle, nCurrPass);
					}
				}

				//we should end any outstanding pieces being rendered so the changing of the pass won't mess them up
				EndRenderableModelPiece(pPrevRPiece);
				pPrevRPiece = NULL;	
			}
		}

		//cleanup any changes we made to the render style
		if (fAlpha < 0.99f) 
		{
			pCurrRenderStyle->SetLightingMaterial(OriginalLightMaterial); 
		}

		if (bOverrodeBlend)
		{
			pCurrRenderStyle->SetRenderPass(0, OriginalRenderPass);
		}
		if (bOverrodeFogColor)
		{
			PD3DDEVICE->SetRenderState(D3DRS_FOGCOLOR, nOldFogColor);
		}

	}

	//we need to unset really close if we entered it
	if(bInReallyClose)
		d3d_UnsetReallyClose(&ReallyCloseData);

	//restore our transform to be the identity matrix
	const D3DMATRIX mIdentity = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
	g_RenderStateMgr.SetTransform(D3DTS_WORLDMATRIX(0),&mIdentity);

	//restore our Z bias
	/*	if (nOldZBias != 0)
	{
	PD3DDEVICE->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, F2DW(1.0f));
	}
	else
	{
	PD3DDEVICE->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, F2DW(0.0f));
	}*/

	PD3DDEVICE->SetRenderState(D3DRS_DEPTHBIAS, nOldDepthBias);

	// Need to reset every time till the render state mgr handles things...
	g_Device.SetDefaultRenderStates();		

	//we are done, clear out the lists
	m_cPieceList.clear();
}

//call this to free all memory associated with the piece list. This will require it to grow
//again, but is a good chance to clean up after some level that used a lot of models
//and caused it to grow too large
void CRenderModelPieceList::FreeListMemory()
{
	//standard STL trick to force vector to give up memory
	TPieceList cEmptyPiece;
	cEmptyPiece.swap(m_cPieceList);
}

//remaps all the render styles using the specified map
void CRenderModelPieceList::RemapRenderStyles(const CRenderStyleMap& Map)
{
	for(TPieceList::iterator it = m_cPieceList.begin(); it != m_cPieceList.end(); it++)
	{
		//see what this pieces render style maps to
		CD3DRenderStyle* pMapTo;
		
		if(it->m_pHookData->m_HookFlags & MHF_NOGLOW)
		{
			pMapTo = (CD3DRenderStyle*)Map.GetNoGlowRenderStyle();
		}
		else
		{
			pMapTo = (CD3DRenderStyle*)Map.MapRenderStyle(it->m_pRenderStyle);
		}		

		//see if we overrode it
		if(pMapTo)
		{
			it->m_pRenderStyle = pMapTo;
		}
	}
}
