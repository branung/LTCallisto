// LithTech 2.x's circular model shadows

#include "precompile.h"
#include "d3d_viewparams.h"
#include "de_objects.h"
#include "d3d_draw.h"
#include "d3d_texture.h"
#include "d3d_renderstatemgr.h"
#include "rendererconsolevars.h"
#include "common_draw.h"
#include "tagnodes.h"
#include "lt2modelshadow.h"

#include "world_client_bsp.h"
#include "world_tree.h"
#include "era_vars.h"

static IWorldClientBSP *world_bsp_client;
define_holder(IWorldClientBSP, world_bsp_client);

static const uint32 kLT2BlobSize = 16;
static const uint32 kLT2MaxShadowPolys = 256;
static const uint32 kLT2MaxShadowVerts = 256 + 6; // A polygon's 255, and one more for each clip plane

#define LT2SHADOWVERTEX_FORMAT (D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1)

struct CLT2ShadowVertex
{
	LTVector	m_Vec;
	uint32		m_Color;
	float		m_TU, m_TV;
};

// The light above one model. m_fSlope is the half-width of its cone per unit of distance
struct SLT2ShadowLight
{
	LTVector	m_vPos;
	LTVector	m_vDir;
	LTVector	m_vX, m_vZ;
	LTVector	m_vEnd;
	float		m_fNear, m_fFar;	// Distances from the light, along m_vDir
	float		m_fSlopeX, m_fSlopeZ;
	float		m_fRadius;
};

struct SLT2ShadowQuery
{
	const SLT2ShadowLight	*m_pLight;
	LTVector				m_vCamera;
	bool					m_bHasVisBSP;
	uint32					m_nPolies;
	const WorldPoly			*m_Polies[kLT2MaxShadowPolys];
};

static IDirect3DTexture9 *g_pLT2BlobTexture = NULL;

void d3d_ReleaseLT2ShadowBlob()
{
	if (g_pLT2BlobTexture)
	{
		g_pLT2BlobTexture->Release();
		g_pLT2BlobTexture = NULL;
	}
}

// A white texture whose alpha falls off from the middle
static bool LT2_CreateBlobTexture()
{
	if (g_pLT2BlobTexture)
		return true;

	if (FAILED(PD3DDEVICE->CreateTexture(kLT2BlobSize, kLT2BlobSize, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_pLT2BlobTexture)))
	{
		g_pLT2BlobTexture = NULL;
		return false;
	}

	D3DLOCKED_RECT sRect;
	if (FAILED(g_pLT2BlobTexture->LockRect(0, &sRect, NULL, 0)))
	{
		d3d_ReleaseLT2ShadowBlob();
		return false;
	}

	const float fCenter = (kLT2BlobSize - 1) * 0.5f;
	for (uint32 y = 0; y < kLT2BlobSize; ++y)
	{
		uint32 *pRow = (uint32*)((uint8*)sRect.pBits + y * sRect.Pitch);
		for (uint32 x = 0; x < kLT2BlobSize; ++x)
		{
			float fX = (float)x - fCenter;
			float fY = (float)y - fCenter;
			float t = LTMIN(sqrtf(fX * fX + fY * fY) / fCenter, 1.0f);
			uint32 nAlpha = (uint32)((1.0f - t * t * t) * 255.0f);
			pRow[x] = (nAlpha << 24) | 0x00FFFFFF;
		}
	}
	g_pLT2BlobTexture->UnlockRect(0);
	return true;
}

// The polygons along the segment that are near it, face the camera and don't face down
static void LT2_CollectPolies(const Node *pNode, LTVector vStart, LTVector vEnd, SLT2ShadowQuery &query)
{
	const float fRadius = query.m_pLight->m_fRadius;

	while (pNode && !(pNode->GetFlags() & (NF_IN | NF_OUT)))
	{
		const LTPlane *pPlane = pNode->GetPlane();
		float d1 = pPlane->DistTo(vStart);
		float d2 = pPlane->DistTo(vEnd);

		if (d1 > fRadius && d2 > fRadius)
		{
			pNode = pNode->GetNode(1);
			continue;
		}
		if (d1 < -fRadius && d2 < -fRadius)
		{
			pNode = pNode->GetNode(0);
			continue;
		}

		float t = (fabsf(d1 - d2) > 0.00001f) ? d1 / (d1 - d2) : 0.0f;
		LTVector vMid = vStart + (vEnd - vStart) * t;

		const WorldPoly *pPoly = pNode->GetPoly();
		if (query.m_nPolies < kLT2MaxShadowPolys &&
			!(pPoly->GetSurface()->GetFlags() & (SURF_INVISIBLE | SURF_SKY)) &&
			pPlane->DistTo(query.m_vCamera) > 1.0f &&
			query.m_pLight->m_vDir.Dot(pPlane->m_Normal) < 0.7f &&
			(vMid - pPoly->GetCenter()).Mag() < pPoly->GetRadius() + fRadius)
		{
			uint32 i = 0;
			while (i < query.m_nPolies && query.m_Polies[i] != pPoly)
				++i;
			if (i == query.m_nPolies)
				query.m_Polies[query.m_nPolies++] = pPoly;
		}

		uint32 nSide = (d1 > 0.0f) ? 1 : 0;
		if (t > 0.0f && t < 1.0f)
		{
			LT2_CollectPolies(pNode->GetNode(nSide), vStart, vMid, query);
			vStart = vMid;
		}
		else
		{
			LT2_CollectPolies(pNode->GetNode(nSide), vStart, vEnd, query);
		}
		pNode = pNode->GetNode(1 - nSide);
	}
}

static void LT2_CollectObject(WorldTreeObj *pTreeObj, void *pUser)
{
	if (pTreeObj->GetObjType() != WTObj_DObject)
		return;

	LTObject *pObject = (LTObject*)pTreeObj;
	SLT2ShadowQuery &query = *(SLT2ShadowQuery*)pUser;
	if (pObject->m_ObjectType != OT_WORLDMODEL)
		return;

	const WorldBsp *pBsp = pObject->ToWorldModel()->GetValidBsp();
	if (!pBsp)
		return;

	// The physics BSP repeats the VisBSP's polygons, and a terrain section's object is never visible
	if (pBsp->GetWorldInfoFlags() & WIF_PHYSICSBSP)
	{
		if (query.m_bHasVisBSP)
			return;
	}
	else if (!(pBsp->GetWorldInfoFlags() & WIF_TERRAIN) &&
		(!(pObject->m_Flags & FLAG_VISIBLE) || pObject->m_ColorA == 0))
	{
		return;
	}

	LT2_CollectPolies(pBsp->GetRootNode(), query.m_pLight->m_vPos, query.m_pLight->m_vEnd, query);
}

static const WorldBsp *LT2_FindVisBSP()
{
	for (uint32 i = 0; i < world_bsp_client->NumWorldModels(); ++i)
	{
		const WorldBsp *pBsp = world_bsp_client->GetWorldModel(i)->m_pValidBsp;
		if (pBsp && (pBsp->GetWorldInfoFlags() & WIF_VISBSP) && pBsp->m_nPolies)
			return pBsp;
	}
	return NULL;
}

// Keeps the part of the polygon where vNormal.Dot(p) >= fDist
static uint32 LT2_ClipPoly(const LTVector *pIn, uint32 nIn, const LTVector &vNormal, float fDist, LTVector *pOut)
{
	uint32 nOut = 0;
	for (uint32 i = 0; i < nIn; ++i)
	{
		const LTVector &a = pIn[i];
		const LTVector &b = pIn[(i + 1 == nIn) ? 0 : i + 1];
		float da = vNormal.Dot(a) - fDist;
		float db = vNormal.Dot(b) - fDist;
		if (da >= 0.0f)
			pOut[nOut++] = a;
		if ((da >= 0.0f) != (db >= 0.0f))
			pOut[nOut++] = a + (b - a) * (da / (da - db));
	}
	return nOut;
}

static void LT2_DrawShadowOnPoly(const SLT2ShadowLight &light, const WorldPoly *pPoly, uint32 nColor)
{
	LTVector aVerts[2][kLT2MaxShadowVerts];
	CLT2ShadowVertex aOut[kLT2MaxShadowVerts];

	uint32 nVerts = pPoly->GetNumVertices();
	LTVector vLift = pPoly->GetPlane()->m_Normal * g_CV_ModelShadowOffset.m_Val;
	for (uint32 i = 0; i < nVerts; ++i)
		aVerts[0][i] = pPoly->GetVertex(i) + vLift;

	// The light's cone, from the model's own height down to the end of the shadow
	const LTVector vNormals[6] =
	{
		light.m_vDir,
		-light.m_vDir,
		light.m_vDir * light.m_fSlopeX - light.m_vX,
		light.m_vDir * light.m_fSlopeX + light.m_vX,
		light.m_vDir * light.m_fSlopeZ - light.m_vZ,
		light.m_vDir * light.m_fSlopeZ + light.m_vZ
	};
	const float fDists[6] = { light.m_fNear, -light.m_fFar, 0.0f, 0.0f, 0.0f, 0.0f };

	uint32 nCur = 0;
	for (uint32 i = 0; i < 6; ++i)
	{
		nVerts = LT2_ClipPoly(aVerts[nCur], nVerts, vNormals[i], vNormals[i].Dot(light.m_vPos) + fDists[i], aVerts[1 - nCur]);
		nCur = 1 - nCur;
		if (nVerts < 3)
			return;
	}

	for (uint32 i = 0; i < nVerts; ++i)
	{
		const LTVector &vPos = aVerts[nCur][i];
		LTVector vRel = vPos - light.m_vPos;
		float fDown = vRel.Dot(light.m_vDir);
		aOut[i].m_Vec = vPos;
		aOut[i].m_Color = nColor;
		aOut[i].m_TU = 0.5f + 0.5f * vRel.Dot(light.m_vX) / (fDown * light.m_fSlopeX);
		aOut[i].m_TV = 0.5f + 0.5f * vRel.Dot(light.m_vZ) / (fDown * light.m_fSlopeZ);
	}

	D3D_CALL(PD3DDEVICE->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, nVerts - 2, aOut, sizeof(CLT2ShadowVertex)));
	IncFrameStat(eFS_ModelShadowTriangles, nVerts - 2);
}

static bool LT2_SetupLight(ModelInstance *pInstance, SLT2ShadowLight &light)
{
	const Model *pModel = pInstance->GetModelDB();
	if (!pModel || !pModel->m_bShadowEnable)
		return false;

	const float fLength = pModel->m_fShadowLightDist + pModel->m_fShadowProjectLength;
	if (pModel->m_fShadowSizeX <= 0.0f || pModel->m_fShadowSizeY <= 0.0f || pModel->m_fShadowLightDist <= 0.0f || fLength <= 0.0f)
		return false;

	const LTVector vPos = pInstance->GetPos();
	light.m_vPos = vPos + LTVector(0.0f, pModel->m_fShadowLightDist, 0.0f);
	light.m_vDir.Init(0.0f, -1.0f, 0.0f);
	light.m_vEnd = light.m_vPos + light.m_vDir * fLength;

	light.m_vX.Init(1.0f, 0.0f, 0.0f);
	light.m_vZ.Init(0.0f, 0.0f, 1.0f);

	light.m_fNear = pModel->m_fShadowLightDist;
	light.m_fFar = fLength;
	light.m_fSlopeX = pModel->m_fShadowSizeX / fLength;
	light.m_fSlopeZ = pModel->m_fShadowSizeY / fLength;
	light.m_fRadius = LTMAX(pModel->m_fShadowSizeX, pModel->m_fShadowSizeY);
	return true;
}

void d3d_DrawLT2ModelShadows(const ViewParams& Params, BaseObjectSet* pSet)
{
	if (!g_bLT2BlobShadows || !pSet || pSet->IsEmpty() || g_CV_MaxModelShadows.m_Val <= 0)
		return;
	if (Params.m_eRenderMode != ViewParams::eRenderMode_Normal || !g_have_world || !world_bsp_client->ClientTree())
		return;
	if (!LT2_CreateBlobTexture())
		return;

	const uint32 nAlpha = (uint32)LTMAX(0.0f, LTMIN(g_CV_ModelShadowAlpha.m_Val, 255.0f));
	if (nAlpha == 0)
		return;

	static SLT2ShadowQuery query;
	const WorldBsp *pVisBSP = LT2_FindVisBSP();
	query.m_vCamera = Params.m_Pos;
	query.m_bHasVisBSP = (pVisBSP != NULL);

	d3d_DisableTexture(0);
	StateSet ssFog(D3DRS_FOGENABLE, FALSE);
	StateSet ssBlend(D3DRS_ALPHABLENDENABLE, TRUE);
	StateSet ssSrc(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	StateSet ssDst(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	StateSet ssZWrite(D3DRS_ZWRITEENABLE, FALSE);
	StateSet ssLight(D3DRS_LIGHTING, FALSE);
	StateSet ssCull(D3DRS_CULLMODE, D3DCULL_NONE);
	StateSet ssAlphaTest(D3DRS_ALPHATESTENABLE, FALSE);
	StageStateSet tsColorOp(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	StageStateSet tsColorArg(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
	StageStateSet tsAlphaOp(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	StageStateSet tsAlphaArg1(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	StageStateSet tsAlphaArg2(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	StageStateSet tsCoord(0, D3DTSS_TEXCOORDINDEX, 0);
	StageStateSet tsTransform(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	StageStateSet tsColorOp1(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	StageStateSet tsAlphaOp1(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	SamplerStateSet ssU(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	SamplerStateSet ssV(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

	g_RenderStateMgr.SetTransform(D3DTS_WORLDMATRIX(0), (const D3DMATRIX*)&Params.m_mIdentity);
	D3D_CALL(PD3DDEVICE->SetVertexShader(NULL));
	D3D_CALL(PD3DDEVICE->SetPixelShader(NULL));
	D3D_CALL(PD3DDEVICE->SetFVF(LT2SHADOWVERTEX_FORMAT));
	D3D_CALL(PD3DDEVICE->SetTexture(0, g_pLT2BlobTexture));

	for (uint32 i = 0; i < pSet->m_nObjects; ++i)
	{
		LTObject *pObject = pSet->m_pObjects[i];
		if (!pObject || pObject->m_ObjectType != OT_MODEL)
			continue;
		if (!(pObject->m_Flags & FLAG_SHADOW) || (pObject->m_Flags & FLAG_REALLYCLOSE))
			continue;

		SLT2ShadowLight light;
		if (!LT2_SetupLight(pObject->ToModel(), light))
			continue;

		query.m_pLight = &light;
		query.m_nPolies = 0;
		if (pVisBSP)
			LT2_CollectPolies(pVisBSP->GetRootNode(), light.m_vPos, light.m_vEnd, query);

		LTVector vRadius(light.m_fRadius, light.m_fRadius, light.m_fRadius);
		LTVector vMin, vMax;
		VEC_MIN(vMin, light.m_vPos, light.m_vEnd);
		VEC_MAX(vMax, light.m_vPos, light.m_vEnd);
		vMin -= vRadius;
		vMax += vRadius;
		world_bsp_client->ClientTree()->FindObjectsInBox(&vMin, &vMax, LT2_CollectObject, &query);

		for (uint32 nPoly = 0; nPoly < query.m_nPolies; ++nPoly)
			LT2_DrawShadowOnPoly(light, query.m_Polies[nPoly], nAlpha << 24);
	}

	D3D_CALL(PD3DDEVICE->SetTexture(0, NULL));
}
