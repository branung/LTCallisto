// Die Hard's CGameClientShell, built from the managers and helpers the shell owns

#include "GameClientShell_dh.h"
#include "iltmessage.h"
#include "DieHardLT2Knobs.h"	// the engine knobs
#include "GameSettings_dh.h"
IClientShell* CreateClientShell(ILTClient *pClientDE)
{
	DieHard_DebugPrint("CreateClientShell()");

	g_pLTClient			= pClientDE;
	g_pDieHardPhysicsLT	= pClientDE->Physics();

	CGameClientShell* pShell = new CGameClientShell;
	g_pGameClientShell = pShell;

	g_pModelLT	= pClientDE->GetModelLT();
	g_pTransLT	= g_pLTClient->GetTransformLT();

	DieHard_DebugPrint("CreateClientShell() EOF");

	return pShell;
}

void DeleteClientShell(IClientShell *pInputShell)
{
	if (pInputShell)
	{
		delete pInputShell;

		g_pLTClient			= LTNULL;
	}
}

CGameClientShell::CGameClientShell()
{
	m_p33d68 = new CDHSoundFilterMgr;

	m_n33e9c	= -1000;
	m_n2cc		= LTTRUE;
	m_n2d0		= LTTRUE;
	m_n320		= LTFALSE;
	m_n2d4		= LTFALSE;
	m_n2d8		= LTFALSE;

	g_fDieHardPrimaryKeyTime	= 0.0f;
	g_fDieHardZippoKeyTime	= 0.0f;
	g_fDieHardWeaponKeyDelay	= 1.0f;

	m_n2dc		= LTTRUE;
	m_n2e0		= LTFALSE;
	m_n300		= LTFALSE;
	m_n324		= LTFALSE;

	g_DieHardLocaleMgr.Init("Attributes\\locale.txt");
	m_FXButeMgr.Init("Attributes\\Fx.txt");
	m_WeaponMgr.Init("Attributes\\Weapons.txt");
	m_ClientSoundMgr.Init(g_pLTClient, "Attributes\\ClientSnd.txt");
	m_SurfaceMgr.Init("Attributes\\Surface.txt");
	m_DebrisMgr.Init("Attributes\\Debris.txt");
	m_ClientButeMgr.Init("Attributes\\ClientButes.txt");
	m_CharacterButeMgr.Init("Attributes\\character.txt");
	m_PropTypeMgr.Init("Attributes\\Prop.txt");

	m_dwPlayerFlags	= 0;
	m_n33d8c		= 0;
	m_n33d80		= 0;
	memset(m_szWorldName, 0, 0x100);

	m_v33d70.Init(-1.0f, -1.0f, -1.0f);

	m_f2e4 = 0.0f;
	m_f2e8 = 0.0f;
	m_f2ec = 0.0f;
	m_v2f4.Init();

	m_n33d6c	= 0;
	m_n160		= 0;
	m_n164		= 0;
	m_f2f0		= 0.0f;
	m_n33e98	= 0;
	m_n33d7c	= 0;
}

CGameClientShell::~CGameClientShell()
{
	g_DieHardLocaleMgr.Term();
	m_DebrisMgr.Term();
	m_ClientButeMgr.Term();
	m_WeaponMgr.Term();
	m_CharacterButeMgr.Term();
	m_FXButeMgr.Term();
	m_SurfaceMgr.Term();
	m_PropTypeMgr.Term();
	m_2afbc.Term();

	delete m_p33d68;
	m_p33d68 = LTNULL;
}

// The weapon and overlay models follow the camera. Fire is held off while the player is dead,
// the camera is held, a menu is up or the fire delay counts down.
extern int		g_nDieHardFireDelay;	// frames before fire is taken again
int				DieHard_IsCameraHeld();

void CGameClientShell::UpdateWeaponModel()
{
	if (!g_pLTClient->GetClientObject()) return;

	LTRotation rRot;
	rRot.Init();
	LTVector vPos(0, 0, 0);

	m_568.GetCameraPosRot(&vPos, &rRot);

	int eFireType = 0;
	LTBOOL bFire = LTFALSE;

	if (g_pLTClient->IsCommandOn(13))
	{
		if (g_DHGameSettings.m_nGameState != 4 && !DieHard_IsCameraHeld() &&
			!m_InterfaceMgr.m_MenuMgr.IsVisible() && !g_nDieHardFireDelay)
		{
			bFire = LTTRUE;
			if (m_InterfaceMgr.m_Hud.m_nMode)
			{
				if (m_InterfaceMgr.m_Hud.m_nMode == 1)
				{
					uint8 nCur = m_PlayerStats.m_nCurWeapon;
					if (nCur != m_PlayerStats.GetPrimary())
					{
						m_WeaponModel.ChangeWeapon(m_PlayerStats.GetPrimary(), LTFALSE, LTFALSE);
					}
				}
				if (m_InterfaceMgr.m_Hud.m_nMode == 2)
				{
					uint8 nCur = m_PlayerStats.m_nCurWeapon;
					if (nCur != m_PlayerStats.GetSecondary())
					{
						m_WeaponModel.ChangeWeapon(m_PlayerStats.GetSecondary(), LTFALSE, LTFALSE);
					}
				}
				m_InterfaceMgr.m_Hud.SetMode(0);
				bFire = LTFALSE;
				g_nDieHardFireDelay = 20;
			}
		}
	}
	else if (g_pLTClient->IsCommandOn(14))
	{
		if (g_DHGameSettings.m_nGameState != 4 && !DieHard_IsCameraHeld() &&
			!m_InterfaceMgr.m_MenuMgr.IsVisible() && !g_nDieHardFireDelay)
		{
			int nWeaponId = m_WeaponModel.m_nWeaponId;
			if (nWeaponId == 3 || nWeaponId == 0)
			{
				bFire = LTTRUE;
				eFireType = 1;
			}
		}
	}

	if (g_nDieHardFireDelay)
	{
		g_nDieHardFireDelay--;
	}

	// The enum, which MSVC will not make from an int
	m_WeaponModel.UpdateWeaponModel(rRot, vPos, bFire, (FireType)eFireType);
	m_OverlayModel.UpdateModel(rRot, vPos);
}

void CGameClientShell::OnModelKey(HLOCALOBJ hObj, ArgList *pArgs)
{
	if (m_WeaponModel.m_hObject == hObj)
	{
		m_WeaponModel.OnModelKey(hObj, pArgs);
	}
	else if (m_OverlayModel.m_hObject == hObj)
	{
		m_OverlayModel.OnModelKey(hObj, pArgs);
	}
	else
	{
		m_sfxMgr.OnModelKey(hObj, pArgs);
	}
}

#include "LocaleMgr_dh.h"
extern CDHLocaleMgr* g_pLocaleMgr;

extern HWND		g_hMainWnd;
extern WNDPROC	g_pfnMainWndProc;
extern int		g_bDieHardNoCursorClip;	// no cursor clip while set
extern int		g_bDieHardKeyPressed;	// a key has been pressed
void DieHard_SendScriptKey(uint32 dwA, uint32 dwB);

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGameClientShell::SetRenderMode
//
//	PURPOSE:	Set the mode, or 640 x 480 with bDieHard, else 640 x 480 x 16
//				hardware, else software, and size the HUD to it. Answers TRUE
//				only when nothing could be set, after asking the engine to quit.
//
// ----------------------------------------------------------------------- //

LTBOOL CGameClientShell::SetRenderMode(DHRMode* pMode, LTBOOL bDieHard)
{
	DHRMode rMode;

	if (!bDieHard)
	{
		if (g_pLTClient->SetRenderMode((RMode*)pMode) != LT_OK)
		{
			memset(&rMode, 0, sizeof(rMode));
			g_pLTClient->DebugOut("CLIENT_DEBUG_OUT: %s Error: Couldn't set render mode!\n", "Nakatomi");

			rMode.m_Width		= 640;
			rMode.m_Height		= 480;
			rMode.m_BitDepth	= 16;
			rMode.m_bHardware	= pMode->m_bHardware;

			sprintf(rMode.m_InternalName, "");
			sprintf(rMode.m_Description, "");

			if (g_pLTClient->SetRenderMode((RMode*)&rMode) != LT_OK)
			{
				rMode.m_bHardware = LTFALSE;

				sprintf(rMode.m_InternalName, "");
				sprintf(rMode.m_Description, "");

				if (g_pLTClient->SetRenderMode((RMode*)&rMode) != LT_OK)
				{
					goto failed;
				}
			}

			m_InterfaceMgr.m_Hud.SetScreen(rMode.m_Width, rMode.m_Height);
		}
		else
		{
			m_InterfaceMgr.m_Hud.SetScreen(pMode->m_Width, pMode->m_Height);
		}
		return LTFALSE;
	}
	else
	{
		DHRMode rSmall = *pMode;
		rSmall.m_Width	= 640;
		rSmall.m_Height	= 480;

		if (g_pLTClient->SetRenderMode((RMode*)&rSmall) != LT_OK)
		{
			memset(&rMode, 0, sizeof(rMode));
			g_pLTClient->DebugOut("CLIENT_DEBUG_OUT: %s Error: Couldn't set render mode!\n", "Nakatomi");

			rMode.m_Width		= 640;
			rMode.m_Height		= 480;
			rMode.m_BitDepth	= 16;
			rMode.m_bHardware	= pMode->m_bHardware;

			sprintf(rMode.m_InternalName, "");
			sprintf(rMode.m_Description, "");

			if (g_pLTClient->SetRenderMode((RMode*)&rMode) != LT_OK)
			{
				rMode.m_bHardware = LTFALSE;

				sprintf(rMode.m_InternalName, "");
				sprintf(rMode.m_Description, "");

				if (g_pLTClient->SetRenderMode((RMode*)&rMode) != LT_OK)
				{
					goto failed;
				}
			}
		}

		m_InterfaceMgr.m_Hud.SetScreen(rSmall.m_Width, rSmall.m_Height);
		return LTFALSE;
	}

failed:
	char szMsg[256];
	sprintf(szMsg, "%s\n", g_pLocaleMgr->m_szD3dError1);
	g_pLTClient->ShutdownWithMessage(szMsg);
	return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGameClientShell::InitSound
//
//	PURPOSE:	Asks for DirectSound3D hardware
//
// ----------------------------------------------------------------------- //

LTRESULT CGameClientShell::InitSound()
{
	InitSoundInfo soundInfo;
	soundInfo.Init();
	strcpy(soundInfo.m_sz3DProvider, "DirectSound3D Hardware Support");
	g_pLTClient->InitSound(&soundInfo);
	return LT_OK;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	DieHard_HookedWindowProc
//
//	PURPOSE:	The mouse and keys to the interface manager, and a key to
//				the server while a splash screen shows. The rest to the engine.
//
// ----------------------------------------------------------------------- //

LRESULT CALLBACK DieHard_HookedWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (uMsg != WM_MOUSEMOVE)
	{
		switch (uMsg)
		{
			case WM_KEYDOWN:
				g_bDieHardKeyPressed = 1;
				g_pGameClientShell->m_InterfaceMgr.OnKeyDown(wParam, lParam);
				if (g_pGameClientShell->m_InterfaceMgr.IsSplashActive())
				{
					DieHard_SendScriptKey(wParam, lParam);
				}
				break;

			case WM_LBUTTONDOWN:
				g_pGameClientShell->m_InterfaceMgr.OnLButtonDown((int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam));
				return 0;

			case WM_LBUTTONUP:
				g_pGameClientShell->m_InterfaceMgr.OnLButtonUp((int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam));
				return 0;

			case WM_LBUTTONDBLCLK:
				g_pGameClientShell->m_InterfaceMgr.OnLButtonDblClick((int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam));
				return 0;

			case WM_RBUTTONDOWN:
				g_pGameClientShell->m_InterfaceMgr.OnRButtonDown((int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam));
				return 0;

			case WM_RBUTTONUP:
				g_pGameClientShell->m_InterfaceMgr.OnRButtonUp((int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam));
				return 0;

			case WM_RBUTTONDBLCLK:
				g_pGameClientShell->m_InterfaceMgr.OnRButtonDblClick((int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam));
				return 0;
		}

		// Nothing is subclassed, so the glue calls this procedure itself
		return g_pfnMainWndProc ? CallWindowProc(g_pfnMainWndProc, hWnd, uMsg, wParam, lParam) : 0;
	}

	g_pGameClientShell->m_InterfaceMgr.OnMouseMove((int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam));
	return 0;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	DieHard_HookWindow
//
//	PURPOSE:	Sets the cursor clip flag and the window's title
//
// ----------------------------------------------------------------------- //

BOOL DieHard_HookWindow()
{
	if (!g_pLTClient->GetScreenSurface())
		return FALSE;

	if (g_pLTClient->GetEngineHook("HWND", (void **)&g_hMainWnd) != LT_OK)
		return FALSE;

	// The engine's window is not subclassed, because the glue hands SDL's input to
	// DieHard_HookedWindowProc itself. Without a clip the menus would pin the cursor to the desktop's corner.
	g_bDieHardNoCursorClip = 1;
	return FALSE;
}

void CGameClientShell::OnObjectRemove(HLOCALOBJ hObj)
{
	if (!hObj) return;

	m_sfxMgr.RemoveSpecialFX(hObj);
	m_168.OnObjectRemove(hObj);
}

LTRESULT CGameClientShell::OnTouchNotify(HOBJECT hMain, CollisionInfo *pInfo, float forceMag)
{
	m_334.OnShellTouchNotify(hMain, pInfo, forceMag);
	m_sfxMgr.OnTouchNotify(hMain, pInfo, forceMag);
	return LT_OK;
}

void CGameClientShell::OnEnterWorld()
{
	m_334.OnEnterWorld();
	m_InterfaceMgr.OnWorldChange();
	m_PlayerStats.OnEnterWorld(0);

	g_pLTClient->ClearInput();

	m_n160 = 0;
	m_n2cc = LTTRUE;
	m_n2d4 = LTTRUE;
	EndZoom();
	m_n164 = 0;

	extern int g_nDieHardLoadingSave;
	extern int g_nDieHardStartRender;
	void DieHard_SetStartRender(int n);
	if (g_nDieHardLoadingSave && g_nDieHardStartRender)
	{
		DieHard_SetStartRender(1);
	}
}

void CGameClientShell::OnExitWorld()
{
	m_334.OnExitWorld();
	m_568.RemoveCamera();
	m_InterfaceMgr.OnWorldChange();
	m_PlayerStats.Update();
	m_2f990.Term();
	ClearScreenTint();
	m_WeaponModel.Reset();
	m_sfxMgr.RemoveAll();

	m_n2d4 = 0;
	m_n164 = 0;
}

extern int		g_nDieHardPauseCount;
extern float	g_fDieHardPauseTime;
extern int		g_nDieHardStartRender;	// sounds resume only while set
void DieHard_AdjustUpdateTimes(float f);	// the effects' update times
void DieHard_UpdateMenuItems();

// Pauses or resumes the game, counting nested pauses. The first pause and the last resume
// switch ClientPaused, the sounds and the effects' update times, and tell the server.
// With bMusic the music drops to intensity 0 for the pause.
void CGameClientShell::PauseGame(LTBOOL bPause, LTBOOL bMusic)
{
	if (bPause)
		g_nDieHardPauseCount++;
	else
		g_nDieHardPauseCount--;

	if (g_nDieHardPauseCount == 1)
	{
		if (bPause)
		{
			g_pLTClient->RunConsoleString("ClientPaused 1");
			g_pLTClient->PauseSounds();
			g_fDieHardPauseTime = g_pLTClient->GetTime();
			DieHard_UpdateMenuItems();

			HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xd1);
			g_pLTClient->WriteToMessageByte(hMessage, (uint8)g_nDieHardPauseCount);
			g_pLTClient->EndMessage(hMessage);
		}
	}
	else if (g_nDieHardPauseCount == 0 && !bPause)
	{
		g_pLTClient->RunConsoleString("ClientPaused 0");
		if (g_nDieHardStartRender)
		{
			g_pLTClient->ResumeSounds();
		}

		float fPausedTime = g_pLTClient->GetTime() - g_fDieHardPauseTime;
		DieHard_AdjustUpdateTimes(fPausedTime);
		DieHard_UpdateMenuItems();
		if (m_n2e0)
		{
			m_f2e4 += fPausedTime;
		}

		HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xd1);
		g_pLTClient->WriteToMessageByte(hMessage, (uint8)g_nDieHardPauseCount);
		g_pLTClient->EndMessage(hMessage);
	}

	if (bMusic)
	{
		if (bPause)
		{
			if (m_n33e9c == -1000)
			{
				m_n33e9c = m_Music.GetMusicState()->nIntensity;
				m_Music.ChangeIntensity(0, 2);
			}
		}
		else
		{
			if (m_n33e9c != -1000)
			{
				m_Music.ChangeIntensity(m_n33e9c, 2);
				m_n33e9c = -1000;
			}
		}
	}

	if (g_nDieHardPauseCount < 0)
	{
		g_nDieHardPauseCount = 0;
	}
}

extern int		g_nDieHardNoGame;
int				DieHard_IsCameraHeld();
// an enum declared without its list is MSVC's extension
#include "ContainerCodes.h"
LTBOOL			IsLiquid(ContainerCode code);

// The chat box, whose keys take over while it is up
#include "Radio_dh.h"

#include "client_physics.h"

extern int		g_nDieHardMusicOn;	// the music is on
HOBJECT			DieHard_GetCamera();

CDHRadio	g_DieHardRadio;
LTVector		g_vWorldWindVel(-50.0f, -10.0f, 50.0f);	// the particle effects read it
PhysicsState_t	g_normalPhysicsState;
PhysicsState_t	g_waterPhysicsState;
VarTrack		g_vtShowTimingTrack;
VarTrack		g_vtFOVXNormal;
VarTrack		g_vtFOVYNormal;

// The machine's memory as a level: 0 below 135 MB, 1 below 250 MB, else 2
int DieHard_GetMemoryLevel()
{
	MEMORYSTATUS ms;
	GlobalMemoryStatus(&ms);

	int nMB = ms.dwTotalPhys >> 20;
	if (nMB < 135) return 0;
	return (nMB >= 250) + 1;
}

int				g_nDieHardMemoryLevel = DieHard_GetMemoryLevel();

// Runs only while the music is on
void MusicFn(int argc, char **argv)
{
	if (!g_nDieHardMusicOn) return;

	if (!g_pGameClientShell->m_Music.IsInitialized())
	{
        g_pLTClient->CPrint("Direct Music hasn't been initialized!");
	}

	if (argc < 2)
	{
        g_pLTClient->CPrint("Music <command>");
        g_pLTClient->CPrint("  Commands: (syntax -> Command <Required> [Optional])");
        g_pLTClient->CPrint("    I  <intensity number to set> [when to enact change]");
        g_pLTClient->CPrint("    PS <segment name> [when to begin playing]");
        g_pLTClient->CPrint("    PM <motif style> <motif name> [when to begin playing]");
        g_pLTClient->CPrint("    V  <volume adjustment in db>");
        g_pLTClient->CPrint("    SS <segment name> [when to stop]");
        g_pLTClient->CPrint("    SM <motif name> [when to stop]");
        g_pLTClient->CPrint(" ");
        g_pLTClient->CPrint("  Enact Change Values:");
        g_pLTClient->CPrint("    Default     - Will use the default value that is defined in the Control File or by DirectMusic");
        g_pLTClient->CPrint("    Immediately - Will happen immediately");
        g_pLTClient->CPrint("    Beat        - Will happen on the next beat");
        g_pLTClient->CPrint("    Measure     - Will happen on the next measure");
        g_pLTClient->CPrint("    Grid        - Will happen on the next grid");
        g_pLTClient->CPrint("    Segment     - Will happen on the next segment transition");

		return;
	}

	// Build the command...

	char buf[512];
	buf[0] = '\0';
	sprintf(buf, "Music");
	for (int i=0; i < argc; i++)
	{
		strcat(buf, " ");
		strcat(buf, argv[i]);
	}

	g_pGameClientShell->m_Music.ProcessMusicMessage(buf);
}

// The frame callback Update installs: the client effects' update, with the camera
void DieHard_RenderCallback()
{
	CGameClientShell* pShell = g_pGameClientShell;
	pShell->m_168.UpdateAllActiveFX(true, DieHard_GetCamera());
}


// The command numbers are Die Hard's, not NOLF's COMMAND_ID_ values
void CGameClientShell::OnCommandOn(int command)
{
	static float s_fWeaponKeyTime = g_pLTClient->GetTime();

	if (DieHard_IsCameraHeld() && command != 0x32 && command != 0x37) return;
	if (g_DHGameSettings.m_nGameState == 4 && command != 0x32 && command != 0x37 &&
		command != 0x34 && command != 0x33) return;

	if (!g_DieHardRadio.IsRadioUp())
	{
		if (g_pWeaponMgr->GetFirstWeaponCommandId() == command || g_pWeaponMgr->GetFirstWeaponCommandId() + 1 == command)
		{
			s_fWeaponKeyTime = g_pLTClient->GetTime();
		}

		if (g_pWeaponMgr->GetFirstWeaponCommandId() == command)
		{
			if (g_pLTClient->GetTime() > g_fDieHardPrimaryKeyTime)
			{
				EndZoom();
				uint8 nCur = m_PlayerStats.m_nCurWeapon;
				if (nCur == 8 || nCur == 9)
				{
					if (m_PlayerStats.GetNumPrimaryWeapons() > 0)
						m_WeaponModel.ChangeWeapon(m_PlayerStats.GetPrimary(), LTFALSE, LTFALSE);
					else
						m_WeaponModel.ChangeWeapon(m_PlayerStats.GetSecondary(), LTFALSE, LTFALSE);
					return;
				}

				int nMode = m_InterfaceMgr.m_Hud.m_nMode;
				if (nMode == 1)
				{
					NextListWeapon();
				}
				else if (nMode == 2)
				{
					if (m_PlayerStats.GetNumPrimaryWeapons() > 0)
					{
						m_WeaponModel.ChangeWeapon(m_PlayerStats.GetPrimary(), LTFALSE, LTFALSE);
					}
					if (m_PlayerStats.GetNumPrimaryWeapons() > 1)
						m_InterfaceMgr.m_Hud.SetMode(1);
					else
						m_InterfaceMgr.m_Hud.SetMode(0);
				}
				else
				{
					if (nCur != m_PlayerStats.GetPrimary() && m_PlayerStats.GetNumPrimaryWeapons() > 0)
					{
						EndZoom();
						m_WeaponModel.ChangeWeapon(m_PlayerStats.GetPrimary(), LTFALSE, LTFALSE);
					}
					if (m_PlayerStats.GetNumPrimaryWeapons() > 1)
					{
						m_InterfaceMgr.m_Hud.SetMode(1);
					}
				}

				g_fDieHardZippoKeyTime = g_pLTClient->GetTime() + g_fDieHardWeaponKeyDelay;
			}
			return;
		}

		if (g_pWeaponMgr->GetFirstWeaponCommandId() + 1 == command)
		{
			uint8 nCur = m_PlayerStats.m_nCurWeapon;
			if (nCur == 8 || nCur == 9)
			{
				m_WeaponModel.ChangeWeapon(m_PlayerStats.GetSecondary(), LTFALSE, LTFALSE);
				return;
			}

			int nMode = m_InterfaceMgr.m_Hud.m_nMode;
			if (nMode == 2)
			{
				NextListWeapon();
				return;
			}

			if (nMode == 1)
			{
				if (m_PlayerStats.GetNumSecondaryWeapons() > 0)
				{
					EndZoom();
					m_WeaponModel.ChangeWeapon(m_PlayerStats.GetSecondary(), LTFALSE, LTFALSE);
				}
				if (m_PlayerStats.GetNumSecondaryWeapons() > 1)
					m_InterfaceMgr.m_Hud.SetMode(2);
				else
					m_InterfaceMgr.m_Hud.SetMode(0);
			}
			else
			{
				if (nCur != m_PlayerStats.GetSecondary() && m_PlayerStats.GetNumSecondaryWeapons() > 0)
				{
					EndZoom();
					m_WeaponModel.ChangeWeapon(m_PlayerStats.GetSecondary(), LTFALSE, LTFALSE);
				}
				if (m_PlayerStats.GetNumSecondaryWeapons() > 1)
				{
					if (m_WeaponModel.m_nWeaponId == 6 && m_WeaponModel.m_bDieHard1a00)
					{
						m_WeaponModel.ChangeWeapon(0, LTFALSE, LTFALSE);
						m_PlayerStats.SetSecondary(0);
						return;
					}
					m_InterfaceMgr.m_Hud.SetMode(2);
				}
				else
				{
					m_InterfaceMgr.m_Hud.SetMode(0);
				}
			}
			return;
		}

		if (command == 0x16)
		{
			if (g_pLTClient->GetTime() > g_fDieHardZippoKeyTime)
			{
				if (!g_DieHardRadio.IsRadioUp() && !IsLiquid((ContainerCode)m_n33d80) &&
					!g_pGameClientShell->m_568.m_bHoldCamera &&
					!g_pGameClientShell->m_InterfaceMgr.m_bLetterBox &&
					!m_2afbc.IsActive() && !m_2afbc.IsFading())
				{
					EndZoom();
					if (m_PlayerStats.HaveWeapon(0xb) && m_WeaponModel.m_eState != 2)
					{
						if (m_OverlayModel.m_bActive)
						{
							m_OverlayModel.Deactivate();
						}
						else
						{
							m_InterfaceMgr.m_Hud.SetMode(0);
							int nWeapon = m_WeaponModel.m_nWeaponId;
							if (nWeapon != 0 && nWeapon != 0xff)
							{
								if (!m_OverlayModel.m_bDieHard3c)
								{
									if (nWeapon != 8 && nWeapon != 9)
									{
										m_WeaponModel.ToggleHolster();
										m_PlayerStats.m_nCurWeapon = 0xff;
										m_OverlayModel.ActivateWhenHolstered();
									}
									else
									{
										DropWeapon();
										m_OverlayModel.Activate();
									}
								}
							}
							else
							{
								int nState = m_WeaponModel.m_eState;
								if (nState != 7 && nState != 5)
									m_OverlayModel.Activate();
								else
									m_OverlayModel.ActivateWhenHolstered();
							}
						}
					}
				}

				g_fDieHardPrimaryKeyTime = g_pLTClient->GetTime() + g_fDieHardWeaponKeyDelay;
				g_fDieHardZippoKeyTime = g_pLTClient->GetTime() + g_fDieHardWeaponKeyDelay;
			}
			return;
		}

		if (command == 0x17)
		{
			if (m_WeaponModel.m_nWeaponId != 0xc && m_WeaponModel.CanChangeToWeapon(0xc, LTFALSE))
			{
				m_InterfaceMgr.m_Hud.SetMode(0);
				EndZoom();
				m_WeaponModel.ChangeWeapon(0xc, LTFALSE, LTFALSE);

				HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xf4);
				g_pLTClient->WriteToMessageByte(hMessage, 2);
				g_pLTClient->EndMessage(hMessage);
			}
			return;
		}
	}

	if (command == 0x18)
	{
		if (!g_pGameClientShell->m_568.m_bHoldCamera &&
			!g_pGameClientShell->m_InterfaceMgr.m_bLetterBox &&
			!m_2afbc.IsActive() && !m_2afbc.IsFading())
		{
			m_InterfaceMgr.m_Hud.SetMode(0);
			g_DieHardRadio.OpenFromKey();
		}
		return;
	}

	switch (command)
	{
		case 0x0f:
		{
			if (!g_DieHardRadio.IsRadioUp())
			{
				if (m_WeaponModel.m_nWeaponId == 0 && m_OverlayModel.m_bActive &&
					(uint32)m_PlayerStats.GetClipCount(0) < 17 && m_PlayerStats.GetAmmoCount(1) > 0)
				{
					m_OverlayModel.DeactivateForReload();
					m_OverlayModel.m_bDieHard160c = LTTRUE;
				}
				else
				{
					m_WeaponModel.ReloadClip(LTTRUE, -1, LTFALSE);
				}
			}
		}
		break;

		case 0x11:
		{
			if (m_WeaponModel.m_nWeaponId != 8 && m_WeaponModel.m_nWeaponId != 9)
			{
				m_WeaponModel.ToggleHolster();
				m_PlayerStats.m_nCurWeapon = 0xff;
			}
		}
		break;

		case 0x13:
		{
			m_InterfaceMgr.m_Hud.m_bFill = !m_InterfaceMgr.m_Hud.m_bFill;
		}
		break;

		case 0x29:
		{
			NextListWeapon();
		}
		break;

		case 0x2a:
		{
			PrevListWeapon();
		}
		break;

		case 0x32:
		{
			g_pLTClient->Shutdown();
		}
		break;

		case 0x33:
		{
			m_n2d0 = !m_n2d0;
			m_334.AllowMovement(m_n2d0);
			m_568.SetEditOffsets(!m_n2d0);
		}
		break;

		case 0x34:
		{
			m_568.ToggleFirstPerson();
		}
		break;

		case 0x37:
		{
			if (DieHard_IsCameraHeld())
			{
				HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xd2);
				if (hMessage)
				{
					g_pLTClient->WriteToMessageByte(hMessage, 0x12);
					g_pLTClient->WriteToMessageByte(hMessage, 0);
					g_pLTClient->EndMessage2(hMessage, 0x80);
				}
			}
			else if (g_DieHardRadio.IsActive())
			{
				g_DieHardRadio.SkipConversation();
			}
			else
			{
				bool bMenu = true;
				if (g_DHGameSettings.m_bCapturing) bMenu = false;
				if (!m_InterfaceMgr.m_bMoviesDone) bMenu = false;
				if (g_nDieHardNoGame) bMenu = false;
				if (!g_nDieHardStartRender) bMenu = false;
				if (g_DHGameSettings.m_nGameState == 4) bMenu = false;
				if (bMenu)
				{
					m_InterfaceMgr.ToggleMenu();
				}
			}
		}
		break;

		case 0x38:
		{
			DH_SendCameraMsg(0);
		}
		break;

		case 0x3a:
		{
			if (!g_DieHardRadio.IsActive())
			{
				QuickSave();
			}
		}
		break;

		case 0x3b:
		{
			if (!g_DieHardRadio.IsActive())
			{
				g_pGameClientShell->ClearScreenTint();
				if (g_pDHSaveMgr->SelectQuickSlot())
				{
					LoadGame();
				}
			}
		}
		break;

		case 0x3f:
		{
			m_334.ToggleSprint();
		}
		break;
	}
}

// The screen's size, read off the screen surface, or 640 x 480 if that fails
uint32 CGameClientShell::GetScreenWidth()
{
	uint32 nWidth = 640;
	uint32 nHeight = 480;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &nWidth, &nHeight);
	return nWidth;
}

uint32 CGameClientShell::GetScreenHeight()
{
	uint32 nHeight;
	uint32 nWidth = 640;
	nHeight = 480;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &nWidth, &nHeight);
	return nHeight;
}

// The console switches HandleCheat sets
extern int		g_nDieHardShowFPS;	// "perf"
extern int		g_nDieHardShowHUD;	// "hud"
extern LTBOOL	g_bDieHardWeaponFX;	// "sfx"
extern float	g_fDieHardSpeedScale;	// "speed"
extern int		g_bDieHardSoundOn;	// "menu_sound"
extern LTBOOL g_bDieHardHolstering;
extern LTBOOL g_bInfiniteAmmo;
void DieHard_SendCheatMessage(uint8 nA, uint8 nB);
void DieHard_SendTweakMessage(int argc, char **argv);

// A few named commands, with the arguments passed on to the server, and with one argument a console switch.
// "toggledebug" is compared and does nothing.
void CGameClientShell::HandleCheat(int argc, char **argv)
{
	if (argc < 1) return;

	char szMsg[100];
	sprintf(szMsg, "argv[0]=%s", argv[0]);

	if (!_stricmp(argv[0], "weapons"))
	{
		m_PlayerStats.ResetInventory();
		DieHard_SendCheatMessage(0, 0);
	}
	else if (!_stricmp(argv[0], "mainmenu"))
	{
		m_InterfaceMgr.m_MenuMgr.SetMenu(1);
	}
	else if (!_stricmp(argv[0], "aitime"))
	{
		DieHard_SendCheatMessage(3, 0);
	}
	else if (!_stricmp(argv[0], "pauseai"))
	{
		DieHard_SendCheatMessage(6, 0);
	}
	else if (!_stricmp(argv[0], "toggledebug"))
	{
	}

	DieHard_SendTweakMessage(argc, argv);

	if (argc == 2)
	{
		char* szCmd = argv[0];
		char* szVal = argv[1];

		if (!_stricmp(szCmd, "perf"))
		{
			g_nDieHardShowFPS = atoi(szVal);
		}
		else if (!_stricmp(szCmd, "hud"))
		{
			g_nDieHardShowHUD = atoi(szVal);
		}
		else if (!_stricmp(szCmd, "sfx"))
		{
			g_bDieHardWeaponFX = atoi(szVal);
		}
		else if (!_stricmp(szCmd, "speed"))
		{
			g_fDieHardSpeedScale = (float)atof(szVal);
		}
		else if (!_stricmp(szCmd, "menu_sound"))
		{
			g_bDieHardSoundOn = atoi(szVal);
		}
		else if (!_stricmp(szCmd, "ailines"))
		{
			g_bDieHardHolstering = atoi(szVal);
		}
		else if (!_stricmp(argv[0], "canfire"))
		{
			g_bInfiniteAmmo = atoi(argv[1]);
		}
	}
}

void DieHard_SendCheatMessage(uint8 nA, uint8 nB)
{
	HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0x6b);
	g_pLTClient->WriteToMessageByte(hMsg, nA);
	g_pLTClient->WriteToMessageByte(hMsg, nB);
	g_pLTClient->EndMessage(hMsg);
}

CDHStaminaSound* DieHard_GetStaminaSound()
{
	return g_pGameClientShell->m_p33ea0;
}

void CGameClientShell::DH_UpdateFrameTime()
{
	g_fDieHardFrameTime = g_pLTClient->GetFrameTime();
	if (g_fDieHardFrameTime > 0.1f)
	{
		g_fDieHardFrameTime = 0.1f;
	}

	SetPhysicsStateTimeStep(&g_normalPhysicsState, g_fDieHardFrameTime);
	SetPhysicsStateTimeStep(&g_waterPhysicsState, g_fDieHardFrameTime);
}

// Whether the engine is already in pMode's size and depth, because Jupiter's SetRenderMode
// always makes a new window. Only those are compared, because the two RMode layouts differ.
static LTBOOL DH_IsCurrentRenderMode(const DHRMode* pMode)
{
	DHRMode rCur;
	memset(&rCur, 0, sizeof(rCur));
	if (g_pLTClient->GetRenderMode((RMode*)&rCur) != LT_OK) return LTFALSE;
	return rCur.m_Width == pMode->m_Width && rCur.m_Height == pMode->m_Height &&
		rCur.m_BitDepth == pMode->m_BitDepth;
}

void CGameClientShell::OnMoviesDone()
{
	// The real mode is set before the movies, so it is set again only when a start fell back to another mode
	if (DH_IsCurrentRenderMode(&m_RMode))
	{
		m_InterfaceMgr.m_Hud.SetScreen(m_RMode.m_Width, m_RMode.m_Height);
	}
	else
	{
		SetRenderMode(&m_RMode, LTFALSE);
	}
	m_568.RemoveInterfaceCamera();
	m_568.CreateInterfaceCamera();
	m_InterfaceMgr.m_MenuMgr.Term();
	m_InterfaceMgr.m_MenuMgr.BuildMenus(1);
	m_InterfaceMgr.ShowMenu(1, 1);
}

void CGameClientShell::DeleteStaminaSound()
{
	if (m_p33ea0)
	{
		delete m_p33ea0;
	}
	m_p33ea0 = LTNULL;
}

// The stamina sound, made once
void CGameClientShell::CreateStaminaSound()
{
	if (!m_p33ea0)
	{
		m_p33ea0 = new CDHStaminaSound("Sound\\Actions\\Stamina1.wav", 100.0f, 0.0f, 0.05f, 0.5f);
	}
}

// Die Hard's ClearScreen and End3D take one more argument than NOLF's SDK says
typedef LTRESULT (*DHCLEARSCREENFN)(LTRect* pClearRect, uint32 flags, void* pColor);
typedef LTRESULT (*DHEND3DFN)(uint32 flags);
typedef void (*DHRENDERCALLBACK)();
typedef void (*DHSETRENDERCALLBACKFN)(DHRENDERCALLBACK pFn);
// LT2Compat's ClearScreen takes LT2's color, and Jupiter's End3D takes the flags
#define DH_ClearScreen2(a, b, c)	g_pLTClient->ClearScreen(a, b, (LTVector*)(c))
#define DH_End3D2(a)				g_pLTClient->End3D(a)

// Type 5 moves the load screen's progress and type 6 sets its text.
// Either redraws the interface.
LTRESULT CGameClientShell::OnLoadProgress(int nType, uintptr_t dwParam)
{
	switch (nType)
	{
		case 5:
		{
			m_InterfaceMgr.DH_GetLevelLoad()->SetProgress((int)dwParam);
		}
		break;

		case 6:
		{
			m_InterfaceMgr.DH_GetLevelLoad()->SetText((char*)dwParam);
		}
		break;

		default:
			return LT_OK;
	}

	DH_ClearScreen2(LTNULL, CLEARSCREEN_SCREEN | CLEARSCREEN_RENDER, LTNULL);
	g_pLTClient->Start3D();
	g_pLTClient->StartOptimized2D();
	m_InterfaceMgr.Update();
	DH_End3D2(1);
	g_pLTClient->FlipScreen(0);

	return LT_OK;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGameClientShell::Update
//
//	PURPOSE:	The frame
//
// ----------------------------------------------------------------------- //

// The frame rate display. The average is smoothed by 0.99 and shown once a second.
struct DHPerfInfo
{
	uint32	m_nSize;
	uint32	m_n04;
	uint32	m_n08;
	uint32	m_n0c;
	uint32	m_nFPS;
	uint32	m_nW;
	uint32	m_nP;
	uint32	m_nM;
	uint32	m_n20;
};
typedef LTRESULT (*DHGETPERFINFOFN)(DHPerfInfo* pInfo);

extern int		g_nDieHardShowFPS;
extern float	g_fDieHardShownFPS;
extern float	g_fDieHardFPSTime;
extern int		g_nDieHardInDevMenu;
static float	s_fDieHardAvgFPS = 100.0f;
void	DieHard_SetDebugText(intptr_t a);	// the text, as an int
int		DieHard_MenuHidesGame(LTBOOL bWant);
HOBJECT	DieHard_GetCamera();

void DieHard_RenderCallback();

void CGameClientShell::Update()
{
	if (g_nDieHardShowFPS)
	{
		float fTime = g_pLTClient->GetTime();

		DHPerfInfo info;
		info.m_nSize = sizeof(DHPerfInfo);
		((DHGETPERFINFOFN)g_pLTClient->GetPerformanceInfo)(&info);

		s_fDieHardAvgFPS = (float)info.m_nFPS * 0.01f + s_fDieHardAvgFPS * 0.99f;
		if (g_fDieHardFPSTime <= fTime)
		{
			g_fDieHardShownFPS = s_fDieHardAvgFPS;
			g_fDieHardFPSTime = fTime + 1.0f;
		}

		char szBuf[200];
		sprintf(szBuf, "w %d p %d m %d avg %0.1f fps %d", info.m_nW, info.m_nP, info.m_nM,
			g_fDieHardShownFPS, info.m_nFPS);
		DieHard_SetDebugText((intptr_t)szBuf);
	}

	if (!m_InterfaceMgr.m_bMoviesDone)
	{
		DH_ClearScreen2(LTNULL, CLEARSCREEN_SCREEN | CLEARSCREEN_RENDER, LTNULL);
		g_pLTClient->Start3D();
		g_pLTClient->StartOptimized2D();
		m_InterfaceMgr.Update();
		DH_End3D2(1);
		g_pLTClient->FlipScreen(0);

		if (m_InterfaceMgr.m_bMoviesDone)
		{
			OnMoviesDone();
		}
		return;
	}

	LTBOOL bMenu = m_InterfaceMgr.m_MenuMgr.IsVisible();
	int nInterface = DieHard_MenuHidesGame(bMenu);
	LTBOOL bNoGame = !(m_n2d4 && !g_nDieHardNoGame);
	LTBOOL bLoading = m_InterfaceMgr.DH_GetLevelLoad()->IsActive();
	LTBOOL bSplash = m_InterfaceMgr.IsSplashActive();
	g_nDieHardInDevMenu = 0;
	LTBOOL bInMenu;
	if (bMenu) bInMenu = LTTRUE; else bInMenu = LTFALSE;

	if ((bNoGame || bInMenu || bSplash) && nInterface)
	{
		DH_ClearScreen2(LTNULL, CLEARSCREEN_SCREEN | CLEARSCREEN_RENDER, LTNULL);
		g_pLTClient->Start3D();
		g_pLTClient->StartOptimized2D();
		m_InterfaceMgr.Update();
		DH_End3D2(1);
		g_pLTClient->FlipScreen(0);
		return;
	}

	if (bLoading) return;

	if (m_n2cc)
	{
		DH_InitFOVVars();
	}

	DH_UpdateFrameTime();

	if (!g_nDieHardPauseCount)
	{
		UpdateScreenFlash();
	}

	if (g_nDieHardStartRender)
	{
		m_2f9b8.Update();
	}

	m_PlayerStats.Update();

	if (!m_334.IsHeadInLiquid() && !DieHard_IsCameraHeld())
	{
		m_p33ea0->SetLevel(m_PlayerStats.m_nStamina, false);
	}
	else
	{
		m_p33ea0->SetVolume(0.0f, true);
	}
	m_p33ea0->Update();

	m_334.Update();
	m_568.Update();
	UpdateContainerFX();
	UpdateWeaponModel();

	if (!bMenu && !g_nDieHardPauseCount)
	{
		m_sfxMgr.UpdateSpecialFX();
		m_168.PreUpdateAllActiveFX(DieHard_GetCamera());
	}

	DH_ClearScreen2(LTNULL, CLEARSCREEN_SCREEN | CLEARSCREEN_RENDER, LTNULL);
	g_pLTClient->Start3D();

	if (g_nDieHardStartRender)
	{
		((DHSETRENDERCALLBACKFN)g_pLTClient->SetSceneCallback)(DieHard_RenderCallback);
		m_568.RenderCamera();
		// Jupiter's scene draw has no call point for the callback, so it runs here, inside Start3D
		DieHard_RenderCallback();
	}

	g_pLTClient->StartOptimized2D();
	m_InterfaceMgr.Update();
	g_pLTClient->EndOptimized2D();
	DH_End3D2(1);
	g_pLTClient->FlipScreen(FLIPSCREEN_COPY);

	m_334.SendPlayerUpdate(LTFALSE);

	if (g_nDieHardStartRender && !g_nDieHardPauseCount)
	{
		m_2afbc.Update();
	}

	g_DieHardRadio.EndFrame();
}

void CGameClientShell::GetCameraRotation(LTRotation* pRot)
{
	LTVector vPos;
	m_568.GetCameraPosRot(&vPos, pRot);
}

void CGameClientShell::OnEvent(uint32 dwEventID, uint32 dwParam)
{
	switch (dwEventID)
	{
		case 3:
		{
			m_n2d8 = LTTRUE;
			if (!g_hMainWnd)
			{
				DieHard_HookWindow();
			}
			if (!g_bDieHardRenderInit)
			{
				PauseGame(LTFALSE, LTTRUE);
			}
			g_bDieHardRenderInit = LTTRUE;
		}
		break;

		case 4:
		{
			m_n2d8 = LTFALSE;
			if (g_bDieHardRenderInit)
			{
				PauseGame(LTTRUE, LTTRUE);
			}
			g_bDieHardRenderInit = LTFALSE;
		}
		break;

		case 6:
		{
			m_n2d8 = LTFALSE;
			if (g_bDieHardAppFocus)
			{
				PauseGame(LTTRUE, LTTRUE);
			}
			g_bDieHardAppFocus = LTFALSE;
		}
		break;

		case 7:
		{
			m_n2d8 = LTFALSE;
			if (!g_bDieHardAppFocus)
			{
				PauseGame(LTFALSE, LTTRUE);
			}
			g_bDieHardAppFocus = LTTRUE;
		}
		break;
	}

	m_InterfaceMgr.OnEvent(dwEventID, dwParam);
}

void CGameClientShell::OnEngineTerm()
{
	DHRMode mode;
	g_pLTClient->GetRenderMode((RMode*)&mode);
	g_pLTClient->ShutdownRender(1);

	UnhookWindow();

	m_InterfaceMgr.Term();
	m_32eb0.Term();
	m_PlayerStats.Term();
	m_2f990.Term();

	g_pLTClient->UnregisterConsoleProgram("cheat");
	g_pLTClient->UnregisterConsoleProgram("tweak");
	g_pLTClient->UnregisterConsoleProgram("Event");

	m_ClientSoundMgr.Term();
	m_568.OnEngineTerm();
	DeleteStaminaSound();
	m_Music.Term();
}

void DieHard_SendTweakMessage(int argc, char **argv)
{
	HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0x6b);
	g_pLTClient->WriteToMessageByte(hMsg, 4);
	g_pLTClient->WriteToMessageByte(hMsg, 0);
	g_pLTClient->WriteToMessageByte(hMsg, argc);

	for (int i = 0; i < argc; i++)
	{
		HSTRING hStr = g_pLTClient->CreateString(argv[i]);
		g_pLTClient->WriteToMessageHString(hMsg, hStr);
		g_pLTClient->FreeString(hStr);
	}

	g_pLTClient->EndMessage(hMsg);
}

void CGameClientShell::DH_InitFOVVars()
{
	g_pLTClient->GetClientObject();

	g_vtFOVXNormal.Init(g_pLTClient, "FOVXNormal", LTNULL, 90.0f);

	// The camera's FOV is always 480/640, so the water effect uses that and leaves wide screens unchanged
	float fFovY = m_568.GetFOV() * 0.75f;

	g_vtFOVYNormal.Init(g_pLTClient, "FOVYNormal", LTNULL, fFovY);

	m_n2cc = LTFALSE;
}

void CGameClientShell::SpecialEffectNotify(HLOCALOBJ hObj, HMESSAGEREAD hMessage)
{
	if (hObj)
	{
		uint32 dwCFlags = g_pLTClient->GetObjectClientFlags(hObj);
		g_pLTClient->SetObjectClientFlags(hObj, dwCFlags | CF_NOTIFYREMOVE);
	}

	uint8 nId = g_pLTClient->ReadFromMessageByte(hMessage);

	if (nId < 0x34)
	{
		if (nId == 0x2f)
		{
			DHSFX2F data;
			data.m_f00 = g_pLTClient->ReadFromMessageFloat(hMessage);
			data.m_f08 = g_pLTClient->ReadFromMessageFloat(hMessage);
			data.m_f0c = g_pLTClient->ReadFromMessageFloat(hMessage);
			data.m_f04 = g_pLTClient->ReadFromMessageFloat(hMessage);
			data.m_n10 = g_pLTClient->ReadFromMessageByte(hMessage);
			data.m_n14 = g_pLTClient->ReadFromMessageByte(hMessage);
			data.m_n18 = g_pLTClient->ReadFromMessageByte(hMessage);
			m_2afbc.Start(&data);
		}
		else
		{
			m_sfxMgr.HandleSFXMsg(nId, hObj, hMessage);
		}
	}
	else
	{
		m_168.OnSpecialEffectNotify(nId, hObj, DH_MSG(hMessage));
	}
}

void CGameClientShell::DH_SendCameraMsg(uint8 nByte)
{
	LTVector vPos;
	LTVector vF;
	LTVector vR;
	LTVector vU;
	LTRotation rRot;

	m_568.GetCameraPosRot(&vPos, &rRot);
	g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

	HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0x76);
	g_pLTClient->WriteToMessageVector(hMsg, &vPos);
	g_pLTClient->WriteToMessageVector(hMsg, &vF);
	g_pLTClient->WriteToMessageByte(hMsg, nByte);
	g_pLTClient->EndMessage(hMsg);
}


// The next weapon in the list the HUD has open: primary slots 1-4 forward with wraparound, secondary 0, 6, 7
void CGameClientShell::NextListWeapon()
{
	if (m_InterfaceMgr.m_Hud.m_nMode == 1)
	{
		switch (m_PlayerStats.GetPrimary())
		{
			case 1:
				if (m_PlayerStats.HaveWeapon(2)) m_PlayerStats.SetPrimary(2);
				else if (m_PlayerStats.HaveWeapon(3)) m_PlayerStats.SetPrimary(3);
				else if (m_PlayerStats.HaveWeapon(4)) m_PlayerStats.SetPrimary(4);
				break;
			case 2:
				if (m_PlayerStats.HaveWeapon(3)) m_PlayerStats.SetPrimary(3);
				else if (m_PlayerStats.HaveWeapon(4)) m_PlayerStats.SetPrimary(4);
				else if (m_PlayerStats.HaveWeapon(1)) m_PlayerStats.SetPrimary(1);
				break;
			case 3:
				if (m_PlayerStats.HaveWeapon(4)) m_PlayerStats.SetPrimary(4);
				else if (m_PlayerStats.HaveWeapon(1)) m_PlayerStats.SetPrimary(1);
				else if (m_PlayerStats.HaveWeapon(2)) m_PlayerStats.SetPrimary(2);
				break;
			case 4:
				if (m_PlayerStats.HaveWeapon(1)) m_PlayerStats.SetPrimary(1);
				else if (m_PlayerStats.HaveWeapon(2)) m_PlayerStats.SetPrimary(2);
				else if (m_PlayerStats.HaveWeapon(3)) m_PlayerStats.SetPrimary(3);
				break;
		}
	}

	if (m_InterfaceMgr.m_Hud.m_nMode == 2)
	{
		switch (m_PlayerStats.GetSecondary())
		{
			case 0:
				if (m_PlayerStats.HaveWeapon(6)) m_PlayerStats.SetSecondary(6);
				else if (m_PlayerStats.HaveWeapon(7)) m_PlayerStats.SetSecondary(7);
				break;
			case 6:
				if (m_PlayerStats.HaveWeapon(7)) m_PlayerStats.SetSecondary(7);
				else if (m_PlayerStats.HaveWeapon(0)) m_PlayerStats.SetSecondary(0);
				break;
			case 7:
				if (m_PlayerStats.HaveWeapon(0)) m_PlayerStats.SetSecondary(0);
				else if (m_PlayerStats.HaveWeapon(6)) m_PlayerStats.SetSecondary(6);
				break;
		}
	}
}

// The previous weapon in the list the HUD has open
void CGameClientShell::PrevListWeapon()
{
	if (m_InterfaceMgr.m_Hud.m_nMode == 1)
	{
		switch (m_PlayerStats.GetPrimary())
		{
			case 1:
				if (m_PlayerStats.HaveWeapon(4)) m_PlayerStats.SetPrimary(4);
				else if (m_PlayerStats.HaveWeapon(3)) m_PlayerStats.SetPrimary(3);
				else if (m_PlayerStats.HaveWeapon(2)) m_PlayerStats.SetPrimary(2);
				break;
			case 2:
				if (m_PlayerStats.HaveWeapon(1)) m_PlayerStats.SetPrimary(1);
				else if (m_PlayerStats.HaveWeapon(4)) m_PlayerStats.SetPrimary(4);
				else if (m_PlayerStats.HaveWeapon(3)) m_PlayerStats.SetPrimary(3);
				break;
			case 3:
				if (m_PlayerStats.HaveWeapon(2)) m_PlayerStats.SetPrimary(2);
				else if (m_PlayerStats.HaveWeapon(1)) m_PlayerStats.SetPrimary(1);
				else if (m_PlayerStats.HaveWeapon(4)) m_PlayerStats.SetPrimary(4);
				break;
			case 4:
				if (m_PlayerStats.HaveWeapon(3)) m_PlayerStats.SetPrimary(3);
				else if (m_PlayerStats.HaveWeapon(2)) m_PlayerStats.SetPrimary(2);
				else if (m_PlayerStats.HaveWeapon(1)) m_PlayerStats.SetPrimary(1);
				break;
		}
	}

	if (m_InterfaceMgr.m_Hud.m_nMode == 2)
	{
		switch (m_PlayerStats.GetSecondary())
		{
			case 0:
				if (m_PlayerStats.HaveWeapon(7)) m_PlayerStats.SetSecondary(7);
				else if (m_PlayerStats.HaveWeapon(6)) m_PlayerStats.SetSecondary(6);
				break;
			case 6:
				if (m_PlayerStats.HaveWeapon(0)) m_PlayerStats.SetSecondary(0);
				else if (m_PlayerStats.HaveWeapon(7)) m_PlayerStats.SetSecondary(7);
				break;
			case 7:
				if (m_PlayerStats.HaveWeapon(6)) m_PlayerStats.SetSecondary(6);
				else if (m_PlayerStats.HaveWeapon(0)) m_PlayerStats.SetSecondary(0);
				break;
		}
	}
}

extern CInterfaceMgr*	g_pInterfaceMgr;
extern int		g_nDieHardWorldLoading;	// set once the end game load has started
extern int		g_nDieHardLoadingSave;
class CDHNodeOutline; extern CDHNodeOutline*	g_pDHNodeOutline;
class CDHPushTable; extern CDHPushTable*	g_pDHPushTable;
void			DieHard_SetUnderWater(int n);

// Saves to slot 6 unless the end game load has started or the world is the end game.
// The menus close on a TRUE answer.
int CGameClientShell::QuickSave()
{
	if (g_nDieHardWorldLoading)
	{
		return LTFALSE;
	}
	else if (!_stricmp(m_szWorldName, "worlds/endgame"))
	{
		return LTFALSE;
	}
	else
	{
		g_pDHSaveMgr->QuickSave(m_szWorldName);
		g_pInterfaceMgr->m_aTexts[1].Set((char*)g_pLocaleMgr->m_szGameSaved, 8, 8, 0.0f, 0.0f, "font1", 2.0f, 0);
		return SaveGame(g_pDHSaveMgr->m_pCur);
	}
}

// Saves to the slot the player chose (the menus).
int CGameClientShell::SaveToSlot(int nSlot, intptr_t nValue)
{
	g_pDHSaveMgr->SaveToSlot(m_szWorldName, nSlot, (char*)nValue);
	return SaveGame(g_pDHSaveMgr->m_pCur);
}

// Loads slot 6, then slot 5, then any slot (the menus).
int CGameClientShell::LoadQuickSave()
{
	if (!g_pDHSaveMgr->SelectQuickSlot()) return LTFALSE;
	return LoadGame();
}

int CGameClientShell::LoadAutoSave()
{
	if (!g_pDHSaveMgr->SelectAutoSaveSlot()) return LTFALSE;
	return LoadGame();
}

int CGameClientShell::LoadSlot(int nSlot)
{
	if (!g_pDHSaveMgr->SelectSlot(nSlot)) return LTFALSE;
	return LoadGame();
}

// MID_SAVE_GAME with the slot's file and the client's save data, then the settings are saved and the menus rebuilt
int CGameClientShell::SaveGame(DHSAVESLOT* pSlot)
{
	char szPath[_MAX_PATH];

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xb5);
	g_pLTClient->WriteToMessageByte(hMessage, 0);

	char* pObjectsFile = CDHSaveMgr::GetSavePath(szPath, pSlot->m_nIndex);
	HSTRING hSaveObjectsName = g_pLTClient->CreateString(pObjectsFile);
	g_pLTClient->WriteToMessageHString(hMessage, hSaveObjectsName);

	BuildClientSaveMsg(hMessage);

	g_pLTClient->EndMessage(hMessage);
	g_pLTClient->FreeString(hSaveObjectsName);

	g_DHGameSettings.Save();
	DieHard_UpdateMenuItems();
	return LTTRUE;
}

// MID_LOAD_GAME for the save slot the manager has current, then the camera, weapon,
// light scale, load screen and HUD are reset for the load
int CGameClientShell::LoadGame()
{
	char szPath[_MAX_PATH];

	m_n2e0 = 0;
	g_nDieHardWorldLoading = 1;
	ClearScreenTint();
	g_nDieHardLoadingSave = 1;
	m_InterfaceMgr.m_Credits.Start(0, 0);

	DHSAVESLOT* pSlot = g_pDHSaveMgr->m_pCur;
	CDHSaveMgr::GetSavePath(szPath, pSlot->m_nIndex);
	char* pWorldFile = pSlot->m_szWorld;

	m_InterfaceMgr.m_MenuMgr.SetVisible(LTFALSE);
	g_nDieHardPauseCount = 1;
	PauseGame(LTFALSE, LTFALSE);
	g_pLTClient->PauseSounds();
	m_Music.ChangeIntensity(0, 2);

	g_nDieHardStartRender = 0;
	g_nDieHardNoGame = 0;
	g_pDHNodeOutline = LTNULL;
	g_pDHPushTable = LTNULL;

	if (!pWorldFile) return LTFALSE;

	m_InterfaceMgr.m_aTexts[0].Update();

	HSTRING hWorldFile			= g_pLTClient->CreateString(pWorldFile);
	HSTRING hCurWorldSaveFile	= g_pLTClient->CreateString(" ");
	HSTRING hRestoreObjectsFile	= g_pLTClient->CreateString(szPath);

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xb4);
	g_pLTClient->WriteToMessageByte(hMessage, 3);
	g_pLTClient->WriteToMessageByte(hMessage, g_DHGameSettings.m_nDifficulty);
	g_pLTClient->WriteToMessageByte(hMessage, 0);
	g_pLTClient->WriteToMessageHString(hMessage, hWorldFile);
	g_pLTClient->WriteToMessageHString(hMessage, hCurWorldSaveFile);
	g_pLTClient->WriteToMessageHString(hMessage, hRestoreObjectsFile);
	g_pLTClient->EndMessage(hMessage);

	g_pLTClient->FreeString(hWorldFile);
	g_pLTClient->FreeString(hCurWorldSaveFile);
	g_pLTClient->FreeString(hRestoreObjectsFile);

	ZoomIn();
	m_WeaponModel.Disable(LTFALSE);
	g_DHGameSettings.m_nGameState = 2;
	ClearScreenTint();
	m_2afbc.Clear();
	g_DieHardRadio.Reset();
	m_InterfaceMgr.DH_GetLevelLoad()->Start(pWorldFile + 7);
	m_InterfaceMgr.m_Hud.SetMode(0);

	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	if (!hScreen) return LTFALSE;

	uint32 nWidth, nHeight;
	g_pLTClient->GetSurfaceDims(hScreen, &nWidth, &nHeight);
	m_InterfaceMgr.m_Hud.SetScreen(nWidth, nHeight);
	return LTTRUE;
}

// The client's state, with the fog console variables
void CGameClientShell::BuildClientSaveMsg(HMESSAGEWRITE hMessage)
{
	HMESSAGEWRITE hData = g_pLTClient->StartHMessageWrite();

	g_pLTClient->WriteToMessageFloat(hData, m_334.GetYaw());
	g_pLTClient->WriteToMessageFloat(hData, m_568.GetPitch());

	m_PlayerStats.Save(hData);
	g_DieHardRadio.Save(hData);
	m_Music.Save(hData);
	m_334.Save(hData);

	g_pLTClient->WriteToMessageByte(hData, m_n2e0);
	g_pLTClient->WriteToMessageFloat(hData, m_f2e4);
	g_pLTClient->WriteToMessageFloat(hData, m_f2e8);
	g_pLTClient->WriteToMessageFloat(hData, m_f2ec);
	g_pLTClient->WriteToMessageFloat(hData, m_f2f0);
	g_pLTClient->WriteToMessageVector(hData, &m_v2f4);

	float fFogEnable	= 0.0f;
	float fFogNearZ		= 0.0f;
	float fFogFarZ		= 0.0f;
	float fFogR			= 0.0f;
	float fFogG			= 0.0f;
	float fFogB			= 0.0f;
	float fFarZ			= 22000.0f;

	HCONSOLEVAR hVar;
	hVar = g_pLTClient->GetConsoleVar("FogEnable");
	if (hVar) fFogEnable = g_pLTClient->GetVarValueFloat(hVar);
	hVar = g_pLTClient->GetConsoleVar("FogNearZ");
	if (hVar) fFogNearZ = g_pLTClient->GetVarValueFloat(hVar);
	hVar = g_pLTClient->GetConsoleVar("FogFarZ");
	if (hVar) fFogFarZ = g_pLTClient->GetVarValueFloat(hVar);
	hVar = g_pLTClient->GetConsoleVar("FogR");
	if (hVar) fFogR = g_pLTClient->GetVarValueFloat(hVar);
	hVar = g_pLTClient->GetConsoleVar("FogG");
	if (hVar) fFogG = g_pLTClient->GetVarValueFloat(hVar);
	hVar = g_pLTClient->GetConsoleVar("FogB");
	if (hVar) fFogB = g_pLTClient->GetVarValueFloat(hVar);
	hVar = g_pLTClient->GetConsoleVar("FarZ");
	if (hVar) fFarZ = g_pLTClient->GetVarValueFloat(hVar);

	g_pLTClient->WriteToMessageFloat(hData, fFogEnable);
	g_pLTClient->WriteToMessageFloat(hData, fFogNearZ);
	g_pLTClient->WriteToMessageFloat(hData, fFogFarZ);
	g_pLTClient->WriteToMessageFloat(hData, fFogR);
	g_pLTClient->WriteToMessageFloat(hData, fFogG);
	g_pLTClient->WriteToMessageFloat(hData, fFogB);
	g_pLTClient->WriteToMessageFloat(hData, fFarZ);

	g_pLTClient->WriteToMessageByte(hData, m_n33d80);

	m_p33ea0->Save(DH_MSG(hData));
	m_OverlayModel.Save(hData);
	m_2f990.Save(DH_MSG(hData), 0);
	m_568.Save(hData);
	m_p33d68->Save(DH_MSG(hData));

		// Jupiter frees a released message, so the copy goes first
	g_pLTClient->WriteToMessageHMessageWrite(hMessage, hData);
	g_pLTClient->EndHMessageWrite(hData);
}

// Reads back what BuildClientSaveMsg wrote and sets the fog variables again
void CGameClientShell::UnpackClientSaveMsg(HMESSAGEREAD hMessage)
{
	if (!hMessage) return;

	char szBuf[0x200];

	HMESSAGEREAD hData = g_pLTClient->ReadFromMessageHMessageRead(hMessage);

	m_334.SetYaw(g_pLTClient->ReadFromMessageFloat(hData));
	m_568.SetPitch(g_pLTClient->ReadFromMessageFloat(hData));

	m_PlayerStats.Load(hData);
	g_DieHardRadio.Load(hData);
	m_Music.Load(hData);
	m_334.Load(hData);

	m_n2e0 = g_pLTClient->ReadFromMessageByte(hData);
	m_f2e4 = g_pLTClient->ReadFromMessageFloat(hData);
	m_f2e8 = g_pLTClient->ReadFromMessageFloat(hData);
	m_f2ec = g_pLTClient->ReadFromMessageFloat(hData);
	m_f2f0 = g_pLTClient->ReadFromMessageFloat(hData);
	g_pLTClient->ReadFromMessageVector(hData, &m_v2f4);

	float fFogEnable	= g_pLTClient->ReadFromMessageFloat(hData);
	float fFogNearZ		= g_pLTClient->ReadFromMessageFloat(hData);
	float fFogFarZ		= g_pLTClient->ReadFromMessageFloat(hData);
	float fFogR			= g_pLTClient->ReadFromMessageFloat(hData);
	float fFogG			= g_pLTClient->ReadFromMessageFloat(hData);
	float fFogB			= g_pLTClient->ReadFromMessageFloat(hData);
	float fFarZ			= g_pLTClient->ReadFromMessageFloat(hData);

	m_n33d80 = g_pLTClient->ReadFromMessageByte(hData);

	sprintf(szBuf, "%s %f", "FogEnable", fFogEnable);
	g_pLTClient->RunConsoleString(szBuf);
	sprintf(szBuf, "%s %f", "FogNearZ", fFogNearZ);
	g_pLTClient->RunConsoleString(szBuf);
	sprintf(szBuf, "%s %f", "FogFarZ", fFogFarZ);
	g_pLTClient->RunConsoleString(szBuf);
	sprintf(szBuf, "%s %f", "FogR", fFogR);
	g_pLTClient->RunConsoleString(szBuf);
	sprintf(szBuf, "%s %f", "FogG", fFogG);
	g_pLTClient->RunConsoleString(szBuf);
	sprintf(szBuf, "%s %f", "FogB", fFogB);
	g_pLTClient->RunConsoleString(szBuf);
	sprintf(szBuf, "%s %f", "Farz", fFarZ);
	g_pLTClient->RunConsoleString(szBuf);

	m_p33ea0->Load(DH_MSG(hData));
	m_OverlayModel.Load(hData);
	m_2f990.Load(DH_MSG(hData), 0);
	if ((uint8)m_2f990.IsDark())
	{
		ClearScreenTint();
	}
	m_568.Load(hData);
	m_p33d68->Load(DH_MSG(hData));

	DH_MSG(hData)->GetLength();
	DH_MSG(hData)->GetPos();
	g_pLTClient->EndHMessageRead(hData);

	DieHard_SetUnderWater(IsLiquid((ContainerCode)m_n33d80));
}


extern float	g_fDieHardCutCornerFactor;	// "CutCornerFactor"
extern int		g_bDieHardSoundOn;	// "MenuSound"
void	CheatFn(int argc, char **argv);
void	MusicFn(int argc, char **argv);
void	DieHard_EventFn(int argc, char **argv);
void	DieHard_RunFn(int argc, char **argv);
void	DieHard_StopFn(int argc, char **argv);
void	DieHard_SendStringCE(char* pStr);


// The settings, sound, music, render mode, managers and physics states, then the first world.
// LT_ERROR on the first failure.
LTRESULT CGameClientShell::OnEngineInitialized(RMode *pMode, LTGUID *pAppGuid)
{
	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized()");

	m_p33ea0 = LTNULL;

	g_pLTClient->RegisterConsoleProgram("Music", (ConsoleProgramFn)MusicFn);	// Jupiter's argv is const char**

	HCONSOLEVAR hVar = g_pLTClient->GetConsoleVar("CutCornerFactor");
	if (hVar)
	{
		g_fDieHardCutCornerFactor = g_pLTClient->GetVarValueFloat(hVar);
	}

	if (g_DHGameSettings.Init(this, g_pLTClient)) return LT_ERROR;

	if (!g_hMainWnd)
	{
		DieHard_HookWindow();
	}

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 1");

	hVar = g_pLTClient->GetConsoleVar("dev");
	if (hVar)
	{
		g_DHGameSettings.m_nDev = (int)g_pLTClient->GetVarValueFloat(hVar);
	}

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 2");

	if (InitSound()) return LT_ERROR;

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 3");

	CreateStaminaSound();

	g_nDieHardMusicOn = (g_DHGameSettings.m_nMusicVolume > 0);
	if (g_nDieHardMusicOn && !m_Music.IsInitialized())
	{
		m_Music.Init(g_pLTClient);
	}

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 4");

	m_RMode = *(DHRMode*)pMode;

	// The real mode is set now and the movies are fitted to it, because retail's 640x480 makes a small window
	if (SetRenderMode((DHRMode*)pMode, LTFALSE)) return LT_ERROR;

	// The LT2 set and then Die Hard's table over it, after the render mode because some variables exist only once the renderer does
	LT2Compat_ApplyLT2ClientDefaults(g_pLTClient);
	LT2Compat_ApplyLT2ClientKnobs(g_pLTClient, DIEHARD_LT2_KNOBS);

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 5");

	if (m_334.Init(g_pLTClient)) return LT_ERROR;

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 6");

	if (m_568.Init(this, g_pLTClient)) return LT_ERROR;

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 7");

	if (m_sfxMgr.Init(g_pLTClient) != LTTRUE) return LT_ERROR;

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 8");

	if (!m_168.Init(g_pLTClient)) return LT_ERROR;

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 9");

	if (!m_OverlayModel.Init(11, 10)) return LT_ERROR;

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 10");

	m_168.LoadFxDll("clientfx.fxd");

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 11");

	m_168.LoadFxGroups("sfx", "clientfx.fxf");

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 12");

	if (g_DHGameSettings.m_nDev)
	{
		g_pLTClient->RegisterConsoleProgram("cheat", (ConsoleProgramFn)CheatFn);
		g_pLTClient->RegisterConsoleProgram("Event", (ConsoleProgramFn)DieHard_EventFn);
		g_pLTClient->RegisterConsoleProgram("Run", (ConsoleProgramFn)DieHard_RunFn);
		g_pLTClient->RegisterConsoleProgram("Stop", (ConsoleProgramFn)DieHard_StopFn);

		hVar = g_pLTClient->GetConsoleVar("MenuSound");
		if (hVar)
		{
			g_bDieHardSoundOn = (int)g_pLTClient->GetVarValueFloat(hVar);
		}
	}

	m_MissionData.Clear();

	g_normalPhysicsState.m_vGravityAccel.Init(0.0f, -1000.0f, 0.0f);
	g_normalPhysicsState.m_fVelocityDampen = 0.5f;
	g_waterPhysicsState.m_vGravityAccel.Init(0.0f, -500.0f, 0.0f);
	g_waterPhysicsState.m_fVelocityDampen = 0.25f;

	g_vtShowTimingTrack.Init(g_pLTClient, "ShowTiming", NULL, 0.0f);

	m_2f990.Init();

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 13");

	m_32eb0.Init();

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 14");

	if (m_InterfaceMgr.Init(g_pLTClient)) return LT_ERROR;

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 15");

	if (!m_PlayerStats.Init()) return LT_ERROR;

	if (StartInitialWorld()) return LT_ERROR;

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 16");

	if (m_WeaponModel.Init() != LTTRUE) return LT_ERROR;

	DieHard_DebugPrint("CGameClientShell::OnEngineInitialized() 17");


	return LT_OK;
}

// Starts the world named by "runworld", or worlds/empty when there is none.
// On success the world's name goes to the server.
LTRESULT CGameClientShell::StartInitialWorld()
{
	StartGameRequest request;
	char szWorld[0x100];

	g_DieHardGameInfo.m_pWeaponMgr			= g_pWeaponMgr;
	g_DieHardGameInfo.m_p8c					= LTNULL;
	g_DieHardGameInfo.m_pFXButeMgr			= g_pFXButeMgr;
	g_DieHardGameInfo.m_pSurfaceMgr			= g_pSurfaceMgr;
	g_DieHardGameInfo.m_p88					= LTNULL;
	g_DieHardGameInfo.m_pPropTypeMgr		= g_pPropTypeMgr;
	g_DieHardGameInfo.m_pDebrisMgr			= g_pDebrisMgr;
	g_DieHardGameInfo.m_p7c					= LTNULL;
	g_DieHardGameInfo.m_p70					= LTNULL;
	g_DieHardGameInfo.m_pCharacterButeMgr	= g_pCharacterButeMgr;
	g_DieHardGameInfo.m_n94					= 1;

	request.m_pGameInfo		= &g_DieHardGameInfo;
	request.m_GameInfoLen	= sizeof(DHGAMEINFO);
	request.m_Type			= STARTGAME_NORMAL;

	char* pWorld = LTNULL;
	HCONSOLEVAR hVar = g_pLTClient->GetConsoleVar("runworld");
	if (hVar)
	{
		pWorld = (char*)g_pLTClient->GetVarValueString(hVar);	// Jupiter answers const char*
	}

	if (!pWorld)
	{
		g_nDieHardNoGame = 1;
		strcpy(request.m_WorldName, "worlds/empty");
	}
	else
	{
		strcpy(request.m_WorldName, "worlds/");
		strcat(request.m_WorldName, pWorld);
		strcpy(szWorld, pWorld);
	}

	g_DHGameSettings.m_nGameState = 1;

	if (g_pLTClient->StartGame(&request) == LT_OK)
	{
		DieHard_SendStringCE(szWorld);
	}

	return LT_OK;
}

// The developer console programs "Event", "Run" and "Stop", sent to the server
void DieHard_EventFn(int argc, char **argv)
{
	if (argc < 2) return;

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xd0);
	g_pLTClient->WriteToMessageByte(hMessage, 2);
	HSTRING hName = g_pLTClient->CreateString(argv[0]);
	g_pLTClient->WriteToMessageHString(hMessage, hName);
	g_pLTClient->WriteToMessageByte(hMessage, atoi(argv[1]));
	g_pLTClient->EndMessage(hMessage);
}

void DieHard_RunFn(int argc, char **argv)
{
	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xd0);
	g_pLTClient->WriteToMessageByte(hMessage, 2);
	HSTRING hName = g_pLTClient->CreateString(argv[0]);
	g_pLTClient->WriteToMessageHString(hMessage, hName);
	g_pLTClient->WriteToMessageByte(hMessage, 1);
	g_pLTClient->EndMessage(hMessage);
}

void DieHard_StopFn(int argc, char **argv)
{
	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xd0);
	g_pLTClient->WriteToMessageByte(hMessage, 8);
	HSTRING hName = g_pLTClient->CreateString(argv[0]);
	g_pLTClient->WriteToMessageHString(hMessage, hName);
	g_pLTClient->EndMessage(hMessage);
}

// The debug print, empty in this build
void DieHard_DebugPrint(const char* pMsg)
{
}



// ----------------------------------------------------------------------- //
// The shell's globals
int			g_bDieHardNoWeaponDrop;
int			g_nDieHardLoadingSave;
float		g_fDieHardPrimaryKeyTime;
DHGAMEINFO	g_DieHardGameInfo;
float		g_fDieHardZippoKeyTime;
float		g_fDieHardWeaponKeyDelay;
ILTPhysics*	g_pDieHardPhysicsLT;
CDHNodeOutline*	g_pDHNodeOutline;
CDHPushTable*	g_pDHPushTable;
int			g_nDieHardStartRender;
int			g_nDieHardFireDelay;
int			g_nDieHardWorldLoading;
int			g_nDieHardInDevMenu;
float		g_fDieHardFrameTime;
int			g_nDieHardPauseCount;
int			g_bDieHardNoCursorClip;
int			g_nDieHardShowFPS;
float		g_fDieHardShownFPS;
float		g_fDieHardFPSTime;
LTBOOL		g_bInfiniteAmmo;
float		g_fDieHardSpeedScale;
int			g_nDieHardForceMove;
int			g_bDieHardKeyPressed;
int			g_bDieHardRenderInit;
float		g_fDieHardPauseTime;
float		g_fDieHardCutCornerFactor = 1.5f;



// NOLF's two. Nothing is subclassed, so UnhookWindow has nothing to put back.
void CheatFn(int argc, char **argv)
{
	if (g_pGameClientShell)
	{
		g_pGameClientShell->HandleCheat(argc, argv);
	}
}

void UnhookWindow()
{
}
