// The adapters dh_ltdrawprim.h declares: Die Hard's texture and draw primitive calls on Jupiter's
// ILTTexInterface and ILTDrawPrim. The client prefix's renamings are undone first, so the interfaces are Jupiter's.

#include "dh_ltdrawprim.h"
#include "ilttexinterface.h"

#undef ILTClient
#undef g_pLTClient
#include "iltclient.h"
extern ILTClient *g_pLTClient;	// SETUP_CLIENTSHELL()'s, in dh_clientglue.cpp

static CDHTexInterface	s_TexInterface;
static CDHHudDrawPrim	s_DrawPrim;
CDHTexInterface*	DHLTCLIENTVIEW::m_pTexInterface	= &s_TexInterface;
CDHHudDrawPrim*		DHLTCLIENTVIEW::m_pDrawPrim		= &s_DrawPrim;

static ILTTexInterface *DH_Tex()	{ return g_pLTClient ? g_pLTClient->GetTexInterface() : LTNULL; }
static ILTDrawPrim *DH_DP()			{ return g_pLTClient ? g_pLTClient->GetDrawPrim() : LTNULL; }

// Find, then Create, as dh_ltdrawprim.h describes
LTRESULT CDHTexInterface::FindTextureFromName(DHTEXTURE& hTex, const char* szName)
{
	ILTTexInterface *p = DH_Tex();
	if (!p) return LT_ERROR;
	if (p->FindTextureFromName(hTex, szName) == LT_OK) return LT_OK;
	return p->CreateTextureFromName(hTex, szName);
}

LTRESULT CDHTexInterface::CreateTextureFromName(DHTEXTURE& hTex, const char* szName)
{
	ILTTexInterface *p = DH_Tex();
	return p ? p->CreateTextureFromName(hTex, szName) : LT_ERROR;
}

LTRESULT CDHTexInterface::ReleaseTextureHandle(DHTEXTURE hTex)
{
	ILTTexInterface *p = DH_Tex();
	return (p && p->ReleaseTextureHandle(hTex)) ? LT_OK : LT_ERROR;
}

LTRESULT CDHHudDrawPrim::SetCamera(HOBJECT hCamera)		{ ILTDrawPrim *p = DH_DP(); return p ? p->SetCamera(hCamera) : LT_ERROR; }
LTRESULT CDHHudDrawPrim::SetTexture(DHTEXTURE hTex)		{ ILTDrawPrim *p = DH_DP(); return p ? p->SetTexture(hTex) : LT_ERROR; }
LTRESULT CDHHudDrawPrim::SetTransformType(uint32 e)		{ ILTDrawPrim *p = DH_DP(); return p ? p->SetTransformType((ELTTransformType)e) : LT_ERROR; }
LTRESULT CDHHudDrawPrim::SetColorOp(uint32 e)			{ ILTDrawPrim *p = DH_DP(); return p ? p->SetColorOp((ELTColorOp)e) : LT_ERROR; }
LTRESULT CDHHudDrawPrim::SetAlphaBlendMode(uint32 e)	{ ILTDrawPrim *p = DH_DP(); return p ? p->SetAlphaBlendMode((ELTBlendMode)e) : LT_ERROR; }
LTRESULT CDHHudDrawPrim::SetZBufferMode(uint32 e)		{ ILTDrawPrim *p = DH_DP(); return p ? p->SetZBufferMode((ELTZBufferMode)e) : LT_ERROR; }

LTRESULT CDHHudDrawPrim::DrawPrimF4(DHPOLYF4* pPrim, uint32 nCount)
{
	ILTDrawPrim *p = DH_DP();
	if (!p) return LT_ERROR;
	p->BeginDrawPrim();
	LTRESULT r = p->DrawPrim(pPrim, nCount);
	p->EndDrawPrim();
	return r;
}

LTRESULT CDHHudDrawPrim::DrawPrimFT4(DHPOLYFT4* pPrim, uint32 nCount)
{
	ILTDrawPrim *p = DH_DP();
	if (!p) return LT_ERROR;
	p->BeginDrawPrim();
	LTRESULT r = p->DrawPrim(pPrim, nCount);
	p->EndDrawPrim();
	return r;
}

void CDHHudDrawPrim::SetXYWHF4(DHPOLYF4* pPrim, float x, float y, float w, float h)		{ if (ILTDrawPrim *p = DH_DP()) p->SetXYWH(pPrim, x, y, w, h); }
void CDHHudDrawPrim::SetXYWHFT4(DHPOLYFT4* pPrim, float x, float y, float w, float h)	{ if (ILTDrawPrim *p = DH_DP()) p->SetXYWH(pPrim, x, y, w, h); }
void CDHHudDrawPrim::SetUV4(DHPOLYFT4* pPrim, float u0, float v0, float u1, float v1,
							float u2, float v2, float u3, float v3)
{
	if (ILTDrawPrim *p = DH_DP()) p->SetUV4(pPrim, u0, v0, u1, v1, u2, v2, u3, v3);
}
void CDHHudDrawPrim::SetRGBA(DHPOLYF4* pPrim, uint32 dwColor)	{ if (ILTDrawPrim *p = DH_DP()) p->SetRGBA(pPrim, dwColor); }
void CDHHudDrawPrim::SetRGBA(DHPOLYFT4* pPrim, uint32 dwColor)	{ if (ILTDrawPrim *p = DH_DP()) p->SetRGBA(pPrim, dwColor); }

LTRESULT CDHHudDrawPrim::SetCullMode(uint32 e)	{ ILTDrawPrim *p = DH_DP(); return p ? p->SetCullMode((ELTDPCullMode)e) : LT_ERROR; }

LTRESULT CDHHudDrawPrim::DrawPrim(DHHOSEPOLY* pPrim, uint32 nCount)
{
	return DrawPrimFT4(pPrim, nCount);
}

LTRESULT CDHHudDrawPrim::DrawPrim(void* pPrim, uint32 nCount)
{
	ILTDrawPrim *p = DH_DP();
	if (!p) return LT_ERROR;
	p->BeginDrawPrim();
	LTRESULT r = p->DrawPrim((LT_POLYGT4*)pPrim, nCount);
	p->EndDrawPrim();
	return r;
}
