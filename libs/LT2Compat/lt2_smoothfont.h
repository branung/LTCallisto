/*
    lt2_smoothfont.h: a bitmap font's glyphs redrawn at the screen's scale, for an interface the engine upscales.

    NOLF's glyph sheets are antialiased in shades of gray, which LT2 blended onto the screen as coverage.
    A color keyed blit draws every gray as solid instead, and stretching that gives blocky letters with their
    openings filled in. This keeps the grays and draws each glyph from its own cell, one texel to one pixel.
*/

#ifndef __LT2_SMOOTHFONT_H__
#define __LT2_SMOOTHFONT_H__

#include "LithFontDefs.h"

class CLT2SmoothFont
{
public:

    CLT2SmoothFont();
    ~CLT2SmoothFont();

    //! The interface's scale and offset on the screen. A scale of 0 turns smooth glyphs off.
    static void SetScale(float fScaleX, float fScaleY, int nOffsetX, int nOffsetY);
    static bool IsOn() { return s_fScaleX > 0.0f && s_fScaleY > 0.0f; }

    //! The opacity of the draws that follow, for text that fades. 1 is solid.
    static void SetAlpha(float fAlpha);

    //! Draws one line at an interface position. False means nothing was drawn and the caller should blit instead.
    //! LTNULL draws black, as LT2's blend did. pClip is in interface units.
    bool        Draw(ILTClient *pClient, HSURFACE hSheet, const uint32 *pOffsets, const uint32 *pWidths,
                     int nSpace, const char *pStr, int x, int y, HLTCOLOR color, const LTRect *pClip);

    void        Term();

protected:

    struct Cell { int x, y, w; };

    bool        ReadSheet(HSURFACE hSheet, const uint32 *pOffsets);
    bool        Build(const uint32 *pOffsets);
    void        FreeTexture();

    ILTClient  *m_pClient;
    uint8      *m_pGray;        //!< the sheet's gray levels
    int         m_nSheetW, m_nSheetH;
    bool        m_bUnusable;    //!< the sheet is not gray, or its texture failed

    HTEXTURE    m_hTex;
    Cell        m_aCells[LTF_NUM_TOTAL_CHARS];
    int         m_nCellH;
    int         m_nTexW, m_nTexH;
    float       m_fScaleX, m_fScaleY;   //!< the scale the texture was built for

    static float s_fScaleX, s_fScaleY;
    static int   s_nOffsetX, s_nOffsetY;
    static float s_fAlpha;
};

#endif // __LT2_SMOOTHFONT_H__
