// Die Hard's menu controls: the on/off toggle, the key name table, the key binding control and
// the controls object's rebind, the text field, two list fillers and the cycling list. NOLF has none of these.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHMenu.h"

extern ILTClient* g_pLTClient;

int		DieHard_DrawString(intptr_t a, int b, int c, intptr_t d, int e);
LTBOOL	DieHard_IsFrench();
LTBOOL	DieHard_IsGerman();

// The interface manager as the controls reach it
#include "InterfaceMgr_dh.h"
extern CInterfaceMgr* g_pInterfaceMgr;

// The engine's device input record. It has the control code the NOLF SDK's DeviceInput lacks,
// and it is Jupiter's layout, which has the object id before the value.
struct DHDEVICEINPUT
{
	uint32	m_DeviceType;
	char	m_DeviceName[128];
	uint32	m_ControlType;
	char	m_ControlName[64];
	uint16	m_ControlCode;
	uint32	m_nObjectId;	// Jupiter's, not in retail's record
	uint32	m_InputValue;
};
static_assert(sizeof(DHDEVICEINPUT) == sizeof(DeviceInput), "TrackDevice fills an array of these");

#include "GameSettings_dh.h"

#define DH_MAX_BINDINGS		200

// The settings: the option setters (DHMenuMgr2_dh.cpp) and the key bindings
extern CDHGameSettings g_DHGameSettings;

// The 2D state every control's Draw sets and restores
__forceinline void DH_BeginCtrlText(LTBOOL bSelected)
{
	if (bSelected)
	{
		g_pLTClient->SetOptimized2DColor(0xff4040);
		g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	}
	else
	{
		g_pLTClient->SetOptimized2DColor(0xfff6);
		g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	}
}

__forceinline void DH_EndCtrlText()
{
	g_pLTClient->SetOptimized2DColor(0xffffff);
	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ALPHA);
}

// ----------------------------------------------------------------------- //
// The toggle
// ----------------------------------------------------------------------- //

CDHOnOffCtrl::CDHOnOffCtrl(int x, int y, int w, int h, char* szText, int bValue, intptr_t szOn, intptr_t szOff, int nId, int nFont)
	: CDHCtrl(x, y, w, h, szText, nId, 0, nFont)
{
	m_bValue = bValue;
	strncpy(m_szOn, (char*)szOn, 19);
	strncpy(m_szOff, (char*)szOff, 19);
}

CDHOnOffCtrl::~CDHOnOffCtrl()
{
}

void CDHOnOffCtrl::Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected)
{
	DH_BeginCtrlText(bSelected);
	DieHard_DrawString(m_hFont, m_nX, m_nY, (intptr_t)m_szText, 0x80000000);
	if (m_bValue)
	{
		DieHard_DrawString(m_hFont, m_nX + 240, m_nY, (intptr_t)m_szOn, 0x80000000);
	}
	else
	{
		DieHard_DrawString(m_hFont, m_nX + 240, m_nY, (intptr_t)m_szOff, 0x80000000);
	}
	DH_EndCtrlText();
}

void CDHOnOffCtrl::OnLButtonUp(int x, int y)
{
	m_bValue = !m_bValue;
}

void CDHOnOffCtrl::OnLeft(int nMenu)
{
	m_bValue = !m_bValue;
	CDHMenuMgr* pMenuMgr = &g_pInterfaceMgr->m_MenuMgr;
	pMenuMgr->HandleCommand(nMenu, m_nId, GetCommand());
}

void CDHOnOffCtrl::OnRight(int nMenu)
{
	m_bValue = !m_bValue;
	CDHMenuMgr* pMenuMgr = &g_pInterfaceMgr->m_MenuMgr;
	pMenuMgr->HandleCommand(nMenu, m_nId, GetCommand());
}

// The toggle's and the list's GetCommand and SetCommand share their bodies with the slider's and the list's
intptr_t CDHOnOffCtrl::GetCommand()
{
	return m_bValue;
}

void CDHOnOffCtrl::SetCommand(intptr_t nCommand)
{
	m_bValue = nCommand;
}

// ----------------------------------------------------------------------- //
// Key names: the names the engine gives controls, shown as the layout file's
// strings, and the French and German keyboards' punctuation.
// ----------------------------------------------------------------------- //

char* DH_TranslateKey(char* szKey)
{
	if (!strcmp("X-axis", szKey)) return (char*)g_pLocaleMgr->m_szYAxis;
	if (!strcmp("Button 0", szKey)) return (char*)g_pLocaleMgr->m_szButton0;
	if (!strcmp("Button 1", szKey)) return (char*)g_pLocaleMgr->m_szButton1;
	if (!strcmp("Left Alt", szKey)) return (char*)g_pLocaleMgr->m_szLeftAlt;
	if (!strcmp("Right Alt", szKey)) return (char*)g_pLocaleMgr->m_szRightAlt;
	if (!strcmp("Numpad 1", szKey)) return (char*)g_pLocaleMgr->m_szNumpad1;
	if (!strcmp("Numpad 2", szKey)) return (char*)g_pLocaleMgr->m_szNumpad2;
	if (!strcmp("Numpad 3", szKey)) return (char*)g_pLocaleMgr->m_szNumpad3;
	if (!strcmp("Numpad 4", szKey)) return (char*)g_pLocaleMgr->m_szNumpad4;
	if (!strcmp("Numpad 5", szKey)) return (char*)g_pLocaleMgr->m_szNumpad5;
	if (!strcmp("Numpad 6", szKey)) return (char*)g_pLocaleMgr->m_szNumpad6;
	if (!strcmp("Numpad 7", szKey)) return (char*)g_pLocaleMgr->m_szNumpad7;
	if (!strcmp("Numpad 8", szKey)) return (char*)g_pLocaleMgr->m_szNumpad8;
	if (!strcmp("Numpad 9", szKey)) return (char*)g_pLocaleMgr->m_szNumpad9;
	if (!strcmp("Numpad +", szKey)) return (char*)g_pLocaleMgr->m_szNumpadPlus;
	if (!strcmp("Numpad -", szKey)) return (char*)g_pLocaleMgr->m_szNumpadMinus;
	if (!strcmp("Numpad *", szKey)) return (char*)g_pLocaleMgr->m_szNumpadMul;
	if (!strcmp("Numpad /", szKey)) return (char*)g_pLocaleMgr->m_szNumpadDiv;
	if (!strcmp("Up Arrow", szKey)) return (char*)g_pLocaleMgr->m_szUpArrow;
	if (!strcmp("Left Arrow", szKey)) return (char*)g_pLocaleMgr->m_szLeftArrow;
	if (!strcmp("Down Arrow", szKey)) return (char*)g_pLocaleMgr->m_szDownArrow;
	if (!strcmp("Right Arrow", szKey)) return (char*)g_pLocaleMgr->m_szRightArrow;
	if (!strcmp("PgUp", szKey)) return (char*)g_pLocaleMgr->m_szPgUp;
	if (!strcmp("PgDn", szKey)) return (char*)g_pLocaleMgr->m_szPgDown;
	if (!strcmp("Home", szKey)) return (char*)g_pLocaleMgr->m_szHome;
	if (!strcmp("End", szKey)) return (char*)g_pLocaleMgr->m_szEnd;
	if (!strcmp("Backspace", szKey)) return (char*)g_pLocaleMgr->m_szBackspace;
	if (!strcmp("Tab", szKey)) return (char*)g_pLocaleMgr->m_szTab;
	if (!strcmp("Enter", szKey)) return (char*)g_pLocaleMgr->m_szEnter;
	if (!strcmp("Left Ctrl", szKey)) return (char*)g_pLocaleMgr->m_szLeftCtrl;
	if (!strcmp("Right Ctrl", szKey)) return (char*)g_pLocaleMgr->m_szRightCtrl;
	if (!strcmp("Left Shift", szKey)) return (char*)g_pLocaleMgr->m_szLeftShift;
	if (!strcmp("Right Shift", szKey)) return (char*)g_pLocaleMgr->m_szRightShift;
	if (!strcmp("Space", szKey)) return (char*)g_pLocaleMgr->m_szSpace;
	if (!strcmp("CapsLock", szKey)) return (char*)g_pLocaleMgr->m_szCapsLock;
	if (!strcmp("Wheel up", szKey)) return (char*)g_pLocaleMgr->m_szWheelUp;
	if (!strcmp("Wheel down", szKey)) return (char*)g_pLocaleMgr->m_szWheelDown;

	if (DieHard_IsFrench())
	{
		if (!strcmp("`", szKey)) return "\xb2";
		if (!strcmp("1", szKey)) return "&";
		if (!strcmp("2", szKey)) return "\xe9";
		if (!strcmp("3", szKey)) return "\"";
		if (!strcmp("4", szKey)) return "'";
		if (!strcmp("5", szKey)) return "(";
		if (!strcmp("6", szKey)) return "-";
		if (!strcmp("7", szKey)) return "\xe8";
		if (!strcmp("8", szKey)) return "_";
		if (!strcmp("9", szKey)) return "\xe7";
		if (!strcmp("0", szKey)) return "\xe0";
		if (!strcmp("-", szKey)) return ")";
		if (!strcmp("[", szKey)) return "^";
		if (!strcmp("]", szKey)) return "$";
		if (!strcmp("\\", szKey)) return "*";
		if (!strcmp("'", szKey)) return "\xf9";
		if (!strcmp(".", szKey)) return ":";
		if (!strcmp("/", szKey)) return "!";
	}
	else if (DieHard_IsGerman())
	{
		if (!strcmp("`", szKey)) return "^";
		if (!strcmp("-", szKey)) return "\xdf";
		if (!strcmp("=", szKey)) return "\xb4";
		if (!strcmp("[", szKey)) return "\xfc";
		if (!strcmp("]", szKey)) return "+";
		if (!strcmp("\\", szKey)) return "#";
		if (!strcmp(";", szKey)) return "\xf6";
		if (!strcmp("'", szKey)) return "\xe4";
		if (!strcmp("/", szKey)) return "-";
	}

	return szKey;
}

// ----------------------------------------------------------------------- //
// The key binding
// ----------------------------------------------------------------------- //

CDHBindingCtrl::CDHBindingCtrl(int x, int y, int w, int h, char* pBinding, int nId, int nFont)
	: CDHCtrl(x, y, w, h, ((DHBINDING*)pBinding)->szName, nId, 0, nFont)
{
	m_bCapturing = LTFALSE;
	m_bSkipClick = LTFALSE;
	m_pBinding = (DHBINDING*)pBinding;
}

CDHBindingCtrl::~CDHBindingCtrl()
{
}

intptr_t CDHBindingCtrl::GetCommand()
{
	return (intptr_t)m_pBinding;
}

void CDHBindingCtrl::UpdateText()
{
	if (m_bCapturing)
	{
		strcpy(m_szValue, (char*)g_pLocaleMgr->m_szPressButton);
	}
	else if (!m_pBinding->szKey[0])
	{
		strcpy(m_szValue, (char*)g_pLocaleMgr->m_szUndefined);
	}
	else
	{
		sprintf(m_szValue, "<%s>", DH_TranslateKey(m_pBinding->szKey));
	}
}

void CDHBindingCtrl::StartCapture()
{
	if (m_bCapturing) return;

	if (g_pLTClient->StartDeviceTrack(DEVICETYPE_KEYBOARD | DEVICETYPE_MOUSE | DEVICETYPE_JOYSTICK, MAX_INPUT_BUFFER_SIZE / 4) != LT_OK)
	{
		g_pLTClient->EndDeviceTrack();
		return;
	}

	m_bCapturing = LTTRUE;
	g_DHGameSettings.SetCapturing(LTTRUE);
}

int DieHard_IsWheelCode(const char* szCode);
void DieHard_GetWheelActions(char* szUp, char* szDown);
void DieHard_SetWheelActions(const char* szUp, const char* szDown);
void DieHard_ClearWheelAction(const char* szAction);

// Binds a control to a binding: unbinds whatever else had the same control,
// restores the binding's previous control, and writes autoexec.cfg. The wheel's other direction keeps its action.
int CDHGameSettings::BindWheel(int nDevice, DHBINDING* pBinding, LTBOOL bDown)
{
	char szDevice[200];
	char szCmd[500];
	char szPrevDevice[200];

	if (m_pClientDE->GetDeviceName(nDevice, szDevice, sizeof(szDevice)) != LT_OK) return 1;

	for (int i = 0; i < m_nBindings; i++)
	{
		DHBINDING* pOther = &m_aBindings[i];
		if (pOther == pBinding) continue;
		if (strcmp(pOther->szKey, pBinding->szKey)) continue;
		if (pOther->nDevice != pBinding->nDevice) continue;

		if (pOther->szKey[0])
		{
			DieHard_ClearWheelAction(pOther->szAction);
			pOther->szKey[0] = 0;
		}
		break;
	}

	if (pBinding->szPrevKey[0])
	{
		if (m_pClientDE->GetDeviceName(pBinding->nPrevDevice, szPrevDevice, sizeof(szPrevDevice)) != LT_OK) return 1;
		if (pBinding->nPrevDevice == DEVICETYPE_MOUSE && DieHard_IsWheelCode(pBinding->szPrevCode))
		{
			DieHard_ClearWheelAction(pBinding->szAction);
		}
		else
		{
			sprintf(szCmd, "rangebind \"%s\" \"%s\" 0 0 \"\"", szPrevDevice, pBinding->szPrevCode);
			m_pClientDE->RunConsoleString(szCmd);
		}
	}

	DieHard_GetWheelActions(m_szWheelUp, m_szWheelDown);

	if (pBinding->szKey[0])
	{
		if (bDown)
		{
			sprintf(m_szWheelDown, "%s", pBinding->szAction);
		}
		else
		{
			sprintf(m_szWheelUp, "%s", pBinding->szAction);
		}
	}

	DieHard_SetWheelActions(m_szWheelUp, m_szWheelDown);
	m_pClientDE->WriteConfigFile("autoexec.cfg");
	return 0;
}

void CDHBindingCtrl::OnDeviceInput(int nDevice, char* szControl, DHDEVICEINPUT* pInput, char* szCode)
{
	if (nDevice == DEVICETYPE_MOUSE && !_stricmp(szCode, "##2"))
	{
		// The wheel: one binding for both directions
		m_bCapturing = LTFALSE;
		strcpy(m_pBinding->szPrevCode, m_pBinding->szCode);
		strcpy(m_pBinding->szPrevKey, m_pBinding->szKey);
		m_pBinding->nPrevDevice = m_pBinding->nDevice;
		m_pBinding->nDevice = DEVICETYPE_MOUSE;
		strcpy(m_pBinding->szKey, szControl);
		strcpy(m_pBinding->szCode, szCode);
		g_pLTClient->EndDeviceTrack();

		if ((int)pInput->m_InputValue < 0)
		{
			strcpy(m_pBinding->szKey, "Wheel down");
			g_DHGameSettings.BindWheel(DEVICETYPE_MOUSE, m_pBinding, LTTRUE);
		}
		else
		{
			strcpy(m_pBinding->szKey, "Wheel up");
			g_DHGameSettings.BindWheel(DEVICETYPE_MOUSE, m_pBinding, LTFALSE);
		}

		g_DHGameSettings.SetCapturing(LTFALSE);
	}
	else
	{
		m_bCapturing = LTFALSE;
		strcpy(m_pBinding->szPrevCode, m_pBinding->szCode);
		strcpy(m_pBinding->szPrevKey, m_pBinding->szKey);
		m_pBinding->nPrevDevice = m_pBinding->nDevice;
		m_pBinding->nDevice = nDevice;
		strcpy(m_pBinding->szKey, szControl);
		strcpy(m_pBinding->szCode, szCode);
		g_pLTClient->EndDeviceTrack();
		g_DHGameSettings.BindControl(nDevice, m_pBinding, 1);
		g_DHGameSettings.SetCapturing(LTFALSE);
	}
}

void CDHBindingCtrl::StopCapture()
{
	m_bSkipClick = LTFALSE;
	if (m_bCapturing)
	{
		g_pLTClient->EndDeviceTrack();
		m_bCapturing = LTFALSE;
		g_DHGameSettings.SetCapturing(LTFALSE);
	}
}

void CDHBindingCtrl::PollDevices()
{
	DHDEVICEINPUT aInput[8];
	int nInput = 8;
	g_pLTClient->TrackDevice((DeviceInput*)aInput, (uint32*)&nInput);

	for (int i = 0; i < nInput; i++)
	{
		if (aInput[i].m_InputValue && aInput[i].m_DeviceType == DEVICETYPE_KEYBOARD)
		{
			if (aInput[i].m_ControlCode == 1)
			{
				StopCapture();
				return;
			}

			char szCode[20];
			sprintf(szCode, "##%d", aInput[i].m_ControlCode);
			OnDeviceInput(DEVICETYPE_KEYBOARD, aInput[i].m_ControlName, &aInput[i], szCode);
		}

		if (aInput[i].m_InputValue && aInput[i].m_DeviceType == DEVICETYPE_MOUSE)
		{
			uint16 nCode = aInput[i].m_ControlCode;
			if (nCode == 0 || nCode == 1) continue;
			if (nCode == 3) m_bSkipClick = LTTRUE;

			char szCode[20];
			sprintf(szCode, "##%d", nCode);
			OnDeviceInput(DEVICETYPE_MOUSE, aInput[i].m_ControlName, &aInput[i], szCode);
		}

		if (aInput[i].m_InputValue && aInput[i].m_DeviceType == DEVICETYPE_JOYSTICK && g_DHGameSettings.IsJoystickEnabled())
		{
			if (aInput[i].m_ControlType == 1 || aInput[i].m_ControlType == 2 || aInput[i].m_ControlType == 3 || aInput[i].m_ControlType == 4 || aInput[i].m_ControlType == 5 || aInput[i].m_ControlType == 6 || aInput[i].m_ControlType == 7) continue;

			char szCode[20];
			sprintf(szCode, "##%d", aInput[i].m_ControlCode);
			OnDeviceInput(DEVICETYPE_JOYSTICK, aInput[i].m_ControlName, &aInput[i], szCode);
		}
	}
}

void CDHBindingCtrl::Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected)
{
	if (m_bCapturing) PollDevices();
	UpdateText();

	DH_BeginCtrlText(bSelected);
	DieHard_DrawString(m_hFont, m_nX, m_nY, (intptr_t)m_szText, 0x80000000);
	DieHard_DrawString(m_hFont, m_nX + 150, m_nY, (intptr_t)m_szValue, 0x80000000);
	DH_EndCtrlText();
}

void CDHBindingCtrl::OnLButtonUp(int x, int y)
{
	if (!m_bSkipClick)
	{
		StartCapture();
	}
	else
	{
		m_bSkipClick = LTFALSE;
	}
}

void CDHBindingCtrl::OnLoseFocus()
{
	if (m_bCapturing) StopCapture();
}

// ----------------------------------------------------------------------- //
// The text field
// ----------------------------------------------------------------------- //

CDHEditCtrl::CDHEditCtrl(int x, int y, int w, int h, char* szText, intptr_t szValue, int nId, int nFont)
	: CDHCtrl(x, y, w, h, szText, nId, 0, nFont)
{
	strcpy(m_szValue, (char*)szValue);
	m_nCursor = 0;
	m_nValueX = 150;
}

CDHEditCtrl::~CDHEditCtrl()
{
}

intptr_t CDHEditCtrl::GetCommand()
{
	return (intptr_t)m_szValue;
}

void CDHEditCtrl::SetCommand(intptr_t nCommand)
{
	strcpy(m_szValue, (char*)nCommand);
}

void CDHEditCtrl::Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected)
{
	DH_BeginCtrlText(bSelected);
	DieHard_DrawString(m_hFont, m_nX, m_nY, (intptr_t)m_szText, 0x80000000);
	DieHard_DrawString(m_hFont, m_nX + m_nValueX, m_nY, (intptr_t)m_szValue, 0x80000000);
	DH_EndCtrlText();
}

void CDHEditCtrl::OnLButtonUp(int x, int y)
{
	m_bCaptured = LTTRUE;
	strcpy(m_szBackup, m_szValue);
}

void CDHEditCtrl::OnKeyDown(int nKey, int nRep)
{
	if (!m_bCaptured) return;

	int nChar = (uint8)nKey;
	switch (nChar)
	{
		case VK_RETURN:
		{
			m_bCaptured = LTFALSE;
		}
		break;

		case VK_ESCAPE:
		{
			strcpy(m_szValue, m_szBackup);
			m_bCaptured = LTFALSE;
		}
		break;

		case VK_LEFT:
		{
			m_nCursor--;
			if (m_nCursor < 0) m_nCursor = 0;
		}
		break;

		case VK_RIGHT:
		{
			m_nCursor++;
			if (m_nCursor > (int)strlen(m_szValue)) m_nCursor = strlen(m_szValue);
		}
		break;

		case VK_UP:
		case VK_DOWN:
		break;

		case VK_HOME:
		{
			m_nCursor = 0;
		}
		break;

		case VK_END:
		{
			m_nCursor = strlen(m_szValue);
		}
		break;

		case VK_DELETE:
		{
			if (!m_szValue[m_nCursor]) break;
			for (int i = m_nCursor; i < 254; i++)
			{
				m_szValue[i] = m_szValue[i + 1];
			}
		}
		break;

		case VK_BACK:
		{
			if (m_nCursor == 0) break;
			m_nCursor--;
			for (int i = m_nCursor; i < 254; i++)
			{
				m_szValue[i] = m_szValue[i + 1];
			}
		}
		break;

		default:
		{
			if ((nChar >= 'a' && nChar <= 'z') || (nChar >= 'A' && nChar <= 'Z') ||
				(nChar >= '0' && nChar <= '9') || nChar == ' ' || nChar == 0xbe || nChar == 0xbd)
			{
				int bUpper = GetKeyState(VK_CAPITAL) >> 1;
				SHORT nShift = GetKeyState(VK_SHIFT);
				nShift &= 0xfffe;
				if (nShift)
				{
					bUpper = !bUpper;
				}

				if (nChar == 0xbd) nChar = '-';

				char ch = bUpper ? toupper(nChar) : tolower(nChar);

				for (int i = 254; i > m_nCursor; i--)
				{
					m_szValue[i] = m_szValue[i - 1];
				}

				m_szValue[m_nCursor] = ch;
				m_nCursor++;
				if (m_nCursor >= 256) m_nCursor = 255;
				m_szValue[255] = 0;
			}
		}
		break;
	}
}

// ----------------------------------------------------------------------- //
// List fillers, called by the menu builder
// ----------------------------------------------------------------------- //

// The two managers' records as the fillers read them: a name and an id
struct DHListSurfaceView
{
	char*	szName;
	int		nId;
};

#include "SurfaceMgr_dh.h"
class CSurfaceMgr; extern CSurfaceMgr* g_pSurfaceMgr;

struct DHListDebrisView
{
	uint8	nId;
	char*	szName;
};

#include "DebrisMgr_dh.h"
class CDebrisMgr; extern CDebrisMgr* g_pDebrisMgr;

int DH_FillSurfaceList(CDHCycleCtrl* pList)
{
	int nRecords = g_pSurfaceMgr->GetNumSurfaces();
	for (int i = 0; i < nRecords; i++)
	{
		DHListSurfaceView* pRec = (DHListSurfaceView*)g_pSurfaceMgr->GetSurface(i);
		if (pRec) pList->AddItem(pRec->szName);
	}
	return 0;
}

int DH_FillDebrisList(CDHCycleCtrl* pList)
{
	int nRecords = g_pDebrisMgr->GetNumDebris();
	for (int i = 0; i < nRecords; i++)
	{
		DHListDebrisView* pRec = (DHListDebrisView*)g_pDebrisMgr->GetDebris(i);
		if (pRec) pList->AddItem(pRec->szName);
	}
	return 0;
}

// ----------------------------------------------------------------------- //
// The cycling list
// ----------------------------------------------------------------------- //

CDHCycleCtrl::CDHCycleCtrl(int x, int y, int w, int h, char* szText, int nCur, int nId, int nFont)
	: CDHCtrl(x, y, w, h, szText, nId, 0, nFont)
{
	m_nItems = 0;
	m_nCur = nCur;
	memset(m_aszItems, 0, sizeof(m_aszItems));
}

CDHCycleCtrl::~CDHCycleCtrl()
{
}

void CDHCycleCtrl::SetCommand(intptr_t nCommand)
{
	m_nCur = nCommand;
}

void CDHCycleCtrl::SelectItem(int n)
{
	if ((uint32)n < m_nItems) m_nCur = n;
}

void CDHCycleCtrl::AddItem(char* szText)
{
	if (m_nItems < DHCTRL_MAX_ITEMS)
	{
		strcpy(m_aszItems[m_nItems], szText);
		m_nItems++;
	}
}

void CDHCycleCtrl::Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected)
{
	DH_BeginCtrlText(bSelected);
	DieHard_DrawString(m_hFont, m_nX, m_nY, (intptr_t)m_szText, 0x80000000);
	DieHard_DrawString(m_hFont, m_nX + 170, m_nY, (intptr_t)m_aszItems[m_nCur], 0x80000000);
	DH_EndCtrlText();
}

void CDHCycleCtrl::OnLButtonUp(int x, int y)
{
	m_nCur++;
	if (m_nCur >= m_nItems) m_nCur = 0;
}

void CDHCycleCtrl::OnLeft(int nMenu)
{
	m_nCur--;
	CDHMenuMgr* pMenuMgr = &g_pInterfaceMgr->m_MenuMgr;
	pMenuMgr->HandleCommand(nMenu, m_nId, GetCommand());
}

void CDHCycleCtrl::OnRight(int nMenu)
{
	m_nCur++;
	if (m_nCur >= m_nItems) m_nCur = 0;
	CDHMenuMgr* pMenuMgr = &g_pInterfaceMgr->m_MenuMgr;
	pMenuMgr->HandleCommand(nMenu, m_nId, GetCommand());
}

// The same body as the slider's
intptr_t CDHCycleCtrl::GetCommand()
{
	return m_nCur;
}
