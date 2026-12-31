//------------------------------------------------------------------
//
//  FILE      : drawmirrors.cpp
//
//  PURPOSE   : LT1.5's mirrors (LT1_5Mirrors).
//
//  Each mirror's reflection is rendered into a texture, then drawn on
//  the mirror's face over the finished scene. The reflected camera's
//  right vector is negated to keep it a rotation, so back face culling
//  is unchanged and the texture comes out flipped left to right. The
//  face reads it flipped back.
//
//------------------------------------------------------------------

#include "precompile.h"
#include "d3d_device.h"
#include "d3d_shell.h"
#include "renderstruct.h"
#include "common_draw.h"
#include "d3d_draw.h"
#include "d3d_renderworld.h"
#include "d3d_renderblock.h"
#include "d3d_texture.h"
#include "rendererconsolevars.h"
#include "tagnodes.h"
#include "drawobjects.h"
#include "de_objects.h"
#include "de_world.h"

#include <algorithm>
#include <vector>

extern bool g_have_world;
extern ViewParams g_ViewParams;
extern uint32 g_CurObjectFrameCode;
extern bool g_bMirrorGather;
extern void d3d_FlushObjectQueues(const ViewParams& Params);
extern SceneDesc *g_pSceneDesc;


// SURF_MIRROR, which the world conversion sets on LT1.5's mirror surfaces
static const uint32 kSurfMirror    = 1u << 23;
static const uint32 kSurfInvisible = 1u << 2;

// LT1.5's limit on mirror faces per frame
static const uint32 kMaxMirrors = 32;

// The mirror's options, which the world conversion puts in the top byte of the surface flags
static const uint32 kMirrorOverlay = 0x01;
static const uint32 kMirrorRotate  = 0x02;

// The rotating mirrors' angle, one for all of them
static float s_fRotateAngle = 0.0f;

// How far in front of the mirror the reflection starts
static const float kClipBias = 0.25f;

// Set while a reflection is rendered, whose own sky isn't copied
static bool s_bInReflection = false;

void d3d_FreeMirrorTargets();

namespace
{
	struct MirrorFace
	{
		const WorldModelInstance	*m_pInstance;
		const WorldPoly				*m_pPoly;
		LTVector					m_vNormal;	// world space
		float						m_fDist;	// plane distance, world space
		float						m_fEyeDist;	// to the poly center, for the sort
		uint32						m_nOptions;	// kMirrorOverlay, kMirrorRotate
	};

	struct ByDistance
	{
		bool operator()(const MirrorFace& a, const MirrorFace& b) const { return a.m_fEyeDist < b.m_fEyeDist; }
	};

	// The reflection's render target
	LPDIRECT3DTEXTURE9	s_pTarget	= NULL;
	LPDIRECT3DSURFACE9	s_pDepth	= NULL;
	uint32				s_nWidth	= 0;
	uint32				s_nHeight	= 0;

	// The main frame's sky. LT1.5 draws its mirrors before the sky, which then covers them inside the sky portals' bounds.
	// Here the mirrors are drawn last, so the sky is kept and drawn over them
	LPDIRECT3DTEXTURE9	s_pSky		= NULL;
	uint32				s_nSkyW		= 0;
	uint32				s_nSkyH		= 0;
	RECT				s_SkyRect;
	bool				s_bSkyValid	= false;

	bool EnsureTarget(uint32 nWidth, uint32 nHeight)
	{
		if (s_pTarget && s_nWidth == nWidth && s_nHeight == nHeight)
			return true;

		d3d_FreeMirrorTargets();

		D3DFORMAT iFormat = g_Device.GetModeInfo()->Format;
		if (FAILED(PD3DDEVICE->CreateTexture(nWidth, nHeight, 1, D3DUSAGE_RENDERTARGET, iFormat, D3DPOOL_DEFAULT, &s_pTarget)))
		{
			s_pTarget = NULL;
			return false;
		}

		D3DFORMAT iDepth = g_Device.GetDefaultDepthStencilFormat(g_CV_ZBitDepth, g_CV_StencilBitDepth);
		if (FAILED(PD3DDEVICE->CreateDepthStencilSurface(nWidth, nHeight, iDepth, D3DMULTISAMPLE_NONE, 0, 1, &s_pDepth, NULL)))
		{
			s_pDepth = NULL;
			d3d_FreeMirrorTargets();
			return false;
		}

		s_nWidth  = nWidth;
		s_nHeight = nHeight;
		return true;
	}

	// Leaves the player view objects out of the visible set while it lives.
	// They're moved to the end of each set, and the set's count is cut
	struct ReallyCloseStash
	{
		BaseObjectSet	*m_pSets[16];
		uint32			m_nCounts[16];
		uint32			m_nSets;

		static bool NotReallyClose(const LTObject *pObject) { return (pObject->m_Flags & FLAG_REALLYCLOSE) == 0; }

		ReallyCloseStash(VisibleSet *pVis)
		{
			BaseObjectSet *aSets[] =
			{
				&pVis->m_SolidModels, &pVis->m_TranslucentModels, &pVis->m_TranslucentSprites,
				&pVis->m_NoZSprites, &pVis->m_SolidWorldModels, &pVis->m_TranslucentWorldModels,
				&pVis->m_SolidPolyGrids, &pVis->m_EarlyTranslucentPolyGrids, &pVis->m_TranslucentPolyGrids,
				&pVis->m_LineSystems, &pVis->m_ParticleSystems, &pVis->m_SolidVolumeEffects,
				&pVis->m_TranslucentVolumeEffects, &pVis->m_SolidCanvases, &pVis->m_TranslucentCanvases
			};
			m_nSets = sizeof(aSets) / sizeof(aSets[0]);
			for (uint32 i = 0; i < m_nSets; ++i)
			{
				BaseObjectSet *pSet = aSets[i];
				m_pSets[i]   = pSet;
				m_nCounts[i] = pSet->m_nObjects;
				LTObject **pEnd = std::stable_partition(pSet->m_pObjects, pSet->m_pObjects + pSet->m_nObjects, NotReallyClose);
				pSet->m_nObjects = (uint32)(pEnd - pSet->m_pObjects);
			}
		}

		~ReallyCloseStash()
		{
			for (uint32 i = 0; i < m_nSets; ++i)
				m_pSets[i]->m_nObjects = m_nCounts[i];
		}
	};

	// Keeps the main frame's visible set and puts it back at the end
	struct SavedVisibleSet
	{
		VisibleSet					*m_pVis;
		std::vector<LTObject*>		m_Objects[16];
		BaseObjectSet				*m_pSets[16];
		uint32						m_nSets;

		SavedVisibleSet(VisibleSet *pVis) : m_pVis(pVis), m_nSets(0)
		{
			for (LTLink *pLink = pVis->m_Sets.m_pNext; pLink != &pVis->m_Sets && m_nSets < 16; pLink = pLink->m_pNext)
			{
				BaseObjectSet *pSet = (BaseObjectSet*)pLink->m_pData;
				m_pSets[m_nSets] = pSet;
				m_Objects[m_nSets].assign(pSet->m_pObjects, pSet->m_pObjects + pSet->m_nObjects);
				++m_nSets;
			}
		}

		~SavedVisibleSet()
		{
			m_pVis->ClearSet();
			for (uint32 i = 0; i < m_nSets; ++i)
				for (uint32 j = 0; j < m_Objects[i].size(); ++j)
					m_pSets[i]->Add(m_Objects[i][j]);
		}
	};

	void CollectMirrors(const ViewParams& Params, std::vector<MirrorFace>& Faces)
	{
		VisibleSet *pVis = d3d_GetVisibleSet();
		BaseObjectSet *aSets[] = { &pVis->m_SolidWorldModels, &pVis->m_TranslucentWorldModels };

		for (uint32 nSet = 0; nSet < 2; ++nSet)
		{
			BaseObjectSet *pSet = aSets[nSet];
			for (uint32 nObj = 0; nObj < pSet->m_nObjects; ++nObj)
			{
				// Only a brush whose object says it may be a mirror
				if (!(pSet->m_pObjects[nObj]->m_Flags2 & FLAG2_MIRRORBRUSH))
					continue;
				const WorldModelInstance *pInstance = (const WorldModelInstance*)pSet->m_pObjects[nObj];
				const WorldBsp *pBsp = pInstance->GetOriginalBsp();
				if (!pBsp)
					continue;

				for (uint32 nPoly = 0; nPoly < pBsp->m_nPolies; ++nPoly)
				{
					const WorldPoly *pPoly = pBsp->m_Polies[nPoly];
					if (!pPoly || !pPoly->GetSurface() || pPoly->GetNumVertices() < 3)
						continue;
					const uint32 nFlags = pPoly->GetSurface()->GetFlags();
					if (!(nFlags & kSurfMirror) || (nFlags & kSurfInvisible))
						continue;

					MirrorFace Face;
					Face.m_pInstance = pInstance;
					Face.m_pPoly     = pPoly;
					Face.m_nOptions  = nFlags >> 24;

					// The plane in world space
					LTVector vNormal = pPoly->GetPlane()->m_Normal;
					pInstance->m_Transform.Apply3x3(vNormal);
					vNormal.Normalize();
					LTVector vPoint;
					pInstance->m_Transform.Apply(pPoly->GetVertex(0), vPoint);
					Face.m_vNormal = vNormal;
					Face.m_fDist   = vNormal.Dot(vPoint);

					// Only a face turned to the eye reflects anything
					if (vNormal.Dot(Params.m_Pos) - Face.m_fDist <= 0.01f)
						continue;

					LTVector vCenter;
					pInstance->m_Transform.Apply(pPoly->GetCenter(), vCenter);
					Face.m_fEyeDist = (vCenter - Params.m_Pos).MagSqr();
					Faces.push_back(Face);
				}
			}
		}

		std::sort(Faces.begin(), Faces.end(), ByDistance());
		if (Faces.size() > kMaxMirrors)
			Faces.resize(kMaxMirrors);
	}

	LTVector ReflectDir(const LTVector& v, const LTVector& n)
	{
		return v - n * (2.0f * n.Dot(v));
	}

	// v turned about n, by the angle whose cosine and sine are c and s
	LTVector RotateAbout(const LTVector& v, const LTVector& n, float c, float s)
	{
		return v * c + n.Cross(v) * s + n * (n.Dot(v) * (1.0f - c));
	}

	// Renders the scene, reflected through the face's plane, into the target
	bool RenderReflection(const ViewParams& Params, const MirrorFace& Face)
	{
		LPDIRECT3DSURFACE9 pPrevDepth  = NULL;
		LPDIRECT3DSURFACE9 pPrevTarget = NULL;
		PD3DDEVICE->GetDepthStencilSurface(&pPrevDepth);
		PD3DDEVICE->GetRenderTarget(&pPrevTarget);

		D3DVIEWPORT9 OldViewport;
		PD3DDEVICE->GetViewport(&OldViewport);

		LPDIRECT3DSURFACE9 pSurface = NULL;
		bool bOk = SUCCEEDED(s_pTarget->GetSurfaceLevel(0, &pSurface)) &&
				   SUCCEEDED(PD3DDEVICE->SetRenderTarget(pSurface, s_pDepth));
		if (pSurface)
			pSurface->Release();

		if (bOk)
		{
			D3DVIEWPORT9 Viewport;
			Viewport.X = 0;
			Viewport.Y = 0;
			Viewport.Width  = s_nWidth;
			Viewport.Height = s_nHeight;
			Viewport.MinZ = OldViewport.MinZ;
			Viewport.MaxZ = OldViewport.MaxZ;
			PD3DDEVICE->SetViewport(&Viewport);
			PD3DDEVICE->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DRGBA_255(0, 0, 0, 0), 1.0f, 0);

			// The eye and its axes through the plane, with the right vector negated
			const LTVector& n = Face.m_vNormal;
			LTVector vEye   = Params.m_Pos - n * (2.0f * (n.Dot(Params.m_Pos) - Face.m_fDist));
			LTVector vRight = -ReflectDir(Params.m_Right, n);
			LTVector vUp    = ReflectDir(Params.m_Up, n);
			LTVector vFwd   = ReflectDir(Params.m_Forward, n);

			// A rotating mirror turns the camera about the mirror's normal
			if (Face.m_nOptions & kMirrorRotate)
			{
				const float c = cosf(s_fRotateAngle), s = sinf(s_fRotateAngle);
				vRight = RotateAbout(vRight, n, c, s);
				vUp    = RotateAbout(vUp, n, c, s);
				vFwd   = RotateAbout(vFwd, n, c, s);
			}

			LTMatrix mCamera;
			Mat_SetBasisVectors(&mCamera, &vRight, &vUp, &vFwd);
			mCamera.SetTranslation(vEye);

			ViewBoxDef ViewBox = Params.m_ViewBox;
			ViewParams MirrorParams;
			d3d_InitFrustum2(&MirrorParams, &ViewBox, 0.0f, 0.0f, (float)s_nWidth, (float)s_nHeight,
				&mCamera, LTVector(1.0f, 1.0f, 1.0f), ViewParams::eRenderMode_Normal);
			d3d_SetD3DTransformStates(MirrorParams);

			// Clip off what's behind the mirror, and the mirror itself. LT1.5 has no clip plane,
			// but only reflects what the main view can see, which is in front of the mirror
			float aPlane[4] = { n.x, n.y, n.z, -(Face.m_fDist + kClipBias) };
			PD3DDEVICE->SetClipPlane(0, aPlane);
			StateSet ssClip(D3DRS_CLIPPLANEENABLE, D3DCLIPPLANE0);

			s_bInReflection = true;

			// Gather again for the reflected view, because the main frame's gather left out what's behind the camera
			{
				SavedVisibleSet Saved(d3d_GetVisibleSet());
				ViewParams MainParams = g_ViewParams;
				g_ViewParams = MirrorParams;
				g_CurObjectFrameCode = g_pStruct->IncObjectFrameCode();

				d3d_InitObjectQueues();
				g_bMirrorGather = true;
				d3d_TagVisibleLeaves(MirrorParams);
				{
					ReallyCloseStash Stash(d3d_GetVisibleSet());
					d3d_FlushObjectQueues(MirrorParams);
				}
				g_bMirrorGather = false;

				g_ViewParams = MainParams;
			}
			s_bInReflection = false;
		}

		PD3DDEVICE->SetRenderTarget(pPrevTarget, pPrevDepth);
		if (pPrevTarget)
			pPrevTarget->Release();
		if (pPrevDepth)
			pPrevDepth->Release();
		PD3DDEVICE->SetViewport(&OldViewport);
		d3d_SetD3DTransformStates(Params);

		return bOk;
	}

	struct MirrorVertex
	{
		float x, y, z;
		float s, t, q;		// projective: (u*w, v*w, w)
	};
	#define MIRRORVERTEX_FORMAT (D3DFVF_XYZ | D3DFVF_TEX1 | D3DFVF_TEXCOORDSIZE3(0))

	// Draws the reflection on the face, at the face's own depth. The texture coordinates are the vertex's screen position,
	// kept homogeneous so the clip and the divide are exact
	void DrawFace(const ViewParams& Params, const MirrorFace& Face)
	{
		static MirrorVertex Verts[64];
		const uint32 nVerts = LTMIN(Face.m_pPoly->GetNumVertices(), (uint32)64);

		const LTMatrix& m = Params.m_FullTransform;
		const float fLeft = (float)Params.m_Rect.left, fTop = (float)Params.m_Rect.top;
		const float fW = (float)s_nWidth, fH = (float)s_nHeight;

		for (uint32 i = 0; i < nVerts; ++i)
		{
			LTVector p;
			Face.m_pInstance->m_Transform.Apply(Face.m_pPoly->GetVertex(i), p);
			const float X = m.m[0][0]*p.x + m.m[0][1]*p.y + m.m[0][2]*p.z + m.m[0][3];
			const float Y = m.m[1][0]*p.x + m.m[1][1]*p.y + m.m[1][2]*p.z + m.m[1][3];
			const float W = m.m[3][0]*p.x + m.m[3][1]*p.y + m.m[3][2]*p.z + m.m[3][3];

			Verts[i].x = p.x;
			Verts[i].y = p.y;
			Verts[i].z = p.z;
			// Flipped left to right
			Verts[i].s = W - (X - (fLeft + 0.5f) * W) / fW;
			Verts[i].t = (Y - (fTop - 0.5f) * W) / fH;
			Verts[i].q = W;
		}

		LTMatrix mIdentity;
		mIdentity.Identity();
		d3d_SetD3DMat(D3DTS_WORLD, &mIdentity);
		d3d_SetD3DMat(D3DTS_TEXTURE0, &mIdentity);

		d3d_SetTextureDirect(s_pTarget, 0);

		const float fBias = -0.00001f;
		StateSet ssFog(D3DRS_FOGENABLE, 0);
		StateSet ssLighting(D3DRS_LIGHTING, 0);
		StateSet ssZEnable(D3DRS_ZENABLE, 1);
		StateSet ssZWrite(D3DRS_ZWRITEENABLE, 0);
		StateSet ssZFunc(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
		StateSet ssBias(D3DRS_DEPTHBIAS, *(const uint32*)&fBias);
		StateSet ssCull(D3DRS_CULLMODE, D3DCULL_NONE);
		StateSet ssAlphaTest(D3DRS_ALPHATESTENABLE, 0);
		StateSet ssBlend(D3DRS_ALPHABLENDENABLE, 0);

		StageStateSet tss0(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		StageStateSet tss1(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		StageStateSet tss2(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		StageStateSet tss3(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
		StageStateSet tss4(0, D3DTSS_TEXCOORDINDEX, 0);
		StageStateSet tss5(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT3 | D3DTTFF_PROJECTED);
		StageStateSet tss6(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		StageStateSet tss7(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

		SamplerStateSet sss0(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		SamplerStateSet sss1(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		SamplerStateSet sss2(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		SamplerStateSet sss3(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		SamplerStateSet sss4(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);

		PD3DDEVICE->SetVertexShader(NULL);
		PD3DDEVICE->SetFVF(MIRRORVERTEX_FORMAT);
		PD3DDEVICE->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, nVerts - 2, Verts, sizeof(MirrorVertex));

		// Then the main frame's sky over it, inside the sky's bounds
		if (s_bSkyValid && s_pSky)
		{
			for (uint32 i = 0; i < nVerts; ++i)
			{
				const float W = Verts[i].q;
				LTVector p;
				Face.m_pInstance->m_Transform.Apply(Face.m_pPoly->GetVertex(i), p);
				const float SX = m.m[0][0]*p.x + m.m[0][1]*p.y + m.m[0][2]*p.z + m.m[0][3];
				const float SY = m.m[1][0]*p.x + m.m[1][1]*p.y + m.m[1][2]*p.z + m.m[1][3];
				Verts[i].s = (SX + 0.5f * W) / (float)s_nSkyW;
				Verts[i].t = (SY + 0.5f * W) / (float)s_nSkyH;
			}
			d3d_SetTextureDirect(s_pSky, 0);
			PD3DDEVICE->GetDevice()->SetScissorRect(&s_SkyRect);
			StateSet ssScissor(D3DRS_SCISSORTESTENABLE, TRUE);
			PD3DDEVICE->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, nVerts - 2, Verts, sizeof(MirrorVertex));
		}

		d3d_SetTextureDirect(NULL, 0);
	}
	struct OverlayVertex
	{
		float x, y, z;
		uint32 color;
		float u, v;
	};
	#define OVERLAYVERTEX_FORMAT (D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1)

	// The overlay option draws the face's own texture over its reflection, blended by the texture's alpha.
	// The texture coordinates come from the render block, because the physics polygons have none
	void DrawOverlay(const MirrorFace& Face)
	{
		SharedTexture *pTexture = Face.m_pPoly->GetSurface()->m_pTexture;
		const WorldBsp *pBsp = Face.m_pInstance->GetOriginalBsp();
		if (!pTexture || !pBsp || !g_Device.m_pRenderWorld)
			return;
		CD3D_RenderWorld *pWorld = g_Device.m_pRenderWorld->FindWorldModel(pBsp->m_WorldName);
		if (!pWorld)
			return;

		static std::vector<OverlayVertex> s_Verts;
		s_Verts.clear();
		for (uint32 nBlock = 0; nBlock < pWorld->GetNumRenderBlocks(); ++nBlock)
		{
			const CD3D_RenderBlock *pBlock = pWorld->GetRenderBlock(nBlock);
			const SRBVertex *pVerts = pBlock->GetVertices();
			const uint16 *pIndices = pBlock->GetIndices();
			if (!pVerts || !pIndices)
				continue;
			for (uint32 nSection = 0; nSection < pBlock->GetNumSections(); ++nSection)
			{
				const CRBSection &Section = pBlock->GetSection(nSection);
				if (Section.m_pTexture[0] != pTexture)
					continue;
				for (uint32 i = 0; i < Section.m_nTriCount * 3; ++i)
				{
					const SRBVertex &Src = pVerts[pIndices[Section.m_nStartIndex + i]];
					OverlayVertex v;
					v.x = Src.m_vPos.x;
					v.y = Src.m_vPos.y;
					v.z = Src.m_vPos.z;
					v.color = 0xFFFFFFFF;
					v.u = Src.m_fU0;
					v.v = Src.m_fV0;
					s_Verts.push_back(v);
				}
			}
		}
		if (s_Verts.empty())
			return;

		d3d_SetD3DMat(D3DTS_WORLD, &Face.m_pInstance->m_Transform);
		if (!d3d_SetTexture(pTexture, 0, eFS_WorldBaseTexMemory))
			return;

		StateSet ssFog(D3DRS_FOGENABLE, 0);
		StateSet ssLighting(D3DRS_LIGHTING, 0);
		StateSet ssZEnable(D3DRS_ZENABLE, 1);
		StateSet ssZWrite(D3DRS_ZWRITEENABLE, 0);
		StateSet ssZFunc(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
		StateSet ssCull(D3DRS_CULLMODE, D3DCULL_NONE);
		StateSet ssAlphaTest(D3DRS_ALPHATESTENABLE, 0);
		StateSet ssBlend(D3DRS_ALPHABLENDENABLE, 1);
		StateSet ssSrc(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		StateSet ssDest(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

		StageStateSet tss0(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		StageStateSet tss1(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
		StageStateSet tss2(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
		StageStateSet tss3(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		StageStateSet tss4(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
		StageStateSet tss5(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		StageStateSet tss6(0, D3DTSS_TEXCOORDINDEX, 0);
		StageStateSet tss7(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
		StageStateSet tss8(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		StageStateSet tss9(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

		SamplerStateSet sss0(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
		SamplerStateSet sss1(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);

		PD3DDEVICE->SetVertexShader(NULL);
		PD3DDEVICE->SetFVF(OVERLAYVERTEX_FORMAT);
		PD3DDEVICE->DrawPrimitiveUP(D3DPT_TRIANGLELIST, (UINT)(s_Verts.size() / 3), &s_Verts[0], sizeof(OverlayVertex));

		LTMatrix mIdentity;
		mIdentity.Identity();
		d3d_SetD3DMat(D3DTS_WORLD, &mIdentity);
		d3d_DisableTexture(0);
	}
}

void d3d_FreeMirrorTargets()
{
	if (s_pTarget)
		s_pTarget->Release();
	if (s_pDepth)
		s_pDepth->Release();
	s_pTarget = NULL;
	s_pDepth  = NULL;
	s_nWidth  = 0;
	s_nHeight = 0;
	if (s_pSky)
		s_pSky->Release();
	s_pSky = NULL;
	s_nSkyW = s_nSkyH = 0;
	s_bSkyValid = false;
}

// Draws the main frame's sky again, alone, into a texture the size of the screen.
// The render target can't be copied, because world models are drawn before the sky here
extern void d3d_DrawSkyObjects(const ViewParams& SkyParams);
// The sky portals the eye can reach, in screen space (d3d_renderworld.cpp)
float g_MirrorSkyMinX = FLT_MAX, g_MirrorSkyMinY = FLT_MAX, g_MirrorSkyMaxX = -FLT_MAX, g_MirrorSkyMaxY = -FLT_MAX;
void d3d_MirrorSkySnapshot(const ViewParams& SkyParams)
{
	if (!g_CV_LT1_5Mirrors.m_Val || s_bInReflection)
		return;
	LPDIRECT3DSURFACE9 pRT = NULL;
	if (FAILED(PD3DDEVICE->GetRenderTarget(&pRT)) || !pRT)
		return;
	D3DSURFACE_DESC Desc;
	pRT->GetDesc(&Desc);
	if (!s_pSky || s_nSkyW != Desc.Width || s_nSkyH != Desc.Height)
	{
		if (s_pSky)
			s_pSky->Release();
		s_pSky = NULL;
		s_nSkyW = s_nSkyH = 0;
		if (SUCCEEDED(PD3DDEVICE->CreateTexture(Desc.Width, Desc.Height, 1, D3DUSAGE_RENDERTARGET, Desc.Format, D3DPOOL_DEFAULT, &s_pSky)))
		{
			s_nSkyW = Desc.Width;
			s_nSkyH = Desc.Height;
		}
		else
			s_pSky = NULL;
	}
	RECT r;
	r.left   = LTMAX((LONG)floorf(g_MirrorSkyMinX), (LONG)0);
	r.top    = LTMAX((LONG)floorf(g_MirrorSkyMinY), (LONG)0);
	r.right  = LTMIN((LONG)ceilf(g_MirrorSkyMaxX), (LONG)Desc.Width);
	r.bottom = LTMIN((LONG)ceilf(g_MirrorSkyMaxY), (LONG)Desc.Height);
	LPDIRECT3DSURFACE9 pDst = NULL;
	if (s_pSky && r.right > r.left && r.bottom > r.top && SUCCEEDED(s_pSky->GetSurfaceLevel(0, &pDst)))
	{
		D3DVIEWPORT9 Viewport;
		PD3DDEVICE->GetViewport(&Viewport);
		LPDIRECT3DSURFACE9 pDepth = NULL;
		PD3DDEVICE->GetDepthStencilSurface(&pDepth);
		if (SUCCEEDED(PD3DDEVICE->SetRenderTarget(pDst, pDepth)))
		{
			PD3DDEVICE->SetViewport(&Viewport);
			D3DRECT Clear = { r.left, r.top, r.right, r.bottom };
			PD3DDEVICE->Clear(1, &Clear, D3DCLEAR_TARGET, D3DRGBA_255(0, 0, 0, 0), 1.0f, 0);
			d3d_SetD3DTransformStates(SkyParams);
			d3d_DrawSkyObjects(SkyParams);
			s_SkyRect = r;
			s_bSkyValid = true;
		}
		PD3DDEVICE->SetRenderTarget(pRT, pDepth);
		PD3DDEVICE->SetViewport(&Viewport);
		if (pDepth)
			pDepth->Release();
		pDst->Release();
	}
	pRT->Release();
}

void d3d_DrawMirrors(const ViewParams& Params)
{
	if (!g_CV_LT1_5Mirrors.m_Val)
		return;

	static std::vector<MirrorFace> s_Faces;
	s_Faces.clear();
	CollectMirrors(Params, s_Faces);
	struct DropSky { ~DropSky() { s_bSkyValid = false; } } dropSky;
	if (s_Faces.empty())
		return;

	// The rotating mirrors turn pi / 8 radians per second, at LT1.5's own limits on the frame time
	float fFrameTime = g_pSceneDesc ? g_pSceneDesc->m_FrameTime : 0.0f;
	if (fFrameTime > 0.5f)
		fFrameTime = 0.5f;
	if (fFrameTime < 0.0f)
		fFrameTime = 0.001f;
	s_fRotateAngle += fFrameTime * 0.39269909f;

	const uint32 nWidth  = (uint32)(Params.m_Rect.right - Params.m_Rect.left);
	const uint32 nHeight = (uint32)(Params.m_Rect.bottom - Params.m_Rect.top);
	if (!nWidth || !nHeight || !EnsureTarget(nWidth, nHeight))
		return;

	for (uint32 i = 0; i < s_Faces.size(); ++i)
	{
		if (RenderReflection(Params, s_Faces[i]))
		{
			DrawFace(Params, s_Faces[i]);
			if (s_Faces[i].m_nOptions & kMirrorOverlay)
				DrawOverlay(s_Faces[i]);
		}
	}
}

