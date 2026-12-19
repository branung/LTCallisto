#include "clientheaders.h"
#include "JoystickMenu.h"
#include "TextHelper.h"
#include "ClientRes.h"
#include "RiotMenu.h"
#include "ClientUtilities.h"
#include "RiotClientShell.h"
#include <stdio.h>

extern CommandID g_CommandArray[];

#define ID_LOOKSENS			0
#define ID_INVERTLOOK		1
#define ID_SWAPSTICKS		2
#define ID_MENUQUICKSAVES	3
#define ID_PADFIRST			4
#define ID_RESET			(ID_PADFIRST + NUM_PAD_CONTROLS)
#define ID_BACK				(ID_RESET + 1)
#define NUM_JOY_ITEMS		(ID_BACK + 1)

static_assert(NUM_JOY_ITEMS <= MAX_GENERIC_ITEMS, "the Joystick menu's rows overflow m_GenericItem");

// Start and Back are not rows. The engine sends them as keys: Start is Escape and Back is F1, the mission log.

// The pad's controls, as the engine names them
struct PadControl
{
	const char	*m_pLabel;
	const char	*m_pTrigger;
	LTBOOL		m_bAnalogTrigger;	// bound over a range: past a quarter pull
};

static const PadControl s_aPadControls[NUM_PAD_CONTROLS] =
{
	{ "right trigger",		"Right Trigger",	LTTRUE  },
	{ "left trigger",		"Left Trigger",		LTTRUE  },
	{ "a button",			"Button 0",			LTFALSE },
	{ "b button",			"Button 1",			LTFALSE },
	{ "x button",			"Button 2",			LTFALSE },
	{ "y button",			"Button 3",			LTFALSE },
	{ "left bumper",		"Button 4",			LTFALSE },
	{ "right bumper",		"Button 5",			LTFALSE },
	{ "left stick click",	"Button 8",			LTFALSE },
	{ "right stick click",	"Button 9",			LTFALSE },
	{ "d-pad up",			"Button 12",		LTFALSE },
	{ "d-pad down",			"Button 13",		LTFALSE },
	{ "d-pad left",			"Button 14",		LTFALSE },
	{ "d-pad right",		"Button 15",		LTFALSE },
};

// A modern pad's layout when nothing has bound the joystick, in the shape of Shogo's own analog profiles.
// The sticks are bound by ApplyPadSticks. A saved PadDefaultLayout older than this one is replaced.
#define PAD_DEFAULT_LAYOUT	3

static const char *s_aDefaultPadBindings[] =
{
	"AddAction AxisYaw -10001",
	"AddAction AxisPitch -10002",
	"AddAction AxisLeftRight -10003",
	"AddAction AxisForwardBackward -10004",

	"rangebind \"##joystick\" \"Right Trigger\" 16384 65535 \"Fire\"",
	"rangebind \"##joystick\" \"Left Trigger\" 16384 65535 \"TractorBeam\"",
	"rangebind \"##joystick\" \"Button 0\" 0 0 \"Jump\"",
	"rangebind \"##joystick\" \"Button 1\" 0 0 \"Duck\"",
	"rangebind \"##joystick\" \"Button 2\" 0 0 \"VehicleModeToggle\"",
	"rangebind \"##joystick\" \"Button 3\" 0 0 \"DoubleJump\"",
	"rangebind \"##joystick\" \"Button 4\" 0 0 \"PrevWeapon\"",
	"rangebind \"##joystick\" \"Button 5\" 0 0 \"NextWeapon\"",
	"rangebind \"##joystick\" \"Button 8\" 0 0 \"RunLock\"",
	"rangebind \"##joystick\" \"Button 9\" 0 0 \"CenterView\"",
	"rangebind \"##joystick\" \"Button 12\" 0 0 \"ShowOrdinance\"",
	"rangebind \"##joystick\" \"Button 13\" 0 0 \"ChaseView\"",
	"rangebind \"##joystick\" \"Button 15\" 0 0 \"FragCount\"",
};

#define DEFAULT_LOOK_SENSITIVITY	5

static float JoystickMenuVar (ILTClient* pClientDE, const char* pName, float fDefault)
{
	HCONSOLEVAR hVar = pClientDE->GetConsoleVar ((char*)pName);
	return hVar ? pClientDE->GetVarValueFloat (hVar) : fDefault;
}

// check if a binding with the given action name exists (only checks first action!)
LTBOOL JoystickMenuDoesBindingExist(ILTClient *pClientDE, char* lpszActionName)
{
	LTBOOL bBindingExists = LTFALSE;

	// Get the bindings
	DeviceBinding *pBinding=pClientDE->GetDeviceBindings(DEVICETYPE_JOYSTICK);

	// Iterate through each binding look for the one with our action name
	DeviceBinding *pCurrentBinding=pBinding;
	while (pCurrentBinding != NULL)
	{
		if (pCurrentBinding->pActionHead != NULL)
		{
			char *lpszFoundActionName=pCurrentBinding->pActionHead->strActionName;
			if (lpszFoundActionName != NULL)
			{
				if (stricmp(lpszActionName, lpszFoundActionName) == 0) bBindingExists = LTTRUE;
			}
		}
		pCurrentBinding=pCurrentBinding->pNext;
		if (pCurrentBinding == pBinding) break;
	}

	// Free the device bindings
	pClientDE->FreeDeviceBindings(pBinding);

	return bBindingExists;
}

CJoystickMenu::CJoystickMenu() : CBaseMenu()
{
	m_nSecondColumn = 0;
	m_bJoystickEnabled = LTFALSE;
	m_bJoystickMenuDisabled = LTFALSE;
	m_nLookSensitivity = DEFAULT_LOOK_SENSITIVITY;
	m_bSwapSticks = LTFALSE;
	m_bMenuQuickSaves = LTTRUE;
	for (int i = 0; i < NUM_PAD_CONTROLS; i++)
	{
		m_nControlSelections[i] = NUM_COMMANDS - 1;
	}
}

LTBOOL CJoystickMenu::Init (ILTClient* pClientDE, CRiotMenu* pRiotMenu, CBaseMenu* pParent, int nScreenWidth, int nScreenHeight)
{
	if (!pClientDE || !pRiotMenu) return LTFALSE;

	// first check to see if the joystick is enabled...if not, try once more
	// if still not enabled, set parent menu and return

	CRiotClientShell* pClientShell = pRiotMenu->GetClientShell();
	if (!pClientShell) return LTFALSE;

	if (!pClientShell->IsJoystickEnabled() && !pClientShell->EnableJoystick())
	{
		m_bJoystickEnabled = LTFALSE;
		return LTTRUE;
	}

	m_bJoystickEnabled = LTTRUE;
	m_pClientDE = pClientDE;
	m_pRiotMenu = pRiotMenu;

	m_nLookSensitivity = (int)JoystickMenuVar (pClientDE, "PadLookSensitivity", (float)DEFAULT_LOOK_SENSITIVITY);
	if (m_nLookSensitivity < 0 || m_nLookSensitivity > 10) m_nLookSensitivity = DEFAULT_LOOK_SENSITIVITY;
	m_bSwapSticks = JoystickMenuVar (pClientDE, "PadSwapSticks", 0.0f) != 0.0f;
	m_bMenuQuickSaves = JoystickMenuVar (pClientDE, "PadMenuQuickSaves", 1.0f) != 0.0f;

	// read in the JOYSTICK.CFG file
	LTRESULT hJoystickCfg = pClientDE->ReadConfigFile ("joystick.cfg");

	// The default pad layout unless a joystick.cfg chose one, and the sticks follow the menu's settings on every launch
	if (hJoystickCfg != LT_OK)
	{
		HCONSOLEVAR hLayout = pClientDE->GetConsoleVar("PadDefaultLayout");
		int nLayout = hLayout ? (int)pClientDE->GetVarValueFloat(hLayout) : 0;

		DeviceBinding *pPadBindings = pClientDE->GetDeviceBindings(DEVICETYPE_JOYSTICK);
		bool bApply = (pPadBindings == LTNULL) || (nLayout < PAD_DEFAULT_LAYOUT);
		if (pPadBindings)
			pClientDE->FreeDeviceBindings(pPadBindings);

		if (bApply)
			ApplyDefaultLayout();

		ApplyPadSticks();
	}

	// check if the joystick menu is disabled, which a retail joystick.cfg does
	m_bJoystickMenuDisabled = LTFALSE;
	{
		HCONSOLEVAR hVar;
		hVar = pClientDE->GetConsoleVar( "JoystickMenuDisabled");
		if (hVar != NULL) 
		{
			if (pClientDE->GetVarValueFloat(hVar) == 1) m_bJoystickMenuDisabled = LTTRUE;
		}
	}

	// if the fixedaxispitch variable is set make sure that the AxisPitch binding is present or clear the variable
	{
		HCONSOLEVAR hVar = pClientDE->GetConsoleVar( "FixedAxisPitch");
		if (hVar != NULL) if (pClientDE->GetVarValueFloat(hVar) == 1) 
		{
			if (!JoystickMenuDoesBindingExist(pClientDE, "AxisPitch"))
			{
				pClientDE->RunConsoleString("FixedAxisPitch 0.0");
			};
		}
	}

	m_sliderLookSensitivity.Init (pClientDE, 60, 11);
	m_sliderLookSensitivity.SetEnabled();
	m_sliderLookSensitivity.SetPos (m_nLookSensitivity);

	ReadControlSelections();

	// call the base class Init() function

	LTBOOL bSuccess = CBaseMenu::Init (pClientDE, pRiotMenu, pParent, nScreenWidth, nScreenHeight);

	if (nScreenWidth < 512)
	{
		m_nSecondColumn = 110;
	}
	else if (nScreenWidth < 640)
	{
		m_nSecondColumn = 120;
	}
	else
	{
		m_nSecondColumn = 155;
	}
	FitSecondColumn();

	return bSuccess;
}

void CJoystickMenu::ScreenDimsChanged (int nScreenWidth, int nScreenHeight)
{
	CBaseMenu::ScreenDimsChanged (nScreenWidth, nScreenHeight);

	if (nScreenWidth < 512)
	{
		m_nSecondColumn = 110;
	}
	else if (nScreenWidth < 640)
	{
		m_nSecondColumn = 120;
	}
	else
	{
		m_nSecondColumn = 155;
	}
	FitSecondColumn();
}

// Push the value column out to clear the widest caption, never pull it in
void CJoystickMenu::FitSecondColumn()
{
	const int nGap = 16;
	int nWidest = 0;
	for (int i = 0; i < ID_RESET; i++)
	{
		if ((int)m_GenericItem[i].szMenuItem.cx > nWidest)
			nWidest = (int)m_GenericItem[i].szMenuItem.cx;
	}
	if (nWidest > 0 && m_nSecondColumn < nWidest + nGap)
		m_nSecondColumn = nWidest + nGap;
}

void CJoystickMenu::Reset()
{
	if (!m_pRiotMenu || !m_pClientDE) return;

	m_sliderLookSensitivity.SetSelected (LTFALSE);

	CBaseMenu::Reset();
}

void CJoystickMenu::SelectionChanging (LTBOOL bLeaving)
{
	if (m_nSelection == ID_LOOKSENS) m_sliderLookSensitivity.SetSelected (!bLeaving);
}

void CJoystickMenu::Up()
{
	SelectionChanging (LTTRUE);
	CBaseMenu::Up();
	SelectionChanging (LTFALSE);
}

void CJoystickMenu::Down()
{
	SelectionChanging (LTTRUE);
	CBaseMenu::Down();
	SelectionChanging (LTFALSE);
}

void CJoystickMenu::Change (int nDirection)
{
	if (!m_pClientDE || !m_pRiotMenu) return;

	CRiotSettings* pSettings = m_pRiotMenu->GetSettings();
	if (!pSettings) return;

	if (m_nSelection == ID_LOOKSENS)
	{
		if (nDirection < 0 ? !m_sliderLookSensitivity.DecPos() : !m_sliderLookSensitivity.IncPos()) return;
		m_nLookSensitivity = m_sliderLookSensitivity.GetPos();

		char str[64];
		sprintf (str, "+PadLookSensitivity %d", m_nLookSensitivity);
		m_pClientDE->RunConsoleString (str);
		ApplyPadSticks();
	}
	else if (m_nSelection == ID_INVERTLOOK)
	{
		pSettings->Control[RS_CTRL_JOYINVERTY].nValue = !pSettings->Control[RS_CTRL_JOYINVERTY].nValue;
		SetValueSurface (ID_INVERTLOOK, pSettings->JoyInvertY() ? IDS_YES : IDS_NO);
		ApplyPadSticks();
	}
	else if (m_nSelection == ID_SWAPSTICKS)
	{
		m_bSwapSticks = !m_bSwapSticks;
		m_pClientDE->RunConsoleString (m_bSwapSticks ? "+PadSwapSticks 1" : "+PadSwapSticks 0");
		SetValueSurface (ID_SWAPSTICKS, m_bSwapSticks ? IDS_YES : IDS_NO);
		ApplyPadSticks();
	}
	else if (m_nSelection == ID_MENUQUICKSAVES)
	{
		// Read by CRiotClientShell::PadMenuQuickSavesShown
		m_bMenuQuickSaves = !m_bMenuQuickSaves;
		m_pClientDE->RunConsoleString (m_bMenuQuickSaves ? "+PadMenuQuickSaves 1" : "+PadMenuQuickSaves 0");
		SetValueSurface (ID_MENUQUICKSAVES, m_bMenuQuickSaves ? IDS_YES : IDS_NO);
	}
	else if (m_nSelection >= ID_PADFIRST && m_nSelection < ID_PADFIRST + NUM_PAD_CONTROLS)
	{
		int nControl = m_nSelection - ID_PADFIRST;
		int &nSel = m_nControlSelections[nControl];
		nSel += nDirection;
		if (nSel < 0) nSel = NUM_COMMANDS - 1;
		if (nSel >= NUM_COMMANDS) nSel = 0;
		SetValueSurface (m_nSelection, g_CommandArray[nSel].nStringID);
		BindPadControl (nControl);
	}
	else
	{
		return;
	}
}

void CJoystickMenu::Left()
{
	Change (-1);
	CBaseMenu::Left();
}

void CJoystickMenu::Right()
{
	Change (1);
	CBaseMenu::Right();
}

void CJoystickMenu::PageUp()
{
	SelectionChanging (LTTRUE);
	CBaseMenu::PageUp();
	SelectionChanging (LTFALSE);
}

void CJoystickMenu::PageDown()
{
	SelectionChanging (LTTRUE);
	CBaseMenu::PageDown();
	SelectionChanging (LTFALSE);
}

void CJoystickMenu::Home()
{
	SelectionChanging (LTTRUE);
	CBaseMenu::Home();
	SelectionChanging (LTFALSE);
}

void CJoystickMenu::End()
{
	SelectionChanging (LTTRUE);
	CBaseMenu::End();
	SelectionChanging (LTFALSE);
}

void CJoystickMenu::Return()
{
	if (!m_pRiotMenu) return;

	if (m_nSelection == ID_BACK)
	{
		m_pRiotMenu->SetCurrentMenu (m_pParent);
		CBaseMenu::Return();
	}
	else if (m_nSelection == ID_RESET)
	{
		CRiotSettings* pSettings = m_pRiotMenu->GetSettings();
		if (pSettings) pSettings->Control[RS_CTRL_JOYINVERTY].nValue = 0.0f;
		m_nLookSensitivity = DEFAULT_LOOK_SENSITIVITY;
		m_bSwapSticks = LTFALSE;
		m_bMenuQuickSaves = LTTRUE;
		m_sliderLookSensitivity.SetPos (m_nLookSensitivity);

		char str[64];
		sprintf (str, "+PadLookSensitivity %d", m_nLookSensitivity);
		m_pClientDE->RunConsoleString (str);
		m_pClientDE->RunConsoleString ("+PadSwapSticks 0");
		m_pClientDE->RunConsoleString ("+PadMenuQuickSaves 1");

		ApplyDefaultLayout();
		ApplyPadSticks();
		ReadControlSelections();
		RefreshValueSurfaces();
		CBaseMenu::Return();
	}
	else if (m_nSelection == ID_INVERTLOOK || m_nSelection == ID_SWAPSTICKS || m_nSelection == ID_MENUQUICKSAVES)
	{
		Change (1);
		CBaseMenu::Return();
	}
}

void CJoystickMenu::Esc()
{
	CBaseMenu::Esc();
}

void CJoystickMenu::Draw (HSURFACE hScreen, int nScreenWidth, int nScreenHeight, int nTextOffset)
{
	if (!m_pClientDE) return;

	CBaseMenu::Draw (hScreen, nScreenWidth, nScreenHeight, nTextOffset);

	int y = m_nMenuY + m_szMenuTitle.cy + m_nMenuTitleSpacing;
	for (int i = m_nTopItem; i < NUM_JOY_ITEMS; i++)
	{
		if (m_JoySettings[i].hMenuItem)
		{
			m_pClientDE->DrawSurfaceToSurfaceTransparent (hScreen, m_nSelection == i ? m_JoySettings[i].hMenuItemSelected : m_JoySettings[i].hMenuItem, LTNULL, m_nMenuX + m_nSecondColumn, y, LTNULL);
		}

		if (i == ID_LOOKSENS)
		{
			m_sliderLookSensitivity.Draw (hScreen, m_nMenuX + m_nSecondColumn, y);
		}

		y += m_GenericItem[i].szMenuItem.cy + m_nMenuSpacing;
		if (y > GetMenuAreaBottom() - (int)m_GenericItem[i].szMenuItem.cy) break;
	}
}

void CJoystickMenu::SetValueSurface (int nItem, const char* pText)
{
	if (!m_pClientDE || !m_pRiotMenu) return;

	if (m_JoySettings[nItem].hMenuItem) m_pClientDE->DeleteSurface (m_JoySettings[nItem].hMenuItem);
	if (m_JoySettings[nItem].hMenuItemSelected) m_pClientDE->DeleteSurface (m_JoySettings[nItem].hMenuItemSelected);

	m_JoySettings[nItem].hMenuItem = CTextHelper::CreateSurfaceFromString (m_pClientDE, m_pRiotMenu->GetFont08n(), pText);
	m_JoySettings[nItem].hMenuItemSelected = CTextHelper::CreateSurfaceFromString (m_pClientDE, m_pRiotMenu->GetFont08s(), pText);
	m_pClientDE->GetSurfaceDims (m_JoySettings[nItem].hMenuItem, &m_JoySettings[nItem].szMenuItem.cx, &m_JoySettings[nItem].szMenuItem.cy);
}

void CJoystickMenu::SetValueSurface (int nItem, int nStringID)
{
	if (!m_pClientDE || !m_pRiotMenu) return;

	if (m_JoySettings[nItem].hMenuItem) m_pClientDE->DeleteSurface (m_JoySettings[nItem].hMenuItem);
	if (m_JoySettings[nItem].hMenuItemSelected) m_pClientDE->DeleteSurface (m_JoySettings[nItem].hMenuItemSelected);

	m_JoySettings[nItem].hMenuItem = CTextHelper::CreateSurfaceFromString (m_pClientDE, m_pRiotMenu->GetFont08n(), nStringID);
	m_JoySettings[nItem].hMenuItemSelected = CTextHelper::CreateSurfaceFromString (m_pClientDE, m_pRiotMenu->GetFont08s(), nStringID);
	m_pClientDE->GetSurfaceDims (m_JoySettings[nItem].hMenuItem, &m_JoySettings[nItem].szMenuItem.cx, &m_JoySettings[nItem].szMenuItem.cy);
}

void CJoystickMenu::RefreshValueSurfaces()
{
	CRiotSettings* pSettings = m_pRiotMenu ? m_pRiotMenu->GetSettings() : LTNULL;
	if (!pSettings) return;

	SetValueSurface (ID_INVERTLOOK, pSettings->JoyInvertY() ? IDS_YES : IDS_NO);
	SetValueSurface (ID_SWAPSTICKS, m_bSwapSticks ? IDS_YES : IDS_NO);
	SetValueSurface (ID_MENUQUICKSAVES, m_bMenuQuickSaves ? IDS_YES : IDS_NO);
	for (int i = 0; i < NUM_PAD_CONTROLS; i++)
	{
		SetValueSurface (ID_PADFIRST + i, g_CommandArray[m_nControlSelections[i]].nStringID);
	}
}

LTBOOL CJoystickMenu::LoadSurfaces()
{
	if (!m_pClientDE || !m_pRiotMenu) return LTFALSE;

	CRiotSettings* pSettings = m_pRiotMenu->GetSettings();
	if (!pSettings) return LTFALSE;

	CBitmapFont* pFontNormal = m_pRiotMenu->GetFont08n();
	CBitmapFont* pFontSelected = m_pRiotMenu->GetFont08s();
	CBitmapFont* pFontTitle = m_pRiotMenu->GetFont12n();

	// the captions
	const char* aCaptions[ID_RESET + 1];
	aCaptions[ID_LOOKSENS] = "look sensitivity";
	aCaptions[ID_INVERTLOOK] = "invert look";
	aCaptions[ID_SWAPSTICKS] = "swap sticks";
	aCaptions[ID_MENUQUICKSAVES] = "menu quick saves";
	for (int i = 0; i < NUM_PAD_CONTROLS; i++)
	{
		aCaptions[ID_PADFIRST + i] = s_aPadControls[i].m_pLabel;
	}
	aCaptions[ID_RESET] = "reset to defaults";

	for (int i = 0; i <= ID_RESET; i++)
	{
		m_GenericItem[i].hMenuItem = CTextHelper::CreateSurfaceFromString (m_pClientDE, pFontNormal, aCaptions[i]);
		m_GenericItem[i].hMenuItemSelected = CTextHelper::CreateSurfaceFromString (m_pClientDE, pFontSelected, aCaptions[i]);
	}
	m_GenericItem[ID_BACK].hMenuItem = CTextHelper::CreateSurfaceFromString (m_pClientDE, pFontNormal, IDS_BACK);
	m_GenericItem[ID_BACK].hMenuItemSelected = CTextHelper::CreateSurfaceFromString (m_pClientDE, pFontSelected, IDS_BACK);

	// the values
	RefreshValueSurfaces();

	m_hMenuTitle = CTextHelper::CreateSurfaceFromString (m_pClientDE, pFontTitle, IDS_TITLE_JOYSTICK);
	m_pClientDE->GetSurfaceDims (m_hMenuTitle, &m_szMenuTitle.cx, &m_szMenuTitle.cy);

	// check to see that all the surfaces were created successfully

	for (int i = 0; i < NUM_JOY_ITEMS; i++)
	{
		if (!m_GenericItem[i].hMenuItem || !m_GenericItem[i].hMenuItemSelected)
		{
			UnloadSurfaces();
			return LTFALSE;
		}

		if (i == ID_LOOKSENS || i >= ID_RESET) continue;

		if (!m_JoySettings[i].hMenuItem || !m_JoySettings[i].hMenuItemSelected)
		{
			UnloadSurfaces();
			return LTFALSE;
		}
	}

	// get the main surface sizes

	for (int i = 0; i < NUM_JOY_ITEMS; i++)
	{
		m_pClientDE->GetSurfaceDims (m_GenericItem[i].hMenuItem, &m_GenericItem[i].szMenuItem.cx, &m_GenericItem[i].szMenuItem.cy);
	}

	return CBaseMenu::LoadSurfaces();
}

void CJoystickMenu::UnloadSurfaces()
{
	if (!m_pClientDE) return;

	for (int i = 0; i < NUM_JOY_ITEMS; i++)
	{
		if (m_GenericItem[i].hMenuItem) m_pClientDE->DeleteSurface (m_GenericItem[i].hMenuItem);
		if (m_GenericItem[i].hMenuItemSelected) m_pClientDE->DeleteSurface (m_GenericItem[i].hMenuItemSelected);
		m_GenericItem[i].hMenuItem = LTNULL;
		m_GenericItem[i].hMenuItemSelected = LTNULL;
		m_GenericItem[i].szMenuItem.cx = m_GenericItem[i].szMenuItem.cy = 0;

		if (m_JoySettings[i].hMenuItem) m_pClientDE->DeleteSurface (m_JoySettings[i].hMenuItem);
		if (m_JoySettings[i].hMenuItemSelected) m_pClientDE->DeleteSurface (m_JoySettings[i].hMenuItemSelected);
		m_JoySettings[i].hMenuItem = LTNULL;
		m_JoySettings[i].hMenuItemSelected = LTNULL;
	}

	if (m_hMenuTitle) m_pClientDE->DeleteSurface (m_hMenuTitle);
	m_hMenuTitle = LTNULL;

	CBaseMenu::UnloadSurfaces();
}

void CJoystickMenu::PostCalculateMenuDims()
{
	if (!m_pClientDE) return;

	FitSecondColumn();

	// get the maximum width of the menu

	int nMenuMaxWidth = 0;
	uint32 nSettingWidth, nSettingHeight;
	for (int i = 0; i < ID_RESET; i++)
	{
		int nWidth = 0;
		if (i == ID_LOOKSENS)
		{
			nWidth = m_sliderLookSensitivity.GetWidth();
		}
		else if (m_JoySettings[i].hMenuItem)
		{
			m_pClientDE->GetSurfaceDims (m_JoySettings[i].hMenuItem, &nSettingWidth, &nSettingHeight);
			nWidth = (int)nSettingWidth;
		}
		if (m_nSecondColumn + nWidth > nMenuMaxWidth)
		{
			nMenuMaxWidth = m_nSecondColumn + nWidth;
		}
	}

	m_nMenuX = GetMenuAreaLeft() + ((int)m_szMenuArea.cx - nMenuMaxWidth) / 2;
}

// Each control row shows the first action bound to its trigger, or unassigned
void CJoystickMenu::ReadControlSelections()
{
	if (!m_pClientDE) return;

	for (int i = 0; i < NUM_PAD_CONTROLS; i++)
	{
		m_nControlSelections[i] = NUM_COMMANDS - 1;
	}

	DeviceBinding* pBindings = m_pClientDE->GetDeviceBindings (DEVICETYPE_JOYSTICK);
	for (DeviceBinding* pBinding = pBindings; pBinding; pBinding = pBinding->pNext)
	{
		if (!pBinding->pActionHead) continue;
		for (int i = 0; i < NUM_PAD_CONTROLS; i++)
		{
			if (stricmp (pBinding->strTriggerName, s_aPadControls[i].m_pTrigger) == 0)
			{
				m_nControlSelections[i] = CommandToArrayPos (pBinding->pActionHead->nActionCode);
			}
		}
	}
	m_pClientDE->FreeDeviceBindings (pBindings);
}

void CJoystickMenu::BindPadControl (int nControl)
{
	if (!m_pClientDE) return;

	const PadControl &control = s_aPadControls[nControl];

	// "bind" with no actions empties the trigger, so "unassigned" leaves it empty
	char str[160];
	sprintf (str, "bind \"##joystick\" \"%s\"", control.m_pTrigger);
	m_pClientDE->RunConsoleString (str);

	int nCommand = g_CommandArray[m_nControlSelections[nControl]].nCommandID;
	if (nCommand == COMMAND_ID_UNASSIGNED) return;

	if (control.m_bAnalogTrigger)
		sprintf (str, "rangebind \"##joystick\" \"%s\" 16384 65535 \"%s\"", control.m_pTrigger, CommandName (nCommand));
	else
		sprintf (str, "rangebind \"##joystick\" \"%s\" 0 0 \"%s\"", control.m_pTrigger, CommandName (nCommand));
	m_pClientDE->RunConsoleString (str);
}

// The sticks, from the three settings. Moving also carries the movement commands past a fifth of tilt, because Shogo's analog values only cap the speed.
// Looking is a turn per 1/30 s at full tilt, 0.12 radians of yaw and 0.08 of pitch at the middle of the slider, with dead zones of a fifth of tilt.
void CJoystickMenu::ApplyPadSticks()
{
	if (!m_pClientDE || !m_pRiotMenu) return;

	CRiotSettings* pSettings = m_pRiotMenu->GetSettings();
	LTBOOL bInvert = pSettings ? pSettings->JoyInvertY() : LTFALSE;

	const char* pMoveX = m_bSwapSticks ? "Rx-axis" : "X-axis";
	const char* pMoveY = m_bSwapSticks ? "Ry-axis" : "Y-axis";
	const char* pLookX = m_bSwapSticks ? "X-axis" : "Rx-axis";
	const char* pLookY = m_bSwapSticks ? "Y-axis" : "Ry-axis";

	float fScale = 0.4f + 0.12f * (float)m_nLookSensitivity;
	float fYaw = 0.12f * fScale;
	float fPitch = 0.08f * fScale;

	char str[256];
	sprintf (str, "rangebind \"##joystick\" \"%s\" 0 0 \"AxisLeftRight\" 0.2 1.001 \"StrafeRight\" -0.2 -1.001 \"StrafeLeft\"", pMoveX);
	m_pClientDE->RunConsoleString (str);
	sprintf (str, "rangescale \"##joystick\" \"%s\" 1.0 -1.0 1.0 0.0", pMoveX);
	m_pClientDE->RunConsoleString (str);

	sprintf (str, "rangebind \"##joystick\" \"%s\" 0 0 \"AxisForwardBackward\" 0.2 1.001 \"Forward\" -0.2 -1.001 \"Backward\"", pMoveY);
	m_pClientDE->RunConsoleString (str);
	sprintf (str, "rangescale \"##joystick\" \"%s\" 1.0 1.0 -1.0 0.0", pMoveY);
	m_pClientDE->RunConsoleString (str);

	sprintf (str, "rangebind \"##joystick\" \"%s\" 0 0 \"AxisYaw\"", pLookX);
	m_pClientDE->RunConsoleString (str);
	sprintf (str, "rangescale \"##joystick\" \"%s\" %f -1.0 1.0 0.0", pLookX, fYaw);
	m_pClientDE->RunConsoleString (str);

	sprintf (str, "rangebind \"##joystick\" \"%s\" 0 0 \"AxisPitch\"", pLookY);
	m_pClientDE->RunConsoleString (str);
	sprintf (str, "rangescale \"##joystick\" \"%s\" %f %s 0.0", pLookY, fPitch, bInvert ? "1.0 -1.0" : "-1.0 1.0");
	m_pClientDE->RunConsoleString (str);

	m_pClientDE->RunConsoleString ("AxisLeftRightDeadZone 0.2");
	m_pClientDE->RunConsoleString ("AxisForwardBackwardDeadZone 0.2");
	sprintf (str, "AxisYawDeadZone %f", 0.2f * fYaw);
	m_pClientDE->RunConsoleString (str);
	sprintf (str, "AxisPitchDeadZone %f", 0.2f * fPitch);
	m_pClientDE->RunConsoleString (str);
}

// The default layout, with every pad trigger emptied first
void CJoystickMenu::ApplyDefaultLayout()
{
	if (!m_pClientDE) return;

	DeviceBinding *pPadBindings = m_pClientDE->GetDeviceBindings(DEVICETYPE_JOYSTICK);
	for (DeviceBinding *pCur = pPadBindings; pCur; pCur = pCur->pNext)
	{
		// "bind" with no actions empties a trigger
		char szClear[160];
		sprintf(szClear, "bind \"##joystick\" \"%s\"", pCur->strTriggerName);
		m_pClientDE->RunConsoleString(szClear);
	}
	if (pPadBindings)
		m_pClientDE->FreeDeviceBindings(pPadBindings);

	for (unsigned i = 0; i < sizeof(s_aDefaultPadBindings) / sizeof(s_aDefaultPadBindings[0]); ++i)
		m_pClientDE->RunConsoleString((char*)s_aDefaultPadBindings[i]);

	char szLayout[64];
	sprintf(szLayout, "+PadDefaultLayout %d", PAD_DEFAULT_LAYOUT);
	m_pClientDE->RunConsoleString(szLayout);
}
