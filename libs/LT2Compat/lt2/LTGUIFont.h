#ifndef __LT2_LTGUIFONT_H__
#define __LT2_LTGUIFONT_H__

/*!
    CLTGUIFont: LT2's GUI font. The declaration is LT2's own.

    lt2_ltguifont.cpp implements the members NOLF calls, for bitmap and engine fonts, adapted from
    the class's LT1 ancestor in Blood 2. The rest are declared and not defined, so a call to one fails to link.

    LT 2.5's class, an adapter over three LithFonts, is in lt2_lithfont.cpp. The menu members, which only AVP2
    calls, always use it; every other member uses it on an object Init'd while SetLT2_5LithFont is on.
    That is a switch at run time, because NOLF and AVP2 link this one library, and it is off by default for NOLF.
    In 2.5 a bitmap font ignores Draw's color, and a system font with color 0 draws in hDefaultColor.
*/

class LithFont;

#ifndef __ILTCLIENT_H__
#include "iltclient.h"
#endif

#ifndef __LT2_LITHFONTDEFS_H__
#include "LithFontDefs.h"
#endif

// Font types.
#define LGFT_NONE       0
#define LGFT_BITMAP     1
#define LGFT_ENGINE     2
#define LGFT_ARRAY      3
#define LGFT_MENU       4

// Font indices.
#define LGFI_NORMAL     0
#define LGFI_SELECTED   1
#define LGFI_DISABLED   2

#define LGF_MAX_FONTS   3
#define LGF_MAX_LENGTH  128


class CLT2SmoothFont;

class CLTGUIFont
{
public:

    CLTGUIFont();
    virtual ~CLTGUIFont();

    LTBOOL  Init(ILTClient *pClientDE, LITHFONTCREATESTRUCT *lfCS);

    //! A menu font: three LT 2.5 LithFonts, for normal, selected and disabled. NOLF never calls it.
    LTBOOL  Init(ILTClient *pClientDE, LITHFONTCREATESTRUCT *sNormalFont,
                 LITHFONTCREATESTRUCT *sSelectedFont,
                 LITHFONTCREATESTRUCT *sDisabledFont);

    void    Term();

    //! The default color is LTNULL, as LT2 declares it; the implementation draws LTNULL as white.
    void    Draw(HSTRING hString, HSURFACE hDest, int x, int y, int justify,
                 HLTCOLOR color = LTNULL);
    void    Draw(char *szString, HSURFACE hDest, int x, int y, int justify,
                 HLTCOLOR color = LTNULL);

    void    DrawFormat(HSTRING hString, HSURFACE hDest, int x, int y,
                       int nWidth, HLTCOLOR color = LTNULL);
    void    DrawFormat(char *szString, HSURFACE hDest, int x, int y,
                       int nWidth, HLTCOLOR color = LTNULL);

    //! The LITHFONTDRAWDATA draw, which NOLF uses for subtitles and briefings.
    //! Its layout is implemented and its timing is not: the string draws whole and the save data reads finished.
    void    Draw(HSTRING hString, HSURFACE hDest, LITHFONTDRAWDATA *lfDD,
                 int x, int y, LITHFONTSAVEDATA *lfSD = LTNULL);
    void    Draw(char *szString, HSURFACE hDest, LITHFONTDRAWDATA *lfDD,
                 int x, int y, LITHFONTSAVEDATA *lfSD = LTNULL);

    //! A menu font's draws, as LT2 declares them: the state picks the normal, selected or disabled LithFont.
    void    DrawMenu(char *szString, HSURFACE hDest, int x, int y, int justify, int state);
    void    DrawMenu(HSTRING hString, HSURFACE hDest, int x, int y, int justify, int state);

    void    DrawMenuFormat(char *szString, HSURFACE hDest, int x, int y, int width, int state);
    void    DrawMenuFormat(HSTRING hString, HSURFACE hDest, int x, int y, int width, int state);

    LTIntPt GetTextExtents(HSTRING hString);
    LTIntPt GetTextExtents(char *szString);

    LTIntPt GetTextExtentsFormat(HSTRING hString, int nWidth);
    LTIntPt GetTextExtentsFormat(char *szString, int nWidth);

    int     GetHeight();

    LTBOOL  IsChromaKeyed();

    //! True for an engine (system) font, false for a bitmap one.
    LTBOOL  IsSystemFont();

    LTBOOL  IsMenuFriendly() { return (m_nType == LGFT_MENU); }

    static void SetWrapMethod(LTBOOL bUseSpaces) { s_bWrapUseSpaces = bUseSpaces; }

    //! LT 2.5's CLTGUIFont for every font Init'd from now on. Off unless a game turns it on.
    static void SetLT2_5LithFont(LTBOOL bOn) { s_bLT2_5LithFont = bOn; }

    //! Bitmap fonts drawn to the screen use smooth glyphs at this scale. 0 blits the sheet as before.
    static void SetSmoothScale(float fScaleX, float fScaleY, int nOffsetX, int nOffsetY);

    //! True when a draw to this surface uses smooth glyphs, so text needs no surface of its own.
    LTBOOL  DrawsSmooth(HSURFACE hDest);

    //! Clips smooth glyphs as a surface of that size would. LTNULL ends it.
    void    SetSmoothClip(const LTRect *pClip) { m_pSmoothClip = pClip; }

    //! The opacity of smooth glyphs, for text that fades.
    static void SetSmoothAlpha(float fAlpha);

    //! Smooth text over a black shadow one unit down and right. The text wraps at nWidth, unless that is 0.
    //! Only for a font that DrawsSmooth to the screen.
    void    DrawSmoothShadowed(HSTRING hString, int x, int y, int nWidth, HLTCOLOR color,
                               float fAlpha = 1.0f, const LTRect *pClip = LTNULL);

protected:

    //! Loads this font's glyph metrics from FontData.fnt, whose format lt2_ltguifont.cpp describes.
    LTBOOL  LoadBitmapMetrics(const char *pszBitmapName, uint32 nSurfWidth);
    LTBOOL  CalcBitmapMetrics(uint32 nGroupFlags, uint8 nFixedPitch, HLTCOLOR hScanColor,
                              uint32 nSurfWidth, uint32 nSurfHeight);
    uint32  FindGlyphEdge(uint32 nStartX, uint32 nGroupFlags, HLTCOLOR hScanColor,
                          uint32 nSurfWidth, uint32 nSurfHeight);

    //! LT2's line layout, shared by the format draws and GetTextExtentsFormat so measuring and drawing agree.
    struct FormatLine { int nStart; int nEnd; int nWidth; };
    enum { kMaxFormatLines = 511 };
    int     CharAdvance(unsigned char c, int *pEngineCache);
    int     LayoutFormat(const char *pStr, int nFormatWidth, FormatLine *pLines);
    void    DrawLines(const char *pStr, const FormatLine *pLines, int nLines,
                      HSURFACE hDest, int x, int y, int nJustify,
                      HLTCOLOR color);

protected:

    //! LT 2.5's bodies, in lt2_lithfont.cpp. Each public member hands over to one when m_bLithFont is set.
    LTBOOL  LT2_5Init(ILTClient *pClientDE, LITHFONTCREATESTRUCT *lfCS);
    void    LT2_5Term();
    void    LT2_5Draw(const char *szString, HSURFACE hDest, int x, int y, int justify, HLTCOLOR color);
    void    LT2_5DrawFormat(const char *szString, HSURFACE hDest, int x, int y, int nWidth, HLTCOLOR color);
    void    LT2_5Draw(const char *szString, HSURFACE hDest, LITHFONTDRAWDATA *lfDD,
                      int x, int y, LITHFONTSAVEDATA *lfSD);
    LTIntPt LT2_5GetTextExtents(const char *szString);
    LTIntPt LT2_5GetTextExtentsFormat(const char *szString, int nWidth);
    int     LT2_5GetHeight();
    LTBOOL  LT2_5IsChromaKeyed();
    LTBOOL  LT2_5IsSystemFont();
    const char *LT2_5StringData(HSTRING hString);

protected:

    ILTClient *m_pClientDE;
    int        m_nFontHeight;
    int        m_nType;         //!< LGFT_ENGINE or LGFT_BITMAP; both work now
    HLTFONT    m_hFont;         //!< the engine font; the bitmap members below
                                //   hold what a LithBitmapFont would have
    LTBOOL     m_bChromaKey;

    //! Tinted copies of the glyph sheet, one per color drawn. A scaled blit in a solid color takes the
    //! slow software path, so the sheet is tinted once at scale 1 and each glyph is a transparent blit.
    enum { kMaxTints = 8 };
    //! Each is keyed on a color next to its tint, so a filtered edge doesn't pick up the font's own key color.
    struct TintEntry { HLTCOLOR hColor; HSURFACE hSurf; };
    static HLTCOLOR TintKey(HLTCOLOR color) { return (color & 0xFFFFFF) ^ 8; }
    TintEntry  m_aTints[kMaxTints];
    int        m_nTints;
    int        m_nTintNext;
    HSURFACE   TintedSheet(HLTCOLOR color);
    void       FreeTints();

    CLT2SmoothFont *m_pSmooth;
    const LTRect   *m_pSmoothClip;

    // A bitmap font is one surface holding a row of the 94 glyphs '!' to '~', with each glyph's start and advance.
    // m_pOffsets has 95 entries because they are cut points: glyph g spans m_pOffsets[g] to m_pOffsets[g+1].
    // The space is not in the table; see kSpaceAdvance in lt2_ltguifont.cpp.
    HSURFACE   m_hFontSurface;
    HLTCOLOR   m_hTransColor;
    uint32     m_pOffsets[LTF_NUM_TOTAL_CHARS + 1];
    uint32     m_pWidths[LTF_NUM_TOTAL_CHARS];

    static LTBOOL s_bWrapUseSpaces;

    //! LT 2.5's normal, selected and disabled LithFonts; only [0] outside a menu font. Unused by NOLF.
    LithFont  *m_pLithFonts[LGF_MAX_FONTS];
    LTBOOL     m_bLithFont;     //!< this object runs LT 2.5's bodies
    static LTBOOL s_bLT2_5LithFont;
};

#endif // __LT2_LTGUIFONT_H__
