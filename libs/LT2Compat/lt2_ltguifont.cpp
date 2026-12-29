// lt2_ltguifont.cpp: CLTGUIFont for LithTech 2.x, over Jupiter.
//
//////////////////////////////////////////////////////////////////////
//
// Adapted from Blood 2's transcription of the LT1 CLTGUIFont, with LT1's type
// names changed to LT2's. The bodies are kept as read from the binary.
// Formatted text is laid out by LT2's LithFont rules instead.
//
//////////////////////////////////////////////////////////////////////

// The client umbrella, because lt2_compat.h is the server one: its LT2BaseClass
// emits a vtable that needs Jupiter's server BaseClass, which the client library lacks.
#include "lt2_client.h"
#include "LTGUIFont.h"
#include "lt2_fontmetrics.h"
#include "lt2_smoothfont.h"

#ifdef _WIN32
#include <mbstring.h>
#else
// sdk/inc/ltbasedefs.h supplies _mbsinc off Windows, which is all this file uses.
#endif

#include <string.h>

//////////////////////////////////////////////////////////////////////
// Static members
//////////////////////////////////////////////////////////////////////

/*
    True by default, as in Blood 2: wrapping at spaces, which a localized build could turn off.
*/
LTBOOL CLTGUIFont::s_bWrapUseSpaces = LTTRUE;

/*
    LT 2.5's CLTGUIFont for fonts Init'd from now on. Off by default, which leaves every path below unchanged.
    Each member NOLF reaches starts with one line handing an LT 2.5 object to its LT2_5 counterpart.
*/
LTBOOL CLTGUIFont::s_bLT2_5LithFont = LTFALSE;

//////////////////////////////////////////////////////////////////////
// Construction / destruction
//////////////////////////////////////////////////////////////////////

/*
    LT1 left m_pClientDE and m_nFontHeight unset here; both are set, because Init has one entry point.
*/
CLTGUIFont::CLTGUIFont()
{
    m_pClientDE   = LTNULL;
    m_nType       = LGFT_NONE;
    m_hFont       = LTNULL;
    m_nFontHeight = 0;
    m_bChromaKey  = LTFALSE;

    m_hFontSurface = LTNULL;
    m_hTransColor  = 0;
    memset(m_pOffsets, 0, sizeof(m_pOffsets));
    memset(m_pWidths,  0, sizeof(m_pWidths));
    memset(m_aTints, 0, sizeof(m_aTints));
    m_nTints = 0;
    m_nTintNext = 0;
    m_pSmooth = LTNULL;
    m_pSmoothClip = LTNULL;

    memset(m_pLithFonts, 0, sizeof(m_pLithFonts));
    m_bLithFont = LTFALSE;
}

void CLTGUIFont::FreeTints()
{
    for (int i = 0; i < kMaxTints; i++)
    {
        if (m_aTints[i].hSurf && m_pClientDE)
            m_pClientDE->DeleteSurface(m_aTints[i].hSurf);
        m_aTints[i].hSurf = LTNULL;
        m_aTints[i].hColor = 0;
    }
    m_nTints = 0;
    m_nTintNext = 0;
}

// The glyph sheet drawn in one color, built once per color with the unscaled
// draw in a solid color, which is exact. Past kMaxTints the slots are reused in turn.
HSURFACE CLTGUIFont::TintedSheet(HLTCOLOR color)
{
    if (!m_pClientDE || !m_hFontSurface)
        return LTNULL;
    for (int i = 0; i < m_nTints; i++)
        if (m_aTints[i].hColor == color && m_aTints[i].hSurf)
            return m_aTints[i].hSurf;

    uint32 nW = 0, nH = 0;
    m_pClientDE->GetSurfaceDims(m_hFontSurface, &nW, &nH);
    if (!nW || !nH)
        return LTNULL;
    HSURFACE hSurf = m_pClientDE->CreateSurface(nW, nH);
    if (!hSurf)
        return LTNULL;
    m_pClientDE->FillRect(hSurf, LTNULL, TintKey(color));
    m_pClientDE->DrawSurfaceSolidColor(hSurf, m_hFontSurface, LTNULL, 0, 0, m_hTransColor, color);

    // OptimizeSurface keys on the transparency flag, not the color, and NOLF builds its key with SETRGB,
    // which doesn't set it. Without the flag every glyph cell arrives opaque, drawing a black box behind each word.
    // Draw's own transparent blits take the color unflagged, so the flag is added only here.
    m_pClientDE->OptimizeSurface(hSurf, TintKey(color) | COLOR_TRANSPARENCY_MASK);

    int slot;
    if (m_nTints < kMaxTints)
        slot = m_nTints++;
    else
    {
        slot = m_nTintNext;
        m_nTintNext = (m_nTintNext + 1) % kMaxTints;
        if (m_aTints[slot].hSurf)
            m_pClientDE->DeleteSurface(m_aTints[slot].hSurf);
    }
    m_aTints[slot].hColor = color;
    m_aTints[slot].hSurf = hSurf;
    return hSurf;
}

CLTGUIFont::~CLTGUIFont()
{
    Term();
}

void CLTGUIFont::SetSmoothScale(float fScaleX, float fScaleY, int nOffsetX, int nOffsetY)
{
    CLT2SmoothFont::SetScale(fScaleX, fScaleY, nOffsetX, nOffsetY);
}

void CLTGUIFont::SetSmoothAlpha(float fAlpha)
{
    CLT2SmoothFont::SetAlpha(fAlpha);
}

void CLTGUIFont::DrawSmoothShadowed(HSTRING hString, int x, int y, int nWidth, HLTCOLOR color,
                                    float fAlpha, const LTRect *pClip)
{
    if (!m_pClientDE)
        return;
    HSURFACE hScreen = m_pClientDE->GetScreenSurface();
    SetSmoothClip(pClip);
    SetSmoothAlpha(fAlpha);
    DrawFormat(hString, hScreen, x + 1, y + 1, nWidth, SETRGB(0, 0, 0));
    DrawFormat(hString, hScreen, x, y, nWidth, color);
    SetSmoothAlpha(1.0f);
    SetSmoothClip(LTNULL);
}

LTBOOL CLTGUIFont::DrawsSmooth(HSURFACE hDest)
{
    return CLT2SmoothFont::IsOn() && !m_bLithFont && m_nType == LGFT_BITMAP && !m_bChromaKey &&
           m_pClientDE && m_hFontSurface && hDest == m_pClientDE->GetScreenSurface();
}

//////////////////////////////////////////////////////////////////////
// The glyph encoding
//////////////////////////////////////////////////////////////////////

/*
    A bitmap font holds 94 glyphs, '!' through '~', and no space.
    The table is indexed from '!', index -1 is the space, and anything else is skipped.
    Skipping stops a stray byte in a localized string from indexing off the end of the table.
*/
static const int kGlyphNone  = -2;      //!< not drawable, skip it
static const int kGlyphSpace = -1;

static int LT2GlyphIndex(unsigned char c)
{
    int g = (int)c - 0x21;
    if (g == -1)                        return kGlyphSpace;
    if (g < 0 || g > 0x5D)              return kGlyphNone;
    return g;
}

/*!
    How far the pen moves for a space. The LT2 record has no entry for it, so this is LT1's height/2.
*/
static int LT2SpaceAdvance(int nFontHeight)
{
    return nFontHeight / 2;
}


/*!
    The color CalcBitmapMetrics scans for when a bitmap font has no chroma key.
    LithBitmapFont copies hTransColor only for a keyed font, so an unkeyed one scans for its constructor's 0.
*/
static const HLTCOLOR kLT2UnkeyedScanColor = 0;


//////////////////////////////////////////////////////////////////////
// FontData.fnt: the glyph metrics for every bitmap font
//////////////////////////////////////////////////////////////////////

/*
    One file holds the metrics for every bitmap font, keyed by the name of the font's bitmap
    (LTF_OFFSETS_FILENAME). Nothing declares its container, whose layout is:

        uint32  magic          1.0f
        uint32  nRecords
        then nRecords * {
            char    szRefName[LTF_OFFSETS_NAME_SIZE]   (256)
            uint32  pOffsets[LTF_NUM_TOTAL_CHARS + 1]  (95)
            uint32  pWidths [LTF_NUM_TOTAL_CHARS]      (94)
        }                                              = 1012 bytes each

    Some records spell their paths with doubled backslashes and some with single ones,
    so both forms are collapsed before comparing. The table is loaded once and shared.
*/

static const uint32 kFontDataRecordSize =
    LTF_OFFSETS_NAME_SIZE + (LTF_NUM_TOTAL_CHARS + 1) * 4 + LTF_NUM_TOTAL_CHARS * 4;

struct SLT2FontDataFile
{
    LTBOOL  m_bTried;
    uint32  m_nRecords;
    uint8  *m_pData;        //!< the records, header already skipped
};

static SLT2FontDataFile s_FontData = { LTFALSE, 0, NULL };


/*!
    Folds a font path to a comparable form: uppercase, backslashes, and doubled backslashes collapsed.
*/
static void LT2NormaliseFontName(const char *pIn, char *pOut, uint32 nOutSize)
{
    uint32 o = 0;
    char cPrev = 0;

    for (uint32 i = 0; pIn && pIn[i] && o + 1 < nOutSize; ++i)
    {
        char c = pIn[i];
        if (c == '/')
            c = '\\';
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');

        if (c == '\\' && cPrev == '\\')
            continue;               // collapse the doubled separators

        pOut[o++] = c;
        cPrev = c;
    }

    pOut[o] = '\0';
}


//! Reads FontData.fnt once; a failure is remembered too, so it costs one lookup.
static void LT2LoadFontData(ILTClient *pClientDE)
{
    if (s_FontData.m_bTried)
        return;

    s_FontData.m_bTried = LTTRUE;

    if (!pClientDE)
        return;

    ILTStream *pStream = NULL;
    if (pClientDE->OpenFile(LTF_OFFSETS_FILENAME, &pStream) != LT_OK || !pStream)
        return;

    uint32 nLen = pStream->GetLen();

    uint32 nMagic = 0, nRecords = 0;
    if (nLen < 8)
    {
        pStream->Release();
        return;
    }

    pStream->Read(&nMagic, sizeof(nMagic));
    pStream->Read(&nRecords, sizeof(nRecords));

    // The size must match the header's record count, or every record after the first would be misread.
    if (nRecords == 0 || 8 + nRecords * kFontDataRecordSize != nLen)
    {
        pStream->Release();
        return;
    }

    uint8 *pData = new uint8[nRecords * kFontDataRecordSize];
    if (!pData)
    {
        pStream->Release();
        return;
    }

    pStream->Read(pData, nRecords * kFontDataRecordSize);
    pStream->Release();

    s_FontData.m_nRecords = nRecords;
    s_FontData.m_pData    = pData;
}


/*
    FontData.fnt is a cache, and LT2 validates it: a record is taken only when the name matches
    and its last cut point, pOffsets[94], equals the bitmap's width. Otherwise the metrics are
    recomputed from the bitmap (CalcBitmapMetrics below).
*/
LTBOOL LT2FontMetrics_Load(ILTClient *pClientDE, const char *pszBitmapName, uint32 nSurfWidth,
                           uint32 *pOffsets, uint32 *pWidths)
{
    LT2LoadFontData(pClientDE);

    if (!s_FontData.m_pData || !pszBitmapName)
        return LTFALSE;

    char szWanted[LTF_OFFSETS_NAME_SIZE];
    LT2NormaliseFontName(pszBitmapName, szWanted, sizeof(szWanted));

    for (uint32 i = 0; i < s_FontData.m_nRecords; ++i)
    {
        const uint8 *pRec = s_FontData.m_pData + i * kFontDataRecordSize;

        char szHave[LTF_OFFSETS_NAME_SIZE];
        LT2NormaliseFontName((const char *)pRec, szHave, sizeof(szHave));

        if (strcmp(szHave, szWanted) != 0)
            continue;

        uint32 nLastCut = 0;
        memcpy(&nLastCut, pRec + LTF_OFFSETS_NAME_SIZE + LTF_NUM_TOTAL_CHARS * 4,
               sizeof(nLastCut));
        if (nLastCut != nSurfWidth)
            continue;               // stale: LT2 ignores it and recomputes

        const uint32 nOffsetsSize = (LTF_NUM_TOTAL_CHARS + 1) * sizeof(uint32);
        memcpy(pOffsets, pRec + LTF_OFFSETS_NAME_SIZE, nOffsetsSize);
        memcpy(pWidths,  pRec + LTF_OFFSETS_NAME_SIZE + nOffsetsSize,
               LTF_NUM_TOTAL_CHARS * sizeof(uint32));
        return LTTRUE;
    }

    return LTFALSE;
}

LTBOOL CLTGUIFont::LoadBitmapMetrics(const char *pszBitmapName, uint32 nSurfWidth)
{
    return LT2FontMetrics_Load(m_pClientDE, pszBitmapName, nSurfWidth, m_pOffsets, m_pWidths);
}


/*
    LithBitmapFont::CalcOffsets, shared with lt2_lithfont.cpp: the metrics from the bitmap, when the cache has
    no valid record. Each included glyph's edge is scanned for, or is the last plus a fixed pitch that fits.
    A width as wide as the bitmap fails the font. LT2 then rewrites FontData.fnt; this doesn't.
*/
LTBOOL LT2FontMetrics_Calc(ILTClient *pClientDE, HSURFACE hFontSurface, uint32 nGroupFlags,
                           uint8 nFixedPitch, HLTCOLOR hScanColor, uint32 nSurfWidth,
                           uint32 nSurfHeight, uint32 *pOffsets, uint32 *pWidths,
                           const char *pszFontName)
{
    static const struct { uint32 nFlag; uint32 nCount; } kGroups[7] =
    {
        { LTF_INCLUDE_SYMBOLS_1, 15 }, { LTF_INCLUDE_NUMBERS,   10 },
        { LTF_INCLUDE_SYMBOLS_2,  7 }, { LTF_INCLUDE_UPPERCASE, 26 },
        { LTF_INCLUDE_SYMBOLS_3,  6 }, { LTF_INCLUDE_LOWERCASE, 26 },
        { LTF_INCLUDE_SYMBOLS_4,  4 },
    };

    if (!pClientDE || !hFontSurface || !nSurfWidth || !nSurfHeight)
        return LTFALSE;

    // A fixed pitch is used only if the bitmap's width implies it; otherwise LT2 says so and scans.
    bool bFixed = false;
    if (nFixedPitch)
    {
        uint32 nIncluded = 0;
        for (int k = 0; k < 7; ++k)
            if (nGroupFlags & kGroups[k].nFlag) nIncluded += kGroups[k].nCount;
        bFixed = nIncluded && (nSurfWidth / nIncluded == nFixedPitch);
        if (!bFixed)
        {
            if (pszFontName)
                pClientDE->CPrint("LithFontMgr! ERROR!! - A fixed pitch calculation was incorrect on font %s", pszFontName);
            else
                pClientDE->CPrint("LithFontMgr! ERROR!! - A fixed pitch calculation was incorrect");
        }
    }

    pOffsets[0] = 0;
    uint32 nNext = 1, nEnd = 0;
    for (int k = 0; k < 7; ++k)
    {
        nEnd += kGroups[k].nCount;
        for (; nNext <= nEnd; ++nNext)
        {
            if (!(nGroupFlags & kGroups[k].nFlag))
                pOffsets[nNext] = pOffsets[nNext - 1];
            else if (bFixed)
                pOffsets[nNext] = pOffsets[nNext - 1] + nFixedPitch;
            else
                pOffsets[nNext] = LT2FontMetrics_FindEdge(pClientDE, hFontSurface,
                                                          pOffsets[nNext - 1], nGroupFlags,
                                                          hScanColor, nSurfWidth, nSurfHeight);
        }
    }

    for (uint32 g = 0; g < LTF_NUM_TOTAL_CHARS; ++g)
    {
        pWidths[g] = pOffsets[g + 1] - pOffsets[g];
        if (pWidths[g] >= nSurfWidth)
            return LTFALSE;
    }
    return LTTRUE;
}

LTBOOL CLTGUIFont::CalcBitmapMetrics(uint32 nGroupFlags, uint8 nFixedPitch, HLTCOLOR hScanColor,
                                     uint32 nSurfWidth, uint32 nSurfHeight)
{
    return LT2FontMetrics_Calc(m_pClientDE, m_hFontSurface, nGroupFlags, nFixedPitch, hScanColor,
                               nSurfWidth, nSurfHeight, m_pOffsets, m_pWidths, LTNULL);
}


/*
    LithBitmapFont::FindOffset. Walks columns right from nStartX; a column is empty when every pixel
    is the scan color (RGB only). After the first inked column, the first empty one opens a gap and
    the next inked one closes it. The edge is the gap's middle, or its first column under
    LTF_INCLUDE_FIXED_END. Running off the bitmap answers its width.
*/
uint32 LT2FontMetrics_FindEdge(ILTClient *pClientDE, HSURFACE hFontSurface, uint32 nStartX,
                               uint32 nGroupFlags, HLTCOLOR hScanColor,
                               uint32 nSurfWidth, uint32 nSurfHeight)
{
    // Once an edge reaches the right side, every later glyph starts there. LT2 still reads that
    // column, which fails, and answers the width; this skips the read, which would log an error per glyph.
    if (nStartX >= nSurfWidth)
        return nSurfWidth;

    const uint32 nScanRGB = (uint32)hScanColor & 0x00FFFFFF;
    bool bSeenInk = false, bInGap = false;
    uint32 nGapStart = 0, nGapEnd = 0;

    for (uint32 x = nStartX; ; )
    {
        for (uint32 y = 0; y < nSurfHeight; ++y)
        {
            HLTCOLOR hPixel = 0;
            pClientDE->GetPixel(hFontSurface, x, y, &hPixel);
            if (((uint32)hPixel & 0x00FFFFFF) != nScanRGB)
            {
                if (bInGap)       { nGapEnd = x - 1; bInGap = false; }
                else if (!bSeenInk) bSeenInk = true;
                break;
            }
            if (bSeenInk && !bInGap && y == nSurfHeight - 1)
            {
                bInGap = true;
                nGapStart = x;
                break;
            }
        }

        ++x;
        if (nGapStart != 0 && nGapEnd != 0)
            return (nGroupFlags & LTF_INCLUDE_FIXED_END)
                ? nGapStart
                : nGapStart + ((nGapEnd - nGapStart) >> 1);
        if (x >= nSurfWidth)
            return nSurfWidth;
    }
}

uint32 CLTGUIFont::FindGlyphEdge(uint32 nStartX, uint32 nGroupFlags, HLTCOLOR hScanColor,
                                 uint32 nSurfWidth, uint32 nSurfHeight)
{
    return LT2FontMetrics_FindEdge(m_pClientDE, m_hFontSurface, nStartX, nGroupFlags,
                                   hScanColor, nSurfWidth, nSurfHeight);
}


//////////////////////////////////////////////////////////////////////
// Initialisation
//////////////////////////////////////////////////////////////////////

/*
    LT2 replaced LT1's two Inits with one create struct; szFontBitmap picks the half, as LT2's LithFontMgr does.
    Callers set only some fields, so the struct's constructor in lt2/LithFontDefs.h must zero the rest.
*/
LTBOOL CLTGUIFont::Init(ILTClient *pClientDE, LITHFONTCREATESTRUCT *pLFCS)
{
    if (s_bLT2_5LithFont) return LT2_5Init(pClientDE, pLFCS);

    m_pClientDE = pClientDE;
    if (!pClientDE || !pLFCS)
        return LTFALSE;

    if (pLFCS->szFontBitmap && pLFCS->szFontBitmap[0])
    {
        // A bitmap font, which every English NOLF font is: a surface holding one row of glyphs,
        // a transparent color, and a table of cut points from FontData.fnt.
        m_bChromaKey   = pLFCS->bChromaKey;
        m_hFontSurface = pClientDE->CreateSurfaceFromBitmap(pLFCS->szFontBitmap);
        if (!m_hFontSurface)
            return LTFALSE;

        // The height comes from the surface, because the record has none and the glyph row is the bitmap's full height.
        // Read first, because a cached record is valid only for the width it records.
        uint32 nSurfW = 0, nSurfH = 0;
        pClientDE->GetSurfaceDims(m_hFontSurface, &nSurfW, &nSurfH);
        m_nFontHeight = (int)nSurfH;

        // LT2's order: the cache, then the bitmap. The scan color is hTransColor only for a
        // font with a chroma key; otherwise it is kLT2UnkeyedScanColor.
        const HLTCOLOR hScanColor = pLFCS->bChromaKey ? pLFCS->hTransColor : kLT2UnkeyedScanColor;
        if (!LoadBitmapMetrics(pLFCS->szFontBitmap, nSurfW) &&
            !CalcBitmapMetrics(pLFCS->nGroupFlags, pLFCS->nFixedPitch, hScanColor, nSurfW, nSurfH))
        {
            pClientDE->DeleteSurface(m_hFontSurface);
            m_hFontSurface = LTNULL;
            return LTFALSE;
        }

        // LT1 used magenta. LT2 takes the caller's color, and NOLF passes magenta or black.
        m_hTransColor = pLFCS->hTransColor;

        m_nType = LGFT_BITMAP;
        return LTTRUE;
    }

    if (!pLFCS->szFontName)
        return LTFALSE;

    m_hFont = pClientDE->CreateFont(pLFCS->szFontName, pLFCS->nWidth,
                                    pLFCS->nHeight, pLFCS->bItalic != LTFALSE,
                                    pLFCS->bUnderline != LTFALSE,
                                    pLFCS->bBold != LTFALSE);
    if (!m_hFont)
        return LTFALSE;

    // Kept because the engine doesn't report it later
    m_nFontHeight = pLFCS->nHeight;
    m_nType       = LGFT_ENGINE;

    // An engine font never has a chroma key
    m_bChromaKey = LTFALSE;

    return LTTRUE;
}


void CLTGUIFont::Term()
{
	if (m_bLithFont) { LT2_5Term(); return; }

	if (m_nType == LGFT_BITMAP)
	{
		if (m_hFontSurface && m_pClientDE)
		{
			FreeTints();
			delete m_pSmooth;
			m_pSmooth = LTNULL;
			m_pClientDE->DeleteSurface(m_hFontSurface);
			m_hFontSurface = LTNULL;
		}
		// The shared FontData.fnt buffer outlives every font and is not freed here
	}
	else
	{
		if (m_hFont && m_pClientDE)
		{
			m_pClientDE->DeleteFont(m_hFont);
			m_hFont = LTNULL;
		}
	}
}

//////////////////////////////////////////////////////////////////////
// Drawing
//////////////////////////////////////////////////////////////////////

/*
    LT1 had Draw (white) and DrawSolid (a color); LT2 folded them into Draw.
    The engine font is justified by measuring, and its background is SetupColor1(0, 0, 0, LTFALSE) as LT1 had it.
*/
void CLTGUIFont::Draw(HSTRING hString, HSURFACE hDest, int x, int y,
                      int justify, HLTCOLOR color)
{
	if (m_bLithFont) { LT2_5Draw(LT2_5StringData(hString), hDest, x, y, justify, color); return; }

	if (!m_pClientDE)	return;
	if (!hString)		return;

	if (m_nType == LGFT_BITMAP)
	{
		// LTNULL draws a bitmap glyph's own art, and a color fills its shape, as LT1's Draw and DrawSolid did.
		// So LTNULL is not resolved to white on this path, or every glyph would lose its art.
		const char *pStr = m_pClientDE->GetStringData(hString);
		if (!pStr) return;

		int nX = x;
		if (justify == LTF_JUSTIFY_CENTER)
			nX = x - GetTextExtents(hString).x / 2;
		else if (justify == LTF_JUSTIFY_RIGHT)
			nX = x - GetTextExtents(hString).x;

		if (DrawsSmooth(hDest))
		{
			if (!m_pSmooth)
				m_pSmooth = new CLT2SmoothFont;
			if (m_pSmooth->Draw(m_pClientDE, m_hFontSurface, m_pOffsets, m_pWidths,
			                    LT2SpaceAdvance(m_nFontHeight), pStr, nX, y, color, m_pSmoothClip))
				return;
		}

		for (int i = 0; pStr[i]; ++i)
		{
			int g = LT2GlyphIndex((unsigned char)pStr[i]);

			if (g == kGlyphNone)
				continue;

			if (g == kGlyphSpace)
			{
				nX += LT2SpaceAdvance(m_nFontHeight);
				continue;
			}

			// A glyph's source rectangle runs from its own cut point to the next one
			LTRect rcSrc;
			rcSrc.left   = (int)m_pOffsets[g];
			rcSrc.top    = 0;
			rcSrc.right  = (int)m_pOffsets[g + 1];
			rcSrc.bottom = m_nFontHeight;

			if (color == LTNULL)
			{
				m_pClientDE->DrawSurfaceToSurfaceTransparent(
					hDest, m_hFontSurface, &rcSrc, nX, y, m_hTransColor);
			}
			else
			{
				// Through the tinted sheet, so a colored glyph is a plain transparent blit
				HSURFACE hSheet = TintedSheet(color);
				if (hSheet)
					m_pClientDE->DrawSurfaceToSurfaceTransparent(
						hDest, hSheet, &rcSrc, nX, y, TintKey(color));
				else
					m_pClientDE->DrawSurfaceSolidColor(
						hDest, m_hFontSurface, &rcSrc, nX, y, m_hTransColor, color);
			}

			// Advance by the width, which can differ from the rectangle's width
			nX += (int)m_pWidths[g];
		}

		return;
	}

	// LTNULL is the font's own color, which for an engine font is white.
	if (color == LTNULL)
		color = SETRGB(255, 255, 255);

	if (m_hFont)
	{
		uint32	nSurfWidth  = 0;
		uint32	nSurfHeight = 0;

		m_pClientDE->GetSurfaceDims(hDest, &nSurfWidth, &nSurfHeight);

		if (justify == LTF_JUSTIFY_CENTER)
		{
			x -= GetTextExtents(hString).x / 2;
		}
		else if (justify == LTF_JUSTIFY_RIGHT)
		{
			x -= GetTextExtents(hString).x;
		}

		LTRect rect;
		rect.left	= x;
		rect.top	= y;
		rect.right	= (int)nSurfWidth  - 1;
		rect.bottom	= (int)nSurfHeight - 1;

		m_pClientDE->DrawStringToSurface(hDest, m_hFont, hString, &rect, color,
										 m_pClientDE->SetupColor1(0.0f, 0.0f, 0.0f, LTFALSE));
	}
}

/*
    The same call for a plain string, over a temporary HSTRING freed here.
*/
void CLTGUIFont::Draw(char *szString, HSURFACE hDest, int x, int y,
                      int justify, HLTCOLOR color)
{
    if (m_bLithFont) { LT2_5Draw(szString, hDest, x, y, justify, color); return; }

    if (!m_pClientDE || !szString)
        return;

    HSTRING hString = m_pClientDE->CreateString(szString);
    if (!hString)
        return;

    Draw(hString, hDest, x, y, justify, color);
    m_pClientDE->FreeString(hString);
}

/*
    The layout is LithFont's: '\n' always ends a line, width wrapping breaks back to the last space,
    a line with no space is never split, and a width of 0 turns wrapping off.
    The width is used as given, and measuring and drawing share one routine, so they agree.
    A space still advances by LT2SpaceAdvance, through CharAdvance, so menus keep their spacing.
*/

/*
    How far one character moves the pen: Draw's own advances for a bitmap font.
    For an engine font, each character is measured alone and cached, which approximates
    LithSystemFont's measure of a whole line.
*/
int CLTGUIFont::CharAdvance(unsigned char c, int *pCache)
{
	if (m_nType == LGFT_BITMAP)
	{
		int g = LT2GlyphIndex(c);
		if (g == kGlyphNone)  return 0;
		if (g == kGlyphSpace) return LT2SpaceAdvance(m_nFontHeight);
		return (int)m_pWidths[g];
	}

	if (c < 0x20 || !m_hFont)
		return 0;

	if (pCache[c] < 0)
	{
		char sz[2] = { (char)c, '\0' };
		int w = 0, h = 0;
		HSTRING hStr = m_pClientDE->CreateString(sz);
		if (hStr)
		{
			m_pClientDE->GetStringDimensions(m_hFont, hStr, &w, &h);
			m_pClientDE->FreeString(hStr);
		}
		pCache[c] = w;
	}
	return pCache[c];
}

/*
    LithBitmapFont::SetFormatData, over CharAdvance. Fills pLines with byte ranges [nStart, nEnd)
    and widths and returns the count. A range includes the '\n' or space that ended it, and a
    space break doesn't count the space's width. A trailing run with no width is not a line.
    Lines past kMaxFormatLines are dropped.
*/
int CLTGUIFont::LayoutFormat(const char *pStr, int nFormatWidth, FormatLine *pLines)
{
	if (!pStr)
		return 0;

	int aCache[256];
	for (int k = 0; k < 256; ++k)
		aCache[k] = -1;

	int nLines = 0;
	int nWidth = 0, nLineStart = 0, nLastSpace = 0, nWidthAtLastSpace = 0;
	int i = 0;

	while (pStr[i])
	{
		const unsigned char c = (unsigned char)pStr[i];

		if (c == '\n')
		{
			++i;
			if (nLines >= kMaxFormatLines)
				return nLines;
			pLines[nLines].nStart = nLineStart;
			pLines[nLines].nEnd   = i;
			pLines[nLines].nWidth = nWidth;
			++nLines;
			nLineStart = i;
			nWidth = nLastSpace = nWidthAtLastSpace = 0;
			continue;
		}

		if (c == ' ')
		{
			nLastSpace        = i + 1;
			nWidthAtLastSpace = nWidth;
		}

		nWidth += CharAdvance(c, aCache);

		// Strictly wider, as LT2 compares
		if (nFormatWidth > 0 && nWidth > nFormatWidth && nLastSpace != 0)
		{
			if (nLines >= kMaxFormatLines)
				return nLines;
			pLines[nLines].nStart = nLineStart;
			pLines[nLines].nEnd   = nLastSpace;
			pLines[nLines].nWidth = nWidthAtLastSpace;
			++nLines;
			i = nLineStart = nLastSpace;
			nWidth = nLastSpace = nWidthAtLastSpace = 0;
			continue;
		}

		++i;
	}

	if (nWidth && nLines < kMaxFormatLines)
	{
		pLines[nLines].nStart = nLineStart;
		pLines[nLines].nEnd   = i;
		pLines[nLines].nWidth = nWidth;
		++nLines;
	}

	return nLines;
}

/*
    One Draw per line of the layout, leaving out control bytes, which an engine font would draw as boxes.
    The pitch is GetHeight(), and justification is per line, as LT2 does it.
    A line is skipped only when it lies wholly off the destination surface, LT2's ClipFont rule
    without LTF_USE_CLIPRECT_*; rcClip is not read, because LT2 reads it only under those flags.
*/
void CLTGUIFont::DrawLines(const char *pStr, const FormatLine *pLines, int nLines,
                           HSURFACE hDest, int x, int y, int nJustify,
                           HLTCOLOR color)
{
	const int nPitch = GetHeight();
	char szStack[512];

	// A surface that reports no size is not culled against
	uint32 nSurfW = 0, nSurfH = 0;
	m_pClientDE->GetSurfaceDims(hDest, &nSurfW, &nSurfH);
	const bool bCull = (nSurfW != 0 && nSurfH != 0);

	for (int k = 0; k < nLines; ++k)
	{
		const int nY = y + k * nPitch;

		int nX = x;
		if (nJustify == LTF_JUSTIFY_CENTER)
			nX = x - pLines[k].nWidth / 2;
		else if (nJustify == LTF_JUSTIFY_RIGHT)
			nX = x - pLines[k].nWidth;

		if (bCull && (nY + nPitch <= 0 || nY >= (int)nSurfH ||
		              nX + pLines[k].nWidth <= 0 || nX >= (int)nSurfW))
			continue;

		const int nLen = pLines[k].nEnd - pLines[k].nStart;
		char *pBuf = (nLen < (int)sizeof(szStack)) ? szStack : new char[nLen + 1];

		int n = 0;
		for (int j = 0; j < nLen; ++j)
		{
			const unsigned char c = (unsigned char)pStr[pLines[k].nStart + j];
			if (c >= 0x20)
				pBuf[n++] = (char)c;
		}
		pBuf[n] = '\0';

		if (n > 0)
		{
			HSTRING hLine = m_pClientDE->CreateString(pBuf);
			if (hLine)
			{
				Draw(hLine, hDest, nX, nY, LTF_JUSTIFY_LEFT, color);
				m_pClientDE->FreeString(hLine);
			}
		}

		if (pBuf != szStack)
			delete [] pBuf;
	}
}

void CLTGUIFont::DrawFormat(HSTRING hString, HSURFACE hDest, int x, int y,
                            int nWidth, HLTCOLOR color)
{
    if (m_bLithFont) { LT2_5DrawFormat(LT2_5StringData(hString), hDest, x, y, nWidth, color); return; }

    // A smooth draw takes LTNULL as black
    if (color == LTNULL && !DrawsSmooth(hDest))
        color = SETRGB(255, 255, 255);

	if (!m_pClientDE)	return;
	if (!hString)		return;

	// Either kind of font will do, because CharAdvance, GetHeight and Draw handle both.
	// Only the handle that must exist differs.
	if (m_nType == LGFT_BITMAP)
	{
		if (!m_hFontSurface) return;
	}
	else if (!m_hFont)
	{
		return;
	}

	const char *pStr = m_pClientDE->GetStringData(hString);
	if (!pStr) return;

	FormatLine aLines[kMaxFormatLines];
	const int nLines = LayoutFormat(pStr, nWidth, aLines);

	DrawLines(pStr, aLines, nLines, hDest, x, y, LTF_JUSTIFY_LEFT, color);
}

//////////////////////////////////////////////////////////////////////
// Measurement
//////////////////////////////////////////////////////////////////////

LTIntPt CLTGUIFont::GetTextExtents(HSTRING hString)
{
	if (m_bLithFont) return LT2_5GetTextExtents(LT2_5StringData(hString));

	LTIntPt	result;
	result.x = 0;
	result.y = 0;

	if (!m_pClientDE)	return result;
	if (!hString)		return result;

	if (m_nType == LGFT_BITMAP)
	{
		const char *pStr = m_pClientDE->GetStringData(hString);
		if (!pStr) return result;

		int nWidth = 0;
		for (int i = 0; pStr[i]; ++i)
		{
			int g = LT2GlyphIndex((unsigned char)pStr[i]);
			if (g == kGlyphNone)  continue;
			if (g == kGlyphSpace) { nWidth += LT2SpaceAdvance(m_nFontHeight); continue; }
			nWidth += (int)m_pWidths[g];
		}

		result.x = nWidth;
		result.y = m_nFontHeight;
		return result;
	}

	if (m_hFont)
	{
		m_pClientDE->GetStringDimensions(m_hFont, hString, &result.x, &result.y);
	}

	return result;
}

LTIntPt CLTGUIFont::GetTextExtentsFormat(HSTRING hString, int nWidth)
{
	if (m_bLithFont) return LT2_5GetTextExtentsFormat(LT2_5StringData(hString), nWidth);

	LTIntPt	result;
	result.x = 0;
	result.y = 0;

	if (!m_pClientDE)	return result;
	if (!hString)		return result;

	// As in DrawFormat, only the handle differs
	if (m_nType == LGFT_BITMAP)
	{
		if (!m_hFontSurface) return result;
	}
	else if (!m_hFont)
	{
		return result;
	}

	const char *pStr = m_pClientDE->GetStringData(hString);
	if (!pStr) return result;

	FormatLine aLines[kMaxFormatLines];
	const int nLines = LayoutFormat(pStr, nWidth, aLines);

	for (int k = 0; k < nLines; ++k)
	{
		if (aLines[k].nWidth > result.x)
			result.x = aLines[k].nWidth;
	}

	// LT2 answers 0 for a string with no lines; this answers one line,
	// so an empty string keeps the height its callers have always had.
	result.y = ((nLines > 0) ? nLines : 1) * GetHeight();

	return result;
}

int CLTGUIFont::GetHeight()
{
	if (m_bLithFont) return LT2_5GetHeight();

	// A bitmap font needs its real height, because folders and the word wrap step down by it per line.
	if (m_nType == LGFT_BITMAP)
		return m_hFontSurface ? m_nFontHeight : 0;

	if (m_hFont)
		return m_nFontHeight;

	return 0;
}


//////////////////////////////////////////////////////////////////////
// The char* overloads
//////////////////////////////////////////////////////////////////////

/*
    LT2 declares an HSTRING and a char* form of each of these; each char* one wraps the
    HSTRING one over a temporary, freed here.
*/

void CLTGUIFont::DrawFormat(char *szString, HSURFACE hDest, int x, int y,
                            int nWidth, HLTCOLOR color)
{
    if (m_bLithFont) { LT2_5DrawFormat(szString, hDest, x, y, nWidth, color); return; }

    if (!m_pClientDE || !szString)
        return;

    HSTRING hString = m_pClientDE->CreateString(szString);
    if (!hString)
        return;

    DrawFormat(hString, hDest, x, y, nWidth, color);
    m_pClientDE->FreeString(hString);
}


LTIntPt CLTGUIFont::GetTextExtents(char *szString)
{
    if (m_bLithFont) return LT2_5GetTextExtents(szString);

    LTIntPt result;
    result.x = 0;
    result.y = 0;

    if (!m_pClientDE || !szString)
        return result;

    HSTRING hString = m_pClientDE->CreateString(szString);
    if (!hString)
        return result;

    result = GetTextExtents(hString);
    m_pClientDE->FreeString(hString);
    return result;
}


LTIntPt CLTGUIFont::GetTextExtentsFormat(char *szString, int nWidth)
{
    if (m_bLithFont) return LT2_5GetTextExtentsFormat(szString, nWidth);

    LTIntPt result;
    result.x = 0;
    result.y = 0;

    if (!m_pClientDE || !szString)
        return result;

    HSTRING hString = m_pClientDE->CreateString(szString);
    if (!hString)
        return result;

    result = GetTextExtentsFormat(hString, nWidth);
    m_pClientDE->FreeString(hString);
    return result;
}


//////////////////////////////////////////////////////////////////////
// Queries
//////////////////////////////////////////////////////////////////////

/*
    What the create struct asked for. Chroma keying applies only to a bitmap font.
*/
LTBOOL CLTGUIFont::IsChromaKeyed()
{
    if (m_bLithFont) return LT2_5IsChromaKeyed();

    return m_bChromaKey;
}

//! True for an engine font
LTBOOL CLTGUIFont::IsSystemFont()
{
    if (m_bLithFont) return LT2_5IsSystemFont();

    return (m_nType == LGFT_ENGINE) ? LTTRUE : LTFALSE;
}


//////////////////////////////////////////////////////////////////////
// The LITHFONTDRAWDATA path
//////////////////////////////////////////////////////////////////////

/*
    LithFont's draw. Implemented: the layout (LTF_DRAW_FORMATTED adds width wrapping), LTF_DRAW_SOLID,
    LTF_USE_OFFSETS, byJustify, and LTF_EXTRA_LOCKLAST, which LT2 does two ways: with LTF_DRAW_TIMED the
    last line sits nNumWaitLines - 1 lines below the cursor, and without it the block's bottom is at the cursor.
    Not implemented: the timed family, so typed text appears at once; the clip rect flags; letter and line
    spacing, fAlpha and LTF_EXTRA_NEWLINE_UP.
    The save data reads finished, because CMissionText's typing and scroll sounds stop only on that state.
*/
void CLTGUIFont::Draw(HSTRING hString, HSURFACE hDest, LITHFONTDRAWDATA *lfDD,
                      int x, int y, LITHFONTSAVEDATA *lfSD)
{
	if (m_bLithFont) { LT2_5Draw(LT2_5StringData(hString), hDest, lfDD, x, y, lfSD); return; }

	if (!m_pClientDE)	return;
	if (!hString)		return;
	if (!lfDD)			return;

	// Either kind of font will do, because CharAdvance, GetHeight and Draw handle both.
	// Only the handle that must exist differs.
	if (m_nType == LGFT_BITMAP)
	{
		if (!m_hFontSurface) return;
	}
	else if (!m_hFont)
	{
		return;
	}


	// Only a solid draw carries a color; anything else is white, as the plain Draw does
	HLTCOLOR color = SETRGB(255, 255, 255);

	if (lfDD->dwFlags & LTF_DRAW_SOLID)
		color = lfDD->hColor;

	int nX = x;
	int nY = y;

	if (lfDD->dwFlags & LTF_USE_OFFSETS)
	{
		nX += lfDD->nXOffset;
		nY += lfDD->nYOffset;
	}

	const char *pStr = m_pClientDE->GetStringData(hString);
	if (pStr)
	{
		const int nFormatWidth =
			(lfDD->dwFlags & LTF_DRAW_FORMATTED) ? (int)lfDD->dwFormatWidth : 0;

		FormatLine aLines[kMaxFormatLines];
		const int nLines = LayoutFormat(pStr, nFormatWidth, aLines);

		int nFirstY = nY;

		if (lfDD->dwFlags & LTF_EXTRA_LOCKLAST)
		{
			if (lfDD->dwFlags & LTF_DRAW_TIMED)
			{
				// Draw_Method_Timed.  SetDrawData forces a wait of 0 up to 1.
				const int nWait = (lfDD->nNumWaitLines > 0) ? (int)lfDD->nNumWaitLines : 1;
				if (nLines >= nWait)
					nFirstY = nY - (nLines - nWait) * GetHeight();
			}
			else
			{
				// Draw_Method_Normal: no nNumWaitLines term at all.
				nFirstY = nY - nLines * GetHeight();
			}
		}

		int nJustify = (int)lfDD->byJustify;
		if (nJustify != LTF_JUSTIFY_CENTER && nJustify != LTF_JUSTIFY_RIGHT)
			nJustify = LTF_JUSTIFY_LEFT;

		DrawLines(pStr, aLines, nLines, hDest, nX, nFirstY, nJustify, color);
	}

	if (lfSD)
	{
		lfSD->byLastState     = LTF_STATE_DRAW_FINISHED;
		lfSD->fStartDrawTime  = 0.0f;
		lfSD->fTotalDrawTime  = 0.0f;
	}
}


/*
    The char* form over a temporary, freed here.
*/
void CLTGUIFont::Draw(char *szString, HSURFACE hDest, LITHFONTDRAWDATA *lfDD,
                      int x, int y, LITHFONTSAVEDATA *lfSD)
{
	if (m_bLithFont) { LT2_5Draw(szString, hDest, lfDD, x, y, lfSD); return; }

	if (!m_pClientDE || !szString)
		return;

	HSTRING hString = m_pClientDE->CreateString(szString);
	if (!hString)
		return;

	Draw(hString, hDest, lfDD, x, y, lfSD);
	m_pClientDE->FreeString(hString);
}
