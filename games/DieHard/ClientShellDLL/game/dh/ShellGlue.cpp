// Small free functions over the client shell, each reading a member of g_pGameClientShell or forwarding to one

#include <stdio.h>
#include <windows.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmodel.h"
#include "iltcommon.h"
#include "iltcursor.h"
#include "iltdirectmusic.h"
#include <stdlib.h>
#include "GameSettings_dh.h"	// g_DHGameSettings

// intptr_t: an int in retail that carries a pointer (a font, a surface, a string, a sound, an object).
// It is pointer sized here, because an int truncates it on x64.
#ifndef intptr_t
#include <stdint.h>
#endif

extern ILTClient* g_pLTClient;

// The engine's object types' names, OT_NORMAL to OT_CANVAS in the SDK's order, which no code reads
char* g_aszDieHardObjectTypes[] =
{
	"OT_NORMAL",
	"OT_MODEL",
	"OT_WORLDMODEL",
	"OT_SPRITE",
	"OT_LIGHT",
	"OT_CAMERA",
	"OT_PARTICLESYSTEM",
	"OT_POLYGRID",
	"OT_LINESYSTEM",
	"OT_CONTAINER",
	"OT_CANVAS",
};

// The shell's members these functions reach

#include "CMoveMgr_dh.h"

#include "CMoveMgr_dh.h"

#include "ShellCamera_dh.h"

#include "DHCtrl.h"

#include "DHMenu.h"

#include "DHMenu.h"

#include "DHMenu.h"

#include "InterfaceSurfMgr_dh.h"

class CDHFont;
#include "DHFont.h"

#include "InterfaceMgr_dh.h"

#include "GameClientShell_dh.h"

#include "SFXMgr_dh.h"

#include "LightScale_dh.h"

#include "Music.h"

#include "GameClientShell_dh.h"

extern CGameClientShell* g_pGameClientShell;
extern CInterfaceMgr* g_pInterfaceMgr;

#include "ClientSoundMgr_dh.h"

#include "ClientSoundMgr_dh.h"
extern CClientSoundMgr* g_pClientSoundMgr;

#include "AIList_dh.h"
extern CDHNodeOutline* g_pDHNodeOutline;

#include "SaveMgr_dh.h"
extern CDHSaveMgr* g_pDHSaveMgr;

#include "GameClientShell_dh.h"
class CDHSoundFilterMgr; extern CDHSoundFilterMgr* g_pDieHardSoundFilter;

class ILTModel;
extern ILTModel* g_pModelLT;

LTVector DieHard_CameraToWorld(LTVector v);
char* DH_GetCustomCfgValue(const char* szKey);	// in CommonUtilities_dh.cpp
float DieHard_VectorYaw(LTVector* pForward);	// the yaw printed
float DieHard_VectorPitch(LTVector* pForward);	// the pitch printed

extern int g_nDieHardStartRender;
extern int g_nDieHardWorldLoading;

extern int g_bDieHardSoundOn;
extern int g_nDieHardMusicOn;				// set around the music helpers
extern int g_bDieHardNoCursorClip;				// no cursor clip while set

// ----------------------------------------------------------------------- //

int		g_bDieHardCinematicStart;
int		g_nDieHardSavedIntensity;
LTVector g_vDieHardSavedPos;
float	g_fDieHardSavedYaw;
float	g_fDieHardSavedPitch;
HGLOBAL	g_hDieHardClipboard;

HOBJECT DieHard_GetCamera()
{
	return g_pGameClientShell->m_568.m_hCamera;
}

LTBOOL DieHard_HaveClientShell()
{
	return g_pGameClientShell != LTNULL;
}

HLTSOUND DieHard_PlaySoundFromPos(LTVector* pPos, char* pName, float fRadius, int nPriority,
								uint32 dwFlags, int nVolume, float fPitch)
{
	return g_pClientSoundMgr->PlaySoundFromPos(*pPos, pName, fRadius, (SoundPriority)nPriority, dwFlags, (uint8)nVolume, fPitch);
}

void* DieHard_GetSFXMgr()
{
	return &g_pGameClientShell->m_sfxMgr;
}

CMoveMgr* DieHard_GetMoveMgr()
{
	return &g_pGameClientShell->m_334;
}

void DieHard_GetPlayerPos(LTVector* pPos)
{
	g_pLTClient->GetObjectPos(g_pGameClientShell->m_334.m_hObject, pPos);
}

uint32 DieHard_GetPlayerFlags()
{
	return g_pGameClientShell->m_dwPlayerFlags;
}

// The weapon model's shell eject position
LTVector DieHard_GetShellEjectPos(LTVector& vOriginalPos)
{
	return g_pGameClientShell->m_WeaponModel.GetShellEjectPos(vOriginalPos);
}

void* DieHard_GetPlayerStats()
{
	return &g_pGameClientShell->m_PlayerStats;
}

CWeaponModel* DieHard_GetWeaponModel()
{
	return (CWeaponModel*)&g_pGameClientShell->m_WeaponModel;
}

void DieHard_GetCameraRotation(LTRotation* pRot)
{
	g_pGameClientShell->GetCameraRotation(pRot);
}

void DieHard_SetFirstPersonOffset(LTVector v)
{
	g_pGameClientShell->m_568.SetFirstPersonOffset(v);
}

// Menu nMenu's control nId, with the menu manager's own guards
CDHCtrl* DieHard_FindMenuCtrl(int nMenu, int nId)
{
	if (!g_pGameClientShell) return LTNULL;
	CInterfaceMgr* pIM = &g_pGameClientShell->m_InterfaceMgr;
	if (!pIM) return LTNULL;
	CDHMenuMgr* pMenuMgr = &pIM->m_MenuMgr;
	if (!pMenuMgr) return LTNULL;
	CDHMenu* pMenu = pMenuMgr->GetMenu(nMenu);
	if (!pMenu) return LTNULL;
	return pMenu->FindCtrl(nId);
}

CDHMenuMgr* DieHard_GetMenuMgr()
{
	if (!g_pGameClientShell) return LTNULL;
	CInterfaceMgr* pIM = &g_pGameClientShell->m_InterfaceMgr;
	if (!pIM) return LTNULL;
	return &pIM->m_MenuMgr;
}

void DieHard_SendStringCE(char* pStr)
{
	HSTRING hStr = g_pLTClient->CreateString(pStr);
	HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0xce);
	g_pLTClient->WriteToMessageHString(hMsg, hStr);
	g_pLTClient->EndMessage(hMsg);
	g_pLTClient->FreeString(hStr);
}

int DieHard_IsInWorld()
{
	return g_pGameClientShell->m_n2d4;
}

void DieHard_GetScreenDims(uint32* pWidth, uint32* pHeight)
{
	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	if (!hScreen)
	{
		*pWidth = 1;
		*pHeight = 1;
		return;
	}

	uint32 dwWidth, dwHeight;
	g_pLTClient->GetSurfaceDims(hScreen, &dwWidth, &dwHeight);
	*pWidth = dwWidth;
	*pHeight = dwHeight;
}

intptr_t DieHard_GetFont(int nFont)
{
	CInterfaceMgr* pIM = &g_pGameClientShell->m_InterfaceMgr;
	char szName[100];
	sprintf(szName, "font%d", nFont + 1);
	return pIM->m_FontMgr.GetFontArg(szName);
}

intptr_t DieHard_GetFontByName(char* pName)
{
	return g_pGameClientShell->m_InterfaceMgr.m_FontMgr.GetFontArg(pName);
}

uint32 DieHard_GetDuckCommand()
{
	return g_pGameClientShell->m_334.m_dwControlFlags & 0x800;
}

int DieHard_AllowPlayerMovement()
{
	return g_pGameClientShell->m_568.m_bAllowPlayerMovement;
}

int DieHard_GetContainerCode()
{
	return g_pGameClientShell->m_n33d80;
}

LTBOOL DieHard_PlayerNotDead()
{
	return g_DHGameSettings.m_nGameState != 4;
}

void DieHard_ClearPitchLock()
{
	g_pGameClientShell->m_568.SetPitchLock(0, 0.0f);
}

int DieHard_IsLeaning()
{
	return g_pGameClientShell->m_568.IsLeaning();
}

uint32 DieHard_GetStamina()
{
	return g_pGameClientShell->m_PlayerStats.m_nStamina;
}

LTBOOL DieHard_ToggleFirstPerson(int nArg)
{
	g_pGameClientShell->m_568.ToggleFirstPerson();
	return LTFALSE;
}

void DieHard_FlashBang(LTVector* pA, LTVector* pB, float f1, float f2, float f3, float f4,
						int n1, int n2, int n3)
{
	g_pGameClientShell->FlashBang(*pA, *pB, f1, f2, f3, f4, 0, n1, n2, n3);
}

void DieHard_FlashScreen(LTVector* pA, float f1, float f2, float f3)
{
	g_pGameClientShell->FlashScreen(*pA, f1, f2, f3, 0);
}

int DieHard_DrawString(intptr_t a, int b, int c, intptr_t d, int e)
{
	return g_pGameClientShell->m_InterfaceMgr.DrawString(a, b, c, (char*)d, e);
}

int DieHard_DrawStringSolid(intptr_t a, int b, int c, intptr_t d)
{
	return g_pGameClientShell->m_InterfaceMgr.DrawStringSolid(a, b, c, (char*)d);
}

// DrawStringSolid with the font given by index
int DieHard_DrawText(int nFont, int b, int c, intptr_t d)
{
	intptr_t hFont = g_pInterfaceMgr->m_FontMgr.GetFontArg(nFont);
	return g_pGameClientShell->m_InterfaceMgr.DrawStringSolid(hFont, b, c, (char*)d);
}

intptr_t DieHard_GetSurface(intptr_t n)
{
	return g_pGameClientShell->m_InterfaceMgr.m_SurfMgr.GetSurfaceArg(n);
}

// void, as FreeSurface is
void DieHard_FreeSurface(intptr_t n)
{
	g_pGameClientShell->m_InterfaceMgr.m_SurfMgr.FreeSurface((HSURFACE)n);
}

void DieHard_FreeSurfaceByName(intptr_t n)
{
	g_pGameClientShell->m_InterfaceMgr.m_SurfMgr.FreeSurface((char*)n);
}

// Draws one of the interface manager's surfaces at (x, y) on a 640x480 frame centered on the screen.
// It is scaled with the menu inside the load screen's draw.
void DieHard_DrawSurfaceCentred(intptr_t nId, int x, int y)
{
	HSURFACE hSurf = (HSURFACE)g_pGameClientShell->m_InterfaceMgr.m_SurfMgr.GetSurfaceArg(nId);
	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	if (!hScreen) return;

	uint32 nScreenWidth, nScreenHeight;
	g_pLTClient->GetSurfaceDims(hScreen, &nScreenWidth, &nScreenHeight);

	uint32 nWidth, nHeight;
	g_pLTClient->GetSurfaceDims(hSurf, &nWidth, &nHeight);

	LTRect rcSrc;
	rcSrc.left = 0;
	rcSrc.top = 0;
	rcSrc.right = nWidth;
	rcSrc.bottom = nHeight;

	DH_HudBlitOpaque(hScreen, hSurf, &rcSrc,
		(nScreenWidth - 640) / 2 + x, (nScreenHeight - 480) / 2 + y);
}

// Scales a surface into the rectangle (x, y, w, h) of a 640x480 frame centered on the screen, as DieHard_DrawSurfaceCentred does
void DieHard_ScaleSurfaceCentred(HSURFACE hSurf, int x, int y, int nWidth, int nHeight)
{
	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	if (!hScreen) return;

	uint32 nScreenWidth, nScreenHeight;
	g_pLTClient->GetSurfaceDims(hScreen, &nScreenWidth, &nScreenHeight);

	uint32 nSurfWidth, nSurfHeight;
	g_pLTClient->GetSurfaceDims(hSurf, &nSurfWidth, &nSurfHeight);

	LTRect rcSrc(0, 0, nSurfWidth, nSurfHeight);

	x += (nScreenWidth - 640) / 2;
	y += (nScreenHeight - 480) / 2;
	LTRect rcDest(x, y, x + nWidth, y + nHeight);

	DH_HudScaleOpaque(hScreen, hSurf, &rcDest, &rcSrc);
}

void DieHard_PlayInterfaceSound(char* pName)
{
	if (g_bDieHardSoundOn)
	{
		g_pClientSoundMgr->PlayInterfaceSound(pName, 0);
	}
}

void DieHard_SetCameraRotation(intptr_t n)
{
	g_pGameClientShell->m_568.SetRotation((LTRotation*)n);
}

float DieHard_GetCameraPitch()
{
	return g_pGameClientShell->m_568.GetPitch();
}

void DieHard_SendRunThread(char* pStr)
{
	HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0xf3);
	HSTRING hStr = g_pLTClient->CreateString(pStr);
	g_pLTClient->WriteToMessageHString(hMsg, hStr);
	g_pLTClient->EndMessage(hMsg);
	g_pLTClient->FreeString(hStr);
}

int DieHard_MenuHidesGame(LTBOOL bWant)
{
	if (bWant && g_pInterfaceMgr->m_MenuMgr.m_pActive)
	{
		return g_pInterfaceMgr->m_MenuMgr.m_pActive->m_b1e0;
	}

	return 0;
}

int DieHard_GetCurMenuId()
{
	CDHMenu* p = g_pInterfaceMgr->m_MenuMgr.m_pActive;
	if (p) return p->GetId();
	return -1;
}

LTBOOL DieHard_IsServerMenu()
{
	return DieHard_GetCurMenuId() == 0x21;
}

LTBOOL DieHard_IsServerMenuVisible()
{
	CDHMenu* p = g_pInterfaceMgr->m_MenuMgr.m_pActive;
	if ((p ? p->GetId() : 0) == 0x21 && g_pInterfaceMgr->m_MenuMgr.IsVisible())
	{
		return LTTRUE;
	}

	return LTFALSE;
}

int DieHard_IsCameraHeld()
{
	return g_pGameClientShell->m_568.m_bHoldCamera;
}

int DieHard_GetCinematicStart()
{
	if (g_pGameClientShell->m_568.m_bHoldCamera)
	{
		g_bDieHardCinematicStart = 0;
	}

	return g_bDieHardCinematicStart;
}

void DieHard_ClearSavedPos()
{
	g_vDieHardSavedPos.Init();
}

void DieHard_SetPlayerPos(LTVector* pPos, float f334, float f568)
{
	g_pLTClient->SetObjectPos(g_pGameClientShell->m_334.m_hObject, pPos, LTFALSE);
	g_pGameClientShell->m_334.m_dwDH6c = 1;
	g_pGameClientShell->m_568.SetPitch(f568);
	g_pGameClientShell->m_334.SetYaw(f334);
}

void DieHard_RestoreSavedPos()
{
	DieHard_SetPlayerPos(&g_vDieHardSavedPos, g_fDieHardSavedYaw, g_fDieHardSavedPitch);
}

void DieHard_CopyToClipboard(char* pText)
{
	if (!OpenClipboard(NULL)) return;
	if (!EmptyClipboard()) return;

	if (g_hDieHardClipboard)
	{
		GlobalFree(g_hDieHardClipboard);
	}

	g_hDieHardClipboard = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, 1024);
	char* pDest = (char*)GlobalLock(g_hDieHardClipboard);
	strcpy(pDest, pText);
	GlobalUnlock(g_hDieHardClipboard);

	if (!SetClipboardData(CF_TEXT, g_hDieHardClipboard))
	{
		CloseClipboard();
		return;
	}

	CloseClipboard();
}

// The cursor: recentering off (then the cursor is put at x, y) or on, hardware cursor mode on or off, and a clip rectangle unless g_bDieHardNoCursorClip is set.
// The rectangle's parameters come top, bottom, left, right.
void DieHard_SetCursor(LTBOOL bNoCenter, LTBOOL bHardware, LTBOOL bClip, int x, int y,
					int nTop, int nBottom, int nLeft, int nRight)
{
	if (bNoCenter)
	{
		g_pLTClient->RunConsoleString("CursorCenter 0");
		// x and y are the screen surface's, and SetCursorPos takes the desktop's
		extern HWND g_hMainWnd;
		DH_ScreenToWindow(&x, &y);
		POINT pt; pt.x = x; pt.y = y;	// not braces: MFCStub's POINT (Linux) has a constructor
		ClientToScreen(g_hMainWnd, &pt);
		SetCursorPos(pt.x, pt.y);
	}
	else
	{
		g_pLTClient->RunConsoleString("CursorCenter 1");
	}

	g_pLTClient->Cursor()->SetCursorMode((CursorMode)(bHardware != 0));

	if (!g_bDieHardNoCursorClip && bClip)
	{
		RECT rcClip;
		rcClip.top = nTop;
		rcClip.bottom = nBottom;
		rcClip.left = nLeft;
		rcClip.right = nRight;
		ClipCursor(&rcClip);
	}
}

// Clips the cursor to a 420x110 band at the top center of the screen and puts it 55 pixels above the bottom
void DieHard_ClipCursorTop()
{
	int nWidth = 0;
	int nHeight = 0;
	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	g_pLTClient->GetSurfaceDims(hScreen, (uint32*)&nWidth, (uint32*)&nHeight);

	int nX = nWidth / 2;
	DieHard_SetCursor(LTTRUE, LTTRUE, LTTRUE, nX, nHeight - 55, 0, 110, nX - 210, nX + 210);
}

void DieHard_ResetCursor()
{
	DieHard_SetCursor(LTFALSE, LTFALSE, LTFALSE, 0, 0, 0, 5000, 0, 5000);
}

void DieHard_SendNoise(LTVector* pVec, float f)
{
	HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0xf6);
	g_pLTClient->WriteToMessageByte(hMsg, 1);
	g_pLTClient->WriteToMessageVector(hMsg, pVec);
	g_pLTClient->WriteToMessageFloat(hMsg, f);
	g_pLTClient->EndMessage(hMsg);
}

void DieHard_SendAITouch(uint32 dwValue)
{
	static float s_fLastTime = -1000.0f;
	static uint32 s_dwLast = (uint32)-1;

	float fTime = g_pLTClient->GetTime();
	if (dwValue == s_dwLast && fTime - s_fLastTime < 1.0f) return;

	s_dwLast = dwValue;
	s_fLastTime = fTime;

	HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0xf6);
	g_pLTClient->WriteToMessageByte(hMsg, 2);
	g_pLTClient->WriteToMessageDWord(hMsg, dwValue);
	g_pLTClient->EndMessage(hMsg);
}

// GameClientShell2_dh.cpp passes the object read from the message
void DieHard_SetOutlineObject(HOBJECT hObj)
{
	if (g_pDHNodeOutline)
	{
		DHPort_SetOutlineObject(g_pDHNodeOutline, hObj);	// the node manager's outline object
	}
}

void DieHard_SetOutlineObject(int n)
{
	if (g_pDHNodeOutline)
	{
		// The port's callers use the HOBJECT overload above
		DHPort_SetOutlineObject(g_pDHNodeOutline, (HOBJECT)(intptr_t)n);
	}
}

void DieHard_SetDebugText(intptr_t a)
{
	g_pGameClientShell->m_InterfaceMgr.SetDebugText((char*)a);
}

void DieHard_AdjustUpdateTimes(float f)
{
	g_pGameClientShell->m_sfxMgr.AdjustUpdateTimes(f);
}

void DieHard_UpdateMenuItems()
{
	if (!g_pGameClientShell) return;
	CInterfaceMgr* pIM = &g_pGameClientShell->m_InterfaceMgr;
	if (!pIM) return;
	CDHMenuMgr* p = &pIM->m_MenuMgr;
	if (!p) return;
	p->UpdateItems();
}

int DieHard_HasSavedGame()
{
	return g_pDHSaveMgr->m_n8;
}

void DieHard_SendSprint(LTBOOL bValue)
{
	HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0xd0);
	g_pLTClient->WriteToMessageByte(hMsg, 0xd);
	g_pLTClient->WriteToMessageByte(hMsg, bValue);
	g_pLTClient->EndMessage(hMsg);
}

void DieHard_SendScriptKey(uint32 dwA, uint32 dwB)
{
	HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0xd0);
	g_pLTClient->WriteToMessageByte(hMsg, 7);
	g_pLTClient->WriteToMessageDWord(hMsg, dwA);
	g_pLTClient->WriteToMessageDWord(hMsg, dwB);
	g_pLTClient->EndMessage(hMsg);
}

// Stops the music, keeping its intensity for DieHard_ResumeMusic.
void DieHard_StopMusic()
{
	CMusic* pMusic = &g_pGameClientShell->m_Music;
	g_nDieHardMusicOn = 1;
	// m_State is private in Music.h
	g_nDieHardSavedIntensity = pMusic->GetMusicState()->nIntensity;
	g_pGameClientShell->m_InterfaceMgr.SetMenuMusic(0, 1);
	pMusic->TermLevel();
	pMusic->Term();
	g_nDieHardMusicOn = 0;
}

void DieHard_ResumeMusic()
{
	g_nDieHardMusicOn = 1;
	CMusic* pMusic = &g_pGameClientShell->m_Music;
	// m_State is private in Music.h
	pMusic->GetMusicState()->szDirectory[0] = '\0';
	g_pGameClientShell->m_InterfaceMgr.SetMenuMusic(1, 1);
	pMusic->ChangeIntensity(g_nDieHardSavedIntensity, (LTDMEnactTypes)2);
	g_nDieHardMusicOn = 1;
}

HOBJECT DieHard_GetPlayerObject()
{
	return g_pGameClientShell->m_334.m_hObject;
}

void DieHard_GetCameraPos(LTVector* pPos)
{
	g_pLTClient->GetObjectPos(g_pGameClientShell->m_568.m_hCamera, pPos);
}

LTBOOL DieHard_AdjustParticlePos(LTVector* pPos)
{
	if (g_pGameClientShell->m_WeaponModel.m_nWeaponId != 9) return LTFALSE;

	HOBJECT hObj = g_pGameClientShell->m_WeaponModel.m_hObject;
	HMODELSOCKET hSocket;
	if (g_pModelLT->GetSocket(hObj, "foam", hSocket) != LT_OK) return LTFALSE;

	LTransform transform;
	if (g_pModelLT->GetSocketTransform(hObj, hSocket, transform, LTTRUE) != LT_OK) return LTFALSE;

	transform.m_Pos = DieHard_CameraToWorld(transform.m_Pos);
	*pPos = transform.m_Pos;
	return LTTRUE;
}

void DieHard_SetUnderWater(int n)
{
	g_pDieHardSoundFilter->SetUnderWater(n);
}

void DieHard_SendLightLanded(LTVector* pVec)
{
	HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0xd0);
	g_pLTClient->WriteToMessageByte(hMsg, 0xb);
	g_pLTClient->WriteToMessageVector(hMsg, pVec);
	g_pLTClient->EndMessage(hMsg);
}

int DieHard_IsZoomed()
{
	return g_pGameClientShell->m_n324;
}

int DieHard_IsScreenDark()
{
	return g_pGameClientShell->m_2f990.IsDark();
}

void DieHard_SetStartRender(int n)
{
	g_nDieHardStartRender = n;
	if (n && g_pGameClientShell->m_n2d4)
	{
		g_nDieHardStartRender = n;
		g_nDieHardWorldLoading = 0;
		g_pLTClient->SetLoadProgress(1, 0);
		g_pLTClient->ResumeSounds();
		return;
	}
	g_nDieHardStartRender = n;
}

LTBOOL DieHard_IsFrench()
{
	static LTBOOL s_bChecked = LTFALSE;
	static LTBOOL s_bFrench;

	if (!s_bChecked)
	{
		char szLanguage[52];
		strcpy(szLanguage, "english");
		s_bChecked = LTTRUE;

		char* pLanguage = DH_GetCustomCfgValue("language");
		if (pLanguage && !_stricmp(pLanguage, "french"))
		{
			s_bFrench = LTTRUE;
			return LTTRUE;
		}

		s_bFrench = LTFALSE;
		return LTFALSE;
	}

	return s_bFrench;
}

LTBOOL DieHard_IsGerman()
{
	static LTBOOL s_bChecked = LTFALSE;
	static LTBOOL s_bGerman;

	if (!s_bChecked)
	{
		char szLanguage[52];
		strcpy(szLanguage, "english");
		s_bChecked = LTTRUE;

		char* pLanguage = DH_GetCustomCfgValue("language");
		if (pLanguage && !_stricmp(pLanguage, "german"))
		{
			s_bGerman = LTTRUE;
			return LTTRUE;
		}

		s_bGerman = LTFALSE;
		return LTFALSE;
	}

	return s_bGerman;
}

LTBOOL DieHard_IsFrenchKeyboard()
{
	return DieHard_IsFrench();
}

void DieHard_CopyForwardFromAngles(char* pArgs)
{
	ConParse parse;
	parse.Init(pArgs);

	if (g_pLTClient->Common()->Parse(&parse) == LT_OK && parse.m_nArgs == 3)
	{
		LTVector vForward;
		LTVector vAngles;
		VEC_SET(vAngles, (float)((float)atof(parse.m_Args[0]) * MATH_PI) / 180.0f,
			(float)((float)atof(parse.m_Args[1]) * MATH_PI) / 180.0f,
			(float)((float)atof(parse.m_Args[2]) * MATH_PI) / 180.0f);

		LTRotation rRot;
		g_pLTClient->SetupEuler(&rRot, vAngles.x, vAngles.y, vAngles.z);

		LTVector vRight, vUp;
		g_pLTClient->GetRotationVectors(&rRot, &vRight, &vUp, &vForward);

		char szBuf[200];
		sprintf(szBuf, "<%0.4f %0.4f %0.4f>", vForward.x, vForward.y, vForward.z);
		DieHard_CopyToClipboard(szBuf);
	}
}

void DieHard_CopyPlayerTeleport()
{
	HOBJECT hCamera = g_pGameClientShell->m_568.m_hCamera;

	LTVector vPos;
	g_pLTClient->GetObjectPos(hCamera, &vPos);

	LTRotation rRot;
	g_pLTClient->GetObjectRotation(hCamera, &rRot);

	LTVector vRight, vUp, vForward;
	g_pLTClient->GetRotationVectors(&rRot, &vRight, &vUp, &vForward);

	LTFLOAT fPitch = DieHard_VectorPitch(&vForward);
	LTFLOAT fYaw = DieHard_VectorYaw(&vForward);

	char szBuf[200];
	sprintf(szBuf, "Player (Teleport <%0.4f %0.4f %0.4f>, yaw = %0.4f, pitch = %0.4f)\n",
		vPos.x, vPos.y, vPos.z, fYaw, fPitch);
	DieHard_CopyToClipboard(szBuf);
}

// Two float multiplies, by MATH_PI and by 1/180, as retail does
void DieHard_SetSavedAngles(char* pArgs)
{
	ConParse parse;
	parse.Init(pArgs);

	if (g_pLTClient->Common()->Parse(&parse) == LT_OK && parse.m_nArgs == 2)
	{
		g_fDieHardSavedYaw = (float)((float)atof(parse.m_Args[0]) * MATH_PI) / 180.0f;
		g_fDieHardSavedPitch = (float)((float)atof(parse.m_Args[1]) * MATH_PI) / 180.0f;
	}
}

void DieHard_SetSavedPos(char* pArgs)
{
	ConParse parse;
	parse.Init(pArgs);

	if (g_pLTClient->Common()->Parse(&parse) == LT_OK && parse.m_nArgs == 3)
	{
		g_vDieHardSavedPos.x = (float)atof(parse.m_Args[0]);
		g_vDieHardSavedPos.y = (float)atof(parse.m_Args[1]);
		g_vDieHardSavedPos.z = (float)atof(parse.m_Args[2]);
	}
}

// Variables other units declare, each starting at 1
int		g_nDieHardMusicOn = 1;
LTBOOL	g_bDieHardHolstering = 1;
LTBOOL	g_bDieHardWeaponFX = 1;
int		g_bDieHardSoundOn = 1;
int		g_bDieHardAppFocus = 1;

// Readers for units that cannot include the shell's class
LTBOOL DHPort_IsFirstPerson()
{
	return g_pGameClientShell->m_568.m_bFirstPerson;
}

int DHPort_GetLetterbox()
{
	return g_pGameClientShell->m_InterfaceMgr.m_bLetterBox;
}
