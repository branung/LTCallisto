// lt2_ltguicyclectrl.cpp: CLTGUICycleCtrl and CLTGUIOnOffCtrl
//
//////////////////////////////////////////////////////////////////////

/*
    The cycle control is new in LT2, and LT2 made the on/off control a cycle control, so neither follows
    an LT1 body. Both follow LT2's declarations, NOLF's callers and LT1's on/off column layout.
*/

#include "ltguimgr.h"

//////////////////////////////////////////////////////////////////////
// CLTGUICycleCtrl: construction
//////////////////////////////////////////////////////////////////////

// The inherited command members hold the change notification, so OnEnter cycles instead of sending
CLTGUICycleCtrl::CLTGUICycleCtrl()
{
    m_hHeaderText  = LTNULL;
    m_nHeaderWidth = 0;
    m_nSpacerWidth = 0;
    m_nAlign       = LTF_JUSTIFY_LEFT;
    m_bInUpdate    = LTFALSE;
}

// The header string is freed here, because LT2's header gives this class no Destroy() of its own
CLTGUICycleCtrl::~CLTGUICycleCtrl()
{
    if (m_hHeaderText && m_pClientDE)
    {
        m_pClientDE->FreeString(m_hHeaderText);
        m_hHeaderText = LTNULL;
    }
}

//////////////////////////////////////////////////////////////////////
// CLTGUICycleCtrl: creation
//////////////////////////////////////////////////////////////////////

/*
    The value column starts after the header width and the spacer, because NOLF's callers pass two
    numbers that sum to the column. The header is drawn apart from the array, which holds only the values.
*/
LTBOOL CLTGUICycleCtrl::Create(ILTClient *pClientDE, HSTRING hText, CLTGUIFont *pFont,
                               int nHeaderWidth, int nSpacerWidth, int *pnValue,
                               int alignment)
{
    if (!pClientDE)
        return LTFALSE;

    m_pClientDE    = pClientDE;
    m_nHeaderWidth = nHeaderWidth;
    m_nSpacerWidth = nSpacerWidth;
    m_nAlign       = alignment;

    if (hText)
    {
        m_hHeaderText = pClientDE->CopyString(hText);
    }

    if (!SetFont(pFont))
    {
        Destroy();
        return LTFALSE;
    }

    m_pnValue = pnValue;

    return LTTRUE;
}

// Writes the inherited slots directly, because CLTGUICtrl::Create would create the control again
void CLTGUICycleCtrl::NotifyOnChange(uint32 dwCommandID, CLTGUICommandHandler *pCommandHandler,
                                     uint32 dwParam1, uint32 dwParam2)
{
    m_dwCommandID     = dwCommandID;
    m_dwParam1        = dwParam1;
    m_dwParam2        = dwParam2;
    m_pCommandHandler = pCommandHandler;
}

//////////////////////////////////////////////////////////////////////
// CLTGUICycleCtrl: selection
//////////////////////////////////////////////////////////////////////

// A selection change notifies, except inside UpdateData, because loading saved settings isn't the user changing them
void CLTGUICycleCtrl::SetSelIndex(int nIndex)
{
    CLTGUITextItemCtrl::SetSelIndex(nIndex);

    CalculateSize();

    if (!m_bInUpdate && m_pCommandHandler)
    {
        m_pCommandHandler->SendCommand(m_dwCommandID, m_dwParam1, m_dwParam2);
    }
}

void CLTGUICycleCtrl::UpdateData(LTBOOL bSaveAndValidate)
{
    m_bInUpdate = LTTRUE;

    CLTGUITextItemCtrl::UpdateData(bSaveAndValidate);

    m_bInUpdate = LTFALSE;
}

//////////////////////////////////////////////////////////////////////
// CLTGUICycleCtrl: size and rendering
//////////////////////////////////////////////////////////////////////

// The width spans both columns so the folder's hit test covers the value. NOLF gives no cycle control a fixed width
void CLTGUICycleCtrl::CalculateSize()
{
    if (!m_pFont)
        return;

    int nValueWidth = 0;
    int nHeight     = m_pFont->GetHeight();

    if (m_stringArray.GetSize() > 0)
    {
        LTIntPt extents = m_pFont->GetTextExtents(m_stringArray[m_nSelIndex]);

        nValueWidth = extents.x;

        if (extents.y > nHeight)
            nHeight = extents.y;
    }

    if (m_hHeaderText)
    {
        LTIntPt extents = m_pFont->GetTextExtents(m_hHeaderText);

        if (extents.y > nHeight)
            nHeight = extents.y;
    }

    m_dwWidth  = (uint32)(m_nHeaderWidth + m_nSpacerWidth + nValueWidth);
    m_dwHeight = (uint32)nHeight;
}

/*
    m_nAlign justifies the header within its column, and the value is drawn justified left in its own,
    so the value doesn't jump as it cycles. Draw takes x as the anchor, so the anchor is computed.
    A menu font picks its image by GetState().
*/
void CLTGUICycleCtrl::Render(HSURFACE hDestSurf)
{
    if (!m_pFont)
        return;

    HLTCOLOR color = GetCurrentColor();
    const LTBOOL bMenu = m_pFont->IsMenuFriendly();
    const int nState = bMenu ? GetState() : 0;

    if (m_hHeaderText)
    {
        int nAnchorX = m_pos.x;

        if (m_nAlign == LTF_JUSTIFY_CENTER)
            nAnchorX = m_pos.x + m_nHeaderWidth / 2;
        else if (m_nAlign == LTF_JUSTIFY_RIGHT)
            nAnchorX = m_pos.x + m_nHeaderWidth;

        if (bMenu)
            m_pFont->DrawMenu(m_hHeaderText, hDestSurf, nAnchorX, m_pos.y, m_nAlign, nState);
        else
            m_pFont->Draw(m_hHeaderText, hDestSurf, nAnchorX, m_pos.y, m_nAlign, color);
    }

    if (m_stringArray.GetSize() > 0)
    {
        if (bMenu)
            m_pFont->DrawMenu(m_stringArray[m_nSelIndex], hDestSurf,
                              m_pos.x + m_nHeaderWidth + m_nSpacerWidth, m_pos.y,
                              LTF_JUSTIFY_LEFT, nState);
        else
            m_pFont->Draw(m_stringArray[m_nSelIndex], hDestSurf,
                          m_pos.x + m_nHeaderWidth + m_nSpacerWidth, m_pos.y,
                          LTF_JUSTIFY_LEFT, color);
    }
}

//////////////////////////////////////////////////////////////////////
// CLTGUIOnOffCtrl
//////////////////////////////////////////////////////////////////////

// A cycle control with two values: index 0 is off and 1 is on
CLTGUIOnOffCtrl::CLTGUIOnOffCtrl()
{
    m_bOn     = LTFALSE;
    m_pbValue = LTNULL;
    m_hStrOn  = LTNULL;
    m_hStrOff = LTNULL;
}

CLTGUIOnOffCtrl::~CLTGUIOnOffCtrl()
{
    if (m_pClientDE)
    {
        if (m_hStrOn)   m_pClientDE->FreeString(m_hStrOn);
        if (m_hStrOff)  m_pClientDE->FreeString(m_hStrOff);
    }

    m_hStrOn  = LTNULL;
    m_hStrOff = LTNULL;
}

// LT1's label column and 25-wide spacer, so the value starts at nRightColumnOffset
LTBOOL CLTGUIOnOffCtrl::Create(ILTClient *pClientDE, HSTRING hString, CLTGUIFont *pFont,
                               int nRightColumnOffset, LTBOOL *pbValue, int alignment)
{
    if (!CLTGUICycleCtrl::Create(pClientDE, hString, pFont,
                                 nRightColumnOffset - 25, 25, LTNULL, alignment))
    {
        return LTFALSE;
    }

    m_hStrOff = pClientDE->CreateString("OFF");
    m_hStrOn  = pClientDE->CreateString("ON");

    RemoveAll();
    AddString(m_hStrOff);
    AddString(m_hStrOn);

    m_pbValue = pbValue;

    SetOn(LTFALSE);

    return LTTRUE;
}

// This hides the cycle control's UpdateData, so it guards SetOn() itself against notifying
void CLTGUIOnOffCtrl::UpdateData(LTBOOL bSaveAndValidate)
{
    if (!m_pbValue)
        return;

    if (bSaveAndValidate)
    {
        *m_pbValue = m_bOn;
    }
    else
    {
        m_bInUpdate = LTTRUE;
        SetOn(*m_pbValue);
        m_bInUpdate = LTFALSE;
    }
}

// Goes through SetSelIndex, so a toggle notifies
void CLTGUIOnOffCtrl::SetOn(LTBOOL bOn)
{
    m_bOn = bOn;

    SetSelIndex(bOn ? 1 : 0);
}

//////////////////////////////////////////////////////////////////////
// CLTGUIOnOffCtrl: the value strings
//////////////////////////////////////////////////////////////////////

// Rebuilds the array only once both strings exist, because one alone would put on at index 0
void CLTGUIOnOffCtrl::SetOnString(HSTRING hStrOn)
{
    if (!m_pClientDE || !hStrOn)
        return;

    if (m_hStrOn)
        m_pClientDE->FreeString(m_hStrOn);

    m_hStrOn = m_pClientDE->CopyString(hStrOn);

    if (m_hStrOff && m_hStrOn)
    {
        RemoveAll();
        AddString(m_hStrOff);
        AddString(m_hStrOn);

        // A relabel isn't a change, so it doesn't notify. NOLF's Controls screen
        // sets the strings after NotifyOnChange and would crash on the notification
        const LTBOOL bWasInUpdate = m_bInUpdate;
        m_bInUpdate = LTTRUE;
        SetOn(m_bOn);
        m_bInUpdate = bWasInUpdate;
    }
}

void CLTGUIOnOffCtrl::SetOffString(HSTRING hStrOff)
{
    if (!m_pClientDE || !hStrOff)
        return;

    if (m_hStrOff)
        m_pClientDE->FreeString(m_hStrOff);

    m_hStrOff = m_pClientDE->CopyString(hStrOff);

    if (m_hStrOff && m_hStrOn)
    {
        RemoveAll();
        AddString(m_hStrOff);
        AddString(m_hStrOn);

        // A relabel isn't a change, so it doesn't notify
        const LTBOOL bWasInUpdate = m_bInUpdate;
        m_bInUpdate = LTTRUE;
        SetOn(m_bOn);
        m_bInUpdate = bWasInUpdate;
    }
}

// Formats a temporary, sets a copy of it and frees it
void CLTGUIOnOffCtrl::SetOnString(int nStrOnID)
{
    if (!m_pClientDE)
        return;

    HSTRING hString = m_pClientDE->FormatString(nStrOnID);

    SetOnString(hString);

    m_pClientDE->FreeString(hString);
}

void CLTGUIOnOffCtrl::SetOffString(int nStrOffID)
{
    if (!m_pClientDE)
        return;

    HSTRING hString = m_pClientDE->FormatString(nStrOffID);

    SetOffString(hString);

    m_pClientDE->FreeString(hString);
}
