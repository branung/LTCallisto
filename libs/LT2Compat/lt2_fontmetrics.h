/*!
    lt2_fontmetrics.h: the metrics code for bitmap fonts that CLTGUIFont and
    LithBitmapFont share, defined in lt2_ltguifont.cpp. It transcribes
    LithBitmapFont's LoadOffsets, CalcOffsets and FindOffset, which LT 2.2 and
    LT 2.5 share.

    pOffsets holds LTF_NUM_TOTAL_CHARS + 1 cut points and pWidths
    LTF_NUM_TOTAL_CHARS advances, as LITHFONTOFFSETDATA lays them out.
*/

#ifndef __LT2_FONTMETRICS_H__
#define __LT2_FONTMETRICS_H__

#ifndef __ILTCLIENT_H__
#include "iltclient.h"
#endif

//! FontData.fnt's record for this bitmap, accepted only when its last cut
//! point equals the bitmap's width (LoadOffsets)
LTBOOL LT2FontMetrics_Load(ILTClient *pClientDE, const char *pszBitmapName, uint32 nSurfWidth,
                           uint32 *pOffsets, uint32 *pWidths);

//! The metrics scanned from the bitmap itself (CalcOffsets). pszFontName
//! names the font in LT2's fixed pitch error, and NULL prints it without one.
LTBOOL LT2FontMetrics_Calc(ILTClient *pClientDE, HSURFACE hFontSurface, uint32 nGroupFlags,
                           uint8 nFixedPitch, HLTCOLOR hScanColor, uint32 nSurfWidth,
                           uint32 nSurfHeight, uint32 *pOffsets, uint32 *pWidths,
                           const char *pszFontName);

//! One glyph's right edge (FindOffset)
uint32 LT2FontMetrics_FindEdge(ILTClient *pClientDE, HSURFACE hFontSurface, uint32 nStartX,
                               uint32 nGroupFlags, HLTCOLOR hScanColor,
                               uint32 nSurfWidth, uint32 nSurfHeight);

#endif // __LT2_FONTMETRICS_H__
