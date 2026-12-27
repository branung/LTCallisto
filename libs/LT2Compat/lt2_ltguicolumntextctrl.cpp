// lt2_ltguicolumntextctrl.cpp: CLTGUIColumnTextCtrl
//
//////////////////////////////////////////////////////////////////////

// The LT1 library's bodies. The columns that wrap words are LT2's

#include "ltguimgr.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CLTGUIColumnTextCtrl::CLTGUIColumnTextCtrl()
{
    m_pFont           = LTNULL;
    m_dwWidth         = 0;
    m_dwHeight        = 0;
    m_pCommandHandler = LTNULL;
}

CLTGUIColumnTextCtrl::~CLTGUIColumnTextCtrl()
{
    Destroy();
}

//////////////////////////////////////////////////////////////////////
// Creation
//////////////////////////////////////////////////////////////////////

// Always succeeds, because a null font is legal here and Render skips it
LTBOOL CLTGUIColumnTextCtrl::Create(ILTClient *pClientDE, uint32 dwCommandID, CLTGUIFont *pFont,
                                    CLTGUICommandHandler *pCommandHandler,
                                    uint32 dwParam1, uint32 dwParam2)
{
    m_pClientDE       = pClientDE;
    m_pCommandHandler = pCommandHandler;

    CLTGUICtrl::Create(dwCommandID, dwParam1, dwParam2);

    SetFont(pFont);

    return LTTRUE;
}

void CLTGUIColumnTextCtrl::Destroy()
{
    RemoveAllColumns();
}

//////////////////////////////////////////////////////////////////////
// Columns
//////////////////////////////////////////////////////////////////////

// A column owns a copy of its string. The width is updated only by SetFont, as in the original
LTBOOL CLTGUIColumnTextCtrl::AddColumn(HSTRING hString, int nWidth, short nJustify)
{
    if (!hString)
        return LTFALSE;

    LTGUIColumn *pColumn = new LTGUIColumn;

    pColumn->m_nWidth   = nWidth;
    pColumn->m_hString  = m_pClientDE->CopyString(hString);
    pColumn->m_nJustify = nJustify;

    m_columnArray.Add(pColumn);

    return LTTRUE;
}

LTBOOL CLTGUIColumnTextCtrl::AddColumn(int messageCode, int nWidth, short nJustify)
{
    if (!messageCode)
        return LTFALSE;

    HSTRING hString = m_pClientDE->FormatString(messageCode);

    LTBOOL bResult = AddColumn(hString, nWidth, nJustify);

    m_pClientDE->FreeString(hString);

    return bResult;
}

/*
    Nothing in NOLF calls this. A nonzero m_nHeight marks a wrapped column, because only a wrapped column
    needs its own height. Wrapped text is justified left, because DrawFormat takes no justification.
*/
LTBOOL CLTGUIColumnTextCtrl::AddWordWrapColumn(HSTRING hString, int nWidth)
{
    if (!hString)
        return LTFALSE;

    LTGUIColumn *pColumn = new LTGUIColumn;

    pColumn->m_nWidth   = nWidth;
    pColumn->m_hString  = m_pClientDE->CopyString(hString);
    pColumn->m_nJustify = LTF_JUSTIFY_LEFT;

    if (m_pFont)
    {
        pColumn->m_nHeight = m_pFont->GetTextExtentsFormat(hString, nWidth).y;
    }

    m_columnArray.Add(pColumn);

    return LTTRUE;
}

LTBOOL CLTGUIColumnTextCtrl::AddWordWrapColumn(int messageCode, int nWidth)
{
    if (!messageCode)
        return LTFALSE;

    HSTRING hString = m_pClientDE->FormatString(messageCode);

    LTBOOL bResult = AddWordWrapColumn(hString, nWidth);

    m_pClientDE->FreeString(hString);

    return bResult;
}

// Returns a copy the caller frees, unlike CLTGUITextItemCtrl::GetString
HSTRING CLTGUIColumnTextCtrl::GetString(int nColumnIndex)
{
    return m_pClientDE->CopyString(m_columnArray[nColumnIndex]->m_hString);
}

void CLTGUIColumnTextCtrl::SetString(int nColumnIndex, HSTRING hString)
{
    m_pClientDE->FreeString(m_columnArray[nColumnIndex]->m_hString);

    m_columnArray[nColumnIndex]->m_hString = m_pClientDE->CopyString(hString);
}

void CLTGUIColumnTextCtrl::SetString(int nColumnIndex, int messageCode)
{
    if (!messageCode)
        return;

    HSTRING hString = m_pClientDE->FormatString(messageCode);

    SetString(nColumnIndex, hString);

    m_pClientDE->FreeString(hString);
}

void CLTGUIColumnTextCtrl::RemoveColumn(int nIndex)
{
    LTGUIColumn *pColumn = m_columnArray[nIndex];

    if (pColumn)
    {
        if (pColumn->m_hString)
        {
            m_pClientDE->FreeString(pColumn->m_hString);
            pColumn->m_hString = LTNULL;
        }

        delete pColumn;
    }

    m_columnArray.Remove(nIndex);
}

void CLTGUIColumnTextCtrl::RemoveAllColumns()
{
    while (m_columnArray.GetSize() > 0)
    {
        RemoveColumn(0);
    }
}

//////////////////////////////////////////////////////////////////////
// Font and size
//////////////////////////////////////////////////////////////////////

// Also sizes the control: the sum of the column widths, and the font's height or a taller wrapped column's
void CLTGUIColumnTextCtrl::SetFont(CLTGUIFont *pFont)
{
    m_pFont = pFont;

    if (pFont)
        m_dwHeight = pFont->GetHeight();
    else
        m_dwHeight = 0;

    m_dwWidth = 0;

    for (uint32 i = 0; i < m_columnArray.GetSize(); ++i)
    {
        m_dwWidth += m_columnArray[i]->m_nWidth;

        if (m_columnArray[i]->m_nHeight > (int)m_dwHeight)
            m_dwHeight = (uint32)m_columnArray[i]->m_nHeight;
    }
}

//////////////////////////////////////////////////////////////////////
// Rendering
//////////////////////////////////////////////////////////////////////

/*
    Only a column justified right moves the pen, so a centered column centers on its left edge,
    as in the original. A menu font picks its image by GetState().
*/
void CLTGUIColumnTextCtrl::Render(HSURFACE hDestSurf)
{
    if (!m_pFont)
        return;

    HLTCOLOR color = GetCurrentColor();
    const LTBOOL bMenu = m_pFont->IsMenuFriendly();
    const int nState = bMenu ? GetState() : 0;

    int nCurX = m_pos.x;

    for (uint32 i = 0; i < m_columnArray.GetSize(); ++i)
    {
        LTGUIColumn *pColumn = m_columnArray[i];

        if (pColumn->m_nHeight > 0)
        {
            if (bMenu)
                m_pFont->DrawMenuFormat(pColumn->m_hString, hDestSurf, nCurX, m_pos.y,
                                        pColumn->m_nWidth, nState);
            else
                m_pFont->DrawFormat(pColumn->m_hString, hDestSurf, nCurX, m_pos.y,
                                    pColumn->m_nWidth, color);

            nCurX += pColumn->m_nWidth;
            continue;
        }

        int nX = nCurX;

        if (pColumn->m_nJustify == LTF_JUSTIFY_RIGHT)
            nX += pColumn->m_nWidth;

        if (bMenu)
            m_pFont->DrawMenu(pColumn->m_hString, hDestSurf, nX, m_pos.y,
                              pColumn->m_nJustify, nState);
        else
            m_pFont->Draw(pColumn->m_hString, hDestSurf, nX, m_pos.y,
                          pColumn->m_nJustify, color);

        nCurX += pColumn->m_nWidth;
    }
}

//////////////////////////////////////////////////////////////////////
// Input
//////////////////////////////////////////////////////////////////////

// True when there was a handler to send to
LTBOOL CLTGUIColumnTextCtrl::OnEnter()
{
    if (!m_pCommandHandler)
        return LTFALSE;

    m_pCommandHandler->SendCommand(m_dwCommandID, m_dwParam1, m_dwParam2);

    return LTTRUE;
}

void CLTGUIColumnTextCtrl::OnSelChange()
{
    if (!m_bSelected)
    {
        StartFade();
    }
}
