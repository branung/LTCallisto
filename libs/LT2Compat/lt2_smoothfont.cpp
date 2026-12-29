// lt2_smoothfont.cpp: see lt2_smoothfont.h.

#include "lt2_client.h"
#include "lt2_smoothfont.h"
#include "ilttexinterface.h"
#include "iltdrawprim.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

float CLT2SmoothFont::s_fScaleX = 0.0f;
float CLT2SmoothFont::s_fScaleY = 0.0f;
int   CLT2SmoothFont::s_nOffsetX = 0;
int   CLT2SmoothFont::s_nOffsetY = 0;
float CLT2SmoothFont::s_fAlpha = 1.0f;

void CLT2SmoothFont::SetAlpha(float fAlpha)
{
    s_fAlpha = (fAlpha < 0.0f) ? 0.0f : (fAlpha > 1.0f) ? 1.0f : fAlpha;
}

//////////////////////////////////////////////////////////////////////
// Scaling one glyph
//////////////////////////////////////////////////////////////////////

// Empty pixels around each cell, because a scaled letter's edge spreads past its own rectangle
static const int kPad = 2;

// Samples per output pixel, each way
static const int kSamples = 4;

// The Mitchell filter: smooth enough to hide the source pixels, without ringing
static float SmoothKernel(float x)
{
    x = fabsf(x);
    if (x < 1.0f)
        return (7.0f * x * x * x - 12.0f * x * x + 16.0f / 3.0f) / 6.0f;
    if (x < 2.0f)
        return (-7.0f / 3.0f * x * x * x + 12.0f * x * x - 20.0f * x + 32.0f / 3.0f) / 6.0f;
    return 0.0f;
}

// Moves a filtered level towards 0 or 1, which turns the filter's blur back into an edge
static float SmoothEdge(float v, float fLow, float fHigh)
{
    v = (v - fLow) / (fHigh - fLow);
    if (v <= 0.0f) return 0.0f;
    if (v >= 1.0f) return 1.0f;
    return v * v * (3.0f - 2.0f * v);
}

// The four source pixels, and their weights, behind each sample along one axis
struct SmoothTap { int nFirst; float w[4]; };

static void SmoothTaps(std::vector<SmoothTap> &taps, int nOut, float fScale)
{
    taps.resize(nOut * kSamples);
    for (int i = 0; i < nOut * kSamples; ++i)
    {
        const float s = (((float)i + 0.5f) / (float)kSamples - (float)kPad) / fScale - 0.5f;
        const int n = (int)floorf(s);
        taps[i].nFirst = n - 1;
        for (int k = 0; k < 4; ++k)
            taps[i].w[k] = SmoothKernel(s - (float)(n - 1 + k));
    }
}

// Filters a glyph up to kSamples times its final size. Past the glyph's rectangle everything is empty,
// so a neighbor in the sheet never shows.
static void SmoothFilter(const std::vector<float> &src, int nSrcW, int nSrcH,
                         const std::vector<SmoothTap> &tx, const std::vector<SmoothTap> &ty,
                         std::vector<float> &out)
{
    const int W = (int)tx.size(), H = (int)ty.size();
    std::vector<float> rows(W * nSrcH, 0.0f);
    for (int y = 0; y < nSrcH; ++y)
        for (int x = 0; x < W; ++x)
            for (int k = 0; k < 4; ++k)
            {
                const int sx = tx[x].nFirst + k;
                if (sx >= 0 && sx < nSrcW)
                    rows[y * W + x] += src[y * nSrcW + sx] * tx[x].w[k];
            }

    out.assign(W * H, 0.0f);
    for (int y = 0; y < H; ++y)
        for (int k = 0; k < 4; ++k)
        {
            const int sy = ty[y].nFirst + k;
            if (sy < 0 || sy >= nSrcH)
                continue;
            for (int x = 0; x < W; ++x)
                out[y * W + x] += rows[sy * W + x] * ty[y].w[k];
        }
}

// Writes one glyph's cell as ARGB: white, with the letter in alpha
static void SmoothGlyph(const uint8 *pGray, int nPitch, int nSrcW, int nSrcH, float fScaleX, float fScaleY,
                        uint32 *pOut, int nOutPitch, int nOutW, int nOutH)
{
    // At the font's own size its grays are the coverage
    if (fScaleX == 1.0f && fScaleY == 1.0f)
    {
        for (int y = 0; y < nSrcH; ++y)
            for (int x = 0; x < nSrcW; ++x)
                pOut[(y + kPad) * nOutPitch + x + kPad] = ((uint32)pGray[y * nPitch + x] << 24) | 0x00FFFFFF;
        return;
    }

    std::vector<float> src(nSrcW * nSrcH);
    for (int y = 0; y < nSrcH; ++y)
        for (int x = 0; x < nSrcW; ++x)
            src[y * nSrcW + x] = (float)pGray[y * nPitch + x] / 255.0f;

    std::vector<SmoothTap> tx, ty;
    SmoothTaps(tx, nOutW, fScaleX);
    SmoothTaps(ty, nOutH, fScaleY);

    std::vector<float> level;
    SmoothFilter(src, nSrcW, nSrcH, tx, ty, level);

    const int W = nOutW * kSamples;
    for (int y = 0; y < nOutH; ++y)
        for (int x = 0; x < nOutW; ++x)
        {
            float fSum = 0.0f;
            for (int j = 0; j < kSamples; ++j)
                for (int i = 0; i < kSamples; ++i)
                    fSum += SmoothEdge(level[(y * kSamples + j) * W + x * kSamples + i], 0.28f, 0.62f);
            const uint32 nAlpha = (uint32)(fSum * 255.0f / (float)(kSamples * kSamples) + 0.5f);
            pOut[y * nOutPitch + x] = (nAlpha << 24) | 0x00FFFFFF;
        }
}

//////////////////////////////////////////////////////////////////////
// CLT2SmoothFont
//////////////////////////////////////////////////////////////////////

CLT2SmoothFont::CLT2SmoothFont()
{
    m_pClient = LTNULL;
    m_pGray = LTNULL;
    m_nSheetW = m_nSheetH = 0;
    m_bUnusable = false;
    m_hTex = LTNULL;
    memset(m_aCells, 0, sizeof(m_aCells));
    m_nCellH = 0;
    m_nTexW = m_nTexH = 0;
    m_fScaleX = m_fScaleY = 0.0f;
}

CLT2SmoothFont::~CLT2SmoothFont()
{
    Term();
}

void CLT2SmoothFont::Term()
{
    FreeTexture();
    delete [] m_pGray;
    m_pGray = LTNULL;
    m_bUnusable = false;
}

void CLT2SmoothFont::FreeTexture()
{
    ILTTexInterface *pTex = m_pClient ? m_pClient->GetTexInterface() : LTNULL;
    if (m_hTex && pTex)
        pTex->ReleaseTextureHandle(m_hTex);
    m_hTex = LTNULL;
}

void CLT2SmoothFont::SetScale(float fScaleX, float fScaleY, int nOffsetX, int nOffsetY)
{
    s_fScaleX = fScaleX;
    s_fScaleY = fScaleY;
    s_nOffsetX = nOffsetX;
    s_nOffsetY = nOffsetY;
}

// The sheet's gray levels. A sheet with any color in it is refused, because its colors would be lost.
bool CLT2SmoothFont::ReadSheet(HSURFACE hSheet, const uint32 *pOffsets)
{
    uint32 nW = 0, nH = 0;
    m_pClient->GetSurfaceDims(hSheet, &nW, &nH);
    if (!nW || !nH || pOffsets[LTF_NUM_TOTAL_CHARS] > nW)
        return false;

    m_pGray = new uint8[nW * nH];
    m_nSheetW = (int)nW;
    m_nSheetH = (int)nH;
    for (uint32 y = 0; y < nH; ++y)
        for (uint32 x = 0; x < nW; ++x)
        {
            HLTCOLOR c = 0;
            m_pClient->GetPixel(hSheet, x, y, &c);
            const int r = (int)((c >> 16) & 0xFF), g = (int)((c >> 8) & 0xFF), b = (int)(c & 0xFF);
            // A 16 bit surface rounds the three channels of a gray differently
            if (abs(r - g) > 8 || abs(g - b) > 8 || abs(r - b) > 8)
                return false;
            m_pGray[y * nW + x] = (uint8)g;
        }
    return true;
}

// Packs the glyphs into rows and makes their texture
bool CLT2SmoothFont::Build(const uint32 *pOffsets)
{
    ILTTexInterface *pTex = m_pClient->GetTexInterface();
    if (!pTex)
        return false;

    m_nCellH = (int)ceilf((float)m_nSheetH * m_fScaleY) + 2 * kPad;
    bool bFits = false;
    for (m_nTexW = 256; m_nTexW <= 2048 && !bFits; m_nTexW *= 2)
    {
        int x = 0, y = 0;
        bFits = true;
        for (int g = 0; g < LTF_NUM_TOTAL_CHARS && bFits; ++g)
        {
            const int w = (int)ceilf((float)(int)(pOffsets[g + 1] - pOffsets[g]) * m_fScaleX) + 2 * kPad;
            if (x + w > m_nTexW)
            {
                x = 0;
                y += m_nCellH;
            }
            m_aCells[g].x = x;
            m_aCells[g].y = y;
            m_aCells[g].w = w;
            x += w;
            bFits = (w <= m_nTexW);
        }
        for (m_nTexH = 64; m_nTexH < y + m_nCellH; m_nTexH *= 2)
            ;
        bFits = bFits && m_nTexH <= m_nTexW;
        if (bFits)
            break;
    }
    if (!bFits)
        return false;

    std::vector<uint32> image(m_nTexW * m_nTexH, 0);
    for (int g = 0; g < LTF_NUM_TOTAL_CHARS; ++g)
    {
        const int nSrcW = (int)(pOffsets[g + 1] - pOffsets[g]);
        if (nSrcW > 0)
            SmoothGlyph(m_pGray + pOffsets[g], m_nSheetW, nSrcW, m_nSheetH, m_fScaleX, m_fScaleY,
                        &image[m_aCells[g].y * m_nTexW + m_aCells[g].x], m_nTexW, m_aCells[g].w, m_nCellH);
    }

    return pTex->CreateTextureFromData(m_hTex, TEXTURETYPE_ARGB8888, 0, (uint8*)&image[0],
                                       (uint32)m_nTexW, (uint32)m_nTexH, 1) == LT_OK && m_hTex;
}

bool CLT2SmoothFont::Draw(ILTClient *pClient, HSURFACE hSheet, const uint32 *pOffsets, const uint32 *pWidths,
                          int nSpace, const char *pStr, int x, int y, HLTCOLOR color, const LTRect *pClip)
{
    if (!IsOn() || m_bUnusable || !pClient || !hSheet || !pStr)
        return false;
    m_pClient = pClient;
    ILTDrawPrim *pDraw = pClient->GetDrawPrim();
    if (!pDraw)
        return false;

    if (m_fScaleX != s_fScaleX || m_fScaleY != s_fScaleY)
    {
        FreeTexture();
        m_fScaleX = s_fScaleX;
        m_fScaleY = s_fScaleY;
    }
    if (!m_hTex && ((!m_pGray && !ReadSheet(hSheet, pOffsets)) || !Build(pOffsets)))
    {
        m_bUnusable = true;
        return false;
    }

    // Polygons need a 3D block, which this also answers
    if (pClient->StartOptimized2D() != LT_OK)
        return false;

    int nClipL = 0, nClipT = 0, nClipR = 0, nClipB = 0;
    if (pClip)
    {
        nClipL = (int)floorf((float)s_nOffsetX + (float)pClip->left   * m_fScaleX) - 1;
        nClipT = (int)floorf((float)s_nOffsetY + (float)pClip->top    * m_fScaleY) - 1;
        nClipR = (int)ceilf ((float)s_nOffsetX + (float)pClip->right  * m_fScaleX) + 1;
        nClipB = (int)ceilf ((float)s_nOffsetY + (float)pClip->bottom * m_fScaleY) + 1;
    }

    std::vector<LT_POLYGT4> quads;
    quads.reserve(strlen(pStr));
    for (int i = 0; pStr[i]; ++i)
    {
        const int g = (int)(unsigned char)pStr[i] - 0x21;
        if (g == -1)
            x += nSpace;
        if (g < 0 || g >= LTF_NUM_TOTAL_CHARS)
            continue;

        // Rounded as the engine rounds a scaled blit, so the text sits where it would have
        int l = (int)floorf((float)s_nOffsetX + (float)x * m_fScaleX + 0.5f) - kPad;
        int t = (int)floorf((float)s_nOffsetY + (float)y * m_fScaleY + 0.5f) - kPad;
        int r = l + m_aCells[g].w;
        int b = t + m_nCellH;
        const int nU = m_aCells[g].x - l, nV = m_aCells[g].y - t;
        x += (int)pWidths[g];
        if (pClip)
        {
            if (l < nClipL) l = nClipL;
            if (t < nClipT) t = nClipT;
            if (r > nClipR) r = nClipR;
            if (b > nClipB) b = nClipB;
        }
        if (l >= r || t >= b)
            continue;

        LT_POLYGT4 q;
        const int aX[4] = { l, r, r, l }, aY[4] = { t, t, b, b };
        for (int k = 0; k < 4; ++k)
        {
            // Half a pixel back, which puts texel centers on pixel centers
            q.verts[k].x = (float)aX[k] - 0.5f;
            q.verts[k].y = (float)aY[k] - 0.5f;
            q.verts[k].u = (float)(aX[k] + nU) / (float)m_nTexW;
            q.verts[k].v = (float)(aY[k] + nV) / (float)m_nTexH;
            q.verts[k].rgba.r = (uint8)(color >> 16);
            q.verts[k].rgba.g = (uint8)(color >> 8);
            q.verts[k].rgba.b = (uint8)color;
            q.verts[k].rgba.a = (uint8)(s_fAlpha * 255.0f + 0.5f);
        }
        quads.push_back(q);
    }

    if (!quads.empty())
    {
        pDraw->SetCamera(LTNULL);
        pDraw->SetReallyClose(false);
        pDraw->SetTransformType(DRAWPRIM_TRANSFORM_SCREEN);
        pDraw->SetClipMode(DRAWPRIM_FASTCLIP);
        pDraw->SetCullMode(DRAWPRIM_CULL_NONE);
        pDraw->SetFillMode(DRAWPRIM_FILL);
        pDraw->SetFogEnable(false);
        pDraw->SetAlphaTestMode(DRAWPRIM_NOALPHATEST);
        pDraw->SetZBufferMode(DRAWPRIM_NOZ);
        pDraw->SetColorOp(DRAWPRIM_MODULATE);
        pDraw->SetAlphaBlendMode(DRAWPRIM_BLEND_MOD_SRCALPHA);
        pDraw->SetTexture(m_hTex);
        pDraw->DrawPrim(&quads[0], (uint32)quads.size());

        // ILTDrawPrim keeps its state for its next user, so it goes back to its constructor's values
        pDraw->SetTexture(LTNULL);
        pDraw->SetAlphaBlendMode(DRAWPRIM_NOBLEND);
        pDraw->SetColorOp(DRAWPRIM_NOCOLOROP);
        pDraw->SetZBufferMode(DRAWPRIM_ZRW);
    }

    pClient->EndOptimized2D();
    return true;
}
