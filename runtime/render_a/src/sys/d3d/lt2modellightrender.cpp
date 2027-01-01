// LT2's model light law in a vertex shader (LT2ModelLights).
// lt2modellightrender.h has the entry points and lt2modellight.h the shader contract.

#include "precompile.h"
#include "d3d_device.h"
#include "lt2modellight.h"
#include "lt2modellightrender.h"
#include "rendermodelinfolist.h"
#include "d3d_renderstyle.h"
#include "d3d_renderstatemgr.h"
#include "d3d_viewparams.h"
#include "3d_ops.h"
#include "de_objects.h"
#include "era_vars.h"
#include "rendererconsolevars.h"

namespace
{
	// By bones per vertex, 2..4, and the same three + ENV for the chrome pass
	enum { ENV = 5, NUM_SHADERS = 10 };
	IDirect3DVertexShader9*			s_pShader[NUM_SHADERS];
	IDirect3DVertexDeclaration9*	s_pDecl[NUM_SHADERS];
	bool							s_bFailed[NUM_SHADERS];	// creation refused once: stay on the fixed pipeline

	// The chrome pass's stage 0 texgen, off while the shader makes the coordinates. End puts it back.
	bool							s_bEnvPass = false;
	DWORD							s_nSavedTCI = 0, s_nSavedTTF = 0;

	const DWORD* CodeOf(uint32 nBPV, bool bEnv)
	{
		if (bEnv)
			return (const DWORD*)((nBPV == 2) ? g_LT2ModelLightVS_B2_ENV
								: (nBPV == 3) ? g_LT2ModelLightVS_B3_ENV : g_LT2ModelLightVS_B4_ENV);
		return (const DWORD*)((nBPV == 2) ? g_LT2ModelLightVS_B2
							: (nBPV == 3) ? g_LT2ModelLightVS_B3 : g_LT2ModelLightVS_B4);
	}

	// The engine's indexed-blend FVF, XYZB{n} | LASTBETA_UBYTE4 | NORMAL | TEX1, as a declaration.
	// Its stride, which Begin checks against the mesh's own, is 12 + 4 (n - 1) + 4 + 12 + 8.
	bool Create(uint32 nBPV, bool bEnv)
	{
		const uint32 nSlot = nBPV + (bEnv ? ENV : 0);
		if (s_pShader[nSlot] && s_pDecl[nSlot])
			return true;
		if (s_bFailed[nSlot])
			return false;

		const BYTE nWType = (BYTE)(D3DDECLTYPE_FLOAT1 + (nBPV - 2));
		const WORD nIdx = (WORD)(12 + 4 * (nBPV - 1)), nNrm = (WORD)(nIdx + 4), nTex = (WORD)(nNrm + 12);
		D3DVERTEXELEMENT9 aElements[] =
		{
			{ 0, 0,    D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
			{ 0, 12,   nWType,             D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDWEIGHT, 0 },
			{ 0, nIdx, D3DDECLTYPE_UBYTE4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
			{ 0, nNrm, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
			{ 0, nTex, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
			D3DDECL_END()
		};

		if (FAILED(PD3DDEVICE->CreateVertexShader(CodeOf(nBPV, bEnv), &s_pShader[nSlot])) || !s_pShader[nSlot] ||
			FAILED(PD3DDEVICE->CreateVertexDeclaration(aElements, &s_pDecl[nSlot])) || !s_pDecl[nSlot])
		{
			dsi_ConsolePrint("LT2ModelLights: the %u-bone%s shader was refused; models stay on the fixed pipeline",
							 (unsigned)nBPV, bEnv ? " chrome" : "");
			if (s_pShader[nSlot]) { s_pShader[nSlot]->Release(); s_pShader[nSlot] = NULL; }
			if (s_pDecl[nSlot])   { s_pDecl[nSlot]->Release();   s_pDecl[nSlot] = NULL; }
			s_bFailed[nSlot] = true;
			return false;
		}
		return true;
	}

	bool IsOne(const FourFloatColor& c)		{ return c.r == 1.0f && c.g == 1.0f && c.b == 1.0f; }
	bool IsZero(const FourFloatColor& c)	{ return c.r == 0.0f && c.g == 0.0f && c.b == 0.0f; }

	// The pass is one the shader reproduces: lit, the neutral material, and every active stage reading UV set 0 as it is.
	// bChrome: the pass is the environment-map style's chrome, whose stage 0 coordinates the shader makes itself
	bool PassIsPlain(CD3DRenderStyle* pRenderStyle, uint32 iRenderPass, bool bEnvStyle, bool bChrome, float* pAlpha)
	{
		RenderPassOp Pass;
		if (!pRenderStyle || !pRenderStyle->GetRenderPass(iRenderPass, &Pass) || !Pass.DynamicLight)
			return false;
		LightingMaterial Mat;
		if (!pRenderStyle->GetLightingMaterial(&Mat))
			return false;
		// Every NOLF and AVP2 model draws with the backup style, because neither game names a render style.
		// Its material is Jupiter's (diffuse 0.8), not the game's, and LT2 has no material, so it is not reproduced.
		// The environment-map style has the same material. Any other style must be neutral to be drawn here.
		if (!bEnvStyle && pRenderStyle != g_RenderStateMgr.GetBackupRenderStyle())
		{
			if (!IsOne(Mat.Ambient) || !IsOne(Mat.Diffuse) || !IsZero(Mat.Emissive))
				return false;
			if (Mat.SpecularPower > 0.0f && !IsZero(Mat.Specular))
				return false;
		}
		*pAlpha = Mat.Diffuse.a;

		for (DWORD nStage = 0; nStage < 4; ++nStage)
		{
			DWORD nOp = D3DTOP_DISABLE, nTCI = 0, nTTF = D3DTTFF_DISABLE;
			PD3DDEVICE->GetTextureStageState(nStage, D3DTSS_COLOROP, &nOp);
			if (nOp == D3DTOP_DISABLE)
				break;
			PD3DDEVICE->GetTextureStageState(nStage, D3DTSS_TEXCOORDINDEX, &nTCI);
			PD3DDEVICE->GetTextureStageState(nStage, D3DTSS_TEXTURETRANSFORMFLAGS, &nTTF);
			if (bChrome && nStage == 0)
				continue;
			if (nTCI != 0 || nTTF != D3DTTFF_DISABLE)
				return false;		// texgen, a transform or a second UV set: fixed pipeline
		}
		return true;
	}

	// v * M as the shader reads it: register j holds column j
	void ColumnsOf(const D3DMATRIX& M, int nCols, float* pOut)
	{
		for (int j = 0; j < nCols; ++j)
			for (int i = 0; i < 4; ++i)
				pOut[4 * j + i] = M.m[i][j];
	}

	void MulRow(const D3DMATRIX& A, const D3DMATRIX& B, D3DMATRIX& O)
	{
		for (int i = 0; i < 4; ++i)
			for (int j = 0; j < 4; ++j)
				O.m[i][j] = A.m[i][0] * B.m[0][j] + A.m[i][1] * B.m[1][j] + A.m[i][2] * B.m[2][j] + A.m[i][3] * B.m[3][j];
	}
}

bool LT2ModelLight_Begin(ModelInstance* pInstance, CD3DRenderStyle* pRenderStyle, uint32 iRenderPass,
						 uint32 nBonesPerVert, uint32 nVertexSize, uint32 nUVSets, uint32 nSlots)
{
	if (!g_bLT2ModelLights || !pInstance)
		return false;
	if (nBonesPerVert < 2 || nBonesPerVert > 4 || nUVSets != 1 || nSlots > LT2MODELLIGHT_MAX_SLOTS)
		return false;
	if (nVertexSize != 12 + 4 * (nBonesPerVert - 1) + 4 + 12 + 8)
		return false;

	// The record of this instance, from this frame's queue
	CRenderModelInfoList& Infos = CRenderModelInfoList::GetSingleton();
	const uint32 nIndex = pInstance->m_nRenderInfoIndex;
	if (nIndex >= Infos.GetNumQueuedModelInfo() || Infos.GetModelInstance(nIndex) != pInstance)
		return false;
	const SLT2ModelLighting& Rec = Infos.GetLT2Lighting(nIndex);
	if (!Rec.m_bValid)
		return false;

	// LT2's chrome (LT2ModelEnvMap) is two passes, and both must compute positions the same way or the skin misses
	// the chrome's depth. So whatever refuses one refuses both.
	const bool bEnvStyle = g_RenderStateMgr.IsEnvMapRenderStyle(pRenderStyle);
	const bool bChrome = bEnvStyle && iRenderPass == 0;
	if (bEnvStyle)
	{
		if (!g_bLT2ModelEnvMap || nSlots > LT2MODELLIGHT_MAX_SLOTS_ENV)
			return false;
		if (!Create(nBonesPerVert, true))
			return false;
	}

	float fAlpha = 1.0f;
	if (!PassIsPlain(pRenderStyle, iRenderPass, bEnvStyle, bChrome, &fAlpha))
		return false;
	if (!Create(nBonesPerVert, false))
		return false;

	// c1-c4 view x projection, c5 view's z column, c6 fog: whatever the device holds for this draw, really-close projection included
	D3DMATRIX mView, mProj, mVP;
	PD3DDEVICE->GetTransform(D3DTS_VIEW, &mView);
	PD3DDEVICE->GetTransform(D3DTS_PROJECTION, &mProj);
	MulRow(mView, mProj, mVP);
	float aVP[16], aViewZ[16];
	ColumnsOf(mVP, 4, aVP);
	ColumnsOf(mView, 4, aViewZ);
	DWORD nFogStart = 0, nFogEnd = 0;
	PD3DDEVICE->GetRenderState(D3DRS_FOGSTART, &nFogStart);
	PD3DDEVICE->GetRenderState(D3DRS_FOGEND, &nFogEnd);
	float fFogStart, fFogEnd;
	memcpy(&fFogStart, &nFogStart, 4);
	memcpy(&fFogEnd, &nFogEnd, 4);
	float aFog[4] = { fFogEnd, (fFogEnd != fFogStart) ? 1.0f / (fFogEnd - fFogStart) : 0.0f, 0.0f, 0.0f };

	// World to the light frame, as LT2's SetupModelLight builds it: the inverse of the object's transform, through the
	// inverse view for a really-close object, whose position is in camera space.
	// A model with an active NormalRef lights in its node's world transform x the reference pose instead.
	// The lights and the sun go into that frame and are dotted with bind-pose normals, as LT2 does.
	LTMatrix mModel;
	LTVector vPos = pInstance->GetPos(), vScale = pInstance->m_Scale;
	d3d_SetupTransformation(&vPos, (float*)&pInstance->m_Rotation, &vScale, &mModel);
	Model* pModelDB = pInstance->GetModelDB();
	LTMatrix mNormalRef;
	bool bNormalRef = false;
	if (pModelDB && pModelDB->m_bNormalRef && pModelDB->m_iNormalRefNode < pModelDB->NumNodes())
	{
		LTMatrix mNode;
		if (pInstance->GetNodeTransform(pModelDB->m_iNormalRefNode, mNode, true))
		{
			mModel = mNode * pModelDB->m_mNormalRef;
			mNormalRef = mModel;
			bNormalRef = true;
		}
	}
	if (pInstance->m_Flags & FLAG_REALLYCLOSE)
		mModel = g_ViewParams.m_mInvView * mModel;
	// LT2's inverse is a transpose, so for a model at scale s it multiplies by s where a true inverse divides.
	// A light stands s times as far from a scaled model, and the sun's N.L is s times as long.
	LTMatrix mInv = mModel.MakeInverseTransform();

	SLT2ModelLightMS ms;
	memset(&ms, 0, sizeof(ms));
	LTVector vSunDir;
	mInv.Apply3x3(Rec.m_vSunDir, vSunDir);
	const LTVector vSun = -vSunDir * Rec.m_fSunAmount;
	const LTVector* aSrc[5] = { &Rec.m_vAmbient, &Rec.m_vSunColor, &vSun, &Rec.m_vObjectColor, &Rec.m_vLightAdd };
	float* aDst[5] = { ms.m_Ambient, ms.m_Sun, ms.m_SunDir, ms.m_ObjectColor, ms.m_LightAdd };
	for (int j = 0; j < 5; ++j)
	{
		aDst[j][0] = aSrc[j]->x; aDst[j][1] = aSrc[j]->y; aDst[j][2] = aSrc[j]->z;
	}
	ms.m_nLights = Rec.m_nLights;
	for (uint32 i = 0; i < Rec.m_nLights; ++i)
	{
		LTVector vLight;
		mInv.Apply(Rec.m_vLightPos[i], vLight);
		ms.m_LightPos[i][0] = vLight.x; ms.m_LightPos[i][1] = vLight.y; ms.m_LightPos[i][2] = vLight.z;
		ms.m_LightRadius[i] = Rec.m_fLightRadius[i];
		ms.m_LightColor[i][0] = Rec.m_vLightColor[i].x;
		ms.m_LightColor[i][1] = Rec.m_vLightColor[i].y;
		ms.m_LightColor[i][2] = Rec.m_vLightColor[i].z;
	}
	ms.m_fAlpha = fAlpha;

	float aLight[LT2MODELLIGHT_C_COUNT * 4];
	LT2PackModelLight(ms, aLight);

	PD3DDEVICE->SetVertexShaderConstantF(1, aVP, 4);
	PD3DDEVICE->SetVertexShaderConstantF(5, aViewZ + 8, 1);		// view column 2
	PD3DDEVICE->SetVertexShaderConstantF(6, aFog, 1);
	PD3DDEVICE->SetVertexShaderConstantF(LT2MODELLIGHT_C_FIRST, aLight, LT2MODELLIGHT_C_COUNT);
	s_bEnvPass = bChrome;
	if (bChrome)
	{
		// u and v are rows 0 and 1 of the basis on the model file's normal, times 0.5 / EnvScale, plus the pan.
		// The basis is the world to camera rotation, times the reference node's transform and pose for a NormalRef model.
		const LTMatrix& V = g_ViewParams.m_mView;
		const float fEnvScale = (g_CV_EnvScale.m_Val != 0.0f) ? (float)g_CV_EnvScale.m_Val : 1.0f;
		const float S = 0.5f / fEnvScale;
		float aEnv[8];
		for (int i = 0; i < 2; ++i)
			for (int j = 0; j < 3; ++j)
				aEnv[4 * i + j] = S * (bNormalRef ? V.m[i][0] * mNormalRef.m[0][j] + V.m[i][1] * mNormalRef.m[1][j] +
													V.m[i][2] * mNormalRef.m[2][j]
												  : V.m[i][j]);
		aEnv[3] = 0.5f + (float)g_CV_EnvPanSpeed.m_Val * g_ViewParams.m_Pos.x;
		aEnv[7] = 0.5f + (float)g_CV_EnvPanSpeed.m_Val * g_ViewParams.m_Pos.z;
		PD3DDEVICE->SetVertexShaderConstantF(LT2MODELLIGHT_C_ENV, aEnv, 2);

		// Under a shader the runtime wants a stage's own index and no transform
		PD3DDEVICE->GetTextureStageState(0, D3DTSS_TEXCOORDINDEX, &s_nSavedTCI);
		PD3DDEVICE->GetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, &s_nSavedTTF);
		PD3DDEVICE->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
		PD3DDEVICE->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	}
	const uint32 nShader = nBonesPerVert + (bChrome ? ENV : 0);
	PD3DDEVICE->SetVertexDeclaration(s_pDecl[nShader]);
	PD3DDEVICE->SetVertexShader(s_pShader[nShader]);
	return true;
}

void LT2ModelLight_SetPaletteSlots(const void* pTransforms, const uint8* pBones, uint32 nSlots)
{
	const D3DMATRIX* pM = (const D3DMATRIX*)pTransforms;
	float aPal[LT2MODELLIGHT_MAX_SLOTS * 12];
	if (nSlots > LT2MODELLIGHT_MAX_SLOTS)
		nSlots = LT2MODELLIGHT_MAX_SLOTS;
	for (uint32 s = 0; s < nSlots; ++s)
		ColumnsOf(pM[pBones[s]], 3, aPal + 12 * s);
	if (nSlots)
		PD3DDEVICE->SetVertexShaderConstantF(LT2MODELLIGHT_C_PALETTE, aPal, 3 * nSlots);
}

void LT2ModelLight_SetPaletteRange(const void* pTransforms, uint32 nFirst, uint32 nLast, const uint32* pReIndex)
{
	const D3DMATRIX* pM = (const D3DMATRIX*)pTransforms;
	if (nLast >= LT2MODELLIGHT_MAX_SLOTS)
		nLast = LT2MODELLIGHT_MAX_SLOTS - 1;
	if (nFirst > nLast)
		return;
	float aPal[LT2MODELLIGHT_MAX_SLOTS * 12];
	for (uint32 i = nFirst; i <= nLast; ++i)
		ColumnsOf(pM[pReIndex ? pReIndex[i] : i], 3, aPal + 12 * (i - nFirst));
	PD3DDEVICE->SetVertexShaderConstantF(LT2MODELLIGHT_C_PALETTE + 3 * nFirst, aPal, 3 * (nLast - nFirst + 1));
}

void LT2ModelLight_End(uint32 nFVF)
{
	PD3DDEVICE->SetVertexShader(NULL);
	PD3DDEVICE->SetFVF(nFVF);
	if (s_bEnvPass)
	{
		PD3DDEVICE->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, s_nSavedTCI);
		PD3DDEVICE->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, s_nSavedTTF);
		s_bEnvPass = false;
	}
}

void LT2ModelLight_FreeDeviceObjects()
{
	for (int i = 0; i < NUM_SHADERS; ++i)
	{
		if (s_pShader[i]) { s_pShader[i]->Release(); s_pShader[i] = NULL; }
		if (s_pDecl[i])   { s_pDecl[i]->Release();   s_pDecl[i] = NULL; }
		s_bFailed[i] = false;
	}
}
