// lt2_ltguitextitemctrl.cpp: CLTGUITextItemCtrl, the workhorse of NOLF's menus
//
//////////////////////////////////////////////////////////////////////

/*
    The bodies follow the LT1 library's. LT2 has one font where LT1 had an array, so only LT1's solid draw
    is kept, and the fade is always a color ramp. The fixed width and its CalculateSize() are LT2's.
*/

#include "ltguimgr.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

// m_pFont and m_pnValue are zeroed too, because Render tests m_pFont before the control is created
CLTGUITextItemCtrl::CLTGUITextItemCtrl()
{
    m_pFont           = LTNULL;
    m_dwWidth         = 0;
    m_dwHeight        = 0;
    m_bFixedWidth     = LTFALSE;
    m_pnValue         = LTNULL;
    m_nSelIndex       = 0;
    m_pCommandHandler = LTNULL;
}

CLTGUITextItemCtrl::~CLTGUITextItemCtrl()
{
    Destroy();
}

//////////////////////////////////////////////////////////////////////
// Creation
//////////////////////////////////////////////////////////////////////

// The string is added before SetFont, because SetFont measures it to size the control
LTBOOL CLTGUITextItemCtrl::Create(ILTClient *pClientDE, uint32 dwCommandID, HSTRING hText,
                                  CLTGUIFont *pFont, CLTGUICommandHandler *pCommandHandler,
                                  int *pnValue, uint32 dwParam1, uint32 dwParam2)
{
    m_pClientDE       = pClientDE;
    m_pCommandHandler = pCommandHandler;

    CLTGUICtrl::Create(dwCommandID, dwParam1, dwParam2);

    if (hText)
    {
        AddString(hText);
    }

    if (!SetFont(pFont))
    {
        Destroy();
        return LTFALSE;
    }

    m_pnValue = pnValue;

    return LTTRUE;
}

// RemoveAll only, because this control never sets m_bCreated
void CLTGUITextItemCtrl::Destroy()
{
    RemoveAll();
}

// TRUE reads the control into the variable and FALSE writes the control, as in MFC
void CLTGUITextItemCtrl::UpdateData(LTBOOL bSaveAndValidate)
{
    if (!m_pnValue)
        return;

    if (bSaveAndValidate)
    {
        *m_pnValue = m_nSelIndex;
    }
    else
    {
        SetSelIndex(*m_pnValue);
    }
}

//////////////////////////////////////////////////////////////////////
// Strings
//////////////////////////////////////////////////////////////////////

// The control keeps a copy, so the caller still owns the handle it passed in
void CLTGUITextItemCtrl::AddString(HSTRING hString)
{
    if (!hString)       return;
    if (!m_pClientDE)   return;

    m_stringArray.Add(m_pClientDE->CopyString(hString));
}

// Formats a temporary, adds a copy of it and frees it
void CLTGUITextItemCtrl::AddString(int messageCode)
{
    if (!m_pClientDE)
        return;

    HSTRING hString = m_pClientDE->FormatString(messageCode);

    AddString(hString);

    m_pClientDE->FreeString(hString);
}

HSTRING CLTGUITextItemCtrl::GetString(int nIndex)
{
    return m_stringArray[nIndex];
}

void CLTGUITextItemCtrl::RemoveString(int nIndex)
{
    if (m_pClientDE)
    {
        m_pClientDE->FreeString(m_stringArray[nIndex]);
    }

    m_stringArray.Remove(nIndex);
}

void CLTGUITextItemCtrl::RemoveAll()
{
    while (m_stringArray.GetSize() > 0)
    {
        RemoveString(0);
    }
}

// No clamp, as in the original
void CLTGUITextItemCtrl::SetSelIndex(int nIndex)
{
    m_nSelIndex = nIndex;
}

//////////////////////////////////////////////////////////////////////
// Font and size
//////////////////////////////////////////////////////////////////////

// Also sizes the control. A null font fails, and so does Create
LTBOOL CLTGUITextItemCtrl::SetFont(CLTGUIFont *pFont)
{
    if (!pFont)
        return LTFALSE;

    m_pFont = pFont;

    CalculateSize();

    return LTTRUE;
}

/*
    Measures the selected string, not the widest one, so the width changes as the control cycles.
    A fixed width is kept and only the height is measured, because wrapping decides the line count.
*/
void CLTGUITextItemCtrl::CalculateSize()
{
    if (!m_pFont)
        return;

    if (m_stringArray.GetSize() == 0)
    {
        if (!m_bFixedWidth)
            m_dwWidth = 0;

        m_dwHeight = m_pFont->GetHeight();
        return;
    }

    if (m_bFixedWidth)
    {
        LTIntPt extents = m_pFont->GetTextExtentsFormat(m_stringArray[m_nSelIndex],
                                                        (int)m_dwWidth);
        m_dwHeight = extents.y;
        return;
    }

    LTIntPt extents = m_pFont->GetTextExtents(m_stringArray[m_nSelIndex]);

    m_dwWidth  = extents.x;
    m_dwHeight = extents.y;
}

//////////////////////////////////////////////////////////////////////
// Rendering
//////////////////////////////////////////////////////////////////////

/*
    A menu font picks its normal, selected or disabled image by GetState(), as AVP2's library does.
    Any other font fades its color, and a control of fixed width wraps to its width.
*/
void CLTGUITextItemCtrl::Render(HSURFACE hDestSurf)
{
    if (!m_pFont)                       return;
    if (m_nSelIndex < 0)                return;
    if (m_stringArray.GetSize() == 0)   return;

    if (m_pFont->IsMenuFriendly())
    {
        int nState = GetState();
        if (m_bFixedWidth)
            m_pFont->DrawMenuFormat(m_stringArray[m_nSelIndex], hDestSurf,
                                    m_pos.x, m_pos.y, (int)m_dwWidth, nState);
        else
            m_pFont->DrawMenu(m_stringArray[m_nSelIndex], hDestSurf,
                              m_pos.x, m_pos.y, LTF_JUSTIFY_LEFT, nState);
        return;
    }

    if (m_bFixedWidth)
    {
        m_pFont->DrawFormat(m_stringArray[m_nSelIndex], hDestSurf,
                            m_pos.x, m_pos.y, (int)m_dwWidth,
                            GetCurrentColor());
        return;
    }

    m_pFont->Draw(m_stringArray[m_nSelIndex], hDestSurf,
                  m_pos.x, m_pos.y, LTF_JUSTIFY_LEFT,
                  GetCurrentColor());
}

//////////////////////////////////////////////////////////////////////
// Input
//////////////////////////////////////////////////////////////////////

// True when the control used the key: a handler to send to, or strings to cycle
LTBOOL CLTGUITextItemCtrl::OnEnter()
{
    if (!m_pCommandHandler)
        return LTFALSE;

    m_pCommandHandler->SendCommand(m_dwCommandID, m_dwParam1, m_dwParam2);

    return LTTRUE;
}

/*
    Cycles through the strings, wrapping at both ends. It goes through SetSelIndex() because the cycle control
    overrides it to notify a change, and it resizes the control because NOLF tests clicks against its width.
*/
LTBOOL CLTGUITextItemCtrl::OnLeft()
{
    if (m_stringArray.GetSize() == 0)
        return LTFALSE;

    int nNewIndex = m_nSelIndex - 1;

    if (nNewIndex < 0)
        nNewIndex = (int)m_stringArray.GetSize() - 1;

    SetSelIndex(nNewIndex);
    CalculateSize();

    return LTTRUE;
}

LTBOOL CLTGUITextItemCtrl::OnRight()
{
    if (m_stringArray.GetSize() == 0)
        return LTFALSE;

    int nNewIndex = m_nSelIndex + 1;

    if (nNewIndex >= (int)m_stringArray.GetSize())
        nNewIndex = 0;

    SetSelIndex(nNewIndex);
    CalculateSize();

    return LTTRUE;
}

// Starts fading when the control stops being selected
void CLTGUITextItemCtrl::OnSelChange()
{
    if (!m_bSelected)
    {
        StartFade();
    }
}
