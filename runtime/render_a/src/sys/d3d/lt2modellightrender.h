// The renderer's side of LT2's model light law in a vertex shader (LT2ModelLights).
// lt2modellight.h is the contract with the shader; this is where the engine's model state goes in.

#ifndef __LT2MODELLIGHTRENDER_H__
#define __LT2MODELLIGHTRENDER_H__

#include "lt2modellight_vs.h"

class ModelInstance;
class CD3DRenderStyle;

// What LT2's SetupModelLight computes for one model, filled by setupmodel.cpp.
// Kept in world space so an attachment, which shares its parent's record, is taken into its own model space when it draws.
struct SLT2ModelLighting
{
	bool		m_bValid;
	LTVector	m_vAmbient;						// grid sample, 0..255
	LTVector	m_vSunColor;					// 0..255
	LTVector	m_vSunDir;						// the direction the sunlight travels, world
	float		m_fSunAmount;					// 0 when LT2's sun gate fails
	uint32		m_nLights;
	LTVector	m_vLightPos[LT2MODELLIGHT_NUM_LIGHTS];		// world
	float		m_fLightRadius[LT2MODELLIGHT_NUM_LIGHTS];
	LTVector	m_vLightColor[LT2MODELLIGHT_NUM_LIGHTS];	// after the cone blend, 0..255
	LTVector	m_vObjectColor;					// per instance, 0..1
	LTVector	m_vLightAdd;					// per instance

	void		Clear()
	{
		m_bValid = false;
		m_vAmbient.Init(); m_vSunColor.Init(); m_vSunDir.Init();
		m_fSunAmount = 0.0f;
		m_nLights = 0;
		m_vObjectColor.Init(1.0f, 1.0f, 1.0f);
		m_vLightAdd.Init();
	}

	// LT2's AddModelLight, after its acceptance test and cone blend
	void		AddLight(const LTVector& vPos, float fRadius, const LTVector& vColor, uint32 nMax)
	{
		if (m_nLights >= nMax || m_nLights >= LT2MODELLIGHT_NUM_LIGHTS)
			return;
		m_vLightPos[m_nLights]		= vPos;
		m_fLightRadius[m_nLights]	= fRadius;
		m_vLightColor[m_nLights]	= vColor;
		++m_nLights;
	}
};

// For one skeletal-mesh draw. Installs the shader and the per-model constants and returns true when LT2's law can
// replace the fixed pipeline exactly for this pass: LT2ModelLights on, a lit pass with the neutral material, texture
// coordinates passed straight through, one UV set, 2-4 bones per vertex, the palette within the shader's slots, and a
// valid record for this instance. Otherwise it changes nothing, and the fixed pipeline draws with directional lights.
bool	LT2ModelLight_Begin(ModelInstance* pInstance, CD3DRenderStyle* pRenderStyle, uint32 iRenderPass,
							uint32 nBonesPerVert, uint32 nVertexSize, uint32 nUVSets, uint32 nSlots);

// The palette, in place of D3DTS_WORLDMATRIX: slot s takes node pBones[s] ...
void	LT2ModelLight_SetPaletteSlots(const void* pTransforms, const uint8* pBones, uint32 nSlots);

// ... or slot i takes node i (or pReIndex[i]) for i in [nFirst, nLast]
void	LT2ModelLight_SetPaletteRange(const void* pTransforms, uint32 nFirst, uint32 nLast, const uint32* pReIndex);

// Back to the fixed pipeline, with the mesh's own FVF
void	LT2ModelLight_End(uint32 nFVF);

// The shaders and declarations, on device teardown
void	LT2ModelLight_FreeDeviceObjects();

#endif
