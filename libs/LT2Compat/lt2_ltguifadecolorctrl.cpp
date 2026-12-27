// lt2_ltguifadecolorctrl.cpp: CLTGUIFadeColorCtrl
//
//////////////////////////////////////////////////////////////////////

// The LT1 library's body with LT2's type names, because LT2 changed nothing else in this class

#include "ltguimgr.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

// The disabled grey is 96 here and 128 in SetColor's default, as in the original
CLTGUIFadeColorCtrl::CLTGUIFadeColorCtrl()
{
    m_dwFadeTime    = 300;
    m_selColor      = SETRGB(255,255,255);
    m_nonSelColor   = SETRGB(128,128,128);
    m_disabledColor = SETRGB(96,96,96);
    m_fStartTime    = 0.0f;
}

CLTGUIFadeColorCtrl::~CLTGUIFadeColorCtrl()
{
}

//////////////////////////////////////////////////////////////////////
// The fade
//////////////////////////////////////////////////////////////////////

void CLTGUIFadeColorCtrl::SetColor(HLTCOLOR selColor, HLTCOLOR nonSelColor,
                                   HLTCOLOR disabledColor)
{
    m_selColor      = selColor;
    m_nonSelColor   = nonSelColor;
    m_disabledColor = disabledColor;
}

// Only StartFade checks m_pClientDE, as in the original
void CLTGUIFadeColorCtrl::StartFade()
{
    if (m_pClientDE)
    {
        m_fStartTime = m_pClientDE->GetTime();
    }
}

void CLTGUIFadeColorCtrl::StopFade()
{
    m_fStartTime = 0.0f;
}

// 0 is fully selected and 1 fully unselected. The clamp is at the top only, as in the original
float CLTGUIFadeColorCtrl::GetCurrentFadePercentage()
{
    if (m_dwFadeTime == 0)
    {
        return m_bSelected ? 0.0f : 1.0f;
    }

    if (m_bSelected)
    {
        return 0.0f;
    }

    float fPercent = (m_pClientDE->GetTime() - m_fStartTime) /
                     ((float)m_dwFadeTime * 0.001f);

    if (fPercent > 1.0f)
    {
        fPercent = 1.0f;
    }

    return fPercent;
}

// A lerp of each channel with no clamp. Like the original, it drops the top byte, so a fading control loses COLOR_TRANSPARENCY_MASK
HLTCOLOR CLTGUIFadeColorCtrl::GetCurrentColor()
{
    if (!m_bEnabled)
    {
        return m_disabledColor;
    }

    float fPercent = GetCurrentFadePercentage();

    int nRed   = (int)((float)GETR(m_selColor)    * (1.0f - fPercent) +
                       (float)GETR(m_nonSelColor) * fPercent);
    int nGreen = (int)((float)GETG(m_selColor)    * (1.0f - fPercent) +
                       (float)GETG(m_nonSelColor) * fPercent);
    int nBlue  = (int)((float)GETB(m_selColor)    * (1.0f - fPercent) +
                       (float)GETB(m_nonSelColor) * fPercent);

    return (HLTCOLOR)((nRed << 16) | (nGreen << 8) | nBlue);
}
