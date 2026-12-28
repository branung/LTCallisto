// Die Hard's interface manager. It owns the HUD, the menus, the bitmap fonts, the credits, the loading screen,
// the start up splash screens and movies, the letterbox and ten text elements the server drives.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltcursor.h"
#include "iltphysics.h"
#include "iltvideomgr.h"
#include "mfcs_string.h"
#include "VarTrack.h"
#include "Music.h"
#include "DHFont.h"

extern ILTClient* g_pLTClient;

// Two string drawers are declared int by their callers and return nothing.
#pragma warning(disable : 4716)


VarTrack	g_vtLetterBoxFadeInTime;
VarTrack	g_vtLetterBoxFadeOutTime;
VarTrack	g_vtDisableMovies;


#include "TextElement_dh.h"

#include "InterfaceSurfMgr_dh.h"

#include "DHMenu.h"

#include "DHHud_dh.h"

#include "Credits_dh.h"

#include "LevelLoadMgr_dh.h"

#include "LevelLoadMgr_dh.h"

#include "LevelLoadMgr_dh.h"
extern CLevelLoadMgr* g_pLevelLoadMgr;

#include "ClientButeMgr_dh.h"
extern CClientButeMgr* g_pClientButeMgr;

#include "LightScale_dh.h"

#include "CameraLightAdd_dh.h"

#include "ScreenFade_dh.h"

#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

#include "WeaponMgr_dh.h"

#include "WeaponMgr_dh.h"

#include "WeaponMgr_dh.h"
extern CWeaponMgr* g_pWeaponMgr;

#include "PlayerStats_dh.h"

#include "GameClientShell_dh.h"

#include "SpecialFXList.h"

#define DH_DYN_ARRAY_SIZE	0x34

#include "SFXMgr_dh.h"

#include "CMoveMgr_dh.h"

#include "Radio_dh.h"
extern CDHRadio g_DieHardRadio;

#include "GameSettings_dh.h"
extern CDHGameSettings g_DHGameSettings;

// The special effect ids' names, which only Draw reads
extern char* g_aszDieHardSFXNames[];

void*	DieHard_GetSFXMgr();	// the special effect manager
CMoveMgr*	DieHard_GetMoveMgr();	// the move manager
void*	DieHard_GetPlayerStats();		// the player's stats
CWeaponModel*	DieHard_GetWeaponModel();	// the weapon model
int		DieHard_IsInWorld();
float	DieHard_GetCameraPitch();		// the camera's pitch
LTBOOL	DieHard_IsServerMenu();
int		DieHard_IsScreenDark();
HOBJECT	DieHard_GetCamera();
LTBOOL	DieHard_IsServerMenuVisible();
void	DieHard_ClipCursorTop();
void	DieHard_ResetCursor();

extern int		g_nDieHardMusicOn;		// set around the music helpers
extern int		g_bDieHardKeyPressed;
extern HWND g_hMainWnd;
extern int		g_nDieHardStartRender;
extern int		g_bDieHardNoCursorClip;		// no cursor clip while set

// Die Hard's video manager, Jupiter's methods with the sequence's end call as a no op
#include "iltvideomgr.h"
class CDHVideoMgr : public ILTVideoMgr
{
public:
	LTRESULT	DH_Fn0() { return LT_OK; }
};

// Die Hard's ClearScreen takes a third argument
typedef LTRESULT (*DHCLEARSCREENFN)(LTRect* pClearRect, uint32 flags, void* pColor);
// LT2Compat's ClearScreen takes LT2's color
#define DH_ClearScreen(a, b, c)	g_pLTClient->ClearScreen(a, b, (LTVector*)(c))

#include "InterfaceMgr_dh.h"

CInterfaceMgr*	g_pInterfaceMgr;

// The splash screens, shown last to first
static char*	s_aszSplash[] =
{
	"movies\\piranha.pcx",
	"movies\\sierra.pcx",
	"movies\\fox.pcx",
	"movies\\blank.pcx"
};
static int		s_nSplash = 4;
int		g_nDieHardShowHUD = 1;	// the "hud" switch
static LTBOOL	s_bFirstUpdate = LTTRUE;
static HSURFACE	s_hSplash;
static float	s_fSplashEndTime;
static LTBOOL	s_bQuitAfterSplash;

void CInterfaceMgr::UpdateTexts()
{
	for (int i = 0; i < IM_NUM_TEXTS; i++)
	{
		m_aTexts[i].Update();
	}
}

void CInterfaceMgr::HandleTextMsg(HMESSAGEREAD hMessage)
{
	int nIndex = g_pLTClient->ReadFromMessageByte(hMessage);
	if (nIndex < 0 || nIndex >= IM_NUM_TEXTS) return;

	HSTRING hText = g_pLTClient->ReadFromMessageHString(hMessage);
	int n1 = g_pLTClient->ReadFromMessageByte(hMessage);
	int n2 = g_pLTClient->ReadFromMessageByte(hMessage);
	LTVector vPos;
	g_pLTClient->ReadFromMessageVector(hMessage, &vPos);
	HSTRING hFont = g_pLTClient->ReadFromMessageHString(hMessage);
	float fScale = g_pLTClient->ReadFromMessageFloat(hMessage);

	char* szText = g_pLTClient->GetStringData(hText);
	char* szFont = g_pLTClient->GetStringData(hFont);
	int n3 = g_pLTClient->ReadFromMessageByte(hMessage);

	g_pLTClient->GetScreenSurface();
	m_aTexts[nIndex].Set(szText, n1, n2, vPos.x, vPos.y, szFont, fScale, n3);

	// Set has copied both, and a level's script sends its objectives every tick while their key is held
	g_pLTClient->FreeString(hText);
	g_pLTClient->FreeString(hFont);
}

void CInterfaceMgr::SetDebugText(char* szText)
{
	g_pLTClient->GetScreenSurface();
	m_aTexts[0].Set(szText, 0, 0, 0.0f, 0.0f, "font1", 1.0f, 0);
}

void CInterfaceMgr::HandleTextMsg2(HMESSAGEREAD hMessage)
{
	int nIndex = g_pLTClient->ReadFromMessageByte(hMessage);
	if (nIndex >= 0 && nIndex < IM_NUM_TEXTS)
	{
		m_aTexts[nIndex].Read(hMessage);
	}
}

void CInterfaceMgr::HandleMenuMsg(HMESSAGEREAD hMessage)
{
	uint8 nType = g_pLTClient->ReadFromMessageByte(hMessage);
	if (nType == 1)
	{
		m_MenuMgr.BuildServerMenu(hMessage);
		m_Hud.m_bChatWindow = DieHard_IsServerMenuVisible();
		DieHard_ClipCursorTop();
	}
	else if (nType == 0)
	{
		m_MenuMgr.AddServerMenuItem(hMessage);
	}
	else if (nType == 2)
	{
		m_MenuMgr.CloseServerMenu();
		m_Hud.m_bChatWindow = DieHard_IsServerMenuVisible();
		DieHard_ResetCursor();
	}
}

CInterfaceMgr::CInterfaceMgr()
{
	g_pInterfaceMgr = this;

	m_fLetterBoxAlpha = 0.0f;
	m_fLetterBoxFadeEndTime = 0.0f;
	m_hLetterBoxSurface = LTNULL;
	m_bLetterBox = LTFALSE;
	m_f24c84 = 0.0f;
	m_bWasLetterBox = LTFALSE;
	m_n265e0 = 0;
	m_hMovie = LTNULL;
	m_nCurMovie = 0;
	m_bMoviesDone = LTFALSE;
	m_n24c7c = 1;
	m_n24c80 = 0;
	m_bEscape = LTFALSE;
	m_bSavedGameMusic = LTFALSE;
	m_hBlackSurface = LTNULL;

	m_pLevelLoadMgr = new CLevelLoadMgr;
}

CInterfaceMgr::~CInterfaceMgr()
{
	if (m_hLetterBoxSurface)
	{
		g_pLTClient->DeleteSurface(m_hLetterBoxSurface);
	}

	if (m_hBlackSurface)
	{
		g_pLTClient->DeleteSurface(m_hBlackSurface);
		m_hBlackSurface = LTNULL;
	}

	g_pInterfaceMgr = LTNULL;

	if (m_pLevelLoadMgr)
	{
		delete m_pLevelLoadMgr;
	}
}

// Answers TRUE when it fails, as the members' Inits do
LTBOOL CInterfaceMgr::Init(ILTClient* pClientDE)
{
	m_pClientDE = pClientDE;

	if (!pClientDE) return LTTRUE;
	if (m_SurfMgr.Init(pClientDE)) return LTTRUE;
	if (m_FontMgr.Init("Attributes\\font.txt")) return LTTRUE;
	if (m_MenuMgr.BuildMenus(LTTRUE)) return LTTRUE;
	if (m_Hud.Init()) return LTTRUE;
	if (!m_pLevelLoadMgr->m_ButeMgr.InitScreen()) return LTTRUE;
	if (m_Credits.Init("Credits.txt")) return LTTRUE;

	g_vtLetterBoxFadeInTime.Init(g_pLTClient, "LetterBoxFadeInTime", NULL, 0.5f);
	g_vtLetterBoxFadeOutTime.Init(g_pLTClient, "LetterBoxFadeOutTime", NULL, 1.0f);
	g_vtDisableMovies.Init(g_pLTClient, "NoMovies", NULL, 0.0f);

	return LTFALSE;
}

void CInterfaceMgr::Term()
{
	m_SurfMgr.Term();
	m_FontMgr.Term();
	m_MenuMgr.Term();
	m_pLevelLoadMgr->m_ButeMgr.TermScreen();
}

// Draws a string in a bitmap font, each character keyed with dwFlags.
// An unknown character advances by the font's average width.
int CInterfaceMgr::DrawString(intptr_t hFont, int x, int y, char* szText, uint32 dwFlags)
{
	CDHFont* pFont = (CDHFont*)hFont;
	if (pFont)
	{
	char* pText = szText;
	HSURFACE hScreen = m_pClientDE->GetScreenSurface();
	LTRect rcSrc(0, 0, 0, 0);

	while (*pText)
	{
		DHFONTCHAR* pChar = &pFont->m_aChars[(uint8)*pText];
		if (!pChar->bValid)
		{
			x += pFont->m_nAvgWidth;
			pText++;
		}
		else
		{
			int nWidth = pChar->nRight - pChar->nLeft;
			rcSrc.left = pChar->nLeft;
			rcSrc.top = pChar->nTop;
			rcSrc.right = pChar->nRight;
			rcSrc.bottom = pChar->nBottom;
			DH_HudBlit(hScreen, (HSURFACE)pFont->GetSurface(pChar->nPage), &rcSrc, x, y, dwFlags);
			x += nWidth + 2;
			pText++;
		}
	}
	}
	// Every caller ignores the answer
	return 0;
}

// The same without the key, and without the two pixel gap
int CInterfaceMgr::DrawStringSolid(intptr_t hFont, int x, int y, char* szText)
{
	CDHFont* pFont = (CDHFont*)hFont;
	if (pFont)
	{
		char* pText = szText;
		HSURFACE hScreen = m_pClientDE->GetScreenSurface();
		LTRect rcSrc(0, 0, 0, 0);

		while (*pText)
		{
			DHFONTCHAR* pChar = &pFont->m_aChars[(uint8)*pText];
			if (!pChar->bValid)
			{
				x += pFont->m_nAvgWidth;
				pText++;
			}
			else
			{
				int nWidth = pChar->nRight - pChar->nLeft;
				rcSrc.left = pChar->nLeft;
				rcSrc.top = pChar->nTop;
				rcSrc.right = pChar->nRight;
				rcSrc.bottom = pChar->nBottom;
				DH_HudBlitOpaque(hScreen, (HSURFACE)pFont->GetSurface(pChar->nPage), &rcSrc, x, y);
				x += nWidth;
				pText++;
			}
		}
	}
	// Every caller ignores the answer
	return 0;
}

// Measures a string as DrawString draws it: the widths and gaps, and the tallest character.
// Nothing is written without a font.
void CInterfaceMgr::MeasureString(intptr_t hFont, char* szText, int* pWidth, int* pHeight)
{
	int nWidth = 0;
	int nHeight = 0;
	CDHFont* pFont = (CDHFont*)hFont;
	if (!pFont) return;

	char* pText = szText;
	while (*pText)
	{
		DHFONTCHAR* pChar = &pFont->m_aChars[(uint8)*pText];
		if (!pChar->bValid)
		{
			nWidth += pFont->m_nAvgWidth;
			pText++;
		}
		else
		{
			nWidth += pChar->nRight - pChar->nLeft + 2;
			int nCharHeight = pChar->nBottom - pChar->nTop;
			if (nHeight < nCharHeight) nHeight = nCharHeight;
			pText++;
		}
	}

	*pWidth = nWidth;
	*pHeight = nHeight;
}

// The update each frame: the splash screens unless "splashscreens" is 0, then the draw, then the end of the splash
void CInterfaceMgr::Update()
{
	if (s_bFirstUpdate)
	{
		s_bFirstUpdate = LTFALSE;
		HCONSOLEVAR hVar = g_pLTClient->GetConsoleVar("splashscreens");
		if (hVar)
		{
			if (!(int)g_pLTClient->GetVarValueFloat(hVar))
			{
				s_nSplash = -1;
			}
		}
	}

	if (s_nSplash != -1 && !s_hSplash)
	{
		s_nSplash--;
		if (s_nSplash != -1)
		{
			ShowSplash(s_aszSplash[s_nSplash], 3.0f);
		}
	}

	Draw();

	if (s_nSplash != -1 || s_hSplash)
	{
		if (g_pLTClient->GetTime() > s_fSplashEndTime && !s_bQuitAfterSplash)
		{
			ShowSplash(LTNULL, 0.0f);
			if (s_bQuitAfterSplash)
			{
				PostMessage(g_hMainWnd, WM_CLOSE, 0, 0);
			}
		}

		if (g_bDieHardKeyPressed && s_bQuitAfterSplash)
		{
			ShowSplash(LTNULL, 0.0f);
			PostMessage(g_hMainWnd, WM_CLOSE, 0, 0);
		}
	}

	if (m_n24c7c)
	{
		m_n24c7c = 0;
	}
}

// NOLF's UpdateMovieState, ending the sequence instead of opening a folder
void CInterfaceMgr::UpdateMovieState()
{
	CDHVideoMgr* pVideoMgr = (CDHVideoMgr*)g_pLTClient->VideoMgr();
	if (!pVideoMgr || !m_hMovie)
	{
		m_bMoviesDone = LTTRUE;
		return;
	}

	if (pVideoMgr->UpdateVideo(m_hMovie) != LT_OK ||
		pVideoMgr->GetVideoStatus(m_hMovie) == LT_FINISHED)
	{
		NextMovie();
	}
}

// NOLF's NextMovie and GetCurrentMovie, with Die Hard's five movies
void CInterfaceMgr::NextMovie()
{
	CDHVideoMgr* pVideoMgr = (CDHVideoMgr*)g_pLTClient->VideoMgr();
	if (!pVideoMgr) return;

	if (g_vtDisableMovies.GetFloat())
	{
		m_bMoviesDone = LTTRUE;
		return;
	}

	if (m_hMovie)
	{
		pVideoMgr->StopVideo(m_hMovie);
		m_hMovie = LTNULL;
	}

	char* pMovie = LTNULL;
	switch (m_nCurMovie)
	{
		case 0: pMovie = "Movies\\fox.bik"; break;
		case 1: pMovie = "Movies\\sierra.bik"; break;
		case 2: pMovie = "Movies\\Piranha.bik"; break;
		case 3: pMovie = "Movies\\lithtech.bik"; break;
		case 4: pMovie = "Movies\\soundmax.bik"; break;
		default: break;
	}

	if (!pMovie || pVideoMgr->StartOnScreenVideo(pMovie, PLAYBACK_FULLSCREEN, m_hMovie) != LT_OK)
	{
		m_nCurMovie = 0;
		m_hMovie = LTNULL;
		m_bMoviesDone = LTTRUE;
		pVideoMgr->DH_Fn0();
		return;
	}

	m_nCurMovie++;
}

LTBOOL CInterfaceMgr::PlayMovies()
{
	if (m_bMoviesDone) return LTFALSE;

	DH_ClearScreen(LTNULL, CLEARSCREEN_SCREEN, LTNULL);
	m_nCurMovie = 0;
	NextMovie();
	m_n24c80 = LTTRUE;
	return LTTRUE;
}

LTBOOL CInterfaceMgr::IsSplashActive()
{
	return s_hSplash != LTNULL;
}

void CInterfaceMgr::ShowSplash(char* szName, float fDuration)
{
	if (s_hSplash)
	{
		g_pLTClient->DeleteSurface(s_hSplash);
		s_hSplash = LTNULL;
	}

	if (!szName)
	{
		DH_ClearScreen(LTNULL, CLEARSCREEN_SCREEN, LTNULL);
	}
	else
	{
		s_hSplash = g_pLTClient->CreateSurfaceFromBitmap(szName);
		s_fSplashEndTime = g_pLTClient->GetTime() + fDuration;
	}
}

// Clears the screen to black and centers a 640x480 image on it
void CInterfaceMgr::DrawSplash(HSURFACE hImage, HSURFACE hScreen, int nUnused1, int nUnused2)
{
	uint32 nWidth, nHeight;
	g_pLTClient->GetSurfaceDims(hScreen, &nWidth, &nHeight);

	int x = (nWidth - 640) / 2;
	int y = (nHeight - 480) / 2;

	LTRect rcBlack(0, 0, 640, 480);
	if (!m_hBlackSurface)
	{
		m_hBlackSurface = g_pLTClient->CreateSurface(640, 480);
	}

	g_pLTClient->FillRect(m_hBlackSurface, &rcBlack, LTNULL);
	g_pLTClient->OptimizeSurface(m_hBlackSurface, LTNULL);
	g_pLTClient->ScaleSurfaceToSurface(hScreen, m_hBlackSurface, LTNULL, LTNULL);

	LTRect rcImage(0, 0, 640, 480);
	g_pLTClient->DrawSurfaceToSurface(hScreen, hImage, &rcImage, x, y);
}

// The main draw: the movies, the letterbox, the loading screen, the HUD, the splash, the text elements,
// the menus, the crosshair and the "Show VarTrack" debug display
void CInterfaceMgr::Draw()
{
	HSURFACE hScreen = m_pClientDE->GetScreenSurface();
	if (!hScreen) return;

	uint32 nHeight, nWidth;
	g_pLTClient->GetSurfaceDims(hScreen, &nWidth, &nHeight);
	int nScreenWidth = nWidth;
	int nScreenHeight = nHeight;

	if (m_n24c7c && !m_n24c80)
	{
		PlayMovies();
	}

	if (!m_bMoviesDone)
	{
		if (m_bEscape)
		{
			NextMovie();
			m_bEscape = LTFALSE;
		}
		UpdateMovieState();
		return;
	}

	UpdateLetterBox();

	if (m_pLevelLoadMgr->m_ButeMgr.IsActive())
	{
		m_pLevelLoadMgr->m_ButeMgr.Draw();
	}

	CDHHud* pHud = &m_Hud;
	LTBOOL bDrawHud = DieHard_IsInWorld();
	if (m_bLetterBox) bDrawHud = LTFALSE;
	CDHMenuMgr* pMenuMgr = &m_MenuMgr;
	if (pMenuMgr->IsVisible() && !DieHard_IsServerMenu()) bDrawHud = LTFALSE;
	if (g_DHGameSettings.m_nGameState == 4) bDrawHud = LTFALSE;
	if (g_pGameClientShell->m_2afbc.IsActive()) bDrawHud = LTFALSE;
	if (!g_nDieHardStartRender) bDrawHud = LTFALSE;
	if (!g_nDieHardShowHUD) bDrawHud = LTFALSE;
	if (DieHard_IsScreenDark()) bDrawHud = LTFALSE;

	// The HUD is laid out for the screen divided by the scale, and every blit it makes is scaled back up
	float fHudScale = DH_GetHUDScale();
	int nHudWidth = (int)((float)nScreenWidth / fHudScale);
	int nHudHeight = (int)((float)nScreenHeight / fHudScale);
	if (bDrawHud)
	{
		pHud->CheckScreen(nHudWidth, nHudHeight);
		CDHHudDrawScale hudScale(fHudScale);
		pHud->Draw(hScreen);
	}

	if (s_hSplash)
	{
		DrawSplash(s_hSplash, hScreen, nScreenWidth, nScreenHeight);
	}

	if (g_nDieHardStartRender && !pMenuMgr->IsVisible())
	{
		for (int i = 0; i < IM_NUM_TEXTS; i++)
		{
			if (m_aTexts[i].IsShown())
			{
				m_aTexts[i].Draw();
			}
		}
	}

	if (pMenuMgr->IsVisible() && !s_hSplash && !m_pLevelLoadMgr->m_ButeMgr.IsActive())
	{
		pMenuMgr->Draw((intptr_t)hScreen);
	}

	if (m_bLetterBox && g_DieHardRadio.IsRadioUp())
	{
		uint32 nW = 0;
		uint32 nH = 0;
		g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &nW, &nH);
		g_pLTClient->RunConsoleString("CursorCenter 1");
		// The screen surface's coordinates, made the desktop's
		int nX = (int)nW - 200, nY = (int)nH - 68;
		DH_ScreenToWindow(&nX, &nY);
		POINT pt; pt.x = nX; pt.y = nY;	// not braces, because MFCStub's POINT has a constructor
		ClientToScreen(g_hMainWnd, &pt);
		SetCursorPos(pt.x, pt.y);
		g_pLTClient->Cursor()->SetCursorMode((CursorMode)0);

		if (!g_bDieHardNoCursorClip)
		{
			RECT rcClip;
			rcClip.top = 0;
			rcClip.left = 0;
			rcClip.bottom = nH;
			rcClip.right = nW;
			ClipCursor(&rcClip);
		}
	}

	bool bCrosshair = true;
	if (g_pGameClientShell->m_2afbc.IsActive()) bCrosshair = false;
	if (g_DHGameSettings.m_nGameState == 4) bCrosshair = false;
	if (m_pLevelLoadMgr->m_ButeMgr.IsActive()) bCrosshair = false;
	if (m_bLetterBox) bCrosshair = false;
	if (pMenuMgr->IsVisible()) bCrosshair = false;
	if (!DieHard_IsInWorld()) bCrosshair = false;
	if (!g_DHGameSettings.m_bShowCrossHair) bCrosshair = false;
	if (!g_nDieHardStartRender) bCrosshair = false;
	if (!g_nDieHardShowHUD) bCrosshair = false;
	if (DieHard_IsScreenDark()) bCrosshair = false;

	if (bCrosshair)
	{
		// Scaled about the screen's center, which the crosshair is placed on
		CDHHudDrawScale hudScale(fHudScale);
		pHud->DrawCrosshair(hScreen, nScreenWidth, nScreenHeight);
	}

	int nVarTrack = g_DHGameSettings.m_nVarTrackType;
	if (nVarTrack)
	{
		char szBuf[100];

		if (nVarTrack == 1)
		{
			char szTemp[100];
			volatile bool bCur;
			CDHPlayerStats* pStats = (CDHPlayerStats*)DieHard_GetPlayerStats();
			CWeaponModel* pWeaponModel = DieHard_GetWeaponModel();

			int nMaxY = 0;
			int i = 0;
			int x = 100;
			int nCount = g_pWeaponMgr->GetNumWeapons();
			int y = 270;
			int nTop = 270;

			for (i = 0; i < nCount; i++)
			{
				WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(i);
				LTBOOL bHave = pStats->HaveWeapon(pWeapon->nId);
				bCur = (pWeaponModel->m_pWeapon == pWeapon);

				DrawDebugText(pWeapon->szName, x, y, bCur ? RGB(255, 255, 0) : RGB(255, 255, 255), 0);
				y += 12;
				DrawDebugText((char*)(bHave ? "Have: yes" : "Have: no"), x, y, bCur ? RGB(255, 255, 0) : RGB(255, 255, 255), 0);
				y += 12;

				for (int j = 0; j < pWeapon->nNumAmmoTypes; j++)
				{
					AMMO* pAmmo = g_pWeaponMgr->GetAmmo(pWeapon->aAmmoTypes[j]);
					DrawDebugText(pAmmo->szName, x, y, bCur ? RGB(255, 255, 0) : RGB(255, 255, 255), 0);
					y += 12;
					if (nMaxY < y) nMaxY = y;
				}

				x += 80;
				if (x > 740)
				{
					x = 20;
					nTop = nMaxY + 12;
					nMaxY = 0;
				}
				y = nTop;
			}

			nTop = (nMaxY > nTop ? nMaxY : nTop) + 24;
			y = nTop;
			x = 100;
			nMaxY = 0;

			for (i = 0; i < g_pWeaponMgr->GetNumAmmoTypes(); i++)
			{
				AMMO* pAmmo = g_pWeaponMgr->GetAmmo(i);
				bCur = (pWeaponModel->m_pAmmo == pAmmo);
				sprintf(szTemp, "%s: %d", pAmmo->szName, pStats->GetAmmoCount(i));
				DrawDebugText(szTemp, x, y, bCur ? RGB(255, 255, 0) : RGB(255, 255, 255), 0);
				if (nMaxY < y) nMaxY = y;
				y += 12;
				if (y > 300)
				{
					x += 100;
					y = nTop;
				}
			}

			uint8 nPrimary = pStats->GetPrimary();
			uint8 nSecondary = pStats->GetSecondary();
			LTBOOL bHavePrimary = pStats->HaveWeapon(nPrimary);
			LTBOOL bHaveSecondary = pStats->HaveWeapon(nSecondary);

			int nPrimaryAmmo;
			WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(nPrimary);
			if (pWeapon)
			{
				nPrimaryAmmo = pWeapon->aAmmoTypes[0];
			}
			else
			{
				nPrimaryAmmo = -1;
			}

			int nSecondaryAmmo;
			pWeapon = g_pWeaponMgr->GetWeapon(nSecondary);
			if (pWeapon)
			{
				nSecondaryAmmo = pWeapon->aAmmoTypes[0];
			}
			else
			{
				nSecondaryAmmo = -1;
			}

			x = 400;
			int nY = 522;
			sprintf(szTemp, "Prim.Weapon: %s", bHavePrimary ? g_pWeaponMgr->GetWeapon(nPrimary)->szName : "none");
			DrawDebugText(szTemp, x, nY, RGB(255, 255, 0), 0);
			nY += 12;
			sprintf(szTemp, "Prim.InClip: %d", bHavePrimary ? pStats->GetClipCount(nPrimary) : 0);
			DrawDebugText(szTemp, x, nY, RGB(255, 255, 0), 0);
			nY += 12;
			sprintf(szTemp, "Prim.InClipType: %s", bHavePrimary ? g_pWeaponMgr->GetAmmo(nPrimaryAmmo)->szName : "none");
			DrawDebugText(szTemp, x, nY, RGB(255, 255, 0), 0);
			nY += 12;
			nY += 12;
			sprintf(szTemp, "Sec.Weapon: %s", bHaveSecondary ? g_pWeaponMgr->GetWeapon(nSecondary)->szName : "none");
			DrawDebugText(szTemp, x, nY, RGB(255, 255, 0), 0);
			nY += 12;
			sprintf(szTemp, "Sec.InClip: %d", bHaveSecondary ? pStats->GetClipCount(nSecondary) : 0);
			DrawDebugText(szTemp, x, nY, RGB(255, 255, 0), 0);
			nY += 12;
			sprintf(szTemp, "Sec.InClipType: %s", bHaveSecondary ? g_pWeaponMgr->GetAmmo(nSecondaryAmmo)->szName : "none");
			DrawDebugText(szTemp, x, nY, RGB(255, 255, 0), 0);
			nY += 12;

			nY = (nMaxY > nY ? nMaxY : nY) + 24;
			x = 100;

			int nFirst = g_pWeaponMgr->GetFirstWeaponCommandId();
			int nLast = g_pWeaponMgr->GetLastWeaponCommandId();
			int n = 0;
			for (i = nFirst; i < nFirst + nCount; i++)
			{
				WEAPON* pCmdWeapon = g_pWeaponMgr->GetWeapon(g_pWeaponMgr->GetWeaponId(i));
				bCur = (pWeaponModel->m_pWeapon == pCmdWeapon);
				sprintf(szTemp, "<%d> = %s", n, pCmdWeapon->szName);
				DrawDebugText(szTemp, x, nY, bCur ? RGB(255, 255, 0) : RGB(255, 255, 255), 0);
				x += 100;
				if (x > 700)
				{
					x = 100;
					nY += 12;
				}
				n++;
			}

			nY += 12;
			for (i = 0; i < 4; i++)
			{
				sprintf(szTemp, "PrimaryWeapons = <%d>", pStats->m_an24[i]);
				DrawDebugText(szTemp, x, nY, bCur ? RGB(255, 255, 0) : RGB(255, 255, 255), 0);
				nY += 12;
			}

			nY += 12;
			for (i = 0; i < 3; i++)
			{
				sprintf(szTemp, "SecondaryWeapons = <%d>", pStats->m_an34[i]);
				DrawDebugText(szTemp, x, nY, bCur ? RGB(255, 255, 0) : RGB(255, 255, 255), 0);
				nY += 12;
			}
		}

		if (nVarTrack == 2)
		{
			CSFXMgr* pSFXMgr = (CSFXMgr*)DieHard_GetSFXMgr();
			int x = 100;
			int y = 100;

			for (int i = 1; i < DH_DYN_ARRAY_SIZE; i++)
			{
				CSpecialFXList* pList = pSFXMgr->GetFXList(i);
				int nNum = pList->GetNumItems();
				sprintf(szBuf, "%s = count: %d, size: %d", g_aszDieHardSFXNames[i], nNum, pList->GetSize());
				DrawDebugText(szBuf, x, y, nNum ? RGB(0, 0, 255) : RGB(255, 0, 0), RGB(255, 255, 255));
				y += 15;
				if (y > 570)
				{
					x += 250;
					y = 100;
				}
			}
		}

		if (nVarTrack == 3)
		{
			LTVector vPos;
			CMoveMgr* pMoveMgr = DieHard_GetMoveMgr();
			int y = 200;
			int x = 300;

			if (pMoveMgr->m_hObject)
			{
				g_pLTClient->GetObjectPos(pMoveMgr->m_hObject, &vPos);
				sprintf(szBuf, "Client Object Position <%0.3f %0.3f %0.3f>", vPos.x, vPos.y, vPos.z);
				DrawDebugText(szBuf, x, y, RGB(255, 0, 0), RGB(255, 255, 255));
				y += 20;

				g_pLTClient->Physics()->GetObjectDims(pMoveMgr->m_hObject, &vPos);
				sprintf(szBuf, "Client Object Dims <%0.3f %0.3f %0.3f>", vPos.x, vPos.y, vPos.z);
				DrawDebugText(szBuf, x, y, RGB(255, 0, 0), RGB(255, 255, 255));
				y += 20;

				sprintf(szBuf, "Cam Yaw: %0.3f", (pMoveMgr->GetYaw() * 180.0f) / MATH_PI);
				DrawDebugText(szBuf, x, y, RGB(255, 0, 0), RGB(255, 255, 255));
				y += 20;

				sprintf(szBuf, "Cam Pitch: %0.3f", (DieHard_GetCameraPitch() * 180.0f) / MATH_PI);
				DrawDebugText(szBuf, x, y, RGB(255, 0, 0), RGB(255, 255, 255));
				y += 20;
			}

			if (g_pLTClient->GetClientObject())
			{
				g_pLTClient->GetObjectPos(g_pLTClient->GetClientObject(), &vPos);
				sprintf(szBuf, "Server Object Position <%0.3f %0.3f %0.3f>", vPos.x, vPos.y, vPos.z);
				DrawDebugText(szBuf, x, y, RGB(255, 0, 0), RGB(255, 255, 255));
				y += 20;

				g_pLTClient->Physics()->GetObjectDims(g_pLTClient->GetClientObject(), &vPos);
				sprintf(szBuf, "Server Object Dims <%0.3f %0.3f %0.3f>", vPos.x, vPos.y, vPos.z);
				DrawDebugText(szBuf, x, y, RGB(255, 0, 0), RGB(255, 255, 255));
				y += 20;
			}

			if (DieHard_GetCamera())
			{
				g_pLTClient->GetObjectPos(DieHard_GetCamera(), &vPos);
				sprintf(szBuf, "Camera Object Position <%0.3f %0.3f %0.3f>", vPos.x, vPos.y, vPos.z);
				DrawDebugText(szBuf, x, y, RGB(255, 0, 0), RGB(255, 255, 255));
				y += 20;
			}
		}
	}

	m_Credits.SetScreen(nScreenWidth, nScreenHeight);
}

// NOLF's UpdateLetterBox, switched by a member alone, with a fixed 17% border and the surface made on first use
void CInterfaceMgr::UpdateLetterBox()
{
	LTBOOL bOn = m_bLetterBox;

	LTFLOAT fTime = g_pLTClient->GetTime();

	if (bOn && !m_bWasLetterBox)
	{
		m_fLetterBoxAlpha = 0.0f;
		m_fLetterBoxFadeEndTime = fTime + g_vtLetterBoxFadeInTime.GetFloat();
	}
	else if (!bOn && m_bWasLetterBox)
	{
		m_fLetterBoxAlpha = 1.0f;
		m_fLetterBoxFadeEndTime = fTime + g_vtLetterBoxFadeOutTime.GetFloat();
	}

	m_bWasLetterBox = bOn;

	LTFLOAT fTimeLeft = m_fLetterBoxFadeEndTime - fTime;
	if (fTimeLeft < 0.0f) fTimeLeft = 0.0f;

	if (bOn)
	{
		LTFLOAT fFadeTime = g_vtLetterBoxFadeInTime.GetFloat();

		if (fFadeTime <= 0.0f || fTimeLeft <= 0.0f)
		{
			m_fLetterBoxAlpha = 1.0f;
		}
		else
		{
			m_fLetterBoxAlpha = 1.0f - (fTimeLeft / fFadeTime);
		}
	}
	else
	{
		LTFLOAT fFadeTime = g_vtLetterBoxFadeOutTime.GetFloat();

		if (fFadeTime <= 0.0f || fTimeLeft <= 0.0f)
		{
			m_fLetterBoxAlpha = 0.0f;
		}
		else
		{
			m_fLetterBoxAlpha = fTimeLeft / fFadeTime;
		}
	}

	if (!bOn && m_fLetterBoxAlpha <= 0.0f) return;

	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	uint32 dwWidth = 640, dwHeight = 480;
	g_pLTClient->GetSurfaceDims(hScreen, &dwWidth, &dwHeight);

	g_pLTClient->SetSurfaceAlpha(m_hLetterBoxSurface, m_fLetterBoxAlpha);

	int nBorderSize = (int) (float(dwHeight) * ((1.0f - 0.66f) / 2.0f));

	if (!m_hLetterBoxSurface)
	{
		LTRect rcFill(0, 0, 2, 2);
		HLTCOLOR hColor = g_pLTClient->SetupColor1(1.0f, 1.0f, 1.0f, LTTRUE);
		m_hLetterBoxSurface = g_pLTClient->CreateSurface(2, 2);
		g_pLTClient->SetSurfaceAlpha(m_hLetterBoxSurface, 0.0f);
		g_pLTClient->FillRect(m_hLetterBoxSurface, &rcFill, LTNULL);
		g_pLTClient->OptimizeSurface(m_hLetterBoxSurface, hColor);
	}

	LTRect rcDest;
	rcDest.Init(0, 0, dwWidth, nBorderSize);

	LTRect rcSrc;
	rcSrc.Init(0, 0, 2, 2);

	HLTCOLOR hTransColor = g_pLTClient->SetupColor1(1.0f, 1.0f, 1.0f, LTTRUE);

	g_pLTClient->ScaleSurfaceToSurfaceTransparent(hScreen, m_hLetterBoxSurface,
	   &rcDest, &rcSrc, hTransColor);

	rcDest.Init(0, dwHeight - nBorderSize, dwWidth, dwHeight);
	g_pLTClient->ScaleSurfaceToSurfaceTransparent(hScreen, m_hLetterBoxSurface,
	   &rcDest, &rcSrc, hTransColor);
}

// Draws a line of the debug display in 12 point Arial, the colors as COLORREFs
void CInterfaceMgr::DrawDebugText(char* szText, int x, int y, int nBackColor, int nForeColor)
{
	HSURFACE hScreen = m_pClientDE->GetScreenSurface();
	HSTRING hString = m_pClientDE->CreateString(szText);
	HLTFONT hFont = m_pClientDE->CreateFont("Arial", 5, 12, LTFALSE, LTFALSE, LTFALSE);
	HLTCOLOR hBack = m_pClientDE->CreateColor((1.0f / 255.0f) * GetRValue(nBackColor),
		(1.0f / 255.0f) * GetGValue(nBackColor), (1.0f / 255.0f) * GetBValue(nBackColor), LTFALSE);
	HLTCOLOR hFore = m_pClientDE->CreateColor((1.0f / 255.0f) * GetRValue(nForeColor),
		(1.0f / 255.0f) * GetGValue(nForeColor), (1.0f / 255.0f) * GetBValue(nForeColor), LTFALSE);
	HSURFACE hSurf = m_pClientDE->CreateSurfaceFromString(hFont, hString, hFore, hBack, 0, 0);
	m_pClientDE->FreeString(hString);
	m_pClientDE->DrawSurfaceToSurface(hScreen, hSurf, LTNULL, x, y);
	m_pClientDE->DeleteSurface(hSurf);
	m_pClientDE->DeleteFont(hFont);
	m_pClientDE->DeleteColor(hBack);
	m_pClientDE->DeleteColor(hFore);
}

void CInterfaceMgr::ToggleMenu()
{
	m_MenuMgr.Toggle(LTFALSE);
	if (m_MenuMgr.IsVisible())
	{
		SetMenuMusic(LTTRUE, LTTRUE);
		LTVector vScale(1.0f, 1.0f, 1.0f);
		g_pLTClient->SetGlobalLightScale(&vScale);
		g_pGameClientShell->m_2f9b8.Save();
		g_pGameClientShell->m_2f9b8.ClearAll();
	}
	else
	{
		SetMenuMusic(LTTRUE, LTFALSE);
		g_pGameClientShell->m_2f990.Apply();
		g_pGameClientShell->m_2f9b8.Restore();
	}
}

void CInterfaceMgr::ShowMenu(LTBOOL bShow, int nArg)
{
	if (!m_MenuMgr.IsVisible() && bShow || !bShow && m_MenuMgr.IsVisible())
	{
		m_MenuMgr.Toggle(nArg);
	}

	if (m_MenuMgr.IsVisible())
	{
		SetMenuMusic(LTTRUE, LTTRUE);
	}
	else
	{
		SetMenuMusic(LTTRUE, LTFALSE);
	}
}

void CInterfaceMgr::OnKeyDown(int nKey, int nRep)
{
	if (m_MenuMgr.IsVisible())
	{
		m_MenuMgr.OnKeyDown(nKey, nRep);
	}

	if ((uint8)nKey == VK_ESCAPE && !m_bMoviesDone)
	{
		m_bEscape = LTTRUE;
	}
}

void CInterfaceMgr::OnLButtonUp(int x, int y)
{
	if (m_MenuMgr.IsVisible())
	{
		m_MenuMgr.OnLButtonUp(x, y);
	}
}

void CInterfaceMgr::OnLButtonDown(int x, int y)
{
	if (m_MenuMgr.IsVisible())
	{
		m_MenuMgr.OnLButtonDown(x, y);
	}
}

void CInterfaceMgr::OnMouseMove(int x, int y)
{
	if (m_MenuMgr.IsVisible())
	{
		m_MenuMgr.OnMouseMove(x, y);
	}
}

// NOLF's SetMenuMusic: the menu's music file, or the current loading screen's when there is one
LTBOOL CInterfaceMgr::SetMenuMusic(LTBOOL bMusicOn, LTBOOL bMenu)
{
	CMusic* pMusic = g_pGameClientShell->GetMusic();
	if (!pMusic || !g_nDieHardMusicOn) return LTFALSE;

	if (bMusicOn)
	{
		CString strFile;
		if (bMenu)
		{
			strFile = g_pClientButeMgr->GetInterfaceAttributeString("MenuMusicCtrlFile");
		}
		else if (g_pLevelLoadMgr->m_ButeMgr.m_pCurrent)
		{
			strFile = g_pLevelLoadMgr->m_ButeMgr.m_pCurrent->szMusic;
		}
		else
		{
			strFile = g_pClientButeMgr->GetInterfaceAttributeString("MenuMusicCtrlFile");
		}

		if (strFile.IsEmpty()) return LTFALSE;

		CMusicState* pMState = pMusic->GetMusicState();
		if (!pMState) return LTFALSE;

		if (!m_bSavedGameMusic)
		{
			m_bSavedGameMusic = LTTRUE;
			m_GameMusicState.Copy(*pMState);
		}

		if (pMusic->IsPlaying())
		{
			if (stricmp((char *)(LPCSTR)strFile, pMState->szControlFile) == 0)
			{
				return LTTRUE;
			}
		}

		if (!pMusic->IsInitialized())
		{
			if (!pMusic->Init(g_pLTClient))
			{
				return LTFALSE;
			}
		}

		if (!pMusic->IsLevelInitialized())
		{
			CString strDir = g_pClientButeMgr->GetInterfaceAttributeString("MenuMusicDir");

			if (strDir.IsEmpty())
			{
				return LTFALSE;
			}

			CMusicState MusicState;
			strcpy(MusicState.szDirectory, (char *)(LPCSTR)strDir);
			strcpy(MusicState.szControlFile, (char *)(LPCSTR)strFile);

			if (!pMusic->RestoreMusicState(MusicState))
			{
				return LTFALSE;
			}
		}

		if (!pMusic->IsPlaying())
		{
			pMusic->Play();
			pMusic->ChangeIntensity(m_GameMusicState.nIntensity);
		}
	}
	else
	{
		pMusic->Stop();
	}

	return LTTRUE;
}


// Empty members the shell calls
void CInterfaceMgr::OnEvent(uint32 dwEventID, uint32 dwParam) {}
void CInterfaceMgr::OnLButtonDblClick(int x, int y) {}
void CInterfaceMgr::OnRButtonDown(int x, int y) {}
void CInterfaceMgr::OnRButtonUp(int x, int y) {}
void CInterfaceMgr::OnRButtonDblClick(int x, int y) {}
void CInterfaceMgr::OnWorldChange() {}

