// Die Hard's settings object, which keeps the player's options as console variables and the key
// bindings the controls menu edits. Its role is NOLF's CGameSettings, but none of NOLF's code survives.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHMenu.h"

// Die Hard's DeviceBinding: NOLF's with a second name of 100 bytes after the trigger's
struct DHDeviceBinding
{
	char			strDeviceName[INPUTNAME_LEN];
	char			strTriggerName[INPUTNAME_LEN];
	char			strRealName[INPUTNAME_LEN];
	float			nScale;
	float			nRangeScaleMin;
	float			nRangeScaleMax;
	float			nRangeScalePreCenterOffset;
	GameAction*		pActionHead;
	DHDeviceBinding* pNext;
};

#include "GameSettingsTypes_dh.h"

#include "GameClientShell_dh.h"

#include "Music.h"

#include "Footsteps_dh.h"

#include "SFXMgr_dh.h"

#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

extern ILTClient* g_pLTClient;

void	WriteConsoleInt(char* sKey, int nValue);
void	DieHard_SendCheatMessage(uint8 nA, uint8 nB);
LTBOOL	DieHard_IsFrenchKeyboard();
void	DieHard_StopMusic();
void	DieHard_ResumeMusic();

// ----------------------------------------------------------------------- //

#include "GameSettings_dh.h"

// The save the unload made, while the engine still runs
bool CDHGameSettings::s_bSavedAtTerm = false;
void DieHard_SaveSettingsAtTerm();

CDHGameSettings g_DHGameSettings;

void DieHard_SaveSettingsAtTerm()
{
	if (CDHGameSettings::s_bSavedAtTerm) return;
	g_DHGameSettings.Save();
	CDHGameSettings::s_bSavedAtTerm = true;
}

// The three console command buffers the joystick code formats into
char g_szDieHardJoyCmd[3000];
char g_szDieHardJoyAxisCmd[3000];
char g_szDieHardJoyUnbind[3000];

// ----------------------------------------------------------------------- //

// The default bindings: an action number, its movement flag, the action and
// the name the controls menu shows, from the locale table.
int CDHGameSettings::InitBindings()
{
	m_nBindings = 0;

	if (AddBinding(0, 1, "Forward", (char*)g_pLocaleMgr->m_szForward)) return 1;
	if (AddBinding(1, 2, "Reverse", (char*)g_pLocaleMgr->m_szReverse)) return 1;
	if (AddBinding(2, 8, "Left", (char*)g_pLocaleMgr->m_szTurnLeft)) return 1;
	if (AddBinding(3, 4, "Right", (char*)g_pLocaleMgr->m_szTurnRight)) return 1;
	if (AddBinding(4, 0x10, "StrafeLeft", (char*)g_pLocaleMgr->m_szStrafeLeft)) return 1;
	if (AddBinding(5, 0x20, "StrafeRight", (char*)g_pLocaleMgr->m_szStrafeRight)) return 1;
	if (AddBinding(6, 0x40, "LookUp", (char*)g_pLocaleMgr->m_szLookUp)) return 1;
	if (AddBinding(7, 0x80, "LookDown", (char*)g_pLocaleMgr->m_szLookDown)) return 1;
	if (AddBinding(0xa, 0x800, "Duck", (char*)g_pLocaleMgr->m_szCrouch)) return 1;
	if (AddBinding(0xb, 0x400, "Jump", (char*)g_pLocaleMgr->m_szJump)) return 1;
	if (AddBinding(0xc, 0x1000, "Run", (char*)g_pLocaleMgr->m_szRun)) return 1;
	if (AddBinding(0x3f, 0x2000, "AlwaysRun", (char*)g_pLocaleMgr->m_szAlwaysRun)) return 1;
	if (AddBinding(0x16, 0, "Zippo", (char*)g_pLocaleMgr->m_szZippo)) return 1;
	if (AddBinding(0x17, 0, "Badge", (char*)g_pLocaleMgr->m_szBadge)) return 1;
	if (AddBinding(0x18, 0, "Radio", (char*)g_pLocaleMgr->m_szRadio)) return 1;
	if (AddBinding(0x14, 0, "PrimaryWeapon", (char*)g_pLocaleMgr->m_szPrimaryWeapon)) return 1;
	if (AddBinding(0x15, 0, "SecondaryWeapon", (char*)g_pLocaleMgr->m_szSecondaryWeapon)) return 1;
	if (AddBinding(0x11, 0, "Holster", (char*)g_pLocaleMgr->m_szHolster)) return 1;
	if (AddBinding(0xf, 0, "Reload", (char*)g_pLocaleMgr->m_szReload)) return 1;
	if (AddBinding(0x38, 0, "Activate", (char*)g_pLocaleMgr->m_szActivate)) return 1;
	if (AddBinding(0x3a, 0, "QuickSave", (char*)g_pLocaleMgr->m_szQuickSave)) return 1;
	if (AddBinding(0x3b, 0, "QuickLoad", (char*)g_pLocaleMgr->m_szQuickLoad)) return 1;
	if (AddBinding(0x13, 0, "Objectives", (char*)g_pLocaleMgr->m_szObjectives)) return 1;
	if (AddBinding(0x29, 0, "NextWeapon", (char*)g_pLocaleMgr->m_szNextWeapon)) return 1;
	if (AddBinding(0x2a, 0, "PrevWeapon", (char*)g_pLocaleMgr->m_szPrevWeapon)) return 1;
	if (AddBinding(0x2b, 0, "LLEAN", (char*)g_pLocaleMgr->m_szLeanLeft)) return 1;
	if (AddBinding(0x2c, 0, "RLEAN", (char*)g_pLocaleMgr->m_szLeanRight)) return 1;
	if (AddBinding(0xd, 0, "Fire1", (char*)g_pLocaleMgr->m_szFireWeapon)) return 1;
	if (AddBinding(0xe, 0, "Fire2", (char*)g_pLocaleMgr->m_szAltFire)) return 1;
	return 0;
}

int CDHGameSettings::Init(CGameClientShell* pClientShell, ILTClient* pClientDE)
{
	m_pClientDE = pClientDE;
	m_pClientShell = pClientShell;

	if (InitBindings()) return true;

	InitJoystick();
	m_bShowCrossHair = 0;

	HCONSOLEVAR hVar = m_pClientDE->GetConsoleVar("dev");
	if (hVar)
	{
		m_nDev = (int)m_pClientDE->GetVarValueFloat(hVar);
	}

	m_nGameState = 0;
	m_nDifficulty = 0;
	m_nd54c = 0;
	Load();

	// A game controller's default layout, before the menus are built, because the joystick menu shows
	// the axis slots
	ApplyPadLayout(LTFALSE);
	return 0;
}

// Message 0xf7 tells the server.
int CDHGameSettings::SetAutoPickup(int bAutoPickup)
{
	m_bAutoPickup = bAutoPickup;

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xf7);
	g_pLTClient->WriteToMessageByte(hMessage, (uint8)m_bAutoPickup);
	g_pLTClient->EndMessage(hMessage);
	return true;
}

// Message 0xf8 tells the server.
int CDHGameSettings::SetAutoReload(int bAutoReload)
{
	m_bAutoReload = bAutoReload;

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xf8);
	g_pLTClient->WriteToMessageByte(hMessage, (uint8)m_bAutoReload);
	g_pLTClient->EndMessage(hMessage);
	return true;
}

// The defaults: every option, then every key, mouse and joystick control
// unbound and Die Hard's default bindings set (a French keyboard gets its
// own three), then saved.
int CDHGameSettings::InitDefaults()
{
	char szCmd[100];
	int i;

	m_bShowCrossHair = 1;
	m_bPlayerClip = 1;
	m_bAITakeDamage = 1;
	m_bPlayerTakeDamage = 1;
	m_aAxes[0].m_nDeadZone = 1;
	m_aAxes[1].m_nDeadZone = 1;
	m_aAxes[2].m_nDeadZone = 1;
	m_aAxes[3].m_nDeadZone = 1;
	m_bShowClientObject = 0;
	m_bShowServerObject = 0;
	m_bInvertMouse = 0;
	m_nVarTrackType = 0;
	m_bVtrActive = 0;
	m_nDevDifficulty = 0;
	m_nMouseSensitivity = 20;
	m_bJoystickEnabled = 0;
	m_bInvertJoystickY = 0;
	m_nJoyDeadZoneX = 0;
	m_nJoyDeadZoneY = 0;
	m_nJoySensitivityX = 0;
	m_nJoySensitivityY = 0;
	m_bJoyUseWalkMode = 0;
	m_aAxes[0].m_nMapping = 0;
	m_aAxes[0].m_bInvert = 0;
	m_aAxes[1].m_nMapping = 0;
	m_aAxes[1].m_bInvert = 0;
	m_aAxes[2].m_nMapping = 0;
	m_aAxes[2].m_bInvert = 0;
	m_aAxes[3].m_nMapping = 0;
	m_aAxes[3].m_bInvert = 0;
	m_nInputRate = 10;

	m_pClientDE->RunConsoleString("enabledevice \"##keyboard\"");

	for (i = 0; i < 255; i++)
	{
		sprintf(szCmd, "rangebind \"##keyboard\" \"##%d\" 0.000000 0.000000 \"\" ", i);
		m_pClientDE->RunConsoleString(szCmd);
	}

	m_pClientDE->RunConsoleString("rangebind \"##mouse\" \"##0\" 0.000000 0.000000 \"\" ");
	m_pClientDE->RunConsoleString("rangebind \"##mouse\" \"##1\" 0.000000 0.000000 \"\" ");
	m_pClientDE->RunConsoleString("rangebind \"##mouse\" \"##2\" 0.001000 255.000000 \"\" -255.000000 -0.001000 \"\" ");

	for (i = 3; i < 12; i++)
	{
		sprintf(szCmd, "rangebind \"##mouse\" \"##%d\" 0.000000 0.000000 \"\" ", i);
		m_pClientDE->RunConsoleString(szCmd);
	}

	for (i = 0; i < 24; i++)
	{
		sprintf(szCmd, "rangebind \"Joystick 1\" \"##%d\" 0.000000 0.000000 \"\" ", i);
		m_pClientDE->RunConsoleString(szCmd);
	}

	m_pClientDE->RunConsoleString("rangebind \"Joystick 1\" \"X Axis\" 0.000000 0.000000");
	m_pClientDE->RunConsoleString("rangebind \"Joystick 1\" \"Y Axis\" 0.000000 0.000000");
	m_pClientDE->RunConsoleString("rangebind \"Joystick 1\" \"Z Rotation\" 0.000000 0.000000");
	m_pClientDE->RunConsoleString("rangebind \"Joystick 1\" \"Z Axis\" 0.000000 0.000000");

	DHDeviceBinding* pBindings = (DHDeviceBinding*)g_pLTClient->GetDeviceBindings(DEVICETYPE_JOYSTICK);
	for (DHDeviceBinding* ptr = pBindings; ptr; ptr = ptr->pNext)
	{
		sprintf(g_szDieHardJoyCmd, "rangebind \"Joystick 1\" \"%s\" 0 0 \"\"", ptr->strTriggerName);
		g_pLTClient->RunConsoleString(g_szDieHardJoyCmd);
	}
	g_pLTClient->FreeDeviceBindings((DeviceBinding*)pBindings);

	g_pGameClientShell->m_InterfaceMgr.m_MenuMgr.ApplyAxes();

	if (DieHard_IsFrenchKeyboard())
	{
		m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##16\" 0.000000 0.000000 \"StrafeLeft\" ");
		m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##31\" 0.000000 0.000000 \"Reverse\" ");
		m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##44\" 0.000000 0.000000 \"Forward\" ");
		m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##32\" 0.000000 0.000000 \"StrafeRight\" ");
	}
	else
	{
		m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##30\" 0.000000 0.000000 \"StrafeLeft\" ");
		m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##31\" 0.000000 0.000000 \"Reverse\" ");
		m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##17\" 0.000000 0.000000 \"Forward\" ");
		m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##32\" 0.000000 0.000000 \"StrafeRight\" ");
	}

	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##58\" 0.000000 0.000000 \"AlwaysRun\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##48\" 0.000000 0.000000 \"Badge\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##18\" 0.000000 0.000000 \"RLean\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##16\" 0.000000 0.000000 \"LLean\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##67\" 0.000000 0.000000 \"QuickLoad\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##64\" 0.000000 0.000000 \"QuickSave\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##33\" 0.000000 0.000000 \"Activate\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##19\" 0.000000 0.000000 \"Reload\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##35\" 0.000000 0.000000 \"Holster\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##45\" 0.000000 0.000000 \"Radio\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##38\" 0.000000 0.000000 \"Zippo\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##42\" 0.000000 0.000000 \"Run\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##29\" 0.000000 0.000000 \"Duck\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##205\" 0.000000 0.000000 \"Right\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##203\" 0.000000 0.000000 \"Left\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##24\" 0.000000 0.000000 \"Objectives\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##1\" 0.000000 0.000000 \"Menu\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##2\" 0.000000 0.000000 \"PrimaryWeapon\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##3\" 0.000000 0.000000 \"SecondaryWeapon\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##57\" 0.000000 0.000000 \"Jump\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##200\" 0.000000 0.000000 \"LookUp\" ");
	m_pClientDE->RunConsoleString("rangebind \"##keyboard\" \"##208\" 0.000000 0.000000 \"LookDown\" ");
	m_pClientDE->RunConsoleString("enabledevice \"##mouse\"");
	m_pClientDE->RunConsoleString("rangebind \"##mouse\" \"##2\" 0.001000 255.000000 \"PrevWeapon\" -255.000000 -0.001000 \"NextWeapon\" ");
	m_pClientDE->RunConsoleString("rangebind \"##mouse\" \"##3\" 0.000000 0.000000 \"Fire1\" ");
	m_pClientDE->RunConsoleString("rangebind \"##mouse\" \"##4\" 0.000000 0.000000 \"Fire2\" ");
	m_pClientDE->RunConsoleString("rangebind \"##mouse\" \"##1\" 0.000000 0.000000 \"Axis2\" ");
	m_pClientDE->RunConsoleString("scale \"##mouse\" \"##1\" 0.027000");
	m_pClientDE->RunConsoleString("rangebind \"##mouse\" \"##0\" 0.000000 0.000000 \"Axis1\" ");
	m_pClientDE->RunConsoleString("scale \"##mouse\" \"##0\" 0.027000");

	// The defaults include the game controller's layout
	ApplyPadLayout(LTTRUE);

	Save();
	InitBindings();
	g_pGameClientShell->m_InterfaceMgr.m_MenuMgr.Init();
	return 0;
}

// Save: every option as a console variable ("+name value"), then autoexec.cfg
int CDHGameSettings::Save()
{
	char szCmd[100];

	sprintf(szCmd, "+%s %d", "ShowCrossHair", m_bShowCrossHair);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "PlayerClip", m_bPlayerClip);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "ShowClientObject", m_bShowClientObject);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "ShowServerObject", m_bShowServerObject);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "InvertMouse", m_bInvertMouse);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "VarTrackType", m_nVarTrackType);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "32bitTextures", m_b32BitTextures);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "AITakeDamage", m_bAITakeDamage);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "VtrActive", m_bVtrActive);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "PlayerTakeDamage", m_bPlayerTakeDamage);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "DevDifficulty", m_nDevDifficulty);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "MouseSensitivity", m_nMouseSensitivity);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "SFXVolume", m_nSFXVolume);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "MusicVolume", m_nMusicVolume);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "Bilinear", m_bBilinear);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "DetailTextures", m_bDetailTextures);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "MipMapOffset", m_nMipMapOffset);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "FastLight", m_bFastLight);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "DynamicLight", m_bDynamicLight);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "Decals", m_bDecals);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "JoystickEnabled", m_bJoystickEnabled);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "InvertJoystickYAxis", m_bInvertJoystickY);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "JoystickDeadZoneX", m_nJoyDeadZoneX);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "JoystickDeadZoneY", m_nJoyDeadZoneY);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "JoystickSensitivityX", m_nJoySensitivityX);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "JoystickSensitivityY", m_nJoySensitivityY);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "JoystickUseWalkMode", m_bJoyUseWalkMode);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "AutoPickup", m_bAutoPickup);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "AutoReload", m_bAutoReload);
	m_pClientDE->RunConsoleString(szCmd);
	sprintf(szCmd, "+%s %d", "ShowSubtitles", m_bShowSubtitles);
	m_pClientDE->RunConsoleString(szCmd);

	WriteConsoleVar("SoundFiltering", m_nSoundFiltering);
	WriteConsoleVar("InputRate", m_nInputRate);
	WriteConsoleVar("TurnAxisMapping", m_aAxes[0].m_nMapping);
	WriteConsoleVar("TurnAxisDeadZone", m_aAxes[0].m_nDeadZone);
	WriteConsoleVar("TurnAxisInvert", m_aAxes[0].m_bInvert);
	WriteConsoleVar("LookAxisMapping", m_aAxes[1].m_nMapping);
	WriteConsoleVar("LookAxisDeadZone", m_aAxes[1].m_nDeadZone);
	WriteConsoleVar("LookAxisInvert", m_aAxes[1].m_bInvert);
	WriteConsoleVar("MoveAxisMapping", m_aAxes[2].m_nMapping);
	WriteConsoleVar("MoveAxisDeadZone", m_aAxes[2].m_nDeadZone);
	WriteConsoleVar("MoveAxisInvert", m_aAxes[2].m_bInvert);
	WriteConsoleVar("StrafeAxisMapping", m_aAxes[3].m_nMapping);
	WriteConsoleVar("StrafeAxisDeadZone", m_aAxes[3].m_nDeadZone);
	WriteConsoleVar("StrafeAxisInvert", m_aAxes[3].m_bInvert);

	m_pClientDE->WriteConfigFile("autoexec.cfg");
	return 0;
}

// Load: every option back from its console variable (0 where none is set).
int CDHGameSettings::Load()
{
	m_bShowCrossHair		= GetConsoleInt("ShowCrossHair");
	m_bPlayerClip			= GetConsoleInt("PlayerClip");
	m_bShowClientObject		= GetConsoleInt("ShowClientObject");
	m_bShowServerObject		= GetConsoleInt("ShowServerObject");
	m_bInvertMouse			= GetConsoleInt("InvertMouse");
	m_nVarTrackType			= GetConsoleInt("VarTrackType");
	m_b32BitTextures		= GetConsoleInt("32bittextures");
	m_bAITakeDamage			= GetConsoleInt("AITakeDamage");
	m_bVtrActive			= GetConsoleInt("VtrActive");
	m_bPlayerTakeDamage		= GetConsoleInt("PlayerTakeDamage");
	m_nDevDifficulty		= GetConsoleInt("DevDifficulty");
	m_nMouseSensitivity		= GetConsoleInt("MouseSensitivity");
	m_nSFXVolume			= GetConsoleInt("SFXVolume");
	m_nMusicVolume			= GetConsoleInt("MusicVolume");
	m_bBilinear				= GetConsoleInt("Bilinear");
	m_bDetailTextures		= GetConsoleInt("DetailTextures");
	m_nMipMapOffset			= GetConsoleInt("MipMapOffset");
	m_bFastLight			= GetConsoleInt("FastLight");
	m_bDynamicLight			= GetConsoleInt("DynamicLight");
	m_bDecals				= GetConsoleInt("Decals");
	m_bJoystickEnabled		= GetConsoleInt("JoystickEnabled");
	m_bInvertJoystickY		= GetConsoleInt("InvertJoystickYAxis");
	m_nJoyDeadZoneX			= GetConsoleInt("JoystickDeadZoneX");
	m_nJoyDeadZoneY			= GetConsoleInt("JoystickDeadZoneY");
	m_nJoySensitivityX		= GetConsoleInt("JoystickSensitivityX");
	m_nJoySensitivityY		= GetConsoleInt("JoystickSensitivityY");
	m_bShowSubtitles		= GetConsoleInt("ShowSubtitles");
	m_bJoyUseWalkMode		= GetConsoleInt("JoystickUseWalkMode");
	m_bAutoPickup			= GetConsoleInt("AutoPickup");
	m_bAutoReload			= GetConsoleInt("AutoReload");
	m_aAxes[0].m_nMapping	= GetConsoleInt("TurnAxisMapping");
	m_aAxes[0].m_nDeadZone	= GetConsoleInt("TurnAxisDeadZone");
	m_aAxes[0].m_bInvert	= GetConsoleInt("TurnAxisInvert");
	m_aAxes[2].m_nMapping	= GetConsoleInt("MoveAxisMapping");
	m_aAxes[2].m_nDeadZone	= GetConsoleInt("MoveAxisDeadZone");
	m_aAxes[2].m_bInvert	= GetConsoleInt("MoveAxisInvert");
	m_aAxes[1].m_nMapping	= GetConsoleInt("LookAxisMapping");
	m_aAxes[1].m_nDeadZone	= GetConsoleInt("LookAxisDeadZone");
	m_aAxes[1].m_bInvert	= GetConsoleInt("LookAxisInvert");
	m_aAxes[3].m_nMapping	= GetConsoleInt("StrafeAxisMapping");
	m_aAxes[3].m_nDeadZone	= GetConsoleInt("StrafeAxisDeadZone");
	m_aAxes[3].m_bInvert	= GetConsoleInt("StrafeAxisInvert");
	m_nSoundFiltering		= GetConsoleInt("SoundFiltering");
	m_nInputRate			= GetConsoleInt("InputRate");
	return 0;
}

// Apply: every option to the engine and the server.
int CDHGameSettings::Apply()
{
	if (SetShowCrossHair(m_bShowCrossHair)) return 1;
	if (SetPlayerClip(m_bPlayerClip)) return 1;
	if (SetShowClientObject(m_bShowClientObject)) return 1;
	if (SetShowServerObject(m_bShowServerObject)) return 1;
	if (SetInvertMouse(m_bInvertMouse)) return 1;
	if (SetVarTrackType(m_nVarTrackType)) return 1;
	if (SetAITakeDamage(m_bAITakeDamage)) return 1;
	if (SetVtrActive(m_bVtrActive)) return 1;
	if (SetPlayerTakeDamage(m_bPlayerTakeDamage)) return 1;
	if (SetDevDifficulty(m_nDevDifficulty)) return 1;
	if (SetMouseSensitivity(m_nMouseSensitivity)) return 1;
	if (SetSFXVolume(m_nSFXVolume)) return 1;
	if (SetMusicVolume(m_nMusicVolume)) return 1;
	if (ApplyJoystick()) return 1;

	SetAutoPickup(m_bAutoPickup);
	SetAutoReload(m_bAutoReload);

	WriteConsoleInt("DynamicLight", m_bDynamicLight);
	WriteConsoleInt("Bilinear", m_bBilinear);
	WriteConsoleInt("FastLight", m_bFastLight);
	WriteConsoleInt("DetailTextures", m_bDetailTextures);

	g_pGameClientShell->m_sfxMgr.SetShowMarks(m_bDecals);

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xfa);
	g_pLTClient->WriteToMessageByte(hMessage, (uint8)m_bDecals);
	g_pLTClient->EndMessage(hMessage);
	return 0;
}

// "PlayerClip": the player's object collides with the world
int CDHGameSettings::SetPlayerClip(int bPlayerClip)
{
	char szCmd[100];

	if (!m_pClientDE) return 1;

	m_bPlayerClip = bPlayerClip;

	HOBJECT hObj = m_pClientShell->m_334.m_hObject;
	uint32 dwFlags = m_pClientDE->GetObjectFlags(hObj);
	if (m_bPlayerClip)
	{
		dwFlags |= 0x20032000;
	}
	else
	{
		dwFlags &= ~0x20032000;
	}
	m_pClientDE->SetObjectFlags(hObj, dwFlags);

	sprintf(szCmd, "+%s %d", "PlayerClip", bPlayerClip);
	m_pClientDE->RunConsoleString(szCmd);
	return 0;
}

// "ShowClientObject": the player's object is visible.
int CDHGameSettings::SetShowClientObject(int bShowClientObject)
{
	char szCmd[100];

	if (!m_pClientDE) return 1;

	m_bShowClientObject = bShowClientObject;

	HOBJECT hObj = m_pClientShell->m_334.m_hObject;
	uint32 dwFlags = m_pClientDE->GetObjectFlags(hObj);
	if (m_bShowClientObject)
	{
		dwFlags |= FLAG_VISIBLE;
	}
	else
	{
		dwFlags &= ~FLAG_VISIBLE;
	}
	m_pClientDE->SetObjectFlags(hObj, dwFlags);

	sprintf(szCmd, "+%s %d", "ShowClientObject", bShowClientObject);
	m_pClientDE->RunConsoleString(szCmd);
	return 0;
}

// "ShowServerObject": the client object the server made is visible.
int CDHGameSettings::SetShowServerObject(int bShowServerObject)
{
	char szCmd[100];

	if (!m_pClientDE) return 1;

	m_bShowServerObject = bShowServerObject;

	HOBJECT hObj = m_pClientDE->GetClientObject();
	uint32 dwFlags = m_pClientDE->GetObjectFlags(hObj);
	if (m_bShowServerObject)
	{
		dwFlags |= FLAG_VISIBLE;
	}
	else
	{
		dwFlags &= ~FLAG_VISIBLE;
	}
	m_pClientDE->SetObjectFlags(hObj, dwFlags);

	sprintf(szCmd, "+%s %d", "ShowServerObject", bShowServerObject);
	m_pClientDE->RunConsoleString(szCmd);
	return 0;
}

int CDHGameSettings::SetInvertMouse(int bInvertMouse)
{
	char szCmd[100];
	m_bInvertMouse = bInvertMouse;
	sprintf(szCmd, "+%s %d", "InvertMouse", bInvertMouse);
	m_pClientDE->RunConsoleString(szCmd);
	return 0;
}

int CDHGameSettings::SetVarTrackType(int nVarTrackType)
{
	char szCmd[100];
	m_nVarTrackType = nVarTrackType;
	sprintf(szCmd, "+%s %d", "VarTrackType", nVarTrackType);
	m_pClientDE->RunConsoleString(szCmd);
	return 0;
}

// Saved under "m_nDevDifficulty", which Load does not read back (it reads
// "DevDifficulty", which Save writes).
int CDHGameSettings::SetDevDifficulty(int nDevDifficulty)
{
	char szCmd[100];
	m_nDevDifficulty = nDevDifficulty;
	sprintf(szCmd, "+%s %d", "m_nDevDifficulty", nDevDifficulty);
	m_pClientDE->RunConsoleString(szCmd);
	return 0;
}

int CDHGameSettings::SetShowCrossHair(int bShowCrossHair)
{
	char szCmd[100];
	m_bShowCrossHair = bShowCrossHair;
	sprintf(szCmd, "+%s %d", "ShowCrossHair", bShowCrossHair);
	m_pClientDE->RunConsoleString(szCmd);
	return 0;
}

// "32bitTextures": the render mode is set again for it to take effect.
int CDHGameSettings::Set32BitTextures(int b32BitTextures)
{
	char szCmd[100];
	DHRMode mode;

	m_b32BitTextures = b32BitTextures;
	m_pClientDE->GetRenderMode((RMode*)&mode);

	sprintf(szCmd, "+%s %d", "32bitTextures", b32BitTextures);
	m_pClientDE->RunConsoleString(szCmd);

	g_pGameClientShell->SetRenderMode(&mode, LTFALSE);
	return 0;
}

// "AITakeDamage", and message 0x6b (1, value) to the server.
int CDHGameSettings::SetAITakeDamage(int bAITakeDamage)
{
	char szCmd[100];
	m_bAITakeDamage = bAITakeDamage;
	sprintf(szCmd, "+%s %d", "AITakeDamage", bAITakeDamage);
	m_pClientDE->RunConsoleString(szCmd);
	DieHard_SendCheatMessage(1, bAITakeDamage);
	return 0;
}

// "VtrActive", and message 0x6b (5, value).
int CDHGameSettings::SetVtrActive(int bVtrActive)
{
	char szCmd[100];
	m_bVtrActive = bVtrActive;
	sprintf(szCmd, "+%s %d", "VtrActive", bVtrActive);
	m_pClientDE->RunConsoleString(szCmd);
	DieHard_SendCheatMessage(5, bVtrActive);
	return 0;
}

// "PlayerTakeDamage", and message 0x6b (2, value).
int CDHGameSettings::SetPlayerTakeDamage(int bPlayerTakeDamage)
{
	char szCmd[100];
	m_bPlayerTakeDamage = bPlayerTakeDamage;
	sprintf(szCmd, "+%s %d", "PlayerTakeDamage", bPlayerTakeDamage);
	m_pClientDE->RunConsoleString(szCmd);
	DieHard_SendCheatMessage(2, bPlayerTakeDamage);
	return 0;
}

#pragma auto_inline(off)
int CDHGameSettings::WriteConsoleVar(char* szVar, int nValue)
{
	char szCmd[100];
	sprintf(szCmd, "+%s %d", szVar, nValue);
	m_pClientDE->RunConsoleString(szCmd);
	return 0;
}
#pragma auto_inline(on)

int CDHGameSettings::GetConsoleInt(char* szVar)
{
	HCONSOLEVAR hVar = m_pClientDE->GetConsoleVar(szVar);
	if (hVar)
	{
		return (int)m_pClientDE->GetVarValueFloat(hVar);
	}
	return 0;
}

int CDHGameSettings::SetCapturing(int bCapturing)
{
	m_bCapturing = bCapturing;
	return 0;
}

int CDHGameSettings::AddBinding(int nCommand, int nFlags, char* szAction, char* szName)
{
	if (m_nBindings >= DH_MAX_BINDINGS) return 1;

	DHBINDING* pBinding = &m_aBindings[m_nBindings];
	pBinding->nCommand = nCommand;
	pBinding->nFlags = nFlags;
	strcpy(pBinding->szAction, szAction);
	strcpy(pBinding->szName, szName);
	pBinding->szKey[0] = 0;
	strcpy(pBinding->szCode, "undefined");
	pBinding->szPrevKey[0] = 0;

	if (FindBinding(nCommand, pBinding)) return 1;

	m_nBindings++;
	return 0;
}

// The mouse wheel is one trigger with an action for each direction, and a rangebind replaces both,
// so the pair is read back from the engine and only the direction being changed is replaced
int DieHard_IsWheelCode(const char* szCode)
{
	return !_stricmp(szCode, "##2") || !_stricmp(szCode, "##z-axis") || !_stricmp(szCode, "wheel");
}

void DieHard_GetWheelActions(char* szUp, char* szDown)
{
	szUp[0] = 0;
	szDown[0] = 0;

	DeviceBinding* pBindings = g_pLTClient->GetDeviceBindings(DEVICETYPE_MOUSE);
	for (DeviceBinding* ptr = pBindings; ptr; ptr = ptr->pNext)
	{
		if (!DieHard_IsWheelCode(ptr->strRealName)) continue;

		for (GameAction* pAction = ptr->pActionHead; pAction; pAction = pAction->pNext)
		{
			strcpy((pAction->nRangeHigh < 0.0f) ? szDown : szUp, pAction->strActionName);
		}
	}
	if (pBindings) g_pLTClient->FreeDeviceBindings(pBindings);
}

void DieHard_SetWheelActions(const char* szUp, const char* szDown)
{
	char szCmd[500];
	strcpy(szCmd, "rangebind \"##mouse\" \"##2\"");
	if (szDown[0]) sprintf(szCmd + strlen(szCmd), " -255.0 -0.001 \"%s\"", szDown);
	if (szUp[0]) sprintf(szCmd + strlen(szCmd), " 0.001 255.0 \"%s\"", szUp);
	if (!szDown[0] && !szUp[0]) strcat(szCmd, " 0 0 \"\"");
	g_pLTClient->RunConsoleString(szCmd);
}

void DieHard_ClearWheelAction(const char* szAction)
{
	char szUp[128];
	char szDown[128];
	DieHard_GetWheelActions(szUp, szDown);
	if (!strcmp(szUp, szAction)) szUp[0] = 0;
	if (!strcmp(szDown, szAction)) szDown[0] = 0;
	DieHard_SetWheelActions(szUp, szDown);
}

// Binds a control to a binding: unbinds whatever else had the same control,
// unbinds the binding's previous control and binds the new one; writes
// autoexec.cfg if asked. DHCtrls_dh.cpp's BindWheel is the mouse wheel's twin.
int CDHGameSettings::BindControl(int nDevice, DHBINDING* pBinding, int bWrite)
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
			char* szCode = pOther->szCode;
			sprintf(szCmd, "rangebind \"%s\" \"%s\" 0 0 \"\"", szDevice, szCode);
			m_pClientDE->RunConsoleString(szCmd);
			pOther->szKey[0] = 0;
			szCode[0] = 0;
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

	if (pBinding->szKey[0])
	{
		sprintf(szCmd, "rangebind \"%s\" \"%s\" 0 0 \"%s\"", szDevice, pBinding->szCode, pBinding->szAction);
		m_pClientDE->RunConsoleString(szCmd);
	}

	if (bWrite)
	{
		m_pClientDE->WriteConfigFile("autoexec.cfg");
	}
	return 0;
}

// Fills a binding with the control the engine has bound to its action, if
// any: keyboard, then mouse, then joystick. The mouse wheel shows as "Wheel
// up" or "Wheel down" by the sign of the action's range.
int CDHGameSettings::FindBinding(int nCommand, DHBINDING* pBinding)
{
	uint32 aDevices[3] = { DEVICETYPE_KEYBOARD, DEVICETYPE_MOUSE, DEVICETYPE_JOYSTICK };

	for (int i = 0; i < 3; i++)
	{
		DHDeviceBinding* pBindings = (DHDeviceBinding*)m_pClientDE->GetDeviceBindings(aDevices[i]);
		DHDeviceBinding* ptr = pBindings;
		while (ptr)
		{
			GameAction* pAction = ptr->pActionHead;
			while (pAction)
			{
				if (pAction->nActionCode == nCommand)
				{
					strcpy(pBinding->szKey, ptr->strTriggerName);
					strcpy(pBinding->szCode, ptr->strRealName);
					pBinding->nDevice = aDevices[i];
					// The engine saves the wheel as "##z-axis"
					if (aDevices[i] == DEVICETYPE_MOUSE && DieHard_IsWheelCode(ptr->strRealName))
					{
						if (pAction->nRangeHigh < 0.0f)
						{
							strcpy(pBinding->szKey, "Wheel down");
						}
						else
						{
							strcpy(pBinding->szKey, "Wheel up");
						}
					}
					m_pClientDE->FreeDeviceBindings((DeviceBinding*)pBindings);
					return 0;
				}
				pAction = pAction->pNext;
			}
			ptr = ptr->pNext;
		}
		m_pClientDE->FreeDeviceBindings((DeviceBinding*)pBindings);
	}
	return 0;
}

// "MouseSensitivity": the mouse's two axes scaled by a tenth of a percent
// per step.
int CDHGameSettings::SetMouseSensitivity(int nSensitivity)
{
	char szCmd[100];
	char szVar[100];

	m_nMouseSensitivity = nSensitivity;
	float fBase = (float)nSensitivity * 0.1f;
	float fScale = fBase * 0.01f;

	sprintf(szCmd, "scale \"##mouse\" \"##0\" %f", fScale);
	g_pLTClient->RunConsoleString(szCmd);
	sprintf(szCmd, "scale \"##mouse\" \"##1\" %f", fScale);
	g_pLTClient->RunConsoleString(szCmd);

	sprintf(szVar, "+%s %d", "MouseSensitivity", nSensitivity);
	m_pClientDE->RunConsoleString(szVar);
	return 0;
}

int CDHGameSettings::SetSFXVolume(uint16 nVolume)
{
	m_nSFXVolume = nVolume;
	g_pLTClient->SetSoundVolume(nVolume);
	if (g_pGameClientShell->m_568.m_HeadBobMgr.DH_GetFootsteps())
	{
		g_pGameClientShell->m_568.m_HeadBobMgr.DH_GetFootsteps()->SetVolume(nVolume);
	}
	return 0;
}

// 0 stops the menu music; 1-100 is -1485 to 0 hundredths of a decibel.
int CDHGameSettings::SetMusicVolume(uint16 nVolume)
{
	long nVol = (nVolume - 100) * 15;
	uint16 nOld = m_nMusicVolume;
	m_nMusicVolume = nVolume;

	if (!nVolume)
	{
		g_pGameClientShell->m_Music.SetMenuVolume(-100000);
	}
	else
	{
		g_pGameClientShell->m_Music.SetMenuVolume(nVol);
	}

	if (nOld)
	{
		if (!m_nMusicVolume)
		{
			DieHard_StopMusic();
		}
	}
	else if (m_nMusicVolume)
	{
		DieHard_ResumeMusic();
		g_pGameClientShell->m_Music.SetMenuVolume(nVol);
	}
	return 0;
}

int CDHGameSettings::SetJoystickEnabled(int bJoystickEnabled)
{
	m_bJoystickEnabled = bJoystickEnabled;
	if (ApplyJoystick()) return 1;
	return 0;
}

// Binds one joystick axis: the dead zone in the middle of the axis's range,
// each half to one of two actions (swapped when inverted).
int CDHGameSettings::BindJoystickAxis(uint16 nAxis, uint16 nDeadZone, uint16 n3, uint16 bInvert, char* szLow, char* szHigh)
{
	if (!nAxis) return 0;

	if (bInvert)
	{
		sprintf(g_szDieHardJoyAxisCmd, "rangebind \"Joystick 1\" \"%s\" %f %f \"%s\" %f %f \"%s\"",
			g_pLTClient->GetStringData(m_ahJoyObjects[nAxis]), 0.0, 32767.0f * (nDeadZone * 0.01f), szHigh,
			65535.0f - 32767.0f * (nDeadZone * 0.01f), 65535.0, szLow);
	}
	else
	{
		sprintf(g_szDieHardJoyAxisCmd, "rangebind \"Joystick 1\" \"%s\" %f %f \"%s\" %f %f \"%s\"",
			g_pLTClient->GetStringData(m_ahJoyObjects[nAxis]), 0.0, 32767.0f * (nDeadZone * 0.01f), szLow,
			65535.0f - 32767.0f * (nDeadZone * 0.01f), 65535.0, szHigh);
	}
	g_pLTClient->RunConsoleString(g_szDieHardJoyAxisCmd);
	return 0;
}

// The joystick's axes: "none" (the locale's name) and every axis of the
// joystick the engine names, up to 128.
int CDHGameSettings::InitJoystick()
{
	char szDevice[128];
	ILTClient* pClientDE = g_pLTClient;

	m_bJoystickEnabled = 1;
	ApplyJoystick();

	DeviceObject* pObjects = pClientDE->GetDeviceObjects(DEVICETYPE_JOYSTICK);
	DeviceObject* pObj = pObjects;

	HSTRING hNone = g_pLTClient->CreateString((char*)g_pLocaleMgr->m_szDisabled);
	m_nJoyObjects = 0;
	if (hNone)
	{
		m_ahJoyObjects[m_nJoyObjects] = hNone;
		m_nJoyObjects++;

		memset(szDevice, 0, sizeof(szDevice));
		g_pLTClient->GetDeviceName(DEVICETYPE_JOYSTICK, szDevice, sizeof(szDevice) - 1);

		if (pObj)
		{
			do
			{
				if (m_nJoyObjects >= DH_MAX_JOYOBJECTS) break;

				if (pObj->m_ObjectName && pObj->m_DeviceName && pObj->m_DeviceType == DEVICETYPE_JOYSTICK &&
					!strncmp(pObj->m_DeviceName, szDevice, sizeof(szDevice) - 1))
				{
					if (pObj->m_ObjectType == CONTROLTYPE_XAXIS ||
						pObj->m_ObjectType == CONTROLTYPE_YAXIS ||
						pObj->m_ObjectType == CONTROLTYPE_ZAXIS ||
						pObj->m_ObjectType == CONTROLTYPE_RXAXIS ||
						pObj->m_ObjectType == CONTROLTYPE_RYAXIS ||
						pObj->m_ObjectType == CONTROLTYPE_RZAXIS ||
						pObj->m_ObjectType == CONTROLTYPE_SLIDER)
					{
						m_ahJoyObjects[m_nJoyObjects] = g_pLTClient->CreateString(pObj->m_ObjectName);
						m_nJoyObjects++;
					}
				}
				pObj = pObj->m_pNext;
			}
			while (pObj);
			pClientDE->FreeDeviceObjects(pObjects);
		}
		return 0;
	}
	return true;
}

// Off: every joystick control unbound. On: the device enabled and the four
// axes bound.
int CDHGameSettings::ApplyJoystick()
{
	if (!m_bJoystickEnabled)
	{
		DHDeviceBinding* pBindings = (DHDeviceBinding*)g_pLTClient->GetDeviceBindings(DEVICETYPE_JOYSTICK);
		for (DHDeviceBinding* ptr = pBindings; ptr; ptr = ptr->pNext)
		{
			sprintf(g_szDieHardJoyUnbind, "rangebind \"Joystick 1\" \"%s\" 0 0 \"\"", ptr->strTriggerName);
			m_pClientDE->RunConsoleString(g_szDieHardJoyUnbind);
		}
		g_pLTClient->FreeDeviceBindings((DeviceBinding*)pBindings);
	}
	else
	{
		m_pClientDE->RunConsoleString("enabledevice \"Joystick 1\"");
		BindAxes();
	}
	return 0;
}

// ----------------------------------------------------------------------- //
// A game controller

static float DH_PadVar(const char* szName, float fDefault)
{
	HCONSOLEVAR hVar = g_pLTClient->GetConsoleVar((char*)szName);
	return hVar ? g_pLTClient->GetVarValueFloat(hVar) : fDefault;
}

// Binds turn or look (slot 0 or 1) to the analog AxisYaw or AxisPitch, which PadLookAxis reads.
// FALSE leaves the slot to retail's digital form, and PadAnalog 0 binds retail's way.
static LTBOOL DH_BindPadLook(DHAXISSETTING* pAxis, HSTRING* ahJoyObjects, int nJoyObjects, int nSlot)
{
	if (!pAxis->m_nMapping || pAxis->m_nMapping >= nJoyObjects) return LTFALSE;
	if (DH_PadVar("PadAnalog", 1.0f) == 0.0f) return LTFALSE;

	const char* szAction = nSlot ? "AxisPitch" : "AxisYaw";
	const char* szAxis = g_pLTClient->GetStringData(ahJoyObjects[pAxis->m_nMapping]);
	char szCmd[200];

	g_pLTClient->RunConsoleString(nSlot ? (char*)"AddAction AxisPitch -10002" : (char*)"AddAction AxisYaw -10001");
	sprintf(szCmd, "rangebind \"Joystick 1\" \"%s\" 0 0 \"%s\"", szAxis, szAction);
	g_pLTClient->RunConsoleString(szCmd);
	sprintf(szCmd, "rangescale \"Joystick 1\" \"%s\" 1.0 %s 0.0", szAxis, pAxis->m_bInvert ? "1.0 -1.0" : "-1.0 1.0");
	g_pLTClient->RunConsoleString(szCmd);
	return LTTRUE;
}

// The four axis slots bound: turn and look analog where DH_BindPadLook takes them, movement and
// strafing digital, because the mover reads only the movement commands
void CDHGameSettings::BindAxes()
{
	if (!DH_BindPadLook(&m_aAxes[0], m_ahJoyObjects, m_nJoyObjects, 0))
		BindJoystickAxis(m_aAxes[0].m_nMapping, 100 - m_aAxes[0].m_nDeadZone, m_aAxes[0].m_n08, m_aAxes[0].m_bInvert, "Left", "Right");
	if (!DH_BindPadLook(&m_aAxes[1], m_ahJoyObjects, m_nJoyObjects, 1))
		BindJoystickAxis(m_aAxes[1].m_nMapping, 100 - m_aAxes[1].m_nDeadZone, m_aAxes[1].m_n08, m_aAxes[1].m_bInvert, "LookUp", "LookDown");
	BindJoystickAxis(m_aAxes[2].m_nMapping, 100 - m_aAxes[2].m_nDeadZone, m_aAxes[2].m_n08, m_aAxes[2].m_bInvert, "Forward", "Reverse");
	BindJoystickAxis(m_aAxes[3].m_nMapping, 100 - m_aAxes[3].m_nDeadZone, m_aAxes[3].m_n08, m_aAxes[3].m_bInvert, "StrafeLeft", "StrafeRight");
}

// The pad's turn (slot 0) or look (slot 1) as a multiple of the arrow keys'
// rate: the slot's dead zone taken off, the rest raised to PadLookCurve so
// small tilts aim finely, then scaled by PadYawScale (2 at full tilt) or
// PadPitchScale (1.5). 0 unless a pad is attached, the joystick is on and the
// slot is analog. PadConnected is set by the input layer, so keyboard play
// and replays never read the sticks.
float CDHGameSettings::PadLookAxis(int nSlot)
{
	if (!m_bJoystickEnabled || !m_aAxes[nSlot].m_nMapping) return 0.0f;
	if (DH_PadVar("PadConnected", 0.0f) == 0.0f) return 0.0f;
	if (DH_PadVar("PadAnalog", 1.0f) == 0.0f) return 0.0f;

	float fValue = DH_PadVar(nSlot ? "AxisPitch" : "AxisYaw", 0.0f);
	float fDeadZone = m_aAxes[nSlot].m_nDeadZone * 0.01f;
	float fAbs = (float)fabs(fValue);
	if (fAbs <= fDeadZone || fDeadZone >= 1.0f) return 0.0f;

	float t = (fAbs - fDeadZone) / (1.0f - fDeadZone);
	if (t > 1.0f) t = 1.0f;
	float fCurve = DH_PadVar("PadLookCurve", 2.0f);
	if (fCurve > 0.0f && fCurve != 1.0f) t = (float)pow(t, fCurve);
	t *= nSlot ? DH_PadVar("PadPitchScale", 1.5f) : DH_PadVar("PadYawScale", 2.0f);
	return (fValue < 0.0f) ? -t : t;
}

// A modern pad's layout, in the axis slots Die Hard's own joystick menu shows
// and adjusts, and its buttons:
//
//   left stick   move and strafe        right stick  turn and look
//   RT  Fire1    LT  Fire2              A  Jump      B  Duck
//   X   Activate Y   Reload             LB/RB  previous and next weapon
//   Back  Objectives                    Start  the menu (the engine's Escape)
//   left stick click  AlwaysRun (the sprint toggle)
//   right stick click  Zippo
//   d-pad  up Badge, down Holster, left and right lean
//
// Applied with bForce (the menu's default controls), or when the pad has
// nothing bound, or an older version of this layout (PadDefaultLayout).
// Bindings with no layout version are the player's own and are kept. The
// engine saves it all into autoexec.cfg.
#define DH_PAD_DEFAULT_LAYOUT	1

static const char* s_aDHPadButtons[] =
{
	"rangebind \"Joystick 1\" \"Right Trigger\" 16384 65535 \"Fire1\"",
	"rangebind \"Joystick 1\" \"Left Trigger\" 16384 65535 \"Fire2\"",
	"rangebind \"Joystick 1\" \"Button 0\" 0 0 \"Jump\"",
	"rangebind \"Joystick 1\" \"Button 1\" 0 0 \"Duck\"",
	"rangebind \"Joystick 1\" \"Button 2\" 0 0 \"Activate\"",
	"rangebind \"Joystick 1\" \"Button 3\" 0 0 \"Reload\"",
	"rangebind \"Joystick 1\" \"Button 4\" 0 0 \"PrevWeapon\"",
	"rangebind \"Joystick 1\" \"Button 5\" 0 0 \"NextWeapon\"",
	"rangebind \"Joystick 1\" \"Button 6\" 0 0 \"Objectives\"",
	"rangebind \"Joystick 1\" \"Button 8\" 0 0 \"AlwaysRun\"",
	"rangebind \"Joystick 1\" \"Button 9\" 0 0 \"Zippo\"",
	"rangebind \"Joystick 1\" \"Button 12\" 0 0 \"Badge\"",
	"rangebind \"Joystick 1\" \"Button 13\" 0 0 \"Holster\"",
	"rangebind \"Joystick 1\" \"Button 14\" 0 0 \"LLean\"",
	"rangebind \"Joystick 1\" \"Button 15\" 0 0 \"RLean\"",
};

// The index of a joystick object in the axis list the menu cycles through, 0
// ("none") when the pad has no such object.
static uint16 DH_FindJoyObject(HSTRING* ahJoyObjects, int nJoyObjects, const char* szName)
{
	for (int i = 1; i < nJoyObjects; i++)
	{
		const char* szObject = g_pLTClient->GetStringData(ahJoyObjects[i]);
		if (szObject && !_stricmp(szObject, szName)) return (uint16)i;
	}
	return 0;
}

void CDHGameSettings::ApplyPadLayout(LTBOOL bForce)
{
	int i;

	if (!bForce)
	{
		int nLayout = (int)DH_PadVar("PadDefaultLayout", 0.0f);
		if (nLayout >= DH_PAD_DEFAULT_LAYOUT) return;

		if (nLayout == 0)
		{
			// Any pad control with an action is the player's own binding.
			// Retail leaves empty ones behind when it unbinds.
			LTBOOL bOwn = LTFALSE;
			DeviceBinding* pBindings = g_pLTClient->GetDeviceBindings(DEVICETYPE_JOYSTICK);
			for (DeviceBinding* ptr = pBindings; ptr; ptr = ptr->pNext)
			{
				if (ptr->pActionHead && ptr->pActionHead->strActionName[0]) bOwn = LTTRUE;
			}
			if (pBindings) g_pLTClient->FreeDeviceBindings(pBindings);
			if (bOwn) return;
		}
	}

	// Nothing of an older layout survives.
	DeviceBinding* pBindings = g_pLTClient->GetDeviceBindings(DEVICETYPE_JOYSTICK);
	for (DeviceBinding* ptr = pBindings; ptr; ptr = ptr->pNext)
	{
		char szCmd[200];
		sprintf(szCmd, "rangebind \"Joystick 1\" \"%s\" 0 0 \"\"", ptr->strTriggerName);
		g_pLTClient->RunConsoleString(szCmd);
	}
	if (pBindings) g_pLTClient->FreeDeviceBindings(pBindings);

	// The sticks: the slot's dead zone is a percentage of the stick's travel,
	// as the joystick menu's slider shows it. Up on a stick is the low end of
	// its axis, so uninverted the left stick walks forward and the right
	// stick looks up.
	m_aAxes[0].m_nMapping = DH_FindJoyObject(m_ahJoyObjects, m_nJoyObjects, "Rx-axis");
	m_aAxes[1].m_nMapping = DH_FindJoyObject(m_ahJoyObjects, m_nJoyObjects, "Ry-axis");
	m_aAxes[2].m_nMapping = DH_FindJoyObject(m_ahJoyObjects, m_nJoyObjects, "Y-axis");
	m_aAxes[3].m_nMapping = DH_FindJoyObject(m_ahJoyObjects, m_nJoyObjects, "X-axis");
	m_aAxes[0].m_nDeadZone = 15;
	m_aAxes[1].m_nDeadZone = 15;
	m_aAxes[2].m_nDeadZone = 25;
	m_aAxes[3].m_nDeadZone = 25;
	for (i = 0; i < 4; i++) m_aAxes[i].m_bInvert = 0;

	for (i = 0; i < (int)(sizeof(s_aDHPadButtons) / sizeof(s_aDHPadButtons[0])); i++)
	{
		g_pLTClient->RunConsoleString((char*)s_aDHPadButtons[i]);
	}

	// The joystick switch on, and the slots saved as the menu saves them.
	m_bJoystickEnabled = 1;
	WriteConsoleVar("JoystickEnabled", m_bJoystickEnabled);
	WriteConsoleVar("TurnAxisMapping", m_aAxes[0].m_nMapping);
	WriteConsoleVar("TurnAxisDeadZone", m_aAxes[0].m_nDeadZone);
	WriteConsoleVar("TurnAxisInvert", m_aAxes[0].m_bInvert);
	WriteConsoleVar("LookAxisMapping", m_aAxes[1].m_nMapping);
	WriteConsoleVar("LookAxisDeadZone", m_aAxes[1].m_nDeadZone);
	WriteConsoleVar("LookAxisInvert", m_aAxes[1].m_bInvert);
	WriteConsoleVar("MoveAxisMapping", m_aAxes[2].m_nMapping);
	WriteConsoleVar("MoveAxisDeadZone", m_aAxes[2].m_nDeadZone);
	WriteConsoleVar("MoveAxisInvert", m_aAxes[2].m_bInvert);
	WriteConsoleVar("StrafeAxisMapping", m_aAxes[3].m_nMapping);
	WriteConsoleVar("StrafeAxisDeadZone", m_aAxes[3].m_nDeadZone);
	WriteConsoleVar("StrafeAxisInvert", m_aAxes[3].m_bInvert);
	WriteConsoleVar("PadDefaultLayout", DH_PAD_DEFAULT_LAYOUT);

	ApplyJoystick();
}

int CDHGameSettings::HasJoystick()
{
	char szDevice[128];
	memset(szDevice, 0, sizeof(szDevice));
	return g_pLTClient->GetDeviceName(DEVICETYPE_JOYSTICK, szDevice, sizeof(szDevice) - 1) == LT_OK;
}

// The joystick switch's getter, which the controls and the menus call
int CDHGameSettings::IsJoystickEnabled()
{
	return m_bJoystickEnabled;
}

