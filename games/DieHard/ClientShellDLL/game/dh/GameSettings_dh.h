// Die Hard's settings object, the class GameSettings_dh.cpp implements

#ifndef __GAMESETTINGS_DH_H__
#define __GAMESETTINGS_DH_H__

#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "GameSettingsTypes_dh.h"
class CGameClientShell;


class CDHGameSettings
{
public:
	CDHGameSettings() { memset(this, 0, sizeof(CDHGameSettings)); }
		// A GCC module is not unloaded before exit, when the console is gone, so the glue saves at
		// OnEngineTerm and the destructor then does nothing
	virtual ~CDHGameSettings() { if (!s_bSavedAtTerm) Save(); }
	static bool s_bSavedAtTerm;

	int		Init(CGameClientShell* pClientShell, ILTClient* pClientDE);
	int		InitBindings();
	int		SetAutoPickup(int bAutoPickup);
	int		SetAutoReload(int bAutoReload);
	int		InitDefaults();
	int		Save();
	int		Load();
	int		Apply();
	int		SetPlayerClip(int bPlayerClip);
	int		SetShowClientObject(int bShowClientObject);
	int		SetShowServerObject(int bShowServerObject);
	int		SetInvertMouse(int bInvertMouse);
	int		SetVarTrackType(int nVarTrackType);
	int		SetDevDifficulty(int nDevDifficulty);
	int		SetShowCrossHair(int bShowCrossHair);
	int		Set32BitTextures(int b32BitTextures);
	int		SetAITakeDamage(int bAITakeDamage);
	int		SetVtrActive(int bVtrActive);
	int		SetPlayerTakeDamage(int bPlayerTakeDamage);
	int		WriteConsoleVar(char* szVar, int nValue);
	int		GetConsoleInt(char* szVar);
	int		SetCapturing(int bCapturing);
	int		AddBinding(int nCommand, int nFlags, char* szAction, char* szName);
	int		BindControl(int nDevice, DHBINDING* pBinding, int bWrite);
	int		FindBinding(int nCommand, DHBINDING* pBinding);
	int		SetMouseSensitivity(int nSensitivity);
	int		SetSFXVolume(uint16 nVolume);
	int		SetMusicVolume(uint16 nVolume);
	int		SetJoystickEnabled(int bJoystickEnabled);
	int		IsJoystickEnabled();	// the joystick switch's getter
	int		BindJoystickAxis(uint16 nAxis, uint16 nDeadZone, uint16 n3, uint16 bInvert, char* szLow, char* szHigh);
	int		InitJoystick();
	int		ApplyJoystick();
	int		HasJoystick();										// a joystick is present
	// A game controller
	void	BindAxes();
	void	ApplyPadLayout(LTBOOL bForce);
	float	PadLookAxis(int nSlot);
	// Defined in DHCtrls_dh.cpp
	int		BindWheel(int nDevice, DHBINDING* pBinding, LTBOOL bDown);

	ILTClient*			m_pClientDE;
	CGameClientShell*	m_pClientShell;
	int					m_nGameState;
	int					m_nDifficulty;					// the difficulty (message 0xb4)
	int					m_bInvertMouse;			// "InvertMouse"
	int					m_bCapturing;			// a control is taking the input
	int					m_bShowCrossHair;		// "ShowCrossHair"
	int					m_b32BitTextures;		// "32bitTextures"
	uint16				m_nSFXVolume;			// "SFXVolume"
	uint16				m_nMusicVolume;			// "MusicVolume"
	int					m_n28;
	int					m_bJoystickEnabled;		// "JoystickEnabled"
	uint16				m_nJoyDeadZoneX;		// "JoystickDeadZoneX"
	uint16				m_nJoyDeadZoneY;		// "JoystickDeadZoneY"
	int					m_bInvertJoystickY;		// "InvertJoystickYAxis"
	uint16				m_nJoySensitivityX;		// "JoystickSensitivityX"
	uint16				m_nJoySensitivityY;		// "JoystickSensitivityY"
	int					m_bJoyUseWalkMode;		// "JoystickUseWalkMode"
	DHAXISSETTING		m_aAxes[4];				// Turn, Look, Move, Strafe
	uint16				m_nJoyObjects;
	HSTRING				m_ahJoyObjects[DH_MAX_JOYOBJECTS];	// the axis names, "none" first
	int					m_bShowSubtitles;		// "ShowSubtitles"
	int					m_nMipMapOffset;		// "MipMapOffset"
	int					m_bDecals;				// "Decals"
	int					m_bDetailTextures;		// "DetailTextures"
	int					m_bBilinear;			// "Bilinear"
	int					m_bDynamicLight;		// "DynamicLight"
	int					m_bFastLight;			// "FastLight"
	int					m_n2a0;
	int					m_bAutoPickup;			// "AutoPickup"
	int					m_bAutoReload;			// "AutoReload"
	int					m_n2ac;
	int					m_n2b0;
	int					m_bPlayerClip;			// "PlayerClip"
	int					m_bShowClientObject;	// "ShowClientObject"
	int					m_bShowServerObject;	// "ShowServerObject"
	int					m_bAITakeDamage;		// "AITakeDamage"
	int					m_bPlayerTakeDamage;	// "PlayerTakeDamage"
	int					m_nDevDifficulty;		// "DevDifficulty"
	int					m_nMouseSensitivity;	// "MouseSensitivity"
	int					m_bVtrActive;			// "VtrActive"
	int					m_nSoundFiltering;		// "SoundFiltering"
	int					m_nInputRate;			// "InputRate"
	int					m_n2dc;
	int					m_nVarTrackType;		// "VarTrackType"
	int					m_nDev;					// the console variable "dev"
	DHBINDING			m_aBindings[DH_MAX_BINDINGS];
	int					m_nBindings;
	char				m_szWheelUp[128];
	char				m_szWheelDown[128];
	int					m_nd54c;
};

extern CDHGameSettings g_DHGameSettings;

#endif
