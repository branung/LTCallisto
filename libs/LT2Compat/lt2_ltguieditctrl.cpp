// lt2_ltguieditctrl.cpp: CLTGUIEditCtrl
//
//////////////////////////////////////////////////////////////////////

/*
    The LT1 library's bodies, without its key translation table, because LT2's HandleChar gets characters
    already translated. The input modes and the blinking cursor are LT2's.
*/

#include "ltguimgr.h"

#include <math.h>
#include <string.h>

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CLTGUIEditCtrl::CLTGUIEditCtrl()
{
    m_pFont           = LTNULL;
    m_lpszString      = LTNULL;
    m_hDescription    = LTNULL;
    m_nAlignment      = LTF_JUSTIFY_LEFT;
    m_nTextOffset     = 0;
    m_nBufferSize     = 0;
    m_nCursorPos      = 0;
    m_pStringValue    = LTNULL;
    m_bCursorEnabled  = LTFALSE;
    m_hCursorColor    = SETRGB(255,255,255);
    m_fCursorTime     = 0.0f;
    m_eInputMode      = kInputAll;
    m_pCommandHandler = LTNULL;
}

CLTGUIEditCtrl::~CLTGUIEditCtrl()
{
    Destroy();
}

//////////////////////////////////////////////////////////////////////
// Creation
//////////////////////////////////////////////////////////////////////

// A zero buffer size is accepted, as in the original, and AddCharacter rejects every character then
LTBOOL CLTGUIEditCtrl::Create(ILTClient *pClientDE, uint32 dwCommandID, HSTRING hDescription,
                              CLTGUIFont *pFont, int nTextOffset, int nBufferSize,
                              CLTGUICommandHandler *pCommandHandler, char *pStringValue,
                              uint32 dwParam1, uint32 dwParam2)
{
    if (!pClientDE)         return LTFALSE;
    if (!pFont)             return LTFALSE;
    if (nBufferSize < 0)    return LTFALSE;

    m_pClientDE       = pClientDE;
    m_pFont           = pFont;
    m_nTextOffset     = nTextOffset;
    m_nBufferSize     = nBufferSize;
    m_pCommandHandler = pCommandHandler;
    m_pStringValue    = pStringValue;

    CLTGUICtrl::Create(dwCommandID, dwParam1, dwParam2);

    if (hDescription)
    {
        m_hDescription = m_pClientDE->CopyString(hDescription);
    }

    m_lpszString = new char[m_nBufferSize];
    memset(m_lpszString, 0, m_nBufferSize);

    m_nCursorPos = 0;

    return LTTRUE;
}

void CLTGUIEditCtrl::Destroy()
{
    if (m_lpszString)
    {
        delete [] m_lpszString;
        m_lpszString = LTNULL;
    }

    if (m_hDescription)
    {
        m_pClientDE->FreeString(m_hDescription);
        m_hDescription = LTNULL;
    }
}

// The caller's buffer must hold m_nBufferSize bytes, because saving copies with strcpy
void CLTGUIEditCtrl::UpdateData(LTBOOL bSaveAndValidate)
{
    if (!m_pStringValue)
        return;

    if (bSaveAndValidate)
    {
        if (!m_lpszString)
            return;

        strcpy(m_pStringValue, m_lpszString);
    }
    else
    {
        SetText(m_pStringValue);
    }
}

//////////////////////////////////////////////////////////////////////
// Text
//////////////////////////////////////////////////////////////////////

void CLTGUIEditCtrl::SetFont(CLTGUIFont *pFont)
{
    m_pFont = pFont;
}

// strncpy leaves a string that is too long unterminated, as in the original. The cursor goes to the end
void CLTGUIEditCtrl::SetText(char *lpszString)
{
    if (lpszString)
    {
        strncpy(m_lpszString, lpszString, m_nBufferSize);

        m_nCursorPos = (int)strlen(m_lpszString);
    }
}

//////////////////////////////////////////////////////////////////////
// Size
//////////////////////////////////////////////////////////////////////

// The edited text's width only, without the description or the offset, as in the original
int CLTGUIEditCtrl::GetWidth()
{
    if (!m_pFont)       return 0;
    if (!m_lpszString)  return 0;

    HSTRING hString = m_pClientDE->CreateString(m_lpszString);

    LTIntPt extents = m_pFont->GetTextExtents(hString);

    m_pClientDE->FreeString(hString);

    return extents.x;
}

int CLTGUIEditCtrl::GetHeight()
{
    if (!m_pFont)
        return 0;

    return m_pFont->GetHeight();
}

//////////////////////////////////////////////////////////////////////
// Rendering
//////////////////////////////////////////////////////////////////////

/*
    Right alignment moves the description's pen but still draws it justified left, as in the original.
    The cursor is an underscore in its own color. A menu font picks its image by GetState().
*/
void CLTGUIEditCtrl::Render(HSURFACE hDestSurf)
{
    if (!m_pFont)       return;
    if (!m_lpszString)  return;

    HLTCOLOR color = GetCurrentColor();
    const LTBOOL bMenu = m_pFont->IsMenuFriendly();
    const int nState = bMenu ? GetState() : 0;

    if (m_hDescription)
    {
        int nX = m_pos.x;

        if (m_nAlignment == LTF_JUSTIFY_RIGHT)
            nX = m_nTextOffset + m_pos.x - 25;

        if (bMenu)
            m_pFont->DrawMenu(m_hDescription, hDestSurf, nX, m_pos.y, LTF_JUSTIFY_LEFT, nState);
        else
            m_pFont->Draw(m_hDescription, hDestSurf, nX, m_pos.y, LTF_JUSTIFY_LEFT, color);
    }

    HSTRING hString = m_pClientDE->CreateString(m_lpszString);

    if (bMenu)
        m_pFont->DrawMenu(hString, hDestSurf, m_nTextOffset + m_pos.x, m_pos.y,
                          LTF_JUSTIFY_LEFT, nState);
    else
        m_pFont->Draw(hString, hDestSurf, m_nTextOffset + m_pos.x, m_pos.y,
                      LTF_JUSTIFY_LEFT, color);

    if (IsCursorOn())
    {
        LTIntPt extents = m_pFont->GetTextExtents(hString);

        m_pFont->Draw((char *)"_", hDestSurf,
                      m_nTextOffset + m_pos.x + extents.x, m_pos.y,
                      LTF_JUSTIFY_LEFT, m_hCursorColor);
    }

    m_pClientDE->FreeString(hString);
}

//////////////////////////////////////////////////////////////////////
// The cursor
//////////////////////////////////////////////////////////////////////

void CLTGUIEditCtrl::EnableCursor(float fToggleTime, HLTCOLOR hColor)
{
    m_bCursorEnabled = LTTRUE;
    m_fCursorTime    = fToggleTime;
    m_hCursorColor   = hColor;
}

// Shown only while selected, because only then does the control get characters.
// The blink follows the engine clock, and a toggle time of zero or less is a solid cursor
LTBOOL CLTGUIEditCtrl::IsCursorOn()
{
    if (!m_bCursorEnabled)  return LTFALSE;
    if (!m_bSelected)       return LTFALSE;
    if (!m_pClientDE)       return LTFALSE;

    if (m_fCursorTime <= 0.0f)
        return LTTRUE;

    float fPeriod = m_fCursorTime * 2.0f;
    float fPhase  = (float)fmod((double)m_pClientDE->GetTime(), (double)fPeriod);

    return (fPhase < m_fCursorTime) ? LTTRUE : LTFALSE;
}

//////////////////////////////////////////////////////////////////////
// Editing
//////////////////////////////////////////////////////////////////////

// A buffer of N holds N-2 characters, as in the original
void CLTGUIEditCtrl::AddCharacter(char c)
{
    if (!m_lpszString)
        return;

    if ((int)strlen(m_lpszString) + 1 >= m_nBufferSize - 1)
        return;

    int nLen = (int)strlen(m_lpszString);

    m_lpszString[nLen]     = c;
    m_lpszString[nLen + 1] = '\0';

    m_nCursorPos = nLen + 1;
}

void CLTGUIEditCtrl::RemoveCharacter()
{
    if (!m_lpszString)
        return;

    int nLen = (int)strlen(m_lpszString) - 1;

    if (nLen < 0)
        return;

    m_lpszString[nLen] = '\0';

    m_nCursorPos = nLen;
}

//////////////////////////////////////////////////////////////////////
// Input
//////////////////////////////////////////////////////////////////////

// Handles backspace and swallows every key, so the folder's menu doesn't move while typing
LTBOOL CLTGUIEditCtrl::HandleKeyDown(int key, int rep)
{
    if (CLTGUICtrl::HandleKeyDown(key, rep))
        return LTTRUE;

    if (key == 0x08)                                    // VK_BACK
    {
        RemoveCharacter();
        return LTTRUE;
    }

    return LTTRUE;
}

// Control characters are dropped, because HandleKeyDown handles backspace. NOLF uses only kInputAll
LTBOOL CLTGUIEditCtrl::HandleChar(char c)
{
    if (c < 0x20 || c == 0x7F)
        return LTFALSE;

    switch (m_eInputMode)
    {
        case kInputAlphaNumeric:
            if (!isalnum((unsigned char)c) && c != ' ')
                return LTFALSE;
            break;

        case kInputAlphaOnly:
            if (!isalpha((unsigned char)c) && c != ' ')
                return LTFALSE;
            break;

        case kInputNumberOnly:
            if (!isdigit((unsigned char)c))
                return LTFALSE;
            break;

        case kInputFileFriendly:
            if (strchr("\\/:*?\"<>|", c) != LTNULL)
                return LTFALSE;
            break;

        case kInputAll:
        default:
            break;
    }

    AddCharacter(c);

    return LTTRUE;
}

// True when there was a handler to send to
LTBOOL CLTGUIEditCtrl::OnEnter()
{
    if (!m_pCommandHandler)
        return LTFALSE;

    m_pCommandHandler->SendCommand(m_dwCommandID, m_dwParam1, m_dwParam2);

    return LTTRUE;
}

void CLTGUIEditCtrl::OnSelChange()
{
    if (!m_bSelected)
    {
        StartFade();
    }
}
