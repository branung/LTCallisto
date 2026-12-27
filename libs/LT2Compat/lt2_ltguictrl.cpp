// lt2_ltguictrl.cpp: CLTGUICommandHandler and CLTGUICtrl, the roots of LT2's GUI control library
//
//////////////////////////////////////////////////////////////////////

/*
    The declarations are LT2's own header, in lithshared/ltguimgr. Only the bodies are here, because LT2's .lib
    isn't available. They follow the LT1 library's, and what LT2 added has no LT1 body and follows NOLF's callers.
*/

#include "ltguimgr.h"

//////////////////////////////////////////////////////////////////////
// Static members
//////////////////////////////////////////////////////////////////////

// Both start false, because they only cache the key state between key events
LTBOOL CLTGUICtrl::s_bShiftState = LTFALSE;
LTBOOL CLTGUICtrl::s_bCapsState  = LTFALSE;

//////////////////////////////////////////////////////////////////////
// CLTGUICommandHandler
//////////////////////////////////////////////////////////////////////

/*
    LT2's two OnCommands don't override each other. CLTGUICtrl::OnCommand takes one argument and hides
    the base's three, so SendCommand() on a control reaches the base's empty one, as LT2 declared it.
*/
CLTGUICommandHandler::CLTGUICommandHandler()
{
}

CLTGUICommandHandler::~CLTGUICommandHandler()
{
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

// Everything zero except m_bEnabled: a control is enabled until someone disables it.
// NOLF sets m_hTransColor on every control it creates
CLTGUICtrl::CLTGUICtrl()
{
    m_pClientDE     = LTNULL;
    m_dwCommandID   = 0;
    m_dwParam1      = 0;
    m_dwParam2      = 0;
    m_pParamPtr     = NULL;
    m_bCreated      = LTFALSE;
    m_pos.x         = 0;
    m_pos.y         = 0;
    m_bSelected     = LTFALSE;
    m_bEnabled      = LTTRUE;
    m_xBoxDrawAdj   = 0;
    m_dwHelpID      = 0;
    m_hTransColor   = 0;
}

CLTGUICtrl::~CLTGUICtrl()
{
}

//////////////////////////////////////////////////////////////////////
// The defaults
//////////////////////////////////////////////////////////////////////

// The base does nothing. Destroy doesn't clear m_bCreated either, because each derived Destroy does that
void CLTGUICtrl::Destroy()
{
}

void CLTGUICtrl::ResetAnimation()
{
}

// Dispatches nothing, whatever the header's comment says. The folder does the switch itself,
// so a dispatch here would fire every arrow key twice
LTBOOL CLTGUICtrl::HandleKeyDown(int key, int rep)
{
    return LTFALSE;
}

// Only a control that has captured input sees characters, and the edit control overrides this.
// False means not consumed
LTBOOL CLTGUICtrl::HandleChar(char c)
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnLeft()
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnRight()
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnUp()
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnDown()
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnEnter()
{
    return LTFALSE;
}

// The mouse handlers answer not handled, so the folder's own handling stands.
// A control that wants the mouse overrides them
LTBOOL CLTGUICtrl::OnLButtonDown(int x, int y)
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnLButtonUp(int x, int y)
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnLButtonDblClick(int x, int y)
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnRButtonDown(int x, int y)
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnRButtonUp(int x, int y)
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnRButtonDblClick(int x, int y)
{
    return LTFALSE;
}

LTBOOL CLTGUICtrl::OnMouseMove(int x, int y)
{
    return LTFALSE;
}

void CLTGUICtrl::OnCommand(uint32 dwCommandID)
{
}

void CLTGUICtrl::UpdateData(LTBOOL bSaveAndValidate)
{
}

//////////////////////////////////////////////////////////////////////
// Selection
//////////////////////////////////////////////////////////////////////

// Tells the control only when the state changed, after storing it, so OnSelChange() sees the new state
void CLTGUICtrl::Select(LTBOOL bSelected)
{
    if (m_bSelected != bSelected)
    {
        m_bSelected = bSelected;
        OnSelChange();
    }
}
