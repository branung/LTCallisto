#include "precompile.h"

#include "setupmodel.h"
#include "common_stuff.h"
#include "renderstruct.h"
#include "fullintersectline.h"
 
#include "common_draw.h"
#include "3d_ops.h"
#include "de_mainworld.h"
#include "ltb.h"

#include "d3d_renderworld.h"
#include "d3d_renderstatemgr.h"
#include "d3d_cloudmap.h"

#include "counter.h"
#include "animtracker.h"

#include "rendershadowlist.h"
#include "rendermodelpiecelist.h"
#include "rendermodelinfolist.h"

#include "modeldebug.h"

//------------------------------------------------------------------
//------------------------------------------------------------------
// Holders and their headers.
//------------------------------------------------------------------
//------------------------------------------------------------------

//IWorldClientBSP holder
#include "world_client_bsp.h"
static IWorldClientBSP *world_bsp_client;
define_holder(IWorldClientBSP, world_bsp_client);

//IWorldSharedBSP holder
#include "world_shared_bsp.h"
static IWorldSharedBSP *world_bsp_shared;
define_holder(IWorldSharedBSP, world_bsp_shared);

//IFindObj holder
#include "findobj.h"
#include "era_vars.h"
static IFindObj *g_pIFindObj;
define_holder(IFindObj, g_pIFindObj);


// --------------------------------------------------------------- //
// Globals.
// --------------------------------------------------------------- //

// The model drawer..
ModelDraw g_ModelDraw;


// --------------------------------------------------------------- //
// Callback data structures
// --------------------------------------------------------------- //
struct SStaticLightCallbackData
{
	ModelInstance*			m_pInstance;
	CRelevantLightList*		m_pLightList;
	LTVector				m_vModelPos;		// world position the model is lit at (LT2ModelLights)
	SLT2ModelLighting*		m_pLT2;				// the shader's record, or NULL (LT2ModelLights)
	uint32					m_nLT2Max;			// LT2's cap, min(MaxModelLights, 16)
};

// The model radius LT2's lighting reads: LT2's own VisRadius for a model read from an LT2 ABC, and the LTB's VisRadius
// for any other model or with LT2ModelLights off. LT2 reads it unscaled for the light acceptance and the static-light
// box, and times max(scale) for the sun span.
static float LT2ModelLightRadius(const Model* pModel)
{
	if (g_bLT2ModelLights && pModel->m_fLT2VisRadius >= 0.0f)
		return pModel->m_fLT2VisRadius;
	return pModel->m_VisRadius;
}

// LT2's model light law for one dynamic or static light (LT2ModelLights).
// LT2 accepts a light when |model - light| - VisRadius < radius, blends a cone light from its inner to its outer color
// by where the model stands in the cone, and adds color * (r^2 - |v - P|^2) * (L.N) per bind-pose vertex, with L the
// direction from the model's origin to the light. With L fixed per model the law is a directional light, which is what
// this builds for the fixed pipeline, with the falloff taken at the model's origin.
// pLT2, when given, is the vertex shader's record. Every light that passes the acceptance test and the cone goes in,
// including those the origin falloff drops, because the shader evaluates the falloff per vertex.
static void LT2AddModelLight(CRelevantLightList& LightList, const LTVector& vModelPos,
							  float fVisRadius, float fModelScale, bool bReallyClose,
							  const LTVector& vLightPos, float fRadius, LTVector vColor,
							  const LTVector& vOuterColor, const LTVector& vLightDir, float fFOV,
							  SLT2ModelLighting* pLT2, uint32 nLT2Max)
{
	LTVector vDiff = vModelPos - vLightPos;
	float fDist = vDiff.Mag();

	if (!(fDist - fVisRadius < fRadius))
		return;

	if (fFOV > -1.0f && fFOV < 1.0f && fDist != 0.0f)
	{
		float fCos = (1.0f / fDist) * vDiff.Dot(vLightDir);
		if (fCos < fFOV)
			return;
		float t = (1.0f - (fCos + 1.0f) * 0.5f) / (1.0f - (fFOV + 1.0f) * 0.5f);
		vColor = vOuterColor * t + vColor * (1.0f - t);
	}

	if (pLT2)
	{
		// Past the cap LT2 drops a light, and the fixed pipeline's list follows
		if (pLT2->m_nLights >= nLT2Max)
			return;
		pLT2->AddLight(vLightPos, fRadius, vColor, nLT2Max);
	}

	if (fDist == 0.0f || fRadius <= 0.0f)
		return;                             // no direction to light from

	// LT2's inverse model transform is a transpose, so the distance is multiplied by the scale
	float fDistModel = (fModelScale > 0.0f) ? fDist * fModelScale : fDist;
	float fRadiusSqr = fRadius * fRadius;
	float fFalloff = (fRadiusSqr - fDistModel * fDistModel) / fRadiusSqr;
	if (fFalloff <= 0.0f)
		return;

	// The light travels from the light to the model
	LTVector vDir = vDiff / fDist;
	if (bReallyClose)
		g_ViewParams.m_mView.Apply3x3(vDir);

	CRenderLight RenderLight;
	RenderLight.SetupDirLight(vDir, vColor * fFalloff, 0);
	LightList.InsertLight(RenderLight, 0.0f);
}


// --------------------------------------------------------------- //
// Functions.
// --------------------------------------------------------------- //
void d3d_QueueModel(const ViewParams& Params, LTObject *pObject)
{
	CountAdder cTicks_Model(g_pSceneDesc->m_pTicks_Render_Models);

	ModelInstance *pModel = (ModelInstance*)pObject;

    if(!pModel->m_AnimTracker.IsValid())
		return;

	g_ModelDraw.QueueModel(pModel);
}

// --------------------------------------------------------------- //
// ModelDraw implementation.
// --------------------------------------------------------------- //

ModelDraw::ModelDraw()
{
}


ModelDraw::~ModelDraw()
{
}

// LT1_5ModelGouraud: LT1.5's FLAG_MODELGOURAUDSHADE, a bit Jupiter only reads on a light or a sprite
static inline bool LT15IsGouraudModel(uint32 nFlags)
{
	return g_bLT1_5ModelGouraud && g_CV_LightModels.m_Val && (nFlags & (1 << 3));
}


void ModelDraw::CallModelHook(ModelInstance* pInstance, ModelHookData& HookData)
{
	//setup the modelhook data with the appropriate defaults
	HookData.m_ObjectFlags		= pInstance->m_Flags;
	HookData.m_HookFlags		= MHF_USETEXTURE;
	HookData.m_hObject			= (HLOCALOBJ)pInstance;
	HookData.m_LightAdd			= g_pSceneDesc->m_GlobalModelLightAdd;
	HookData.m_ObjectColor.x	= pInstance->m_ColorR;
	HookData.m_ObjectColor.y	= pInstance->m_ColorG;
	HookData.m_ObjectColor.z	= pInstance->m_ColorB;

	// Set defaults.
	if(g_pSceneDesc->m_ModelHookFn)
	{
		g_pSceneDesc->m_ModelHookFn(&HookData, g_pSceneDesc->m_ModelHookUser);
	}

	// LT1 treats a model's object color as a brightining term rather than the light scale Jupiter makes of it.
	// Under LT1ObjectColor, it's folded into the light add and the scale is left at 255.
	// Doing this, LT1's default tint of (0,0,0) adds nothing rather than drawing the model black
	// ..Except for a model with LT1's FLAG_MODELTINT (FLAG2_LT1MODELTINT) at full alpha.
	if((pInstance->m_Flags2 & FLAG2_LT1MODELTINT) && pInstance->m_ColorA == 255)
	{
		const uint8 aColor[3] = { pInstance->m_ColorR, pInstance->m_ColorG, pInstance->m_ColorB };
		float aScale[3];
		for (int i = 0; i < 3; ++i)
		{
			const uint8 c = aColor[i];
			const int nShift = c >= 253 ? 0 : c >= 126 ? 1 : c >= 62 ? 2 : c >= 30 ? 3 : 7;
			aScale[i] = 255.0f / (float)(1 << nShift);
		}
		HookData.m_ObjectColor.Init(aScale[0], aScale[1], aScale[2]);
	}
	else if(LT15IsGouraudModel(HookData.m_ObjectFlags))
	{
		// LT1.5 leaves the light add and the object color out of a gouraud model
		HookData.m_LightAdd.Init(0.0f, 0.0f, 0.0f);
		HookData.m_ObjectColor.Init(255.0f, 255.0f, 255.0f);
	}
	else if(g_bLT1ObjectColor)
	{
		HookData.m_LightAdd += HookData.m_ObjectColor;
		HookData.m_ObjectColor.Init(255.0f, 255.0f, 255.0f);
	}

	// LT1ModelDynLight: LT1 lit a model from a dynamic light as one object.
	// Jupiter's per vertex point lights only put a faint spot on the near side, so SetupModelLight leaves them out here.
	// Not for player view models, whose position is in camera space. Or unlit models, which LT1 gives their object color alone
	if(g_bLT1ModelDynLight && g_CV_LightModels.m_Val && !LT15IsGouraudModel(HookData.m_ObjectFlags) &&
		!(HookData.m_ObjectFlags & (FLAG_NOLIGHT | FLAG_REALLYCLOSE)))
	{
		LTVector vDynamicAdd;
		d3d_CalcLightAdd(pInstance, &vDynamicAdd);
		HookData.m_LightAdd += vDynamicAdd;
		HookData.m_LightAdd.x = LTCLAMP(HookData.m_LightAdd.x, 0.0f, 255.0f);
		HookData.m_LightAdd.y = LTCLAMP(HookData.m_LightAdd.y, 0.0f, 255.0f);
		HookData.m_LightAdd.z = LTCLAMP(HookData.m_LightAdd.z, 0.0f, 255.0f);
	}

	//add in the saturation from the console variable
	if(g_CV_Saturate.m_Val)
		HookData.m_ObjectColor *= g_CV_ModelSaturation.m_Val;
}

void ModelDraw::StaticLightCB(WorldTreeObj *pObj, void *pUser)
{
	ASSERT(pObj->GetObjType() == WTObj_Light);

	SStaticLightCallbackData *pData	 = (SStaticLightCallbackData*)pUser;
	StaticLight *pStaticLight		 = (StaticLight*)pObj;

	//sanity check
	assert(pData);
	assert(pData->m_pInstance);
	assert(pData->m_pLightList);

	//figure out the color for this light
	LTVector vColor(pStaticLight->m_Color);
	if(pStaticLight->m_pLightGroupColor)
	{
		vColor.x *= pStaticLight->m_pLightGroupColor->x;
		vColor.y *= pStaticLight->m_pLightGroupColor->y;
		vColor.z *= pStaticLight->m_pLightGroupColor->z;
	}

	// LT2 has no early out for a dark light. It is accepted, and counts toward the cap, like any other.
	if (g_bLT2ModelLights)
	{
		LTVector vOuter(pStaticLight->m_OuterColor);
		if(pStaticLight->m_pLightGroupColor)
		{
			vOuter.x *= pStaticLight->m_pLightGroupColor->x;
			vOuter.y *= pStaticLight->m_pLightGroupColor->y;
			vOuter.z *= pStaticLight->m_pLightGroupColor->z;
		}
		ModelInstance *pInst = pData->m_pInstance;
		LT2AddModelLight(*pData->m_pLightList, pData->m_vModelPos,
						  LT2ModelLightRadius(pInst->GetModelDB()), pInst->m_Scale.x,
						  (pInst->m_Flags & FLAG_REALLYCLOSE) != 0,
						  pStaticLight->m_Pos, pStaticLight->m_Radius, vColor, vOuter,
						  pStaticLight->m_Dir, pStaticLight->m_FOV, pData->m_pLT2, pData->m_nLT2Max);
		return;
	}

	// LT2_5ModelLightLaw: a light is kept when |model - light| - VisRadius < radius, a cone's color is LT2's lerp
	// from the inner to the outer color, and every light is a D3D point light with attenuation 0.7 + (2 / r^2) d^2
	// and range r^2. The world's own coefficients aren't read.
	if (g_bLT2_5ModelLightLaw)
	{
		ModelInstance *pInst = pData->m_pInstance;
		LTVector vDiff = pData->m_vModelPos - pStaticLight->m_Pos;
		const float fDist = vDiff.Mag();
		if (fDist - LT2ModelLightRadius(pInst->GetModelDB()) >= pStaticLight->m_Radius)
			return;

		const float fFov = pStaticLight->m_FOV;
		if (fFov > -1.0f && fFov < 1.0f && fDist != 0.0f)
		{
			const float fCos = vDiff.Dot(pStaticLight->m_Dir) / fDist;
			if (fCos < fFov)
				return;
			LTVector vOuter(pStaticLight->m_OuterColor);
			if (pStaticLight->m_pLightGroupColor)
			{
				vOuter.x *= pStaticLight->m_pLightGroupColor->x;
				vOuter.y *= pStaticLight->m_pLightGroupColor->y;
				vOuter.z *= pStaticLight->m_pLightGroupColor->z;
			}
			const float t = (1.0f - (fCos + 1.0f) * 0.5f) / (1.0f - (fFov + 1.0f) * 0.5f);
			vColor = vOuter * t + vColor * (1.0f - t);
		}

		LTVector vPos = pStaticLight->m_Pos;
		if (pInst->m_Flags & FLAG_REALLYCLOSE)
			vPos = g_ViewParams.m_mView * vPos;

		const float fRadiusSqr = pStaticLight->m_Radius * pStaticLight->m_Radius;
		if (fRadiusSqr <= 0.0f)
			return;
		CRenderLight RenderLight;
		RenderLight.SetupPointLight(vPos, vColor, LTVector(0.7f, 0.0f, 2.0f / fRadiusSqr),
									fRadiusSqr, eAttenuation_D3D, pStaticLight->m_Flags);
		pData->m_pLightList->InsertLight(RenderLight, 0.0f);
		return;
	}

	//early out if the light isn't going to contribute anything of value (fairly common when
	//lightgroups are turned off)
	if((vColor.x < 1.0f) && (vColor.y < 1.0f) && (vColor.z < 1.0f))
		return;

	LTVector vPos = pStaticLight->m_Pos;
	LTVector vDir = pStaticLight->m_Dir;

	if (pData->m_pInstance->m_Flags & FLAG_REALLYCLOSE)
	{
		// Put the lighting in our space
		vPos = g_ViewParams.m_mView * vPos;
		g_ViewParams.m_mView.Apply3x3(vDir);
	}

	CRenderLight RenderLight;

	if(pStaticLight->m_FOV > -0.99f)
	{
		RenderLight.SetupSpotLight(	vPos, vDir, vColor,
									pStaticLight->m_AttCoefs, 
									pStaticLight->m_Radius,
									pStaticLight->m_FOV,
									pStaticLight->m_eAttenuation,
									pStaticLight->m_Flags);
	}
	else
	{
		RenderLight.SetupPointLight(	vPos, vColor,
										pStaticLight->m_AttCoefs, pStaticLight->m_Radius,
										pStaticLight->m_eAttenuation,
										pStaticLight->m_Flags);
	}
	pData->m_pLightList->InsertLight(RenderLight, pStaticLight->m_fConvertToAmbient);
}

static bool CastRayAtSky( const LTVector& vFrom, const LTVector& vDir )
{
	IntersectQuery iQuery;
	IntersectInfo iInfo;

	iQuery.m_From = vFrom;
	iQuery.m_To = vFrom + vDir;
	iQuery.m_Flags = INTERSECT_HPOLY;

	if(i_IntersectSegment(&iQuery, &iInfo, world_bsp_client->ClientTree()))
	{
		WorldPoly *pPoly = world_bsp_client->GetPolyFromHPoly(iInfo.m_hPoly);
		if (!pPoly)
			return false;
		if (pPoly->GetSurface()->GetFlags() & SURF_SKY)
			return true;
		else
			return false;
	}
	else
	{
		return false;
	}

	return true;
}


float ModelDraw::GetDirLightAmount(ModelInstance* pInstance, const LTVector& vInstancePosition)
{
	const WorldTreeNode* pWTRoot = world_bsp_client->ClientTree()->GetRootNode();

	//the maximum distance we would ever need to cast a node
	float fLongestDist = (pWTRoot->GetBBoxMax() - pWTRoot->GetBBoxMin()).Mag();

	//figure out the segment that we will now intersect (opposite direction that the sun is going
	//since we are shooting towards it)
	LTVector vDir = g_pStruct->m_GlobalLightDir * -fLongestDist;

	// Just do a single intersection in the middle out if the variance calculation's turned off
	if (!g_CV_ModelSunVariance.m_Val)
		return CastRayAtSky(vInstancePosition, vDir) ? 1.0f : 0.0f;

	// Get the orienation of the model instance
	LTMatrix mInstanceTransform;
	pInstance->SetupTransform(mInstanceTransform);

	// Figure out the shadow in/out direction
	LTVector vUp, vForward, vRight;
	mInstanceTransform.GetBasisVectors(&vRight, &vUp, &vForward);
	LTVector vLightUp = g_pStruct->m_GlobalLightDir.Cross(vRight);

	// Apply the size of the model to the shadow direction
	vLightUp *= LT2ModelLightRadius(pInstance->GetModelDB()) *
		LTMAX(pInstance->m_Scale.x, LTMAX(pInstance->m_Scale.y, pInstance->m_Scale.z));

	// Get top/bottom light states
	bool bTopInLight = CastRayAtSky(vInstancePosition + vLightUp, vDir);
	bool bBottomInLight = CastRayAtSky(vInstancePosition - vLightUp, vDir);

	// Jump out if they're the same
	if (bTopInLight == bBottomInLight)
		return (bTopInLight) ? 1.0f : 0.0f;

	// Do a binary subdivision to try and find the point of cross-over
	bool bMiddleInLight;
	float fVariance = 1.0f, fTop = 1.0f, fBottom = -1.0f, fMiddle;
	float fLight = 1.0f;

	while ((fVariance > g_CV_ModelSunVariance.m_Val) && (bBottomInLight != bTopInLight))
	{
		// Find the middle state
		fMiddle = (fTop + fBottom) * 0.5f;
		bMiddleInLight = CastRayAtSky(vInstancePosition + (vLightUp * fMiddle), vDir);
		// Drop the variance
		fVariance *= 0.5f;
		// Keep track of the total
		if (!bMiddleInLight)
			fLight -= fVariance;
		// Decide which half to keep
		if (bMiddleInLight == bTopInLight)
		{
			fTop = fMiddle;
			bTopInLight = bMiddleInLight;
		}
		else
		{
			fBottom = fMiddle;
			bBottomInLight = bMiddleInLight;
		}
	}

	return fLight;
}

// LT1ModelRamp: LT1 lights a vertex in 16 steps along one world direction, floor(8 + 7.94 N.L).
// That is 7.5/16 of the light at N.L = 0. The light of negative color takes the far side below the ambient
static void LT1AddModelRamp(CRelevantLightList& LightList, const LTVector& vLightAdd, const LTVector& vScale, bool bReallyClose)
{
	LTVector v = vScale;
	v.x = LTMAX(0.0f, LTMIN(v.x, 255.0f - vLightAdd.x));
	v.y = LTMAX(0.0f, LTMIN(v.y, 255.0f - vLightAdd.y));
	v.z = LTMAX(0.0f, LTMIN(v.z, 255.0f - vLightAdd.z));
	LightList.AddAmbient(v * (7.5f / 16.0f));

	LTVector vDir(0.0f, -2.0f, -1.0f);
	vDir.Normalize();
	if (bReallyClose)
		g_ViewParams.m_mView.Apply3x3(vDir);

	CRenderLight Light;
	Light.SetupDirLight(vDir, v * (7.94f / 16.0f), 0);
	LightList.InsertLight(Light, 0.0f);
	Light.SetupDirLight(vDir * -1.0f, v * (-7.94f / 16.0f), 0);
	LightList.InsertLight(Light, 0.0f);
}

// One light of a gouraud model. LT1.5 gives every vertex of a node the same direction and distance to it,
// so it's a directional light faded by 1 - d^2 / r^2
static void LT15AddGouraudLight(CRelevantLightList& LightList, const LTVector& vToLight, float fScale,
								const LTVector& vColor, float fRadius, bool bReallyClose)
{
	const float fDist = vToLight.Mag();
	const float fFade = 1.0f - (fDist * fDist * fScale * fScale) / (fRadius * fRadius);
	if (fDist < 0.001f || fFade <= 0.0f)
		return;

	LTVector vDir = vToLight * (-1.0f / fDist);
	if (bReallyClose)
		g_ViewParams.m_mView.Apply3x3(vDir);

	CRenderLight Light;
	Light.SetupDirLight(vDir, vColor * fFade, 0);
	LightList.InsertLight(Light, 0.0f);
}

static void LT15AddGouraudLights(CRelevantLightList& LightList, ModelInstance* pInstance, const LTVector& vModelPos, bool bReallyClose)
{
	const uint32 nMaxLights = 4;
	const float fScale = pInstance->m_Scale.x;
	uint32 nLights = 0;

	LightList.SetArrivalOrder(true, nMaxLights);

	if (g_have_world)
	{
		// The light grid's color, from 128 units toward the camera with a radius of 512
		LTRGBColor Grid;
		w_DoLightLookup(world_bsp_shared->LightTable(), &vModelPos, &Grid);
		LTVector vToCamera = g_ViewParams.m_Pos - vModelPos;
		const float fDist = vToCamera.Mag();
		if (fDist > 0.001f)
			LT15AddGouraudLight(LightList, vToCamera * (128.0f / fDist), fScale,
				LTVector(Grid.rgb.r, Grid.rgb.g, Grid.rgb.b), 512.0f, bReallyClose);
		nLights++;
	}

	const float fModelRadius = pInstance->GetRadius();
	for (uint32 i = 0; i < g_nNumObjectDynamicLights && nLights < nMaxLights; i++)
	{
		const DynamicLight* pLight = g_ObjectDynamicLights[i];
		const LTVector vToLight = pLight->GetPos() - vModelPos;
		if (vToLight.MagSqr() - fModelRadius * fModelRadius >= pLight->m_LightRadius * pLight->m_LightRadius)
			continue;
		LT15AddGouraudLight(LightList, vToLight, fScale,
			LTVector(pLight->m_ColorR, pLight->m_ColorG, pLight->m_ColorB), pLight->m_LightRadius * 2.0f, bReallyClose);
		nLights++;
	}
}

void ModelDraw::SetupModelLight(ModelInstance* pInstance, const ModelHookData& HookData, CRelevantLightList& LightList)
{
	//setup our light list information
	uint32 nMaxLights = LTMIN((uint32)g_CV_MaxModelLights, MAX_LIGHTS_SUPPORTED_BY_D3D);

	LTVector vInstancePosition;

	// Should we skip the root node and use it's first child node
	// for lighting consideration?
	if(g_CV_ModelLightingSkipRootNode)
	{
		// Index of the root node (should be 0)
		uint32 iRootNode = pInstance->NodeGetRootIndex();
		
		// How many children nodes does it have?
		uint32 iRootNodeNumKids = pInstance->NodeGetNumChildren( iRootNode );
		
		// Is there atleast one?
		if(iRootNodeNumKids > 0)
		{
		    // Just get the first one.
			// This assumes the the first child-node translates with the rest
			// of the mesh.
			uint32 iNode = pInstance->NodeGetChild( iRootNode, 0 );
			LTransform tf;
			pInstance->GetNodeTransform( iNode, tf, true );
		
			// Set our calculation position to the node's position
			vInstancePosition = tf.m_Pos;
		}
		else
		{
		    // If the root node doesn't have any children,
			// fall back to the root node's position.
			vInstancePosition = pInstance->GetPos();
		}
	}
	else // No? Then just use the root node position
	{
		//figure out the world position of this instance
		vInstancePosition = pInstance->GetPos();
	}

	LightList.ClearList();
	LightList.SetMaxLights(nMaxLights);
	LightList.SetObjectPos(vInstancePosition);
	LightList.SetObjectDims(pInstance->GetDims());

	// LT2_5ModelLightSlots: LT 2.5 keeps the first min(MaxModelLights, 16) lights to arrive, dynamic ones first,
	// and drops the rest, so the ambient is the light table's sample alone
	if (g_bLT2_5ModelLightSlots)
		LightList.SetArrivalOrder(true, LTMIN((uint32)g_CV_MaxModelLights, (uint32)16));

	// The vertex shader's record (LT2ModelLights): what LT2's SetupModelLight computes for this model, in world space
	SLT2ModelLighting* pLT2 = NULL;
	const uint32 nLT2Max = LTMIN((uint32)g_CV_MaxModelLights, (uint32)LT2MODELLIGHT_NUM_LIGHTS);
	if (g_bLT2ModelLights)
	{
		CRenderModelInfoList& Infos = CRenderModelInfoList::GetSingleton();
		if (pInstance->m_nRenderInfoIndex < Infos.GetNumQueuedModelInfo())
		{
			pLT2 = &Infos.GetLT2Lighting(pInstance->m_nRenderInfoIndex);
			pLT2->Clear();

			// LT2 drops a light past the cap and never folds one into the ambient, as Jupiter's ranking does.
			// A draw the shader refuses takes the device's eight in the order they arrive.
			LightList.SetArrivalOrder(true, nLT2Max);
		}
	}

	if (LT15IsGouraudModel(HookData.m_ObjectFlags))
	{
		const bool bClose = (HookData.m_ObjectFlags & FLAG_REALLYCLOSE) != 0;
		LTVector vPos = vInstancePosition;
		if (bClose)
			g_ViewParams.m_mInvView.Apply(vPos);
		LT15AddGouraudLights(LightList, pInstance, vPos, bClose);
		return;
	}

	// If they don't want lighting, set the values for no lighting and skip out
	if((g_CV_LightModels.m_Val == 0) || (HookData.m_ObjectFlags & FLAG_NOLIGHT))
	{
		// LT1 still runs its ramp on an unlit model, with a light of 255
		if (g_bLT1ModelRamp && g_CV_LightModels.m_Val)
		{
			LT1AddModelRamp(LightList, HookData.m_LightAdd, LTVector(255.0f, 255.0f, 255.0f),
				(HookData.m_ObjectFlags & FLAG_REALLYCLOSE) != 0);
			return;
		}

		LightList.AddAmbient(LTVector(255.0f, 255.0f, 255.0f));

		// LT2 does the same for FLAG_NOLIGHT, ambient 255 and no lights, so the shader draws these models too
		if (pLT2)
		{
			pLT2->m_bValid = true;
			pLT2->m_vAmbient.Init(255.0f, 255.0f, 255.0f);
		}
		return;
	}

	if (pLT2)
		pLT2->m_bValid = true;

	//determine if we are in really close space
	bool bReallyClose = (HookData.m_ObjectFlags & FLAG_REALLYCLOSE) != 0;

	////////////////////////////////////////////////////////////////////
	// Add light from the environment.
	CRenderLight RenderLight;

	if(bReallyClose)
	{
		//this is really close, we need to transform it into the world
		g_ViewParams.m_mInvView.Apply(vInstancePosition);
	}

	// Global directional light dir.
	float fDirLightAmount = 0.0f;
	bool bLT2Sun = false;          // LT2ModelLights: sun deferred to after the ambient
	LTVector vLT2SunDir;

	if (g_have_world && g_CV_ModelApplySun.m_Val && 
		(g_pStruct->m_GlobalLightColor.x || g_pStruct->m_GlobalLightColor.y || g_pStruct->m_GlobalLightColor.z))
	{
		// Use the previous lighting amount if it hasn't moved
		if ((pInstance->m_LastDirLightAmount >= 0.0f) &&
			(((pInstance->m_Flags2 & FLAG2_DYNAMICDIRLIGHT) == 0) ||
			(vInstancePosition.NearlyEquals(pInstance->m_LastDirLightPos, g_CV_ModelSunVariance.m_Val + 0.001f))))
		{
			fDirLightAmount = pInstance->m_LastDirLightAmount;
		}
		else
		{
			// Remember where we were last time we did this
			pInstance->m_LastDirLightPos = vInstancePosition;

			// Calculate the lighting
			fDirLightAmount = GetDirLightAmount(pInstance, vInstancePosition);

			// Remember the result
			pInstance->m_LastDirLightAmount = fDirLightAmount;
		}

		if (pLT2)
		{
			pLT2->m_vSunDir		= g_pStruct->m_GlobalLightDir;
			pLT2->m_vSunColor	= g_pStruct->m_GlobalLightColor;
			pLT2->m_fSunAmount	= fDirLightAmount;
		}
		
		//setup the direction of the light
		LTVector vDirLightDir = g_pStruct->m_GlobalLightDir;
		if (bReallyClose)
		{
			// Put the lighting in our space
			g_ViewParams.m_mView.Apply3x3(vDirLightDir);
		}

		LTVector vScaledLightColor = g_pStruct->m_GlobalLightColor * fDirLightAmount;

		//add the directional light to the light list
		if (g_bLT2ModelLights)
		{
			// LT2 lerps from the ambient to the sun color by N.L instead of adding the sun, so it goes in after the ambient
			bLT2Sun = true;
			vLT2SunDir = vDirLightDir;
		}
		else
		{
			// LT2_5ModelLightSlots: LT 2.5 installs the sun only when its amount isn't zero
			if (!g_bLT2_5ModelLightSlots || fDirLightAmount != 0.0f)
			{
				RenderLight.SetupDirLight(vDirLightDir, vScaledLightColor, FLAG_CASTSHADOWS);
				LightList.InsertLight(RenderLight, g_pStruct->m_GlobalLightConvertToAmbient);
			}
		}
	}

	// Ambient lighting
	if(g_have_world && g_CV_ModelApplyAmbient)
	{
		LTRGBColor ambientColor;
		w_DoLightLookup(world_bsp_shared->LightTable(), &vInstancePosition, &ambientColor);

		LTVector vAmbientLight;
		vAmbientLight.x = ambientColor.rgb.r;
		vAmbientLight.y = ambientColor.rgb.g;
		vAmbientLight.z = ambientColor.rgb.b;

		// Darken a model standing in a cloud shadow to match the ground under it.
		// LT1 applies the factor to the light grid sample and leaves the object color alone
		float fCloudShade;
		if(d3d_GetCloudMapShade(vInstancePosition, fCloudShade))
			vAmbientLight *= fCloudShade;

		if(g_bLT1ModelRamp)
		{
			LT1AddModelRamp(LightList, HookData.m_LightAdd, vAmbientLight, bReallyClose);
		}
		else if(g_bLT1ModelShading)
		{
			// LT1 shades models along a fixed direction
			// Approximated here as 7/16 ambient plus 1/2 directional
			LightList.AddAmbient(vAmbientLight * (7.0f / 16.0f));

			LTVector vDirLightDir(0.0f, -2.0f, -1.0f);
			vDirLightDir.Normalize();
			if(bReallyClose)
				g_ViewParams.m_mView.Apply3x3(vDirLightDir);

			RenderLight.SetupDirLight(vDirLightDir, vAmbientLight * 0.5f, 0); // No shadow, LT1 projects its own
			LightList.InsertLight(RenderLight, 0.0f);
		}
		else
		{
			LightList.AddAmbient(vAmbientLight);
		}

		if (pLT2)
			pLT2->m_vAmbient = vAmbientLight;

		if (bLT2Sun)
		{
			// (sun - ambient) * amount by N.L on top of the ambient, so the lit side reaches the sun color.
			// It goes negative where the grid outshines the sun, which D3D's light colors allow.
			// The scale comes from LT2's transposed inverse.
			LTVector vSunTerm = (g_pStruct->m_GlobalLightColor - vAmbientLight) * (fDirLightAmount * pInstance->m_Scale.x);
			RenderLight.SetupDirLight(vLT2SunDir, vSunTerm, FLAG_CASTSHADOWS);
			LightList.InsertLight(RenderLight, g_pStruct->m_GlobalLightConvertToAmbient);
			bLT2Sun = false;
		}
	}

	if (bLT2Sun)
	{
		// No grid to read, so the ambient is zero and the lerp is the sum
		RenderLight.SetupDirLight(vLT2SunDir, g_pStruct->m_GlobalLightColor * (fDirLightAmount * pInstance->m_Scale.x), FLAG_CASTSHADOWS);
		LightList.InsertLight(RenderLight, g_pStruct->m_GlobalLightConvertToAmbient);
	}


	////////////////////////////////////////////////////////////////////
	// Figure out the lights that will be directionally lighting it.
	
	// Dynamic lights: under LT1ModelDynLight they're already in this model's light
	const uint32 nDynamicLights = (g_bLT1ModelDynLight && !bReallyClose) ? 0 : g_nNumObjectDynamicLights;
	const uint32 nLightsBeforeDynamic = LightList.GetNumLights();
	for(uint32 i=0; i < nDynamicLights; i++)
	{
		DynamicLight* pSrcLight = g_ObjectDynamicLights[i];

		if ((pSrcLight->m_Flags & FLAG_ONLYLIGHTWORLD) != 0)
			continue;

		LTVector vPos = pSrcLight->GetPos();
		if (bReallyClose)
		{
			// Put the lighting in our space
			vPos = g_ViewParams.m_mView * vPos;
		}

		LTVector vColor((float)pSrcLight->m_ColorR, (float)pSrcLight->m_ColorG, (float)pSrcLight->m_ColorB);
		if (g_bLT2ModelLights)
		{
			// LT2 passes a dynamic light through the same AddModelLight, with no cone
			LT2AddModelLight(LightList, vInstancePosition, LT2ModelLightRadius(pInstance->GetModelDB()),
							  pInstance->m_Scale.x, bReallyClose, pSrcLight->GetPos(),
							  pSrcLight->m_LightRadius, vColor, LTVector(0.0f, 0.0f, 0.0f),
							  LTVector(0.0f, 0.0f, 0.0f), -1.0f, pLT2, nLT2Max);
			continue;
		}
		if (g_bLT2_5ModelLightLaw)
		{
			// The same law as a static light, with no cone
			const float fRadiusSqr = pSrcLight->m_LightRadius * pSrcLight->m_LightRadius;
			if (fRadiusSqr <= 0.0f ||
				(vInstancePosition - pSrcLight->GetPos()).Mag() -
					LT2ModelLightRadius(pInstance->GetModelDB()) >= pSrcLight->m_LightRadius)
				continue;
			RenderLight.SetupPointLight(vPos, vColor, LTVector(0.7f, 0.0f, 2.0f / fRadiusSqr),
										fRadiusSqr, eAttenuation_D3D, 0);
			LightList.InsertLight(RenderLight, 0.0f);
			continue;
		}
		LTVector vAttCoeff(1.0f, 0.0f, 19.0f/(pSrcLight->m_LightRadius*pSrcLight->m_LightRadius));
		RenderLight.SetupPointLight(vPos, vColor, vAttCoeff, pSrcLight->m_LightRadius, eAttenuation_D3D, 0);
		LightList.InsertLight(RenderLight, 0.0f);
	}

	const bool bDynamicKept = (LightList.GetNumLights() > nLightsBeforeDynamic);

	// Static lights..
	if(g_have_world)
	{
		//fill out the callback data structure
		SStaticLightCallbackData CallbackData;
		CallbackData.m_pInstance	= pInstance;
		CallbackData.m_pLightList	= &LightList;
		CallbackData.m_vModelPos	= vInstancePosition;
		CallbackData.m_pLT2			= pLT2;
		CallbackData.m_nLT2Max		= nLT2Max;

		//figure out what radius to use for this model
		float fModelRadius = LT2ModelLightRadius(pInstance->GetModelDB());

		FindObjInfo foInfo;
		foInfo.m_iObjArray = NOA_Lights;
		foInfo.m_Min = vInstancePosition - LTVector(fModelRadius, fModelRadius, fModelRadius);
		foInfo.m_Max = vInstancePosition + LTVector(fModelRadius, fModelRadius, fModelRadius);
		foInfo.m_CB = &ModelDraw::StaticLightCB;
		foInfo.m_pCBUser = &CallbackData;

		world_bsp_client->ClientTree()->FindObjectsInBox2(&foInfo);
	}

	// LT 2.5's device takes 4 lights, the sun included, or 5 once a dynamic light was kept
	if (g_bLT2_5ModelLightSlots)
		LightList.LimitLights(bDynamicKept ? 5 : 4);
}

//determines if the current model should have shadows rendered for it
bool ModelDraw::ShouldDrawShadows(ModelInstance* pInstance, const ModelHookData& HookData) const
{
	if ( (HookData.m_ObjectFlags & FLAG_SHADOW) && 
		!(HookData.m_ObjectFlags & FLAG_REALLYCLOSE) &&
		g_CV_ModelShadow_Proj_Enable.m_Val &&
		((g_CV_DrawAllModelShadows.m_Val) || pInstance->GetModelDB()->m_bShadowEnable))
	{
		return true;
	}

	return false;
}

//This will take a node, and recursively run through all attachments. For any models it finds, it will
//setup the parent index to point to the one specified
static void DistributeIDToAttachments(LTObject* pObject, uint16 nParentInfoIndex)
{
	//run through the attachments
	for(Attachment* pAttachment = pObject->m_Attachments; pAttachment; pAttachment = pAttachment->m_pNext)
	{
		//get the object
		LTObject* pAttachObject = g_pIFindObj->FindObjectClient(pAttachment->m_nChildID);

		if(pAttachObject)
		{
			if(pAttachObject->m_ObjectType == OT_MODEL)
			{
				//this is a model, setup the parent index
				pAttachObject->ToModel()->m_nRenderInfoParentIndex = nParentInfoIndex;
			}

			//recurse into it's attachments
			DistributeIDToAttachments(pAttachObject, nParentInfoIndex);		
		}
	}
}

// This function will take all the queued up model information and run through building up the appropriate
//lighting information
void ModelDraw::QueueAllModelInfo()
{
	//for cleanliness cache a reference to the info list
	CRenderModelInfoList& InfoList = CRenderModelInfoList::GetSingleton();

	//first we need to run through and propagate our indices to any attached children. This is mainly to
	//get around the joke of an attachment implementation where the child cannot know about its parent.
	//We also need to call the model hook here as well to make sure it is valid
	uint32 nNumQueuedObjects = CRenderModelInfoList::GetSingleton().GetNumQueuedModelInfo();

	uint32 nCurrObject;
	for(nCurrObject = 0; nCurrObject < nNumQueuedObjects; nCurrObject++)
	{
		//get the model instance
		ModelInstance* pInstance = InfoList.GetModelInstance(nCurrObject);

		//we need to make sure to call the model hook function
		ModelHookData HookData;
		CallModelHook(pInstance, HookData);

		// Skip out if it's invalid or turned off
		if(!pInstance->GetModelDB() || (!g_CV_DrawGuns && (HookData.m_ObjectFlags & FLAG_REALLYCLOSE)))
		{
			//indicate that we don't want to render this by invalidating the parent index
			pInstance->m_nRenderInfoParentIndex = ModelInstance::INVALID_MODEL_INFO_INDEX;
			continue;
		}

		//save our hook data
		InfoList.GetModelHookData(pInstance->m_nRenderInfoIndex) = HookData;

		//see if our parent is different than our own
		if(pInstance->m_nRenderInfoIndex == pInstance->m_nRenderInfoParentIndex)
		{
			//it is, that means that no parent model already came through and distributed its information
			//to our children, we need to distribute ours
			DistributeIDToAttachments(pInstance, pInstance->m_nRenderInfoIndex);
		}
	}

	//alright, now all objects have an index into their own render info, and to their parents (so they
	//can steal the lighting ID). We now need to run through and generate the lighting for any non-attachments
	for(nCurrObject = 0; nCurrObject < nNumQueuedObjects; nCurrObject++)
	{
		//get the model instance
		ModelInstance* pInstance = InfoList.GetModelInstance(nCurrObject);

		//don't bother if it is invalid
		if(pInstance->m_nRenderInfoParentIndex == ModelInstance::INVALID_MODEL_INFO_INDEX)
			continue;

		//determine if we are the root object (meaning we aren't attached to a model)
		if(pInstance->m_nRenderInfoIndex == pInstance->m_nRenderInfoParentIndex)
		{
			//get our hook data
			ModelHookData& HookData = InfoList.GetModelHookData(pInstance->m_nRenderInfoIndex);

			//we also need to build the lighting data
			CRelevantLightList LightList;
			SetupModelLight(pInstance, HookData, LightList);

			//setup our light list
			LightList.CreateDeviceLightList(InfoList.GetDeviceLightList(pInstance->m_nRenderInfoIndex));

			//since we are also a root object, we should queue up shadows if appropriate
			if (ShouldDrawShadows(pInstance, HookData))
			{
				//we want this model's shadows, queue away
				CRenderShadowList::GetSingleton().QueueShadows(pInstance, LightList);
			}

			//handle rendering of debug lighting information
			if (g_CV_ModelDebug_DrawTouchingLights || g_CV_DrawCastShadowLights) 
			{
				NModelDebug::DrawTouchingLights(LightList); 
			}
		}
	}

	//now that we have all the lighting lists, we now need to run through and for all attachments, inherit
	//the lighting list
	for(nCurrObject = 0; nCurrObject < nNumQueuedObjects; nCurrObject++)
	{
		//get the model instance
		ModelInstance* pInstance = InfoList.GetModelInstance(nCurrObject);

		//don't bother if it is invalid
		if(pInstance->m_nRenderInfoParentIndex == ModelInstance::INVALID_MODEL_INFO_INDEX)
			continue;

		//see if this is an attachment
		if(pInstance->m_nRenderInfoIndex != pInstance->m_nRenderInfoParentIndex)
		{
			//it is, steal the parent light list
			InfoList.GetDeviceLightList(pInstance->m_nRenderInfoIndex) = InfoList.GetDeviceLightList(pInstance->m_nRenderInfoParentIndex);

			//and the LT2 record with it, in world space, so the attachment is taken into its own model space when it draws
			InfoList.GetLT2Lighting(pInstance->m_nRenderInfoIndex) = InfoList.GetLT2Lighting(pInstance->m_nRenderInfoParentIndex);
		}
	}

}


// ------------------------------------------------------------------------
// QueueModel( ModelInstance )
// 
// ------------------------------------------------------------------------
void ModelDraw::QueueModel(ModelInstance *pInstance)
{
	//get the index of this instance
	uint32 nParentRenderInfoIndex = pInstance->m_nRenderInfoParentIndex;

	//we can't queue up a model with an invalid model info, so that is our first check
	if(nParentRenderInfoIndex == ModelInstance::INVALID_MODEL_INFO_INDEX)
		return;

	//alright, so we have a valid index, so lets get our model hook data
	ModelHookData& HookData = CRenderModelInfoList::GetSingleton().GetModelHookData(pInstance->m_nRenderInfoIndex);

	//quick sanity check
	assert(pInstance == HookData.m_hObject);

	if (g_CV_ModelDebug_DrawBoxes) 
	{	
		// Draw the model's box if they want...
		NModelDebug::DrawModelBox(pInstance); 
	}

#if(MODEL_OBB)
	if( g_CV_ModelDebug_DrawOBBS )
	{
		NModelDebug::DrawModelOBBS(pInstance);
	}
#endif
	
	if(g_CV_ModelDebug_DrawSkeleton)
	{
		//we need to draw the skeleton of the model
		NModelDebug::DrawModelSkeleton(pInstance);

		//however, if we draw the model, it will cover it up, so we need to bail before anything
		//is queued up
		return;
	}

	if(g_CV_ModelDebug_DrawVertexNormals)
	{
		NModelDebug::DrawModelVertexNormals(pInstance);

		// we don't want to bail as in the model skeleton, because we need to see where the actual
		// verts are in context, otherwise the normals are just floating lines....
	}

	//if we are an attachment, now is the time to steal the light list from our parent

	//alright, before we queue up our pieces, we need to scale our light colors so that we can ignore
	//our instance color. We can't do this before otherwise it will cause the shadow coloring to
	//change as our instance does
	CDeviceLightList& DeviceLightList = CRenderModelInfoList::GetSingleton().GetDeviceLightList(pInstance->m_nRenderInfoIndex);
	DeviceLightList.AddAmbientAndScale(HookData.m_LightAdd, HookData.m_ObjectColor * MATH_ONE_OVER_255);

	//the same two terms for the vertex shader, because LT2 scales the summed light by the object color and adds the light add
	if (g_bLT2ModelLights)
	{
		SLT2ModelLighting& LT2 = CRenderModelInfoList::GetSingleton().GetLT2Lighting(pInstance->m_nRenderInfoIndex);
		LT2.m_vObjectColor	= HookData.m_ObjectColor * MATH_ONE_OVER_255;
		LT2.m_vLightAdd		= HookData.m_LightAdd;
	}
	
	// Draw the model.
	QueueModelPieces(pInstance, HookData, DeviceLightList); 
}

//queues all the pieces of the model into the global list
void ModelDraw::QueueModelPieces(ModelInstance* pInstance, const ModelHookData& HookData, CDeviceLightList& DeviceLightList)
{
	//get the distance to the model
	float fDistToModel = 0.0f;
	if(!(HookData.m_ObjectFlags & FLAG_REALLYCLOSE))
	{
		fDistToModel = (g_ViewParams.m_Pos - pInstance->GetPos()).Mag();
	}

	//Now handle queueing up all of our pieces
	bool bTexture = g_CV_TextureModels && (HookData.m_HookFlags & MHF_USETEXTURE);

	//cache the model pointer
	Model* pModel = pInstance->GetModelDB();
	
	//run through and queue up each piece
	for (uint32 nCurrPiece = 0; nCurrPiece < pModel->NumPieces(); nCurrPiece++) 
	{
		//just ignore this piece if it is currently hidden
		if (pInstance->IsPieceHidden(nCurrPiece)) 
		{
			continue;
		} 

		//get the piece and current LOD
		ModelPiece* pPiece		= pModel->GetPiece(nCurrPiece);
		CDIModelDrawable* pLOD  = pPiece->GetLODFromDist( g_CV_ModelLODOffset.m_Val, fDistToModel );		

		//if it doesn't have an associated LOD to render, we can't do anything
		if (!pLOD || (pLOD->GetPolyCount() == 0)) 
			continue;

		// setup the nodes we need to render this mesh.
		pInstance->SetupLODNodePath(pLOD);
		
		CRenderModelPieceList::GetSingleton().QueuePiece(pInstance, pPiece, pLOD, pInstance->GetRenderingTransforms(), &DeviceLightList, bTexture, &HookData);
	}
}












