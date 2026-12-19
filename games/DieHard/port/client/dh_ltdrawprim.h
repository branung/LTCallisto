// Die Hard's client reaches the texture and draw primitive interfaces through a view of its ILTClient.
// The view's two members are static adapters with the names Die Hard calls, which forward to Jupiter's.
// The texture interface's Find falls back to Create, because Die Hard's callers name that slot both ways.

#ifndef __DH_LTDRAWPRIM_H__
#define __DH_LTDRAWPRIM_H__

#include "ltbasedefs.h"
#include "iltdrawprim.h"

typedef HTEXTURE	DHTEXTURE;
typedef LT_POLYF4	DHPOLYF4;
typedef LT_POLYFT4	DHPOLYFT4;
typedef LT_POLYFT4	DHHOSEPOLY;		// FireHoseFX_dh.cpp's quad: four x, y, z, u, v and a color

class CDHTexInterface
{
public:
	LTRESULT	FindTextureFromName(DHTEXTURE& hTex, const char* szName);
	LTRESULT	CreateTextureFromName(DHTEXTURE& hTex, const char* szName);
	LTRESULT	ReleaseTextureHandle(DHTEXTURE hTex);
};

// Die Hard's ILTDrawPrim has no BeginDrawPrim or EndDrawPrim, so each draw here is bracketed by Jupiter's.
// The state setters stay outside the bracket, as Die Hard's callers set them.
class CDHHudDrawPrim
{
public:
	LTRESULT	SetCamera(HOBJECT hCamera);
	LTRESULT	SetTexture(DHTEXTURE hTex);
	LTRESULT	SetTransformType(uint32 eType);
	LTRESULT	SetColorOp(uint32 eColorOp);
	LTRESULT	SetAlphaBlendMode(uint32 eBlendMode);
	LTRESULT	SetZBufferMode(uint32 eZBufferMode);
	LTRESULT	DrawPrimF4(DHPOLYF4* pPrim, uint32 nCount);
	LTRESULT	DrawPrimFT4(DHPOLYFT4* pPrim, uint32 nCount);
	void		SetXYWHF4(DHPOLYF4* pPrim, float x, float y, float w, float h);
	void		SetXYWHFT4(DHPOLYFT4* pPrim, float x, float y, float w, float h);
	void		SetUV4(DHPOLYFT4* pPrim, float u0, float v0, float u1, float v1,
					float u2, float v2, float u3, float v3);
	void		SetRGBA(DHPOLYF4* pPrim, uint32 dwColor);
	void		SetRGBA(DHPOLYFT4* pPrim, uint32 dwColor);
	LTRESULT	SetCullMode(uint32 eCullMode);
	LTRESULT	DrawPrim(DHHOSEPOLY* pPrim, uint32 nCount);		// FireHoseFX_dh.cpp's
	LTRESULT	DrawPrim(void* pPrim, uint32 nCount);			// PolyLineFX_dh.cpp's, LT_POLYGT4
};

struct DHLTCLIENTVIEW
{
	static CDHTexInterface*	m_pTexInterface;
	static CDHHudDrawPrim*	m_pDrawPrim;
};

// The other two units' names for the same three
typedef CDHTexInterface	CDHHoseTexInterface;
typedef CDHTexInterface	CDHPolyTexInterface;
typedef CDHHudDrawPrim	CDHHoseDrawPrim;
typedef CDHHudDrawPrim	CDHDrawPrim;
typedef DHLTCLIENTVIEW	DHLTCLIENTHOSEVIEW;
typedef DHLTCLIENTVIEW	DHLTCLIENTPOLYVIEW;

#endif
