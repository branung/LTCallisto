// ---------------------------------------------------------------------------
// lt2_customdraw.cpp: CLT2CustomDraw. The values are LT2's canvas code's and
// the calls are Jupiter's; lt2_customdraw.h lists what ILTDrawPrim cannot say.
// ---------------------------------------------------------------------------
#include "lt2_customdraw.h"

#include "ilttexinterface.h"
#include "iltcommon.h"

#include <stdlib.h>
#include <string.h>
#include <string>
#include <map>


namespace
{
    // LT2's canvas texture names to Jupiter's handles, kept for the module's
    // life
    std::map<std::string, HTEXTURE> &TextureCache()
    {
        static std::map<std::string, HTEXTURE> s_Cache;
        return s_Cache;
    }

    // An LTBLEND_ value LT2 does not name becomes ONE, as LT2 does
    uint32 NormalisedBlend(uint32 blend)
    {
        switch (blend)
        {
        case LTBLEND_ZERO:
        case LTBLEND_SRCCOLOR:
        case LTBLEND_INVSRCCOLOR:
        case LTBLEND_SRCALPHA:
        case LTBLEND_INVSRCALPHA:
            return blend;
        }
        return LTBLEND_ONE;
    }

    // An unknown op takes the state's default, as LT2 does
    uint32 NormalisedOp(uint32 op, uint32 dflt)
    {
        switch (op)
        {
        case LTOP_SELECTTEXTURE:
        case LTOP_SELECTDIFFUSE:
        case LTOP_MODULATE:
        case LTOP_ADD:
        case LTOP_ADDSIGNED:
            return op;
        }
        return dflt;
    }

    bool s_bReportedBlend = false;

}


CLT2CustomDraw::CLT2CustomDraw()
    : m_pClient(LTNULL),
      m_pDraw(LTNULL),
      m_hCamera(LTNULL),
      m_bInBlock(false),
      m_bCanvasReallyClose(false),
      m_bBlendDirty(false),
      m_bZDirty(false),
      m_fTexelU(1.0f),
      m_fTexelV(1.0f)
{
    // LT2 zeroes the state record
    memset(m_States, 0, sizeof(m_States));
}


CLT2CustomDraw::~CLT2CustomDraw()
{
    if (m_bInBlock)
        End();
}


// ---------------------------------------------------------------------------
// The translations, matched to what Jupiter's drawprim setters program
// ---------------------------------------------------------------------------

ELTBlendMode CLT2CustomDraw::BlendFor(uint32 bEnable, uint32 src, uint32 dest)
{
    if (!bEnable)
        return DRAWPRIM_NOBLEND;

    src  = NormalisedBlend(src);
    dest = NormalisedBlend(dest);

    // Source and destination to the ILTDrawPrim pair that programs exactly it
    if (src == LTBLEND_SRCALPHA && dest == LTBLEND_INVSRCALPHA) return DRAWPRIM_BLEND_MOD_SRCALPHA;
    if (src == LTBLEND_ONE      && dest == LTBLEND_ONE)         return DRAWPRIM_BLEND_ADD;
    if (src == LTBLEND_SRCCOLOR && dest == LTBLEND_INVSRCCOLOR) return DRAWPRIM_BLEND_MOD_SRCCOLOR;
    if (src == LTBLEND_SRCALPHA && dest == LTBLEND_ONE)         return DRAWPRIM_BLEND_MUL_SRCALPHA_ONE;
    if (src == LTBLEND_SRCALPHA && dest == LTBLEND_ZERO)        return DRAWPRIM_BLEND_MUL_SRCALPHA;
    if (src == LTBLEND_SRCCOLOR && dest == LTBLEND_ONE)         return DRAWPRIM_BLEND_MUL_SRCCOL_ONE;
    if (src == LTBLEND_ONE      && dest == LTBLEND_ZERO)        return DRAWPRIM_NOBLEND;

    // The same blends under other factors: ZERO / SRCCOLOR is Cs*Cd, as
    // DESTCOLOR / ZERO is, and ONE / INVSRCCOLOR is Cs + Cd - Cs*Cd, as
    // SATURATE's INVDESTCOLOR / ONE is.
    if (src == LTBLEND_ZERO     && dest == LTBLEND_SRCCOLOR)    return DRAWPRIM_BLEND_MUL_DSTCOL_ZERO;
    if (src == LTBLEND_ONE      && dest == LTBLEND_INVSRCCOLOR) return DRAWPRIM_BLEND_SATURATE;

    return DRAWPRIM_BLEND_MOD_SRCALPHA;
}


ELTZBufferMode CLT2CustomDraw::ZFor(uint32 bRead, uint32 bWrite)
{
    // D3D's ZENABLE off stops the write as well as the test.
    if (!bRead)
        return DRAWPRIM_NOZ;
    return bWrite ? DRAWPRIM_ZRW : DRAWPRIM_ZRO;
}


ELTColorOp CLT2CustomDraw::ColorOpFor(uint32 colorOp)
{
    switch (NormalisedOp(colorOp, LTOP_MODULATE))
    {
    case LTOP_SELECTTEXTURE:    return DRAWPRIM_DECAL;
    case LTOP_SELECTDIFFUSE:    return DRAWPRIM_NOCOLOROP;
    case LTOP_ADD:
    case LTOP_ADDSIGNED:        return DRAWPRIM_ADD;
    case LTOP_MODULATE:
    default:                    return DRAWPRIM_MODULATE;
    }
}


void CLT2CustomDraw::ApplyBlend()
{
    uint32 src  = NormalisedBlend(m_States[LTRSTATE_SRCBLEND]);
    uint32 dest = NormalisedBlend(m_States[LTRSTATE_DESTBLEND]);
    ELTBlendMode eMode = BlendFor(m_States[LTRSTATE_ALPHABLENDENABLE], src, dest);

    // Reports a pair with no Jupiter row, once
    if (m_States[LTRSTATE_ALPHABLENDENABLE] && eMode == DRAWPRIM_BLEND_MOD_SRCALPHA &&
        !(src == LTBLEND_SRCALPHA && dest == LTBLEND_INVSRCALPHA) && !s_bReportedBlend)
    {
        s_bReportedBlend = true;
        if (m_pClient)
            m_pClient->CPrint("LT2Compat: canvas blend %u/%u has no ILTDrawPrim pair; drawn as SRCALPHA/INVSRCALPHA",
                              (unsigned)src, (unsigned)dest);
    }

    m_pDraw->SetAlphaBlendMode(eMode);
}


void CLT2CustomDraw::ApplyZ()
{
    m_pDraw->SetZBufferMode(ZFor(m_States[LTRSTATE_ZREADENABLE], m_States[LTRSTATE_ZWRITEENABLE]));
}


// ---------------------------------------------------------------------------
// Begin: LT2's canvas defaults, recorded as LT2 records them
// ---------------------------------------------------------------------------

bool CLT2CustomDraw::Begin(ILTClient *pClient, HLOCALOBJ hCanvas, HOBJECT hCamera)
{
    if (m_bInBlock || !pClient || !hCamera)
        return false;

    m_pClient = pClient;
    m_pDraw   = pClient->GetDrawPrim();
    m_hCamera = hCamera;
    if (!m_pDraw)
        return false;

    uint32 dwFlags = 0;
    if (hCanvas && pClient->Common())
        pClient->Common()->GetObjectFlags(hCanvas, OFT_Flags, dwFlags);

    m_States[LTRSTATE_ALPHABLENDENABLE] = 0;
    m_States[LTRSTATE_ZREADENABLE]      = 1;
    m_States[LTRSTATE_ZWRITEENABLE]     = 1;
    m_States[LTRSTATE_SRCBLEND]         = LTBLEND_SRCALPHA;
    m_States[LTRSTATE_DESTBLEND]        = LTBLEND_INVSRCALPHA;
    m_States[LTRSTATE_TEXADDR]          = LTTEXADDR_WRAP;
    m_States[LTRSTATE_COLOROP]          = LTOP_MODULATE;
    m_States[LTRSTATE_ALPHAOP]          = LTOP_SELECTDIFFUSE;

    // Bit 6 is FLAG_REALLYCLOSE in both engines' flag words
    m_bCanvasReallyClose = (dwFlags & FLAG_REALLYCLOSE) != 0;

    m_pDraw->SetCamera(hCamera);
    m_pDraw->SetTransformType(DRAWPRIM_TRANSFORM_WORLD);
    m_pDraw->SetClipMode(DRAWPRIM_FULLCLIP);
    m_pDraw->SetCullMode(DRAWPRIM_CULL_NONE);
    m_pDraw->SetFillMode(DRAWPRIM_FILL);
    m_pDraw->SetAlphaTestMode(DRAWPRIM_NOALPHATEST);
    m_pDraw->SetReallyClose(false);
    m_pDraw->SetTexture(LTNULL);
    m_pDraw->SetColorOp(ColorOpFor(m_States[LTRSTATE_COLOROP]));

    // Fog follows the scene unless the canvas disables it. Jupiter's drawprim
    // always programs FOGENABLE, so this reads the scene's own fog switch.
    bool bFog = !(dwFlags & FLAG_FOGDISABLE);
    HCONSOLEVAR hFog = pClient->GetConsoleVar ? pClient->GetConsoleVar("FogEnable") : LTNULL;
    if (bFog)
        bFog = hFog && pClient->GetVarValueFloat(hFog) != 0.0f;
    m_pDraw->SetFogEnable(bFog);

    ApplyBlend();
    ApplyZ();
    m_bBlendDirty = m_bZDirty = false;

    m_pDraw->BeginDrawPrim();
    m_bInBlock = true;
    return true;
}


void CLT2CustomDraw::End()
{
    if (!m_bInBlock)
        return;

    // EndDrawPrim restores the device. ILTDrawPrim's own state persists into
    // its next user and has no getters, so it goes back to its constructor's
    // values.
    m_pDraw->EndDrawPrim();
    m_bInBlock = false;

    m_pDraw->SetCamera(LTNULL);
    m_pDraw->SetTexture(LTNULL);
    m_pDraw->SetTransformType(DRAWPRIM_TRANSFORM_SCREEN);
    m_pDraw->SetClipMode(DRAWPRIM_FASTCLIP);
    m_pDraw->SetColorOp(DRAWPRIM_NOCOLOROP);
    m_pDraw->SetAlphaBlendMode(DRAWPRIM_NOBLEND);
    m_pDraw->SetZBufferMode(DRAWPRIM_ZRW);
    m_pDraw->SetAlphaTestMode(DRAWPRIM_NOALPHATEST);
    m_pDraw->SetFillMode(DRAWPRIM_FILL);
    m_pDraw->SetCullMode(DRAWPRIM_CULL_NONE);
    m_pDraw->SetFogEnable(false);
    m_pDraw->SetReallyClose(false);
}


// ---------------------------------------------------------------------------
// DrawPrimitive
// ---------------------------------------------------------------------------

LTRESULT CLT2CustomDraw::DrawPrimitive(LTVertex *pVerts, uint32 nVerts, uint32 flags)
{
    if (!pVerts || nVerts < 3)
        return LT_ERROR;
    if (!m_bInBlock)
        return LT_ERROR;

    bool bReallyClose = m_bCanvasReallyClose || (flags & FLAG_REALLYCLOSE) != 0;

    // The really close path needs camera space, because ILTDrawPrim's really
    // close mode sets an identity view.
    LTVector vCamPos, vRight, vUp, vForward;
    if (bReallyClose)
    {
        LTRotation rCam;
        m_pClient->GetObjectPos(m_hCamera, &vCamPos);
        m_pClient->GetObjectRotation(m_hCamera, &rCam);
        vRight   = rCam.Right();
        vUp      = rCam.Up();
        vForward = rCam.Forward();
    }

    // Small fans on the stack, because LT2's callers draw quads
    LT_VERTGT stackVerts[16];
    LT_VERTGT *pOut = (nVerts <= 16) ? stackVerts : new LT_VERTGT[nVerts];

    for (uint32 i = 0; i < nVerts; i++)
    {
        const LTVertex &in = pVerts[i];
        LT_VERTGT &out = pOut[i];

        if (bReallyClose)
        {
            LTVector d = in.m_Vec - vCamPos;
            out.x = d.Dot(vRight);
            out.y = d.Dot(vUp);
            out.z = d.Dot(vForward);
        }
        else
        {
            out.x = in.m_Vec.x;
            out.y = in.m_Vec.y;
            out.z = in.m_Vec.z;
        }

        out.rgba.r = in.m_Color.r;
        out.rgba.g = in.m_Color.g;
        out.rgba.b = in.m_Color.b;
        out.rgba.a = in.m_Color.a;
        out.u = in.m_TU;
        out.v = in.m_TV;
    }

    if (m_bBlendDirty) { ApplyBlend(); m_bBlendDirty = false; }
    if (m_bZDirty)     { ApplyZ();     m_bZDirty = false; }

    if (bReallyClose)
        m_pDraw->SetReallyClose(true);

    LTRESULT res = m_pDraw->DrawPrimFan(pOut, nVerts);

    if (bReallyClose)
        m_pDraw->SetReallyClose(false);

    if (pOut != stackVerts)
        delete [] pOut;


    // LT2 answers LT_OK whether or not the clipper left anything to draw.
    return (res == LT_OK) ? LT_OK : LT_ERROR;
}


// ---------------------------------------------------------------------------
// SetState and GetState
// ---------------------------------------------------------------------------

LTRESULT CLT2CustomDraw::SetState(LTRState state, uint32 val)
{
    if ((uint32)state >= NUM_LTRSTATES)
        return LT_ERROR;

    // Recorded as given, because PolyLineFX saves and restores through
    // GetState
    m_States[state] = val;

    if (!m_bInBlock)
        return LT_OK;

    // The blend and Z pairs resolve at the next draw. Between two SetState
    // calls a pair can be half set, such as ONE / INVSRCALPHA, which has no
    // ILTDrawPrim pair and is never drawn with.
    switch (state)
    {
    case LTRSTATE_ALPHABLENDENABLE:
    case LTRSTATE_SRCBLEND:
    case LTRSTATE_DESTBLEND:
        m_bBlendDirty = true;
        break;
    case LTRSTATE_ZREADENABLE:
    case LTRSTATE_ZWRITEENABLE:
        m_bZDirty = true;
        break;
    case LTRSTATE_COLOROP:
        m_pDraw->SetColorOp(ColorOpFor(val));
        break;
    case LTRSTATE_ALPHAOP:      // folded into the color op
    case LTRSTATE_TEXADDR:      // ILTDrawPrim has no address mode
    default:
        break;
    }
    return LT_OK;
}


LTRESULT CLT2CustomDraw::GetState(LTRState state, uint32 &val)
{
    if ((uint32)state >= NUM_LTRSTATES)
        return LT_ERROR;
    val = m_States[state];
    return LT_OK;
}


// ---------------------------------------------------------------------------
// SetTexture and GetTexelSize
// ---------------------------------------------------------------------------

LTRESULT CLT2CustomDraw::SetTexture(const char *pTexture)
{
    if (!m_bInBlock)
        return LT_ERROR;

    if (!pTexture)
    {
        m_pDraw->SetTexture(LTNULL);
        return LT_OK;
    }

    std::map<std::string, HTEXTURE> &cache = TextureCache();
    std::map<std::string, HTEXTURE>::iterator it = cache.find(pTexture);
    HTEXTURE hTex = LTNULL;
    if (it != cache.end())
    {
        hTex = it->second;
    }
    else
    {
        ILTTexInterface *pTex = m_pClient->GetTexInterface();
        if (!pTex || pTex->CreateTextureFromName(hTex, pTexture) != LT_OK)
            hTex = LTNULL;
        // A failure is cached too, so a missing file is not retried every
        // frame
        cache[pTexture] = hTex;
    }

    if (!hTex)
    {
        m_pDraw->SetTexture(LTNULL);
        return LT_ERROR;
    }

    m_pDraw->SetTexture(hTex);

    uint32 nWidth = 0, nHeight = 0;
    ILTTexInterface *pTex = m_pClient->GetTexInterface();
    if (pTex && pTex->GetTextureDims(hTex, nWidth, nHeight) == LT_OK && nWidth && nHeight)
    {
        m_fTexelU = 1.0f / (float)nWidth;
        m_fTexelV = 1.0f / (float)nHeight;
    }
    return LT_OK;
}


LTRESULT CLT2CustomDraw::GetTexelSize(float &fSizeU, float &fSizeV)
{
    // The last texture set through this interface, or one texel covering the
    // whole texture when none was
    fSizeU = m_fTexelU;
    fSizeV = m_fTexelV;
    return LT_OK;
}
