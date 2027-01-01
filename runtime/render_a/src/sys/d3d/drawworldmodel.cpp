#include "precompile.h"

#include "d3d_convar.h"
#include "d3d_draw.h"
#include "tagnodes.h"
#include "3d_ops.h"
#include "FixedPoint.h"
#include "common_draw.h"
#include "d3d_texture.h"
#include "drawobjects.h"
#include "d3d_renderworld.h"

#include "renderstruct.h"
#include "counter.h"
#include "era_vars.h"

// ---------------------------------------------------------------- //
// External functions.
// ---------------------------------------------------------------- //

// LT1 sorts a WorldModel as translucent when its polygon 0 is SURF_TRANSPARENT, and tests the two lists with different code
static bool d3d_IsLT1TranslucentWorldModel(const LTObject *pObj)
{
	const WorldModelInstance *pInstance = (const WorldModelInstance*)pObj;
	const WorldBsp *pBsp = pInstance->GetOriginalBsp();
	if (!pBsp || !pBsp->m_nPolies || !pBsp->m_Polies || !pBsp->m_Polies[0])
		return false;

	const Surface *pSurface = pBsp->m_Polies[0]->GetSurface();
	return pSurface && ((pSurface->GetFlags() & SURF_TRANSPARENT) != 0);
}

void d3d_ProcessWorldModel(LTObject *pObject)
{
	if(!g_CV_DrawWorldModels.m_Val)
		return;

	// Jupiter's IsTranslucent() tests object alpha and Jupiter era flags, never surface flags.
	// No LT1 content passes it as a result. LT1WorldSort adds LT1's own test
	if (pObject->IsTranslucent() ||
	    (g_bLT1WorldSort && d3d_IsLT1TranslucentWorldModel(pObject)))
	{
		d3d_GetVisibleSet()->m_TranslucentWorldModels.Add(pObject);
	}
	else
	{
		d3d_GetVisibleSet()->m_SolidWorldModels.Add(pObject);
	}
}

extern bool g_bLT2WorldModelAdditiveBlend;

// LT1 and LT2 draw a translucent WorldModel's faces back to front. These models write no depth, so in
// any other order a brush's far side can cover its near one. One face or an additive blend needs no order.
static bool d3d_IsBackToFrontWorldModel(const LTObject *pObj)
{
	return g_bLT1WorldCull && !g_bLT2WorldModelAdditiveBlend && d3d_IsLT1TranslucentWorldModel(pObj) &&
		(((const WorldModelInstance*)pObj)->GetOriginalBsp()->m_nPolies > 1);
}

void d3d_DrawSolidWorldModel(const ViewParams& Params, LTObject *pObj)
{
	CountAdder cTicks_WorldModel(g_pSceneDesc->m_pTicks_Render_WorldModels);

	LTMatrix tempFull;
	WorldModelInstance *pInstance;
	uint32 oldFog;

	pInstance = (WorldModelInstance*)pObj;

	// Every WorldModel draws through here, so this is where LT1WorldCull decides its cull mode.
	uint32 nOldCull = 0;
	if (g_bLT1WorldCull)
	{
		PD3DDEVICE->GetRenderState(D3DRS_CULLMODE, (DWORD *)&nOldCull);
		PD3DDEVICE->SetRenderState(D3DRS_CULLMODE,
			d3d_IsLT1TranslucentWorldModel(pObj) ? D3DCULL_NONE : D3DCULL_CCW);
	}

	// Maybe disable fog.
	D3D_CALL(PD3DDEVICE->GetRenderState(D3DRS_FOGENABLE, (DWORD *)&oldFog));
	if(oldFog)
	{	
		D3D_CALL(PD3DDEVICE->SetRenderState(D3DRS_FOGENABLE, 
			!(pObj->m_Flags & FLAG_FOGDISABLE)));
	}

		// Set the matrices up for the world model's transformation.
		tempFull = Params.m_FullTransform;

		//ok, this is really ugly, but to avoid the complete copy of the view parameter so that we can
		//only change one matrix this is done this way. It ends up being OK since we restore it back
		//to the original state, but copying and changing is the right approach
		ViewParams& NewParams = const_cast<ViewParams&>(Params);

		MatMul(&NewParams.m_FullTransform, &tempFull, &pInstance->m_Transform);

		if (g_Device.m_pRenderWorld)
		{
			CD3D_RenderWorld *pWorldModel = g_Device.m_pRenderWorld->FindWorldModel(pInstance->GetOriginalBsp()->m_WorldName);
			if (pWorldModel)
			{
				d3d_SetD3DMat(D3DTS_WORLD, &pInstance->m_Transform);
				NewParams.m_mInvWorld = pInstance->m_BackTransform;
				if (d3d_IsBackToFrontWorldModel(pObj))
				{
					// The faces turned away first, then the ones turned to the eye
					PD3DDEVICE->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
					pWorldModel->Draw(NewParams, true);
					PD3DDEVICE->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
				}
				pWorldModel->Draw(NewParams, true);
				d3d_SetD3DMat(D3DTS_WORLD, &NewParams.m_mIdentity);
				NewParams.m_mInvWorld.Identity();
			}
		}

		// Restore the matrices as they were.
		NewParams.m_FullTransform = tempFull;

	D3D_CALL(PD3DDEVICE->SetRenderState(D3DRS_FOGENABLE, oldFog));

	if (g_bLT1WorldCull)
		PD3DDEVICE->SetRenderState(D3DRS_CULLMODE, nOldCull);
}

// Is polygon 0 SURF_ADDITIVE? LT2 draws such a translucent WorldModel ONE/ONE with the fog color 0.
bool d3d_IsLT2AdditiveWorldModel(const LTObject *pObj)
{
	const WorldModelInstance *pInstance = (const WorldModelInstance*)pObj;
	const WorldBsp *pBsp = pInstance->GetOriginalBsp();
	if (!pBsp || !pBsp->m_nPolies || !pBsp->m_Polies || !pBsp->m_Polies[0])
		return false;

	const Surface *pSurface = pBsp->m_Polies[0]->GetSurface();
	return pSurface && ((pSurface->GetFlags() & SURF_ADDITIVE) != 0);
}

// The object color and alpha of the WorldModel being drawn under LT2WorldModelColor, white otherwise.
// CRenderShader_Gouraud_Texture_Translucent multiplies its pixels by it.
uint32 g_nLT2WorldModelColor = 0xFFFFFFFF;

// True while an additive WorldModel is drawn under LT2WorldModelAdditive, in the
// world or the sky. CRenderShader_Gouraud_Texture_Translucent then blends ONE / ONE.
bool g_bLT2WorldModelAdditiveBlend = false;

// The object's color tints an additive WorldModel, so black is a light that is off.
void d3d_BeginLT2AdditiveWorldModel(const LTObject *pObj)
{
	g_bLT2WorldModelAdditiveBlend = true;
	g_nLT2WorldModelColor = RGBA_MAKE(pObj->m_ColorR, pObj->m_ColorG, pObj->m_ColorB, 255);
}

void d3d_EndLT2AdditiveWorldModel()
{
	g_bLT2WorldModelAdditiveBlend = false;
	g_nLT2WorldModelColor = 0xFFFFFFFF;
}

static void d3d_DrawTranslucentWorldModel(const ViewParams& Params, LTObject *pObj)
{
	CountAdder cTicks_WorldModel(g_pSceneDesc->m_pTicks_Render_WorldModels);

	// LT2 blends the object's alpha only for a transparent polygon 0 that isn't additive. At alpha 0 nothing shows.
	const bool bObjectColor = g_bLT2WorldModelColor && d3d_IsLT1TranslucentWorldModel(pObj) &&
		!d3d_IsLT2AdditiveWorldModel(pObj);
	if (bObjectColor && pObj->m_ColorA == 0)
		return;

	if (g_bLT2WorldModelAdditive && d3d_IsLT2AdditiveWorldModel(pObj))
	{
		// LT2's factors, not the FLAG2_ADDITIVE branch's SRCALPHA/ONE below
		StateSet ssSrcBlend(D3DRS_SRCBLEND, D3DBLEND_ONE);
		StateSet ssDestBlend(D3DRS_DESTBLEND, D3DBLEND_ONE);
		uint32 nFogColor = 0;
		if (g_bLT2WorldModelAdditive != 1)
			D3D_CALL(PD3DDEVICE->GetRenderState(D3DRS_FOGCOLOR, (DWORD*)&nFogColor));
		StateSet ssFogAddBlend(D3DRS_FOGCOLOR, nFogColor);

		d3d_BeginLT2AdditiveWorldModel(pObj);
		d3d_DrawSolidWorldModel(Params, pObj);
		d3d_EndLT2AdditiveWorldModel();
	}
	else if(pObj->m_Flags2 & FLAG2_ADDITIVE)
	{
		//we are an additive world model, we need to set the blend mode to be such
		//and render
		StateSet ssSrcBlend(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		StateSet ssDestBlend(D3DRS_DESTBLEND, D3DBLEND_ONE);
		StateSet ssFogAddBlend(D3DRS_FOGCOLOR, 0);

		d3d_DrawSolidWorldModel(Params, pObj);
	}
	else
	{
		//just draw the solid world model, nothing special we need to do here
		//as of now since the translucent states are already set
		if (bObjectColor)
			g_nLT2WorldModelColor = RGBA_MAKE(pObj->m_ColorR, pObj->m_ColorG, pObj->m_ColorB, pObj->m_ColorA);
		d3d_DrawSolidWorldModel(Params, pObj);
		g_nLT2WorldModelColor = 0xFFFFFFFF;
	}

	//we need to restore the texture pipeline to its original state since the world
	//doesn't guarantee not to change that
	d3d_SetTranslucentObjectStates();
}



// LT2 draws an opaque WorldModel carrying FLAG2_LT2CHROMAKEY after the chroma-key models, alpha-tested
// GREATER and blended SRCALPHA / INVSRCALPHA, a lightmapped face as texture times lightmap. LT 2.2 doesn't blend.
bool g_bLT2ChromaKeyWorldPass = false;
uint32 g_nLT2ChromaKeyFogColor = 0;

static bool d3d_IsLT2ChromaKeyWorldModel(const LTObject *pObj)
{
	return g_bLT2WorldModelChromaKey && ((pObj->m_Flags2 & FLAG2_LT2CHROMAKEY) != 0);
}

void d3d_DrawSolidWorldModels(const ViewParams& Params)
{
	BaseObjectSet *pSet;

	pSet = &d3d_GetVisibleSet()->m_SolidWorldModels;
	if(pSet->IsEmpty())
		return;

	// The chroma-key models stay in the solid set and are left for d3d_DrawChromaKeyWorldModels
	for (uint32 i = 0; i < pSet->m_nObjects; i++)
	{
		if (!d3d_IsLT2ChromaKeyWorldModel(pSet->m_pObjects[i]))
			d3d_DrawSolidWorldModel(Params, pSet->m_pObjects[i]);
	}
}

void d3d_DrawChromaKeyWorldModels(const ViewParams& Params)
{
	BaseObjectSet *pSet = &d3d_GetVisibleSet()->m_SolidWorldModels;
	if (pSet->IsEmpty())
		return;

	bool bBegun = false;
	for (uint32 i = 0; i < pSet->m_nObjects; i++)
	{
		LTObject *pObj = pSet->m_pObjects[i];
		if (!d3d_IsLT2ChromaKeyWorldModel(pObj))
			continue;

		if (!bBegun)
		{
			// The alpha reference is the texture's, which d3d_SetTexture writes on each bind
			PD3DDEVICE->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
			PD3DDEVICE->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
			PD3DDEVICE->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
			PD3DDEVICE->SetRenderState(D3DRS_SRCBLEND, d3d_ChromaKeyOpaque() ? D3DBLEND_ONE : D3DBLEND_SRCALPHA);
			PD3DDEVICE->SetRenderState(D3DRS_DESTBLEND, d3d_ChromaKeyOpaque() ? D3DBLEND_ZERO : D3DBLEND_INVSRCALPHA);
			DWORD nFogColor = 0;
			PD3DDEVICE->GetRenderState(D3DRS_FOGCOLOR, &nFogColor);
			g_nLT2ChromaKeyFogColor = nFogColor;
			g_bLT2ChromaKeyWorldPass = true;
			bBegun = true;
		}

		d3d_DrawSolidWorldModel(Params, pObj);
	}

	if (bBegun)
	{
		g_bLT2ChromaKeyWorldPass = false;
		PD3DDEVICE->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
		PD3DDEVICE->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	}
}

void d3d_QueueTranslucentWorldModels(const ViewParams& Params, ObjectDrawList& DrawList)
{
	//queue up all the translucent world models
	d3d_GetVisibleSet()->m_TranslucentWorldModels.Queue(DrawList, Params, d3d_DrawTranslucentWorldModel);
}


