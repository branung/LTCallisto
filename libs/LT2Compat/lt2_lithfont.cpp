// ---------------------------------------------------------------------------
// lt2_lithfont.cpp: LT 2.5's LithFont family (LithFont, LithBitmapFont,
// LithSystemFont, LithCursor and their Create and Free functions), and
// LT 2.5's CLTGUIFont over it, for AVP2's client shell, on Jupiter.
//
// The class declarations are LT2's own, reached through lt2/LithFontMgr.h.
// Where this differs from LT2:
//   - FontData.fnt is read through the engine and never written.
//   - Bounds LT2 did not check are checked, past anything shipped content reaches.
//   - A font whose Init fails is destroyed through its own type, so nothing leaks.
//   - The HSTRING forms copy the string before an index truncates it, because
//     Jupiter's GetStringData hands out const char*.
// ---------------------------------------------------------------------------

#ifndef _LITHTECH2
#define _LITHTECH2      // LT2's own build define for this library
#endif

#include "lt2_client.h"
#include "lt2/LithFontMgr.h"
#include "LTGUIFont.h"
#include "lt2_fontmetrics.h"

#include <string.h>
#include <mutex>
#include <string>
#include <unordered_map>

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

static char s_szLT2Empty[1] = { '\0' };     // LT2's m_szString = "" (ctor)

// strcpy into a fixed buffer, bounded
static void LT2CopyName(char *pDest, uint32 nSize, const char *pSrc)
{
    uint32 i = 0;
    for (; pSrc && pSrc[i] && i + 1 < nSize; ++i)
        pDest[i] = pSrc[i];
    pDest[i] = '\0';
}

// _strupr, one byte per character, as AVP2's English build ran
static void LT2Upper(char *p)
{
    for (; p && *p; ++p)
        if (*p >= 'a' && *p <= 'z')
            *p = (char)(*p - 'a' + 'A');
}

// _mbsninc as a walk of one byte per character: n bytes on, stopping at the terminator.
static char *LT2Ninc(char *p, uint32 n)
{
    while (n-- && *p)
        ++p;
    return p;
}

// VC6's (uint32)/(int) of a float: truncate to 64 bits and keep the low 32.
// So a NaN or an infinity answers 0 and a negative value wraps, as LT2's timed method saw them.
static uint32 LT2Ftol32(double v)
{
    if (!(v > -9.2e18 && v < 9.2e18))
        return 0;
    return (uint32)(long long)v;
}

// byJustify as both draw methods switch on it: anything but RIGHT and CENTER is drawn left.
static int LT2JustifyX(uint8 byJustify, int nX, uint32 nWidth)
{
    if (byJustify == LTF_JUSTIFY_RIGHT)  return nX - (int)nWidth;
    if (byJustify == LTF_JUSTIFY_CENTER) return nX - (int)(nWidth / 2);
    return nX;
}

// ---------------------------------------------------------------------------
// LT2PrevString: the format cache's key, AVP2's rule over NOLF's field
// ---------------------------------------------------------------------------
/*
    LT 2.5's SetDrawData skips the layout when !bForceFormat and the previous string is not empty
    and has the same contents, and stores the string only when !bForceFormat. Timed draws advance
    only while that cache holds, and AVP2 rewrites messages in place, so the key must be contents.

    szPrevString points at a copy owned here, registered under the address of its save data, and
    is read only when it is that struct's own copy. Anything else is no previous string, which covers
    a memset struct, an LTNULL assignment, and a struct that moved.
    One copy is kept per save data address, freed on a new layout or Free. The map is never destroyed,
    so static destruction still finds it, and it is locked because AVP2's loading screen draws from its own thread.
*/
namespace
{
    struct LT2PrevStringCopy { char *pBuf; size_t nCap; };
    typedef std::unordered_map<const LITHFONTSAVEDATA*, LT2PrevStringCopy> LT2PrevStringMap;

    LT2PrevStringMap &LT2PrevStrings()
    {
        static LT2PrevStringMap *s_pMap = new LT2PrevStringMap;
        return *s_pMap;
    }

    std::mutex &LT2PrevStringLock()
    {
        static std::mutex *s_pLock = new std::mutex;
        return *s_pLock;
    }
}

// GetLength() != 0 && Compare(sz) == 0
static bool LT2PrevStringMatches(const LITHFONTSAVEDATA *lfSD, const char *sz)
{
    if (!lfSD->szPrevString)
        return false;
    std::lock_guard<std::mutex> lock(LT2PrevStringLock());
    LT2PrevStringMap::const_iterator it = LT2PrevStrings().find(lfSD);
    if (it == LT2PrevStrings().end() || it->second.pBuf != lfSD->szPrevString)
        return false;
    return lfSD->szPrevString[0] != '\0' && strcmp(lfSD->szPrevString, sz) == 0;
}

// CString::CopyString
static void LT2PrevStringSet(LITHFONTSAVEDATA *lfSD, const char *sz)
{
    std::lock_guard<std::mutex> lock(LT2PrevStringLock());
    LT2PrevStringCopy &copy = LT2PrevStrings()[lfSD];
    const size_t n = strlen(sz) + 1;
    if (copy.nCap < n)
    {
        delete [] copy.pBuf;
        copy.pBuf = new char[n];
        copy.nCap = n;
    }
    memcpy(copy.pBuf, sz, n);
    lfSD->szPrevString = copy.pBuf;
}

// CString::ShrinkBuffer(0), which every Free calls on the save data it owns
static void LT2PrevStringFree(LITHFONTSAVEDATA *lfSD)
{
    std::lock_guard<std::mutex> lock(LT2PrevStringLock());
    LT2PrevStringMap::iterator it = LT2PrevStrings().find(lfSD);
    if (it != LT2PrevStrings().end())
    {
        delete [] it->second.pBuf;
        LT2PrevStrings().erase(it);
    }
    lfSD->szPrevString = LTNULL;
}

// ---------------------------------------------------------------------------
// The timed method's clock, shared by both fonts
// ---------------------------------------------------------------------------
/*
    Both fonts' timed blocks share this arithmetic. Sums are doubles, as on LT2's x87 stack, and the
    elapsed time is stored to a float first. Counts are unsigned, so a string of one line under
    LTF_TIMED_SCROLL with nNumWaitLines 2 never finishes; that is LT 2.5's arithmetic and is kept.
*/

// SetFormatData's tail under LTF_DRAW_TIMED, for both fonts
static void LT2SetTimes(ILTClient *pClient, uint32 dwFlags, const LITHFONTDRAWDATA *lfDD,
                        LITHFONTSAVEDATA *lfSD, LITHFONTFORMATDATA *lfFD, uint32 nWaitLines)
{
    lfSD->fStartDrawTime = pClient->GetTime();

    double fTotal = 0.0;
    if (dwFlags & LTF_TIMED_LETTERS)
        fTotal += (double)lfFD->nNumChars * lfDD->fLetterDelay;
    if (dwFlags & LTF_TIMED_LINES)
        fTotal += (double)(uint32)(lfFD->nNumLines - 1) * lfDD->fLineDelay;
    if (dwFlags & LTF_TIMED_SCROLL)
        fTotal += (double)(uint32)(lfFD->nNumLines - nWaitLines) * lfDD->fLineScrollTime;
    lfSD->fTotalDrawTime = (LTFLOAT)fTotal;

    for (uint32 i = 0; i < lfFD->nNumLines; ++i)
        lfFD->pTimes[i] = (LTFLOAT)((double)(lfFD->pIndex[i + 1] - lfFD->pIndex[i]) * lfDD->fLetterDelay);
}

// One line's share of the clock: its letters, its pause, and its scroll from line nWaitLines - 1 on.
static double LT2LineCost(uint32 dwFlags, const LITHFONTDRAWDATA *lfDD,
                          const LITHFONTFORMATDATA *lfFD, uint32 i, uint32 nWaitLines)
{
    double t = 0.0;
    if (dwFlags & LTF_TIMED_LETTERS) t += lfFD->pTimes[i];
    if (dwFlags & LTF_TIMED_LINES)   t += lfDD->fLineDelay;
    if ((dwFlags & LTF_TIMED_SCROLL) && i >= nWaitLines - 1)
        t += lfDD->fLineScrollTime;
    return t;
}

struct LT2TimedFrame
{
    float   fElapsed;   // now - fStartDrawTime
    int     nCurLine;   // lines on screen; nCurLine - 1 is being typed
    double  fLineTime;  // clock at which line nCurLine - 1 began
};

static LT2TimedFrame LT2TimedNow(ILTClient *pClient, uint32 dwFlags, const LITHFONTDRAWDATA *lfDD,
                                 const LITHFONTSAVEDATA *lfSD, const LITHFONTFORMATDATA *lfFD,
                                 uint32 nWaitLines)
{
    LT2TimedFrame f;
    f.fElapsed = pClient->GetTime() - lfSD->fStartDrawTime;
    f.nCurLine = (int)lfFD->nNumLines;

    double t = 0.0;
    for (uint32 i = 0; i < lfFD->nNumLines; ++i)
    {
        t += LT2LineCost(dwFlags, lfDD, lfFD, i, nWaitLines);
        if (t > f.fElapsed) { f.nCurLine = (int)i + 1; break; }
    }

    f.fLineTime = 0.0;
    for (int i = 1; i < f.nCurLine; ++i)
        f.fLineTime += LT2LineCost(dwFlags, lfDD, lfFD, (uint32)(i - 1), nWaitLines);
    return f;
}

// How far LTF_EXTRA_LOCKLAST lifts the block on the timed path: pitch * (nShow - nWait),
// plus the fraction of a pitch the scroll has run.
static int LT2TimedLockShift(uint32 dwFlags, const LITHFONTDRAWDATA *lfDD,
                             const LITHFONTFORMATDATA *lfFD, const LT2TimedFrame &f,
                             uint32 nWaitLines, int nPitch)
{
    if (!(dwFlags & LTF_EXTRA_LOCKLAST) || (uint32)f.nCurLine < nWaitLines)
        return 0;

    double fScroll = 0.0;
    if ((dwFlags & LTF_TIMED_SCROLL) && lfDD->fLineScrollTime > 0.0f &&
        f.nCurLine != (int)lfFD->nNumLines)
    {
        double u = f.fElapsed - f.fLineTime - lfFD->pTimes[f.nCurLine - 1] - lfDD->fLineDelay;
        if (u > 0.0)
        {
            u /= lfDD->fLineScrollTime;
            if (u > 1.0) u = 1.0;
            fScroll = u * nPitch;
        }
    }
    return (f.nCurLine - (int)nWaitLines) * nPitch + (int)LT2Ftol32(fScroll);
}

// The state byte: finished once the budget is spent, else by where the clock is in the current line.
static uint8 LT2TimedState(const LITHFONTDRAWDATA *lfDD, const LITHFONTSAVEDATA *lfSD,
                           const LITHFONTFORMATDATA *lfFD, const LT2TimedFrame &f)
{
    if (f.fElapsed >= lfSD->fTotalDrawTime)
        return LTF_STATE_DRAW_FINISHED;

    // A string with no lines draws nothing, so its letter time is 0.
    const double fLetters = (f.nCurLine > 0) ? lfFD->pTimes[f.nCurLine - 1] : 0.0;
    const double tLine = f.fElapsed - f.fLineTime;

    if (lfDD->fLineScrollTime != 0.0f && tLine > fLetters + lfDD->fLineDelay)
        return LTF_STATE_DRAW_SCROLLING;
    if (lfDD->fLineDelay != 0.0f && tLine > fLetters)
        return LTF_STATE_DRAW_LINE_DELAY;
    return LTF_STATE_DRAW_UPDATING;
}

// The partially typed line's letter count, truncated, so a letter appears once its whole delay has passed.
static uint32 LT2TimedLetters(const LT2TimedFrame &f, float fLineLetters, uint32 nLen)
{
    return LT2Ftol32((f.fElapsed - f.fLineTime) / fLineLetters * (double)nLen);
}

// ---------------------------------------------------------------------------
// LithFont
// ---------------------------------------------------------------------------

LithFont::LithFont()
{
    m_pClient = LTNULL;
    memset(m_szRefName, 0, sizeof(m_szRefName));
    m_nHeight = 0;
}

// Not virtual in LT2; runs LithFont::Free and nothing else
LithFont::~LithFont()
{
    LithFont::Free();
}

// The reference name is szRefName, else the bitmap's file name, else the face name, uppercased.
LTBOOL LithFont::Init(ILTClient *pClient, LITHFONTCREATESTRUCT *lfCS)
{
    if (!pClient || !lfCS)
        return LTFALSE;

    if (lfCS->szRefName)
        LT2CopyName(m_szRefName, sizeof(m_szRefName), lfCS->szRefName);
    else if (lfCS->szFontBitmap)
        GetFilename(lfCS->szFontBitmap, m_szRefName);
    else
        LT2CopyName(m_szRefName, sizeof(m_szRefName), lfCS->szFontName);

    LT2Upper(m_szRefName);
    m_pClient = pClient;
    return LTTRUE;
}

void LithFont::Free()
{
    m_pClient = LTNULL;
}

void LithFont::Draw(HSURFACE pDest, HSTRING szString, LITHFONTDRAWDATA *lfDD, int nX, int nY,
                    LITHFONTSAVEDATA *lfSD)
{
    if (!szString || !m_pClient)
        return;
    Draw(pDest, (char *)m_pClient->GetStringData(szString), lfDD, nX, nY, lfSD);
}

void LithFont::GetTextExtents(HSTRING szString, LITHFONTDRAWDATA *lfDD, uint32 &x, uint32 &y,
                              int index)
{
    if (!szString || !m_pClient)
        return;
    const char *pStr = m_pClient->GetStringData(szString);
    if (index < 0)
    {
        GetTextExtents((char *)pStr, lfDD, x, y, index);
        return;
    }
    std::string sCopy(pStr ? pStr : "");    // see the header: not the engine's buffer
    GetTextExtents(&sCopy[0], lfDD, x, y, index);
}

void LithFont::GetPositionFromIndex(HSTRING szString, LITHFONTDRAWDATA *lfDD, int index,
                                    uint32 &x, uint32 &y)
{
    if (!szString || !m_pClient)
        return;
    const char *pStr = m_pClient->GetStringData(szString);
    std::string sCopy(pStr ? pStr : "");
    GetPositionFromIndex(&sCopy[0], lfDD, index, x, y);
}

// The name after the last backslash, up to the first '.'
void LithFont::GetFilename(char *szFullPath, char *szName)
{
    const char *pStart = szFullPath;
    for (const char *p = strstr(pStart, "\\"); p; p = strstr(p + 1, "\\"))
        pStart = p + 1;

    int i = 0;
    for (; pStart[i] && pStart[i] != '.' && i < LTF_REF_NAME_SIZE - 1; ++i)
        szName[i] = pStart[i];
    szName[i] = '\0';
}

// ---------------------------------------------------------------------------
// LithBitmapFont
// ---------------------------------------------------------------------------

LithBitmapFont::LithBitmapFont()
{
    m_pFont           = LTNULL;
    m_nSurfWidth      = 0;
    m_nSurfHeight     = 0;
    m_nGroupFlags     = 0;
    m_nAvgWidth       = 0;
    m_hTransColor     = 0;      // also FindOffset's scan color when unkeyed
    m_bChromaKey      = LTFALSE;

    m_pDest           = LTNULL;
    m_nDestSurfWidth  = 0;
    m_nDestSurfHeight = 0;
    m_szString        = s_szLT2Empty;
    m_lfDD            = LTNULL;
    m_lfSD            = LTNULL;
    m_lfFD            = LTNULL;
    m_dwFlags         = 0;
    m_byJustify       = 0;
    m_nX              = 0;
    m_nY              = 0;
    m_nExtraLetterSpace = 0;
    m_nWaitLines      = 1;
}

LithBitmapFont::~LithBitmapFont()
{
    Free();
    LithFont::Free();
}

/*
    LithBitmapFont::Init: the surface, which must have group flags; the line pitch is the bitmap's height;
    the trans color is taken only for a font with a chroma key; then the cached metrics, else the scanned ones.
*/
LTBOOL LithBitmapFont::Init(ILTClient *pClient, LITHFONTCREATESTRUCT *lfCS)
{
    if (!LithFont::Init(pClient, lfCS))
        return LTFALSE;

    m_pFont = m_pClient->CreateSurfaceFromBitmap(lfCS->szFontBitmap);
    if (!m_pFont || !lfCS->nGroupFlags)
        return LTFALSE;

    m_pClient->GetSurfaceDims(m_pFont, &m_nSurfWidth, &m_nSurfHeight);
    m_nHeight = (int)m_nSurfHeight;
    m_rRect.Init(0, 0, 0, (int)m_nSurfHeight);

    LT2CopyName(m_lfOD.szRefName, sizeof(m_lfOD.szRefName), lfCS->szFontBitmap);
    LT2Upper(m_lfOD.szRefName);

    m_nGroupFlags = lfCS->nGroupFlags;
    if (lfCS->bChromaKey)
    {
        m_bChromaKey  = LTTRUE;
        m_hTransColor = lfCS->hTransColor;
    }

    if (!LoadOffsets())
    {
        if (!CalcOffsets(lfCS->nFixedPitch))
        {
            Free();
            return LTFALSE;
        }
        SaveOffsets();
    }

    CalcAvgWidth();
    return LTTRUE;
}

// 2.5's Free: only with a client, and it lets the client go
void LithBitmapFont::Free()
{
    if (!m_pClient)
        return;
    if (m_pFont)
    {
        m_pClient->DeleteSurface(m_pFont);
        m_pFont = LTNULL;
    }
    LT2PrevStringFree(&m_temp_lfSD);
    m_pClient = LTNULL;
}

void LithBitmapFont::Draw(HSURFACE pDest, char *szString, LITHFONTDRAWDATA *lfDD, int nX, int nY,
                          LITHFONTSAVEDATA *lfSD)
{
    if (!m_pClient || !pDest || !szString || !lfDD)
        return;

    SetDrawData(pDest, szString, lfDD, nX, nY, lfSD, -1);

    // The dispatch is on LTF_DRAW_TIMED alone
    if (m_dwFlags & LTF_DRAW_TIMED)
        Draw_Method_Timed();
    else
        Draw_Method_Normal();

    ClearDrawData();
}

/*
    SetDrawData with no destination and m_temp_lfSD, so it shares that cache with every Draw passing no save data.
    The widest line by (m_nHeight + nLineSpace) * nNumLines; an empty string is (0, 0).
*/
void LithBitmapFont::GetTextExtents(char *szString, LITHFONTDRAWDATA *lfDD, uint32 &x, uint32 &y,
                                    int index)
{
    if (!m_pClient || !szString || !lfDD)
        return;

    SetDrawData(LTNULL, szString, lfDD, 0, 0, LTNULL, index);

    y = (uint32)((m_lfDD->nLineSpace + m_nHeight) * (int)m_lfFD->nNumLines);
    x = 0;
    for (uint32 i = 0; i < m_lfFD->nNumLines; ++i)
        if (x < m_lfFD->pWidths[i])
            x = m_lfFD->pWidths[i];

    m_lfSD->byLastState = LTF_STATE_EXTENTS;
    ClearDrawData();
}

void LithBitmapFont::GetPositionFromIndex(char *szString, LITHFONTDRAWDATA *lfDD, int index,
                                          uint32 &x, uint32 &y)
{
    if (!m_pClient || !szString || !lfDD)
        return;

    GetTextExtents(szString, lfDD, x, y, index);
    if (y > 0)
        y -= (uint32)(lfDD->nLineSpace + m_nHeight);
}

uint8 LithBitmapFont::GetState(LITHFONTSAVEDATA *lfSD)
{
    return lfSD ? lfSD->byLastState : m_temp_lfSD.byLastState;
}

/*
    LithBitmapFont::SetDrawData, in order: an index truncates the caller's string; the draw state is latched;
    a wait of 0 or 1 is 1; the destination is measured for ClipFont; the offsets apply; then the format
    cache; then the font surface takes fAlpha on every call.
*/
void LithBitmapFont::SetDrawData(HSURFACE pDest, char *szString, LITHFONTDRAWDATA *lfDD, int nX,
                                 int nY, LITHFONTSAVEDATA *lfSD, int index)
{
    if (!m_pClient || !szString || !lfDD)
        return;

    m_pDest    = pDest;
    m_szString = szString;
    if (index >= 0 && index < (int)strlen(szString))
        szString[index] = '\0';

    m_lfDD      = lfDD;
    m_dwFlags   = lfDD->dwFlags;
    m_byJustify = lfDD->byJustify;
    m_nX        = nX;
    m_nY        = nY;
    m_lfSD      = lfSD ? lfSD : &m_temp_lfSD;
    m_nWaitLines = (lfDD->nNumWaitLines > 1) ? lfDD->nNumWaitLines : 1;

    m_nDestSurfWidth = m_nDestSurfHeight = 0;
    if (m_pDest)
        m_pClient->GetSurfaceDims(m_pDest, &m_nDestSurfWidth, &m_nDestSurfHeight);

    m_lfFD = &m_lfSD->lfFD;

    if (m_dwFlags & LTF_USE_OFFSETS)
    {
        m_nX += lfDD->nXOffset;
        m_nY += lfDD->nYOffset;
    }

    if (lfDD->bForceFormat || !LT2PrevStringMatches(m_lfSD, szString))
    {
        if (!lfDD->bForceFormat)
            LT2PrevStringSet(m_lfSD, szString);
        m_nExtraLetterSpace = lfDD->nLetterSpace;
        SetFormatData((m_dwFlags & LTF_DRAW_FORMATTED) ? lfDD->dwFormatWidth : 0);
    }

    if (m_pFont)
        m_pClient->SetSurfaceAlpha(m_pFont, lfDD->fAlpha);
}

void LithBitmapFont::ClearDrawData()
{
    m_szString = s_szLT2Empty;
    m_pDest = LTNULL;
    m_lfDD  = LTNULL;
    m_lfSD  = LTNULL;
    m_lfFD  = LTNULL;
}

LTBOOL LithBitmapFont::LoadOffsets()
{
    if (!m_pClient)
        return LTFALSE;
    return LT2FontMetrics_Load(m_pClient, m_lfOD.szRefName, m_nSurfWidth,
                               m_lfOD.pOffsets, m_lfOD.pWidths);
}

LTBOOL LithBitmapFont::CalcOffsets(uint8 nPitch)
{
    if (!m_pClient)
        return LTFALSE;
    return LT2FontMetrics_Calc(m_pClient, m_pFont, m_nGroupFlags, nPitch, m_hTransColor,
                               m_nSurfWidth, m_nSurfHeight, m_lfOD.pOffsets, m_lfOD.pWidths,
                               m_szRefName);
}

uint32 LithBitmapFont::FindOffset(uint32 nStartPos)
{
    return LT2FontMetrics_FindEdge(m_pClient, m_pFont, nStartPos, m_nGroupFlags, m_hTransColor,
                                   m_nSurfWidth, m_nSurfHeight);
}

// LT2 rewrites FontData.fnt here; the port keeps the scanned metrics in this object.
LTBOOL LithBitmapFont::SaveOffsets()
{
    return LTTRUE;
}

// The mean of the nonzero widths, truncated. A font with no glyphs, where LT2 divided by zero, gets 0.
LTBOOL LithBitmapFont::CalcAvgWidth()
{
    uint32 nTotal = 0, nCount = 0;
    for (uint32 i = 0; i < LTF_NUM_TOTAL_CHARS; ++i)
        if (m_lfOD.pWidths[i]) { nTotal += m_lfOD.pWidths[i]; ++nCount; }
    m_nAvgWidth = nCount ? nTotal / nCount : 0;
    return LTTRUE;
}

// What one byte advances the pen, on every metric path alike
static inline uint32 LT2BitmapAdvance(const uint32 *pWidths, uint32 nAvgWidth, int nExtra,
                                      unsigned char c)
{
    if (c == ' ')
        return nAvgWidth + nExtra;
    if (c >= 0x21 && c <= 0x7e)
        return pWidths[c - 0x21] + nExtra;
    return 0;
}

/*
    (0, 0) is the whole string, an index past the end answers 0, and under bIgnorLastSpace
    a space that ends the range is not charged.
*/
uint32 LithBitmapFont::GetStringLength(uint32 nIndex1, uint32 nIndex2, LTBOOL bIgnorLastSpace)
{
    if (!m_szString)
        return 0;

    const uint32 nLen = (uint32)strlen(m_szString);
    if (!nLen || nIndex1 > nLen || nIndex2 > nLen)
        return 0;
    if (nIndex1 == 0 && nIndex2 == 0)
        nIndex2 = nLen;

    uint32 nWidth = 0;
    for (; nIndex1 < nIndex2; ++nIndex1)
    {
        const unsigned char c = (unsigned char)m_szString[nIndex1];
        if (c == ' ' && bIgnorLastSpace && nIndex1 == nIndex2 - 1)
            continue;
        nWidth += LT2BitmapAdvance(m_lfOD.pWidths, m_nAvgWidth, m_nExtraLetterSpace, c);
    }
    return nWidth;
}

/*
    The single layout pass. pIndex[k] starts line k and pIndex[k+1] ends it. '\n' always breaks; a line
    strictly wider than a nonzero nFormatWidth breaks back to the last space, with the width before it,
    and the scan resumes after it. The 2.5 timed block follows (LT2SetTimes).
*/
void LithBitmapFont::SetFormatData(uint32 nFormatWidth)
{
    if (!m_lfFD)
        return;

    LITHFONTFORMATDATA *fd = m_lfFD;
    fd->nNumLines = 0;
    fd->pIndex[0] = 0;

    uint32 i = 0, nWidth = 0, nLastSpace = 0, nLastWidth = 0;
    while (m_szString[i] && fd->nNumLines < LTF_MAX_FORMAT_LINES - 1)
    {
        const unsigned char c = (unsigned char)m_szString[i];

        if (c == '\n')
        {
            ++i;
            fd->pIndex[fd->nNumLines + 1] = i;
            fd->pWidths[fd->nNumLines]    = nWidth;
            ++fd->nNumLines;
            nWidth = nLastSpace = nLastWidth = 0;
            continue;
        }
        if (c == ' ')
        {
            nLastWidth = nWidth;
            nLastSpace = i + 1;
        }
        nWidth += LT2BitmapAdvance(m_lfOD.pWidths, m_nAvgWidth, m_nExtraLetterSpace, c);

        if (nFormatWidth && nLastSpace && nWidth > nFormatWidth)
        {
            fd->pIndex[fd->nNumLines + 1] = nLastSpace;
            fd->pWidths[fd->nNumLines]    = nLastWidth;
            ++fd->nNumLines;
            i = nLastSpace;
            nWidth = nLastSpace = nLastWidth = 0;
            continue;
        }
        ++i;
    }

    if (nWidth && fd->nNumLines < LTF_MAX_FORMAT_LINES - 1)
    {
        fd->pIndex[fd->nNumLines + 1] = i;
        fd->pWidths[fd->nNumLines]    = nWidth;
        ++fd->nNumLines;
    }
    fd->nNumChars = fd->pIndex[fd->nNumLines];

    if (m_dwFlags & LTF_DRAW_TIMED)
        LT2SetTimes(m_pClient, m_dwFlags, m_lfDD, m_lfSD, fd, m_nWaitLines);
}

/*
    Per line, the source rows reset to the whole bitmap, ClipFont takes the line's box, and _Draw or _DrawSolid
    draws at its possibly clipped top. LTF_EXTRA_NEWLINE_UP negates the pitch; LTF_EXTRA_LOCKLAST lifts the
    block by pitch * nNumLines, one line higher than the timed rule.
*/
void LithBitmapFont::Draw_Method_Normal()
{
    if (!m_lfFD)
        return;

    int nPitch = m_lfDD->nLineSpace + m_nHeight;
    if (m_dwFlags & LTF_EXTRA_NEWLINE_UP)
        nPitch = -nPitch;
    if (m_dwFlags & LTF_EXTRA_LOCKLAST)
        m_nY -= (int)m_lfFD->nNumLines * nPitch;

    const bool bSolid = (m_dwFlags & LTF_DRAW_SOLID) != 0;
    for (uint32 i = 0; i < m_lfFD->nNumLines; ++i)
    {
        const uint32 nWidth = m_lfFD->pWidths[i];
        const int x = LT2JustifyX(m_byJustify, m_nX, nWidth);

        m_rRect.top    = 0;
        m_rRect.bottom = (int)m_nSurfHeight;
        LTRect rcDest(x, m_nY, x + (int)nWidth, m_nY + m_nHeight);
        if (ClipFont(rcDest))
        {
            if (bSolid) _DrawSolid(x, rcDest.top, m_lfFD->pIndex[i], m_lfFD->pIndex[i + 1]);
            else        _Draw     (x, rcDest.top, m_lfFD->pIndex[i], m_lfFD->pIndex[i + 1]);
        }
        m_nY += nPitch;
    }

    m_lfSD->byLastState = LTF_STATE_DRAW;
}

/*
    The timed method: the lines whose time has come, the line being typed drawn partially (LTF_TIMED_LETTERS
    only) and justified by its partial width, LOCKLAST's timed rule with the scroll fraction, and the state.
    The partial line's ClipFont box keeps the whole line's width, as LT2's does.
*/
void LithBitmapFont::Draw_Method_Timed()
{
    if (!m_lfFD || !m_lfDD)
        return;

    const LT2TimedFrame f = LT2TimedNow(m_pClient, m_dwFlags, m_lfDD, m_lfSD, m_lfFD, m_nWaitLines);

    int nPitch = m_lfDD->nLineSpace + m_nHeight;
    if (m_dwFlags & LTF_EXTRA_NEWLINE_UP)
        nPitch = -nPitch;
    m_nY -= LT2TimedLockShift(m_dwFlags, m_lfDD, m_lfFD, f, m_nWaitLines, nPitch);

    const bool bSolid = (m_dwFlags & LTF_DRAW_SOLID) != 0;
    for (int i = 0; i < f.nCurLine; ++i)
    {
        const uint32 nStart = m_lfFD->pIndex[i];
        const uint32 nEnd   = m_lfFD->pIndex[i + 1];
        const uint32 nWidth = m_lfFD->pWidths[i];
        uint32 nDrawEnd = nEnd;
        uint32 nJustifyWidth = nWidth;

        if ((m_dwFlags & LTF_TIMED_LETTERS) && i == f.nCurLine - 1 &&
            f.fElapsed < m_lfSD->fTotalDrawTime)
        {
            nDrawEnd = nStart + LT2TimedLetters(f, m_lfFD->pTimes[i], nEnd - nStart);
            if (nDrawEnd > nEnd)
                nDrawEnd = nEnd;
            nJustifyWidth = GetStringLength(nStart, nDrawEnd, nDrawEnd == nEnd);
        }

        const int x = LT2JustifyX(m_byJustify, m_nX, nJustifyWidth);
        m_rRect.top    = 0;
        m_rRect.bottom = (int)m_nSurfHeight;
        LTRect rcDest(x, m_nY, x + (int)nWidth, m_nY + m_nHeight);
        if (ClipFont(rcDest))
        {
            if (bSolid) _DrawSolid(x, rcDest.top, nStart, nDrawEnd);
            else        _Draw     (x, rcDest.top, nStart, nDrawEnd);
        }
        m_nY += nPitch;
    }

    m_lfSD->byLastState = LT2TimedState(m_lfDD, m_lfSD, m_lfFD, f);
}

/*
    One glyph per blit: the glyph's cut points by m_rRect's rows, which ClipFont may have trimmed.
    Fonts with a chroma key blit transparent, the rest opaque; a space advances m_nAvgWidth + nLetterSpace,
    and bytes outside '!'..'~' draw and advance nothing.
*/
/*
    LT2BitmapStopAtNul: the one place these loops differ from LT 2.5's.
    LT2's loops never test for the terminator, and its format cache can hand a draw a layout made for another
    string: AVP2's message box draws its "No" button with the quit question's layout every frame.
    Clamping each line to the string draws what retail shows and changes nothing for a layout that fits.
*/
void LithBitmapFont::_Draw(int nX, int nY, uint32 nIndex1, uint32 nIndex2)
{
    if (!m_pClient || !m_pDest || !m_pFont || !m_szString)
        return;

    // A stale layout's range is clamped to the string (LT2BitmapStopAtNul)
    const uint32 nLen = (uint32)strlen(m_szString);
    if (nIndex2 > nLen)
        nIndex2 = nLen;
    for (; nIndex1 < nIndex2; ++nIndex1)
    {
        const unsigned char c = (unsigned char)m_szString[nIndex1];
        if (c >= 0x21 && c <= 0x7e)
        {
            m_rRect.left  = (int)m_lfOD.pOffsets[c - 0x21];
            m_rRect.right = (int)m_lfOD.pOffsets[c - 0x21 + 1];
            if (m_bChromaKey)
                m_pClient->DrawSurfaceToSurfaceTransparent(m_pDest, m_pFont, &m_rRect, nX, nY,
                                                           m_hTransColor);
            else
                m_pClient->DrawSurfaceToSurface(m_pDest, m_pFont, &m_rRect, nX, nY);
        }
        nX += (int)LT2BitmapAdvance(m_lfOD.pWidths, m_nAvgWidth, m_nExtraLetterSpace, c);
    }
}

// The same, filling each glyph's nontransparent pixels with lfDD->hColor
void LithBitmapFont::_DrawSolid(int nX, int nY, uint32 nIndex1, uint32 nIndex2)
{
    if (!m_pClient || !m_pDest || !m_pFont || !m_szString)
        return;

    // A stale layout's range is clamped to the string (LT2BitmapStopAtNul)
    const uint32 nLen = (uint32)strlen(m_szString);
    if (nIndex2 > nLen)
        nIndex2 = nLen;
    for (; nIndex1 < nIndex2; ++nIndex1)
    {
        const unsigned char c = (unsigned char)m_szString[nIndex1];
        if (c >= 0x21 && c <= 0x7e)
        {
            m_rRect.left  = (int)m_lfOD.pOffsets[c - 0x21];
            m_rRect.right = (int)m_lfOD.pOffsets[c - 0x21 + 1];
            m_pClient->DrawSurfaceSolidColor(m_pDest, m_pFont, &m_rRect, nX, nY,
                                             m_hTransColor, m_lfDD->hColor);
        }
        nX += (int)LT2BitmapAdvance(m_lfOD.pWidths, m_nAvgWidth, m_nExtraLetterSpace, c);
    }
}

/*
    ClipFont. rcClip is read only under LTF_USE_CLIPRECT_Y/_X; otherwise a line wholly off the destination
    is dropped. LTF_USE_EXCLUSIVE_CLIP drops a line that leaves rcClip at all; without it a line is trimmed
    vertically. The bitmap font has no horizontal trim.
*/
LTBOOL LithBitmapFont::ClipFont(LTRect &rcFont)
{
    const LTRect &rc = m_lfDD->rcClip;

    if (m_dwFlags & LTF_USE_CLIPRECT_Y)
    {
        if (m_dwFlags & LTF_USE_EXCLUSIVE_CLIP)
        {
            if (rcFont.top < rc.top || rcFont.bottom > rc.bottom)
                return LTFALSE;
        }
        else
        {
            if (rcFont.top > rc.bottom || rcFont.bottom < rc.top)
                return LTFALSE;
            if (rcFont.top < rc.top)
            {
                m_rRect.top = rc.top - rcFont.top;
                rcFont.top  = rc.top;
            }
            if (rcFont.bottom > rc.bottom)
                m_rRect.bottom += rc.bottom - rcFont.bottom;
        }
    }
    else if (rcFont.bottom <= 0 || rcFont.top >= (int)m_nDestSurfHeight)
        return LTFALSE;

    if (m_dwFlags & LTF_USE_CLIPRECT_X)
    {
        if ((m_dwFlags & LTF_USE_EXCLUSIVE_CLIP) &&
            (rcFont.left < rc.left || rcFont.right > rc.right))
            return LTFALSE;
    }
    else if (rcFont.right <= 0 || rcFont.left >= (int)m_nDestSurfWidth)
        return LTFALSE;

    return LTTRUE;
}

// ---------------------------------------------------------------------------
// LithSystemFont
// ---------------------------------------------------------------------------
/*
    An engine font. Each candidate line is measured with GetStringDimensions, the layout is drawn white into
    one composite surface, and each line is copied out in one color, so a system font always draws solid,
    in m_hDefaultColor unless LTF_DRAW_SOLID names another.
*/

LithSystemFont::LithSystemFont()
{
    m_pFont           = LTNULL;
    m_hDefaultColor   = 0;
    m_pStringSurf     = LTNULL;

    m_pDest           = LTNULL;
    m_nDestSurfWidth  = 0;
    m_nDestSurfHeight = 0;
    m_szString        = s_szLT2Empty;
    m_lfDD            = LTNULL;
    m_lfSD            = LTNULL;
    m_lfFD            = LTNULL;
    m_dwFlags         = 0;
    m_byJustify       = 0;
    m_nX              = 0;
    m_nY              = 0;
    m_nExtraLetterSpace = 0;
    m_nWaitLines      = 1;
}

LithSystemFont::~LithSystemFont()
{
    Free();
    LithFont::Free();
}

// LithSystemFont::Init: CreateFont from the struct; the pitch is the requested height,
// and 2.5 keeps hDefaultColor.
LTBOOL LithSystemFont::Init(ILTClient *pClient, LITHFONTCREATESTRUCT *lfCS)
{
    if (!LithFont::Init(pClient, lfCS))
        return LTFALSE;

    m_pFont = m_pClient->CreateFont(lfCS->szFontName, lfCS->nWidth, lfCS->nHeight,
                                    lfCS->bItalic != LTFALSE, lfCS->bUnderline != LTFALSE,
                                    lfCS->bBold != LTFALSE);
    if (!m_pFont)
        return LTFALSE;

    m_nHeight       = lfCS->nHeight;
    m_hDefaultColor = lfCS->hDefaultColor;
    return LTTRUE;
}

// 2.5's Free: only with a client, which it then lets go
void LithSystemFont::Free()
{
    if (!m_pClient)
        return;
    if (m_pFont)
    {
        m_pClient->DeleteFont(m_pFont);
        m_pFont = LTNULL;
    }
    LT2PrevStringFree(&m_temp_lfSD);
    if (m_pStringSurf)
    {
        m_pClient->DeleteSurface(m_pStringSurf);
        m_pStringSurf = LTNULL;
    }
    m_pClient = LTNULL;
}

void LithSystemFont::Draw(HSURFACE pDest, char *szString, LITHFONTDRAWDATA *lfDD, int nX, int nY,
                          LITHFONTSAVEDATA *lfSD)
{
    if (!m_pClient || !pDest || !szString || !lfDD)
        return;

    SetDrawData(pDest, szString, lfDD, nX, nY, lfSD, -1);
    if (m_dwFlags & LTF_DRAW_TIMED)
        Draw_Method_Timed();
    else
        Draw_Method_Normal();
    ClearDrawData();
}

void LithSystemFont::GetTextExtents(char *szString, LITHFONTDRAWDATA *lfDD, uint32 &x, uint32 &y,
                                    int index)
{
    if (!m_pClient || !szString || !lfDD)
        return;

    SetDrawData(LTNULL, szString, lfDD, 0, 0, LTNULL, index);

    y = (uint32)((m_lfDD->nLineSpace + m_nHeight) * (int)m_lfFD->nNumLines);
    x = 0;
    for (uint32 i = 0; i < m_lfFD->nNumLines; ++i)
        if (x < m_lfFD->pWidths[i])
            x = m_lfFD->pWidths[i];

    m_lfSD->byLastState = LTF_STATE_EXTENTS;
    ClearDrawData();
}

void LithSystemFont::GetPositionFromIndex(char *szString, LITHFONTDRAWDATA *lfDD, int index,
                                          uint32 &x, uint32 &y)
{
    if (!m_pClient || !szString || !lfDD)
        return;

    GetTextExtents(szString, lfDD, x, y, index);
    if (y > 0)
        y -= (uint32)(lfDD->nLineSpace + m_nHeight);
}

uint8 LithSystemFont::GetState(LITHFONTSAVEDATA *lfSD)
{
    return lfSD ? lfSD->byLastState : m_temp_lfSD.byLastState;
}

/*
    LithSystemFont::SetDrawData: the bitmap font's, except that the cache also needs the letter spacing to
    match nLastLetterSpace, and a new layout first hands the spacing to the engine font. Then the composite
    takes fAlpha and is rebuilt on every call, measuring ones included.
*/
void LithSystemFont::SetDrawData(HSURFACE pDest, char *szString, LITHFONTDRAWDATA *lfDD, int nX,
                                 int nY, LITHFONTSAVEDATA *lfSD, int index)
{
    if (!m_pClient || !szString || !lfDD)
        return;

    m_pDest    = pDest;
    m_szString = szString;
    if (index >= 0 && index < (int)strlen(szString))
        szString[index] = '\0';

    m_lfDD      = lfDD;
    m_dwFlags   = lfDD->dwFlags;
    m_byJustify = lfDD->byJustify;
    m_nX        = nX;
    m_nY        = nY;
    m_lfSD      = lfSD ? lfSD : &m_temp_lfSD;
    m_nWaitLines = (lfDD->nNumWaitLines > 1) ? lfDD->nNumWaitLines : 1;

    m_nDestSurfWidth = m_nDestSurfHeight = 0;
    if (m_pDest)
        m_pClient->GetSurfaceDims(m_pDest, &m_nDestSurfWidth, &m_nDestSurfHeight);

    m_lfFD = &m_lfSD->lfFD;

    if (m_dwFlags & LTF_USE_OFFSETS)
    {
        m_nX += lfDD->nXOffset;
        m_nY += lfDD->nYOffset;
    }

    if (lfDD->bForceFormat || !LT2PrevStringMatches(m_lfSD, szString) ||
        lfDD->nLetterSpace != m_lfSD->nLastLetterSpace)
    {
        if (!lfDD->bForceFormat)
            LT2PrevStringSet(m_lfSD, szString);
        m_lfSD->nLastLetterSpace = lfDD->nLetterSpace;
        m_nExtraLetterSpace      = lfDD->nLetterSpace;
        m_pClient->SetFontExtraSpace(m_pFont, m_nExtraLetterSpace);
        SetFormatData((m_dwFlags & LTF_DRAW_FORMATTED) ? lfDD->dwFormatWidth : 0);
    }

    if (m_pStringSurf)
        m_pClient->SetSurfaceAlpha(m_pStringSurf, lfDD->fAlpha);

    SetupCompositeSurface();
}

void LithSystemFont::ClearDrawData()
{
    m_szString = s_szLT2Empty;
    m_pDest = LTNULL;
    m_lfDD  = LTNULL;
    m_lfSD  = LTNULL;
    m_lfFD  = LTNULL;
}

// The engine's width of [pStart, pEnd), through a temporary HSTRING as LT2 measures it
static int LT2EngineWidth(ILTClient *pClient, HLTFONT hFont, const char *pStart, const char *pEnd,
                          bool bBlankBreaks)
{
    char szTemp[LTF_MAX_STRING_SIZE];
    size_t n = (size_t)(pEnd - pStart);
    if (n > sizeof(szTemp) - 1)
        n = sizeof(szTemp) - 1;
    memcpy(szTemp, pStart, n);
    szTemp[n] = '\0';
    if (bBlankBreaks)
        for (char *p = szTemp; *p; ++p)
            if (*p == '\r' || *p == '\n')
                *p = ' ';

    int nSizeX = 0, nSizeY = 0;
    HSTRING hString = pClient->CreateString(szTemp);
    pClient->GetStringDimensions(hFont, hString, &nSizeX, &nSizeY);
    pClient->FreeString(hString);
    return nSizeX;
}

/*
    LithSystemFont::SetFormatData. At every space, newline or terminator the line so far is measured whole.
    Too wide (strictly, with a format width and a space to go back to): the line ends at the last space,
    and the scan resumes after it. A newline or the terminator ends the line one past it, so the last
    line ends at strlen + 1. An empty string is one line. At both breaks 2.5 forgets the last space and its width.
*/
void LithSystemFont::SetFormatData(uint32 nFormatWidth)
{
    if (!m_lfFD)
        return;

    LITHFONTFORMATDATA *fd = m_lfFD;
    fd->nNumLines = 0;
    fd->pIndex[0] = 0;

    char *pString  = m_szString;
    char *pStart   = pString;
    char *pCurrent = pString;
    uint32 nIndex = 0, nLastSpace = 0, nLastWidth = 0;

    while (fd->nNumLines < LTF_MAX_FORMAT_LINES - 1)
    {
        const char c = *pCurrent;
        if (c == ' ' || c == '\n' || c == '\0')
        {
            const uint32 nWidth = (uint32)LT2EngineWidth(m_pClient, m_pFont, pStart, pCurrent, false);

            if (nFormatWidth && nLastSpace && nWidth > nFormatWidth)
            {
                fd->pIndex[fd->nNumLines + 1] = nLastSpace;
                fd->pWidths[fd->nNumLines]    = nLastWidth;
                ++fd->nNumLines;
                pStart = pCurrent = LT2Ninc(pString, nLastSpace);
                nIndex = nLastSpace;
                nLastSpace = nLastWidth = 0;
                continue;
            }
            if (c == ' ')
            {
                nLastWidth = nWidth;
                nLastSpace = nIndex + 1;
            }
            else
            {
                fd->pIndex[fd->nNumLines + 1] = nIndex + 1;
                fd->pWidths[fd->nNumLines]    = nWidth;
                ++fd->nNumLines;
                pStart = pCurrent = LT2Ninc(pString, nIndex + 1);
                nIndex = nIndex + 1;
                nLastSpace = nLastWidth = 0;
                if (*pStart == '\0')
                    break;
                continue;
            }
        }
        ++pCurrent;
        ++nIndex;
    }
    fd->nNumChars = fd->pIndex[fd->nNumLines];

    if (m_dwFlags & LTF_DRAW_TIMED)
        LT2SetTimes(m_pClient, m_dwFlags, m_lfDD, m_lfSD, fd, m_nWaitLines);
}

/*
    LithSystemFont::Draw_Method_Normal. The color is m_hDefaultColor, or lfDD->hColor under LTF_DRAW_SOLID.
    Line i is rows [i*h, (i+1)*h) of the composite, keyed on magenta. A color of 0 draws black.
*/
void LithSystemFont::Draw_Method_Normal()
{
    if (!m_lfFD)
        return;

    HLTCOLOR hColor = m_hDefaultColor;
    const HLTCOLOR hTransColor = m_pClient->SetupColor2(1.0f, 0.0f, 1.0f, false);

    int nPitch = m_lfDD->nLineSpace + m_nHeight;
    if (m_dwFlags & LTF_EXTRA_NEWLINE_UP)
        nPitch = -nPitch;
    if (m_dwFlags & LTF_EXTRA_LOCKLAST)
        m_nY -= (int)m_lfFD->nNumLines * nPitch;
    if (m_dwFlags & LTF_DRAW_SOLID)
        hColor = m_lfDD->hColor;

    for (uint32 i = 0; i < m_lfFD->nNumLines; ++i)
    {
        const uint32 nWidth = m_lfFD->pWidths[i];
        const int x = LT2JustifyX(m_byJustify, m_nX, nWidth);

        m_rRect.Init(0, (int)i * m_nHeight, (int)nWidth, (int)(i + 1) * m_nHeight);
        LTRect rcDest(x, m_nY, x + (int)nWidth, m_nY + m_nHeight);
        if (ClipFont(rcDest) && m_pStringSurf)
            m_pClient->DrawSurfaceSolidColor(m_pDest, m_pStringSurf, &m_rRect,
                                             rcDest.left, rcDest.top, hTransColor, hColor);
        m_nY += nPitch;
    }

    m_lfSD->byLastState = LTF_STATE_DRAW;
}

/*
    The bitmap font's timed method over the composite, with Draw_Method_Normal's color rule. The partially
    typed line is measured again with its line breaks blanked, and its justification and ClipFont box take that width.
*/
void LithSystemFont::Draw_Method_Timed()
{
    if (!m_lfFD || !m_lfDD)
        return;

    HLTCOLOR hColor = m_hDefaultColor;
    const HLTCOLOR hTransColor = m_pClient->SetupColor2(1.0f, 0.0f, 1.0f, false);

    const LT2TimedFrame f = LT2TimedNow(m_pClient, m_dwFlags, m_lfDD, m_lfSD, m_lfFD, m_nWaitLines);

    int nPitch = m_lfDD->nLineSpace + m_nHeight;
    if (m_dwFlags & LTF_EXTRA_NEWLINE_UP)
        nPitch = -nPitch;
    m_nY -= LT2TimedLockShift(m_dwFlags, m_lfDD, m_lfFD, f, m_nWaitLines, nPitch);
    if (m_dwFlags & LTF_DRAW_SOLID)
        hColor = m_lfDD->hColor;

    for (int i = 0; i < f.nCurLine; ++i)
    {
        const uint32 nStart = m_lfFD->pIndex[i];
        const uint32 nEnd   = m_lfFD->pIndex[i + 1];
        uint32 nWidth = m_lfFD->pWidths[i];

        if ((m_dwFlags & LTF_TIMED_LETTERS) && i == f.nCurLine - 1 &&
            f.fElapsed < m_lfSD->fTotalDrawTime)
        {
            uint32 nIndex = nStart + LT2TimedLetters(f, m_lfFD->pTimes[i], nEnd - nStart);
            if (nIndex > nEnd)
                nIndex = nEnd;
            nWidth = (uint32)LT2EngineWidth(m_pClient, m_pFont, LT2Ninc(m_szString, nStart),
                                            LT2Ninc(m_szString, nIndex), true);
        }

        const int x = LT2JustifyX(m_byJustify, m_nX, nWidth);
        m_rRect.Init(0, i * m_nHeight, (int)nWidth, (i + 1) * m_nHeight);
        LTRect rcDest(x, m_nY, x + (int)nWidth, m_nY + m_nHeight);
        if (ClipFont(rcDest) && m_pStringSurf)
            m_pClient->DrawSurfaceSolidColor(m_pDest, m_pStringSurf, &m_rRect,
                                             rcDest.left, rcDest.top, hTransColor, hColor);
        m_nY += nPitch;
    }

    m_lfSD->byLastState = LT2TimedState(m_lfDD, m_lfSD, m_lfFD, f);
}

// The bitmap font's rule plus a horizontal trim; the vertical trim moves the composite's rows.
LTBOOL LithSystemFont::ClipFont(LTRect &rcFont)
{
    const LTRect &rc = m_lfDD->rcClip;

    if (m_dwFlags & LTF_USE_CLIPRECT_Y)
    {
        if (m_dwFlags & LTF_USE_EXCLUSIVE_CLIP)
        {
            if (rcFont.top < rc.top || rcFont.bottom > rc.bottom)
                return LTFALSE;
        }
        else
        {
            if (rcFont.top > rc.bottom || rcFont.bottom < rc.top)
                return LTFALSE;
            if (rcFont.top < rc.top)
            {
                m_rRect.top += rc.top - rcFont.top;
                rcFont.top   = rc.top;
            }
            if (rcFont.bottom > rc.bottom)
                m_rRect.bottom += rc.bottom - rcFont.bottom;
        }
    }
    else if (rcFont.bottom <= 0 || rcFont.top >= (int)m_nDestSurfHeight)
        return LTFALSE;

    if (m_dwFlags & LTF_USE_CLIPRECT_X)
    {
        if (m_dwFlags & LTF_USE_EXCLUSIVE_CLIP)
        {
            if (rcFont.left < rc.left || rcFont.right > rc.right)
                return LTFALSE;
        }
        else
        {
            if (rcFont.left > rc.right || rcFont.right < rc.left)
                return LTFALSE;
            if (rcFont.left < rc.left)
            {
                m_rRect.left += rc.left - rcFont.left;
                rcFont.left   = rc.left;
            }
            if (rcFont.right > rc.right)
                m_rRect.right += rc.right - rcFont.right;
        }
    }
    else if (rcFont.right <= 0 || rcFont.left >= (int)m_nDestSurfWidth)
        return LTFALSE;

    return LTTRUE;
}

/*
    The composite: widest line by nNumLines * m_nHeight, recreated only when that size changes, cleared to
    magenta, each line drawn white into its rows with its line breaks blanked. Returns whether it is new.
    A layout of size zero makes no surface, so nothing is drawn.
*/
LTBOOL LithSystemFont::SetupCompositeSurface()
{
    const HLTCOLOR hForeColor = m_pClient->SetupColor2(1.0f, 1.0f, 1.0f, false);
    const HLTCOLOR hBackColor = m_pClient->SetupColor2(1.0f, 0.0f, 1.0f, false);

    const uint32 nTotalHeight = m_lfFD->nNumLines * (uint32)m_nHeight;
    uint32 nWidth = 0;
    for (uint32 i = 0; i < m_lfFD->nNumLines; ++i)
        if (nWidth < m_lfFD->pWidths[i])
            nWidth = m_lfFD->pWidths[i];

    uint32 nSurfWidth = 0, nSurfHeight = 0;
    if (m_pStringSurf)
        m_pClient->GetSurfaceDims(m_pStringSurf, &nSurfWidth, &nSurfHeight);

    LTBOOL bNewSurface = LTFALSE;
    if (nSurfWidth != nWidth || nSurfHeight != nTotalHeight)
    {
        if (m_pStringSurf)
        {
            m_pClient->DeleteSurface(m_pStringSurf);
            m_pStringSurf = LTNULL;
        }
        if (nWidth && nTotalHeight)
            m_pStringSurf = m_pClient->CreateSurface(nWidth, nTotalHeight);
        bNewSurface = LTTRUE;
    }

    if (m_pStringSurf && m_pFont)
    {
        m_pClient->FillRect(m_pStringSurf, LTNULL, hBackColor);

        for (uint32 i = 0; i < m_lfFD->nNumLines; ++i)
        {
            const char *pStart = LT2Ninc(m_szString, m_lfFD->pIndex[i]);
            const char *pEnd   = LT2Ninc(m_szString, m_lfFD->pIndex[i + 1]);

            char szTemp[LTF_MAX_STRING_SIZE];
            size_t n = (size_t)(pEnd - pStart);
            if (n > sizeof(szTemp) - 1)
                n = sizeof(szTemp) - 1;
            memcpy(szTemp, pStart, n);
            szTemp[n] = '\0';
            for (char *p = szTemp; *p; ++p)
                if (*p == '\r' || *p == '\n')
                    *p = ' ';

            m_rRect.Init(0, (int)i * m_nHeight, (int)m_lfFD->pWidths[i], (int)(i + 1) * m_nHeight);
            HSTRING hString = m_pClient->CreateString(szTemp);
            m_pClient->DrawStringToSurface(m_pStringSurf, m_pFont, hString, &m_rRect,
                                           hForeColor, hBackColor);
            m_pClient->FreeString(hString);
        }
    }

    return bNewSurface;
}

// ---------------------------------------------------------------------------
// LithCursor
// ---------------------------------------------------------------------------

LithCursor::LithCursor()
{
    m_pClient = LTNULL;
    memset(m_szRefName, 0, sizeof(m_szRefName));
    m_pFont = LTNULL;
    m_pDest = LTNULL;
    m_nX = 0;
    m_nY = 0;
}

LithCursor::~LithCursor()
{
    Free();
}

LTBOOL LithCursor::Init(ILTClient *pClient, LITHCURSORCREATESTRUCT *lcCS)
{
    if (!pClient || !lcCS)
        return LTFALSE;

    m_pClient = pClient;
    if (lcCS->szRefName)
    {
        LT2CopyName(m_szRefName, sizeof(m_szRefName), lcCS->szRefName);
        LT2Upper(m_szRefName);
    }
    m_pFont = lcCS->pFont;
    m_pDest = lcCS->pDest;
    m_nX    = lcCS->nXLoc;
    m_nY    = lcCS->nYLoc;
    memcpy(&m_lfDD, &lcCS->lfDD, sizeof(LITHFONTDRAWDATA));
    return LTTRUE;
}

void LithCursor::Free()
{
    LT2PrevStringFree(&m_lfSD);
    m_pClient = LTNULL;
    m_pFont   = LTNULL;
    m_pDest   = LTNULL;
}

uint8 LithCursor::GetState()
{
    return m_pFont ? m_pFont->GetState(&m_lfSD) : (uint8)LTF_STATE_NONE;
}

// Draw data passed in replaces the cursor's own, which then persists
void LithCursor::Draw(char *szString, LITHFONTDRAWDATA *lfDD)
{
    if (lfDD)
        memcpy(&m_lfDD, lfDD, sizeof(LITHFONTDRAWDATA));
    if (m_pFont && szString)
        m_pFont->Draw(m_pDest, szString, &m_lfDD, m_nX, m_nY, &m_lfSD);
}

void LithCursor::Draw(HSTRING szString, LITHFONTDRAWDATA *lfDD)
{
    if (lfDD)
        memcpy(&m_lfDD, lfDD, sizeof(LITHFONTDRAWDATA));
    if (m_pFont && szString)
        m_pFont->Draw(m_pDest, szString, &m_lfDD, m_nX, m_nY, &m_lfSD);
}

void LithCursor::GetTextExtents(char *szString, LITHFONTDRAWDATA *lfDD, uint32 &x, uint32 &y)
{
    if (m_pFont && szString)
        m_pFont->GetTextExtents(szString, lfDD ? lfDD : &m_lfDD, x, y, -1);
}

void LithCursor::GetTextExtents(HSTRING szString, LITHFONTDRAWDATA *lfDD, uint32 &x, uint32 &y)
{
    if (m_pFont && szString)
        m_pFont->GetTextExtents(szString, lfDD ? lfDD : &m_lfDD, x, y, -1);
}

void LithCursor::GetPositionFromIndex(char *szString, LITHFONTDRAWDATA *lfDD, int index,
                                      uint32 &x, uint32 &y)
{
    if (m_pFont && szString)
        m_pFont->GetPositionFromIndex(szString, lfDD ? lfDD : &m_lfDD, index, x, y);
}

void LithCursor::GetPositionFromIndex(HSTRING szString, LITHFONTDRAWDATA *lfDD, int index,
                                      uint32 &x, uint32 &y)
{
    if (m_pFont && szString)
        m_pFont->GetPositionFromIndex(szString, lfDD ? lfDD : &m_lfDD, index, x, y);
}

// ---------------------------------------------------------------------------
// Create / Free
// ---------------------------------------------------------------------------

/*
    A bitmap font when bEnglish and a bitmap is named, otherwise a system font, which needs a face name;
    the create struct's constructor supplies "Arial" 10x14.
*/
LithFont *CreateLithFont(ILTClient *pClient, LITHFONTCREATESTRUCT *lfCS, LTBOOL bEnglish)
{
    if (!pClient || !lfCS || (!lfCS->szFontBitmap && !lfCS->szFontName))
        return LTNULL;

    if (bEnglish && lfCS->szFontBitmap)
    {
        LithBitmapFont *pFont = new LithBitmapFont;
        if (pFont->Init(pClient, lfCS))
            return pFont;
        delete pFont;
        return LTNULL;
    }

    if (!lfCS->szFontName)
        return LTNULL;

    LithSystemFont *pFont = new LithSystemFont;
    if (pFont->Init(pClient, lfCS))
        return pFont;
    delete pFont;
    return LTNULL;
}

/*
    Free, not delete, as LT2 does: the object outlives the call, empty, so a caller that draws through a freed
    pointer reaches a font with no client and draws nothing, as in retail. The cost is one object per free.
*/
void FreeLithFont(LithFont *lf)
{
    if (lf)
        lf->Free();
}

LithCursor *CreateLithCursor(ILTClient *pClient, LITHCURSORCREATESTRUCT *lcCS)
{
    if (!pClient || !lcCS)
        return LTNULL;

    LithCursor *pCursor = new LithCursor;
    if (pCursor->Init(pClient, lcCS))
        return pCursor;
    delete pCursor;
    return LTNULL;
}

void FreeLithCursor(LithCursor *lc)
{
    if (lc)
        lc->Free();
}

// ---------------------------------------------------------------------------
// CLTGUIFont, LT 2.5's
// ---------------------------------------------------------------------------
/*
    A thin adapter: every entry point fills one LITHFONTDRAWDATA and hands the string to m_pLithFonts[0].
    lt2_ltguifont.cpp's members hand an LT 2.5 object here; the menu members are only ever LT 2.5's.
*/

const char *CLTGUIFont::LT2_5StringData(HSTRING hString)
{
    return (m_pClientDE && hString) ? m_pClientDE->GetStringData(hString) : LTNULL;
}

// LT2 does not Term first, so a second Init leaks the first font, as here. m_nFontHeight is never written.
LTBOOL CLTGUIFont::LT2_5Init(ILTClient *pClientDE, LITHFONTCREATESTRUCT *lfCS)
{
    m_bLithFont = LTTRUE;
    m_pClientDE = pClientDE;
    if (!pClientDE)
        return LTFALSE;

    m_pLithFonts[0] = CreateLithFont(pClientDE, lfCS, LTTRUE);
    if (!m_pLithFonts[0])
        return LTFALSE;

    m_nType = lfCS->szFontBitmap ? LGFT_BITMAP : LGFT_ENGINE;
    return LTTRUE;
}

// LGFT_MENU before anything is made, then the three fonts in order; the first failure returns with no cleanup.
LTBOOL CLTGUIFont::Init(ILTClient *pClientDE, LITHFONTCREATESTRUCT *sNormalFont,
                        LITHFONTCREATESTRUCT *sSelectedFont, LITHFONTCREATESTRUCT *sDisabledFont)
{
    if (!pClientDE || !sNormalFont || !sSelectedFont || !sDisabledFont)
        return LTFALSE;

    m_bLithFont = LTTRUE;
    m_pClientDE = pClientDE;
    m_nType     = LGFT_MENU;

    if (!(m_pLithFonts[LGFI_NORMAL]   = CreateLithFont(pClientDE, sNormalFont,   LTTRUE))) return LTFALSE;
    if (!(m_pLithFonts[LGFI_SELECTED] = CreateLithFont(pClientDE, sSelectedFont, LTTRUE))) return LTFALSE;
    if (!(m_pLithFonts[LGFI_DISABLED] = CreateLithFont(pClientDE, sDisabledFont, LTTRUE))) return LTFALSE;
    return LTTRUE;
}

void CLTGUIFont::LT2_5Term()
{
    for (int i = 0; i < LGF_MAX_FONTS; ++i)
    {
        if (m_pLithFonts[i])
            FreeLithFont(m_pLithFonts[i]);
        m_pLithFonts[i] = LTNULL;
    }
    m_nType = LGFT_NONE;
}

/*
    LTF_DRAW_SOLID only for a system font with a nonzero color, so a bitmap font ignores the color and a
    system font given 0 draws in its hDefaultColor. bForceFormat 1, and only 0, 1 and 2 reach byJustify.
*/
void CLTGUIFont::LT2_5Draw(const char *szString, HSURFACE hDest, int x, int y, int justify,
                           HLTCOLOR color)
{
    if (!m_pClientDE || !szString || !m_pLithFonts[0])
        return;

    LITHFONTDRAWDATA dd;
    dd.dwFlags      = (m_pLithFonts[0]->IsSystemFont() && color) ? LTF_DRAW_SOLID : 0;
    dd.hColor       = color;
    dd.bForceFormat = 1;
    if (justify == LTF_JUSTIFY_LEFT || justify == LTF_JUSTIFY_RIGHT || justify == LTF_JUSTIFY_CENTER)
        dd.byJustify = (uint8)justify;
    m_pLithFonts[0]->Draw(hDest, (char *)szString, &dd, x, y, LTNULL);
}

// The same color rule, LTF_DRAW_FORMATTED at nWidth, left, forced
void CLTGUIFont::LT2_5DrawFormat(const char *szString, HSURFACE hDest, int x, int y, int nWidth,
                                 HLTCOLOR color)
{
    if (!m_pClientDE || !szString || !m_pLithFonts[0])
        return;

    LITHFONTDRAWDATA dd;
    dd.dwFlags       = ((m_pLithFonts[0]->IsSystemFont() && color) ? LTF_DRAW_SOLID : 0) |
                       LTF_DRAW_FORMATTED;
    dd.byJustify     = LTF_JUSTIFY_LEFT;
    dd.bForceFormat  = 1;
    dd.dwFormatWidth = (uint32)nWidth;
    dd.hColor        = color;
    m_pLithFonts[0]->Draw(hDest, (char *)szString, &dd, x, y, LTNULL);
}

// Straight through
void CLTGUIFont::LT2_5Draw(const char *szString, HSURFACE hDest, LITHFONTDRAWDATA *lfDD,
                           int x, int y, LITHFONTSAVEDATA *lfSD)
{
    if (!m_pClientDE || !szString || !m_pLithFonts[0])
        return;
    m_pLithFonts[0]->Draw(hDest, (char *)szString, lfDD, x, y, lfSD);
}

// A draw data of all zeros, not forced, so it keys m_temp_lfSD's cache
LTIntPt CLTGUIFont::LT2_5GetTextExtents(const char *szString)
{
    LTIntPt result;
    result.x = result.y = 0;
    if (!m_pClientDE || !szString || !m_pLithFonts[0])
        return result;

    LITHFONTDRAWDATA dd;
    uint32 x = 0, y = 0;
    m_pLithFonts[0]->GetTextExtents((char *)szString, &dd, x, y, -1);
    result.x = (int)x;
    result.y = (int)y;
    return result;
}

// LTF_DRAW_FORMATTED at nWidth, forced
LTIntPt CLTGUIFont::LT2_5GetTextExtentsFormat(const char *szString, int nWidth)
{
    LTIntPt result;
    result.x = result.y = 0;
    if (!m_pClientDE || !szString || !m_pLithFonts[0])
        return result;

    LITHFONTDRAWDATA dd;
    dd.dwFlags       = LTF_DRAW_FORMATTED;
    dd.bForceFormat  = 1;
    dd.dwFormatWidth = (uint32)nWidth;
    uint32 x = 0, y = 0;
    m_pLithFonts[0]->GetTextExtents((char *)szString, &dd, x, y, -1);
    result.x = (int)x;
    result.y = (int)y;
    return result;
}

int CLTGUIFont::LT2_5GetHeight()
{
    return m_pLithFonts[0] ? m_pLithFonts[0]->Height() : 0;
}

LTBOOL CLTGUIFont::LT2_5IsChromaKeyed()
{
    return m_pLithFonts[0] ? m_pLithFonts[0]->IsChromaKeyed() : LTFALSE;
}

// Not in LT2's class, which no AVP2 caller needed; answered the same way.
LTBOOL CLTGUIFont::LT2_5IsSystemFont()
{
    return m_pLithFonts[0] ? m_pLithFonts[0]->IsSystemFont() : LTFALSE;
}

/*
    A font that is not a menu font draws as Draw(..., 0). Otherwise the state picks the normal, selected or
    disabled font, anything else draws nothing, and the draw data is plain: no flags, not forced,
    justification for 0, 1 and 2 only. So a menu item's color is its bitmap's or its hDefaultColor.
*/
void CLTGUIFont::DrawMenu(char *szString, HSURFACE hDest, int x, int y, int justify, int state)
{
    if (!m_pClientDE || !szString || !hDest)
        return;

    if (m_nType != LGFT_MENU)
    {
        Draw(szString, hDest, x, y, justify, 0);
        return;
    }

    if (state < LGFI_NORMAL || state > LGFI_DISABLED || !m_pLithFonts[state])
        return;

    LITHFONTDRAWDATA dd;
    if (justify == LTF_JUSTIFY_LEFT || justify == LTF_JUSTIFY_RIGHT || justify == LTF_JUSTIFY_CENTER)
        dd.byJustify = (uint8)justify;
    m_pLithFonts[state]->Draw(hDest, szString, &dd, x, y, LTNULL);
}

// Also refuses an empty string, which the char* form does not
void CLTGUIFont::DrawMenu(HSTRING hString, HSURFACE hDest, int x, int y, int justify, int state)
{
    if (!m_pClientDE || !hString || !hDest)
        return;
    const char *pStr = m_pClientDE->GetStringData(hString);
    if (!pStr || !pStr[0])
        return;
    DrawMenu((char *)pStr, hDest, x, y, justify, state);
}

// The same, formatted at width, left
void CLTGUIFont::DrawMenuFormat(char *szString, HSURFACE hDest, int x, int y, int width, int state)
{
    if (!m_pClientDE || !szString || !hDest)
        return;

    if (m_nType != LGFT_MENU)
    {
        DrawFormat(szString, hDest, x, y, width, 0);
        return;
    }

    if (state < LGFI_NORMAL || state > LGFI_DISABLED || !m_pLithFonts[state])
        return;

    LITHFONTDRAWDATA dd;
    dd.dwFlags       = LTF_DRAW_FORMATTED;
    dd.byJustify     = LTF_JUSTIFY_LEFT;
    dd.dwFormatWidth = (uint32)width;
    m_pLithFonts[state]->Draw(hDest, szString, &dd, x, y, LTNULL);
}

void CLTGUIFont::DrawMenuFormat(HSTRING hString, HSURFACE hDest, int x, int y, int width, int state)
{
    if (!m_pClientDE || !hString || !hDest)
        return;
    const char *pStr = m_pClientDE->GetStringData(hString);
    if (!pStr)
        return;
    DrawMenuFormat((char *)pStr, hDest, x, y, width, state);
}
