// The first unit of Die Hard's menu manager: input, the mouse, and the function that builds every menu.
// NOLF has no such unit.

#include <windows.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltcursor.h"
#include "DHMenu.h"	// With LocaleMgr_dh.h, the layout record

#pragma auto_inline(off)

extern ILTClient* g_pLTClient;

// Die Hard's PlayerShared.h: the camera offset, which each unit that includes it gets a copy of

// The interface manager pieces the manager reaches
class CDHFont;
#include "DHFont.h"

#include "InterfaceMgr_dh.h"
extern CInterfaceMgr* g_pInterfaceMgr;
extern CDHFontMgr* g_pDieHardFontMgr;

#include "LightScale_dh.h"

#include "CameraLightAdd_dh.h"

#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

// The level load manager the world list reads
#include "LevelLoadMgr_dh.h"
extern CLevelLoadMgr* g_pLevelLoadMgr;

int		DieHard_HasSavedGame();

// The settings, as the menu builder reads them for the controls' initial values
#include "GameSettings_dh.h"
extern CDHGameSettings g_DHGameSettings;

#define g_szDieHardDevBlank ""	// The pooled empty string

int		DH_AddNumbers(CDHSliderCtrl* pSlider, int nFrom, int nTo, int nStep);
int		DH_FillSurfaceList(CDHCycleCtrl* pList);
int		DH_FillDebrisList(CDHCycleCtrl* pList);

extern HWND g_hMainWnd;
extern int		g_nDieHardInDevMenu;	// Set while menu 20 is up
extern int		g_nDieHardFireDelay;
extern int		g_bDieHardNoCursorClip;	// No cursor clip while set
extern int		g_nDieHardNoGame;
		// Both are inside the settings object: its bindings and their count, which AddBinding fills
#define g_nDieHardNumSaves	(g_DHGameSettings.m_nBindings)
#define g_aszDieHardSaves	((char (*)[sizeof(DHBINDING)])g_DHGameSettings.m_aBindings)
extern float	g_fDieHardMenuToggleTime;

CDHMenuMgr::CDHMenuMgr()
{
	m_pActive = LTNULL;
	m_nMenus = 0;
	m_nF8 = 0;
	strcpy(m_szSelectSound, "Interface\\sound\\select_button.wav");
	strcpy(m_szExitSound, "Interface\\sound\\exit_button.wav");
	m_n1e0 = 0;
	m_b5d6 = 0;
	m_b5d7 = 1;
	m_pCtrlD4 = LTNULL;
	m_pCtrlD8 = LTNULL;
	m_n5e4 = 0;
}

#pragma auto_inline(on)

CDHMenuMgr::~CDHMenuMgr()
{
	Term();
}

#pragma auto_inline(off)

int CDHMenuMgr::AddMenu(int x, int y, char* szName, int nId, int nStyle)
{
	if (m_nMenus == DHMENUMGR_MAX_MENUS) return 1;

	CDHMenu* pMenu = new CDHMenu;
	m_apMenus[m_nMenus] = pMenu;
	m_pCurMenu = pMenu;
	if (!pMenu) return 1;
	if (pMenu->Init(x, y, szName, nId, nStyle)) return 1;

	m_nMenus++;
	return 0;
}

void CDHMenuMgr::UpdateItems()
{
	bool bEnable = true;
	if (g_DHGameSettings.m_nGameState == 5) bEnable = false;
	if (g_DHGameSettings.m_nGameState == 4) bEnable = false;
	if (g_nDieHardNoGame) bEnable = false;

	CDHCtrl* pCtrl = m_pActive->FindCtrl(2);
	if (pCtrl)
	{
		pCtrl->m_dwFlags = !bEnable;
	}
	m_pCtrlD8->m_dwFlags = !bEnable;
	m_pCtrlD4->m_dwFlags = !DieHard_HasSavedGame();
}

int CDHMenuMgr::SetMenu(int nId)
{
	if (nId < 0 || nId >= DHMENUMGR_MAX_MENUS) return 1;

	if (m_pActive)
	{
		OnMenuExit();
	}

	if (m_pActive && m_pActive->GetId() >= 20 && nId == 1)
	{
		g_nDieHardInDevMenu = 0;
	}

	m_pActive = GetMenu(nId);
	if (!m_pActive) return 1;

	POINT pt;
	GetCursorPos(&pt);
	ScreenToClient(g_hMainWnd, &pt);
	// The mouse in the menu's layout
	{
		int x = pt.x, y = pt.y;
		DH_WindowToScreen(&x, &y);
		DH_MenuMouseToLayout(&x, &y);
		pt.x = x;
		pt.y = y;
	}
	m_pActive->OnMouseMove(pt.x, pt.y);

	if (m_pActive->GetId() == 20)
	{
		g_nDieHardInDevMenu = 1;
	}

	UpdateItems();

	if (m_pActive)
	{
		OnMenuEnter();
	}

	return 0;
}

CDHMenu* CDHMenuMgr::GetMenu(int nId)
{
	if (nId < 0 || nId >= DHMENUMGR_MAX_MENUS) return LTNULL;

	for (int i = 0; i < m_nMenus; i++)
	{
		if (m_apMenus[i]->GetId() == nId)
		{
			return m_apMenus[i];
		}
	}

	return LTNULL;
}

void CDHMenuMgr::Term()
{
	for (int i = 0; i < m_nMenus; i++)
	{
		delete m_apMenus[i];
	}

	m_pActive = LTNULL;
	m_nMenus = 0;
	m_bVisible = LTFALSE;
	m_n1dc = 0;
}

LTBOOL CDHMenuMgr::IsVisible()
{
	return m_bVisible;
}

void CDHMenuMgr::Draw(intptr_t nArg)
{
	if (!m_pActive || !m_bVisible) return;

	// The menu's 640x480 frame is centered on the screen, so it scales about the center.
	// The sprites are scaled by their depth (CreateSprites).
	{
		uint32 nWidth = 0, nHeight = 0;
		g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &nWidth, &nHeight);
		CDHHudDrawScale menuScale(DH_GetMenuScale(), (int)nWidth / 2, (int)nHeight / 2);
		m_pActive->Draw(g_pLTClient, nArg);
	}
	g_pLTClient->RenderObjects(g_pGameClientShell->m_568.m_hInterfaceCamera, m_ahObjects, m_nObjects);
}

int CDHMenuMgr::Toggle(LTBOOL bForce)
{
	if (g_DHGameSettings.m_nGameState == 0)
	{
		if (m_bVisible && !bForce) return 0;
	}
	else
	{
		if ((g_DHGameSettings.m_nGameState == 5 || g_DHGameSettings.m_nGameState == 4) && !m_bVisible) return 0;
		if (g_DHGameSettings.m_nGameState == 2 && m_bVisible && !bForce &&
			!m_pActive->GetEscapeBack() && m_pActive->GetId() == 3) return 0;
	}

	int nScreenHeight;
	int nScreenWidth;
	uint32 nWidth = 0;
	uint32 nHeight = 0;
	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	g_pLTClient->GetSurfaceDims(hScreen, &nWidth, &nHeight);
	nScreenWidth = nWidth;
	nScreenHeight = nHeight;

	float fTime = g_pLTClient->GetTime();
	if (fTime - g_fDieHardMenuToggleTime < 0.2f && !bForce) return 0;
	g_fDieHardMenuToggleTime = fTime;

	if (g_DHGameSettings.m_nGameState != 5 && g_DHGameSettings.m_nGameState != 4)
	{
		m_bVisible = !m_bVisible;
	}

	if (m_bVisible)
	{
		if (!m_pActive)
		{
			int nMenu = 1;
			switch (g_DHGameSettings.m_nGameState)
			{
				case 1:
					nMenu = 20;
					break;

				case 2:
					nMenu = 1;
					break;

				case 3:
					nMenu = 1;
					break;
			}
			SetMenu(nMenu);
		}

		if (m_pActive->m_b1dc)
		{
			g_pGameClientShell->PauseGame(1, 0);
		}

		g_pLTClient->SetInputState(LTFALSE);
		g_pLTClient->RunConsoleString("CursorCenter 0");
		g_pLTClient->Cursor()->SetCursorMode((CursorMode)1);

		if (!g_bDieHardNoCursorClip)
		{
			RECT rcClip;
			rcClip.top = 0;
			rcClip.bottom = nScreenHeight;
			rcClip.right = nScreenWidth;
			rcClip.left = 0;
			ClipCursor(&rcClip);
		}
	}
	else
	{
		g_pLTClient->SetInputState(LTTRUE);
		g_pLTClient->RunConsoleString("CursorCenter 1");
		g_pLTClient->Cursor()->SetCursorMode((CursorMode)0);
		g_pGameClientShell->PauseGame(0, 0);
		g_pGameClientShell->m_2f990.Apply();
		g_pGameClientShell->m_2f9b8.Restore();
	}

	UpdateSprites();
	g_pGameClientShell->m_InterfaceMgr.m_Credits.m_bVisible = 0;
	return 0;
}

void CDHMenuMgr::OnKeyDown(int nKey, int nRep)
{
	int n168 = g_DHGameSettings.m_bCapturing;
	m_pActive->OnKeyDown(nKey, nRep);

	switch ((char)nKey)
	{
		case VK_RETURN:
			// The quit box (menu 3) answers to Y and N, which a game controller cannot send.
			// Its A is Enter and answers Yes unless No is the chosen item. The press that opened the box is not seen again here.
			if (m_pActive->GetId() == 3 && m_pActive->GetClickedId() != 0x4e && m_pActive->GetClickedId() != 0x4f)
			{
				QuitGame();
				break;
			}
			HandleCommand(m_pActive->GetId(), m_pActive->GetClickedId(), m_pActive->GetClickedCommand());
			break;

		case VK_ESCAPE:
			// The pad's B is Escape: No in the quit box with no game running, where retail's Escape does nothing
			if (!n168 && g_nDieHardNoGame && m_pActive->GetId() == 3)
			{
				SetMenu(1);
				break;
			}
			if (n168 || g_nDieHardNoGame) break;
			if (m_pActive->GetId() == 0x21) break;

			if (m_pActive->GetEscapeBack() && !g_DHGameSettings.m_nGameState)
			{
				m_pActive->SetMenuAll();
				HandleCommand(m_pActive->GetId(), 7, 0);
			}
			else
			{
				m_pActive->SetMenuAll();
				Toggle(LTFALSE);
			}
			break;

		case 'N':
			if (m_pActive->GetId() == 3)
			{
				SetMenu(1);
			}
			break;

		case 'Y':
			if (m_pActive->GetId() == 3)
			{
				QuitGame();
			}
			break;
	}
}

void CDHMenuMgr::OnLButtonUp(int x, int y)
{
	// The mouse in the menu's layout
	DH_MenuMouseToLayout(&x, &y);
	m_pActive->OnLButtonUp(x, y);
	HandleCommand(m_pActive->GetId(), m_pActive->GetClickedId(), m_pActive->GetClickedCommand());
	g_nDieHardFireDelay = 2;
}

void CDHMenuMgr::OnLButtonDown(int x, int y)
{
	// The mouse in the menu's layout
	DH_MenuMouseToLayout(&x, &y);
	m_pActive->OnLButtonDown(x, y);
}

void CDHMenuMgr::OnMouseMove(int x, int y)
{
	// The mouse in the menu's layout
	DH_MenuMouseToLayout(&x, &y);
	m_pActive->OnMouseMove(x, y);
}

int CDHMenuMgr::AddFileList(char* szDir, char* szExt, LTBOOL bStripExt, int nId, LTBOOL bLevelLoads)
{
	if (bLevelLoads)
	{
		int nCount = g_pLevelLoadMgr->m_ButeMgr.m_nNumLevelLoads;
		for (int i = 0; i < nCount; i++)
		{
			char* szLoad = g_pLevelLoadMgr->m_ButeMgr.GetLevelLoad(i)->szName;
			if (m_pCurMenu->AddText(szLoad, nId, 1)) return 1;
		}
		return 0;
	}

	if (!szDir) return 1;

	FileEntry* pFiles = g_pLTClient->GetFileList(szDir);
	if (!pFiles) return 0;

	for (FileEntry* pFile = pFiles; pFile; pFile = pFile->m_pNext)
	{
		if (szExt && !strstr(pFile->m_pBaseFilename, szExt)) continue;

		char szName[200];
		strcpy(szName, pFile->m_pBaseFilename);
		if (bStripExt && szExt)
		{
			char* pExt = strstr(szName, szExt);
			if (pExt)
			{
				*pExt = '\0';
			}
		}

		if (m_pCurMenu->AddText(szName, nId, 1)) return 1;
	}

	g_pLTClient->FreeFileList(pFiles);
	return 0;
}

int CDHMenuMgr::AddSaveSlots(int nId, int nStart)
{
	int nEnd = (nStart + 10 > g_nDieHardNumSaves) ? g_nDieHardNumSaves : nStart + 10;

	for (int i = nStart; i < nEnd; i++)
	{
		if (m_pCurMenu->AddBinding(g_aszDieHardSaves[i], nId, 1)) return 1;
	}

	return 0;
}

// Centers a text in the layout's column, (left + right - width) / 2, in font nFont
int DieHard_CentreText(char* szText, int nFont, int* pHeight)
{
	intptr_t hFont = (intptr_t)g_pDieHardFontMgr->GetFont(nFont);
	int nWidth, nHeight;
	g_pInterfaceMgr->MeasureString(hFont, szText, &nWidth, &nHeight);
	*pHeight = nHeight;

	int nLeft = g_pLocaleMgr->m_nRightmenustartx;
	return (int)((float)(g_pLocaleMgr->m_nRightmenuendx - nLeft - nWidth) * 0.5f + nLeft);
}

void CDHMenuMgr::Init()
{
	Term();
	BuildMenus(LTFALSE);
	SetVisible(LTTRUE);
}

// Builds every menu: the main, options, controls, display, sound, joystick,
// save/load and the developer and editor menus, each a list of controls
// placed from the layout manager. 0 on success, 1 when a control cannot be
// added.
int CDHMenuMgr::BuildMenus(LTBOOL bReload)
{
	LTBOOL abModes[10];
	uint32 s24, s20;
	CDHCtrl *rebx_2, *rebx_3, *rebx_4, *rebx_5, *redi_0, *redi_1;
	int nX;
	int nY;
	int nTextH;
	int i;
	CDHCtrl* pCtrl;
	CDHCtrl* pLast;

	PrecacheSprites();
	m_n1dc = 0;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &s20, &s24);
	uint32 nOffX = (s20 - 640) >> 1;
	uint32 nOffY = (s24 - 480) >> 1;
	g_pLTClient->RunConsoleString("CursorCenter 0");
	g_pLTClient->Cursor()->SetCursorMode((CursorMode)0);
	m_nMenus = 0;
	nX = (s20 - 0x280) >> 1;
	nY = (s24 - 0x1e0) >> 1;
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szMainMenu, 1, 2);
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetFont(0x53);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nMainstartx, g_pLocaleMgr->m_nMainstarty);
	if (m_pCurMenu->AddText("A", 0xa, g_pLocaleMgr->m_nFontNewtext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x56);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nSavetextx, g_pLocaleMgr->m_nSavetexty);
	if (m_pCurMenu->AddText("A", 0xc, g_pLocaleMgr->m_nFontSavetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCtrlD8 = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x56);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nLoadtextx, g_pLocaleMgr->m_nLoadtexty);
	if (m_pCurMenu->AddText("A", 0xb, g_pLocaleMgr->m_nFontLoadtext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCtrlD4 = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x44);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionstextx, g_pLocaleMgr->m_nOptionstexty);
	if (m_pCurMenu->AddText("A", 0, g_pLocaleMgr->m_nFontOptionstext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x24);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nMainstartx + g_pLocaleMgr->m_nExittextx, g_pLocaleMgr->m_nMainstarty + g_pLocaleMgr->m_nExittexty);
	if (m_pCurMenu->AddText("A", 1, g_pLocaleMgr->m_nFontExittext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontNewgame, g_pLocaleMgr->m_nNewx + nOffX, g_pLocaleMgr->m_nNewy + nOffY, 0xa);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontSavegame, g_pLocaleMgr->m_nSavex + nOffX, g_pLocaleMgr->m_nSavey + nOffY, 0xc);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontLoadgame, g_pLocaleMgr->m_nLoadx + nOffX, g_pLocaleMgr->m_nLoady + nOffY, 0xb);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontOptions, g_pLocaleMgr->m_nOptionsx + nOffX, g_pLocaleMgr->m_nOptionsy + nOffY, 0);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontExit, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 1);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontWelcome, g_pLocaleMgr->m_nWelcomex + nOffX, g_pLocaleMgr->m_nWelcomey + nOffY);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szOptions, 2, 2);
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetFont(0x32);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx, g_pLocaleMgr->m_nOptionsstarty);
	if (m_pCurMenu->AddText("A", 3, g_pLocaleMgr->m_nFontVideotext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nAudiotextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nAudiotexty);
	if (m_pCurMenu->AddText("A", 4, g_pLocaleMgr->m_nFontAudiotext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x52);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nControlstextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nControlstexty);
	if (m_pCurMenu->AddText("A", 5, g_pLocaleMgr->m_nFontControlstext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x52);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nGameplaytextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nGameplaytexty);
	if (m_pCurMenu->AddText("A", 6, g_pLocaleMgr->m_nFontGameplaytext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontVideo, g_pLocaleMgr->m_nNewx + nOffX, g_pLocaleMgr->m_nNewy + nOffY, 3);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontAudio, g_pLocaleMgr->m_nSavex + nOffX, g_pLocaleMgr->m_nSavey + nOffY, 4);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontControls, g_pLocaleMgr->m_nLoadx + nOffX, g_pLocaleMgr->m_nLoady + nOffY, 5);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontGameplay, g_pLocaleMgr->m_nOptionsx + nOffX, g_pLocaleMgr->m_nOptionsy + nOffY, 6);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(nX + g_pLocaleMgr->m_nYouSurex, nY + g_pLocaleMgr->m_nYouSurey, (char*)g_pLocaleMgr->m_szYouSure, 3, 2);
	if (m_pCurMenu->SetEscapeBack(0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetFont(0x26);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nYouSureYesx, g_pLocaleMgr->m_nYouSureYesy);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szYes, 0x4e, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x1c);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nYouSureNox, g_pLocaleMgr->m_nYouSureNoy);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szNo, 0x4f, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	AddMenu(g_pLocaleMgr->m_nNewgamestartx + ((s20 - 0x280) >> 1), g_pLocaleMgr->m_nNewgamestarty + ((s24 - 0x1e0) >> 1), (char*)g_pLocaleMgr->m_szNewGame, 4, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xdf);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	m_pCurMenu->SetPos(DieHard_CentreText((char*)g_pLocaleMgr->m_szEasy, 1, &nTextH) + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY + 5);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szEasy, 0xd, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	nY = nTextH + 5;
	m_pCurMenu->SetPos(DieHard_CentreText((char*)g_pLocaleMgr->m_szEasyDesc, 1, &nTextH) + nOffX, (g_pLocaleMgr->m_nRightmenustarty + nY) + nOffY);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szEasyDesc, -1, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	nY = nY + nTextH * 2;
	m_pCurMenu->SetPos(DieHard_CentreText((char*)g_pLocaleMgr->m_szMedium, 1, &nTextH) + nOffX, (g_pLocaleMgr->m_nRightmenustarty + nY) + nOffY);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szMedium, 0xe, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	nY = nTextH + nY;
	m_pCurMenu->SetPos(DieHard_CentreText((char*)g_pLocaleMgr->m_szMediumDesc, 1, &nTextH) + nOffX, (g_pLocaleMgr->m_nRightmenustarty + nY) + nOffY);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szMediumDesc, -1, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	nY = nY + nTextH * 2;
	m_pCurMenu->SetPos(DieHard_CentreText((char*)g_pLocaleMgr->m_szHard, 1, &nTextH) + nOffX, (g_pLocaleMgr->m_nRightmenustarty + nY) + nOffY);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szHard, 0xf, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	nY = nTextH + nY;
	m_pCurMenu->SetPos(DieHard_CentreText((char*)g_pLocaleMgr->m_szHardDesc, 1, &nTextH) + nOffX, (g_pLocaleMgr->m_nRightmenustarty + nY) + nOffY);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szHardDesc, -1, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(1);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	if (BuildSaveLoadMenus()) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(g_pLocaleMgr->m_nLoadgamestartx2 + ((s20 - 0x280) >> 1), g_pLocaleMgr->m_nVideostarty + ((s24 - 0x1e0) >> 1), (char*)g_pLocaleMgr->m_szVideo, 7, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xdf);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szResolution, 0x26, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szTextureDepth, 0x27, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szSubtitles, g_DHGameSettings.m_bShowSubtitles, 0x50, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szAdvancedGfx, 0x29, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	// HUD scaling's two rows, as in Shogo and Blood 2
	if (DH_AddHUDScaleRows(m_pCurMenu)) return 1;
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(g_pLocaleMgr->m_nGameplaystartx + ((s20 - 0x280) >> 1), g_pLocaleMgr->m_nGameplaystarty + ((s24 - 0x1e0) >> 1), (char*)g_pLocaleMgr->m_szGameplay, 0xa, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xdf);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szAutoPickup, g_DHGameSettings.m_bAutoPickup, 0x31, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szAutoReload, g_DHGameSettings.m_bAutoReload, 0x32, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(g_pLocaleMgr->m_nGameplaystartx + ((s20 - 0x280) >> 1), g_pLocaleMgr->m_nGameplaystarty + ((s24 - 0x1e0) >> 1), (char*)g_pLocaleMgr->m_szConfirm, 0x27, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xdf);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX - 5, g_pLocaleMgr->m_nRightmenustarty + nOffY + 0x46);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szOverwrite, -1, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szOverwrite2, -1, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetFont(0x26);
	m_pCurMenu->SetCurPos(0x5f, 0x3c);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szYes, 0x4e, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x1c);
	m_pCurMenu->SetCurPos(0x9b, 0x3c);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szNo, 0x4f, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(1);
	AddMenu(g_pLocaleMgr->m_nAudiostartx + ((s20 - 0x280) >> 1), g_pLocaleMgr->m_nAudiostarty + ((s24 - 0x1e0) >> 1), (char*)g_pLocaleMgr->m_szAudio, 8, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xdf);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddSlider((char*)g_pLocaleMgr->m_szSfxVolume, g_DHGameSettings.m_nSFXVolume, 0, 0x64, 0x34, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		CDHCtrl* pSlider;
		pSlider = m_pCurMenu->GetLastCtrl();
		if (DH_AddNumbers((CDHSliderCtrl*)pSlider, 0, 0x64, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		{
			int x, y, w, h;
			((CDHCtrl*)pSlider)->GetRect(&x, &y, &w, &h);
			((CDHCtrl*)pSlider)->SetRect(x, y, w, h);
		}
	}
	if (m_pCurMenu->AddSlider((char*)g_pLocaleMgr->m_szMusicVolume, g_DHGameSettings.m_nMusicVolume, 0, 0x64, 0x36, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		CDHCtrl* pSlider;
		pSlider = m_pCurMenu->GetLastCtrl();
		if (DH_AddNumbers((CDHSliderCtrl*)pSlider, 0, 0x64, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		{
			int x, y, w, h;
			((CDHCtrl*)pSlider)->GetRect(&x, &y, &w, &h);
			((CDHCtrl*)pSlider)->SetRect(x, y, w, h);
		}
	}
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szSoundFlt, g_DHGameSettings.m_nSoundFiltering, 0x33, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	nX = g_pLocaleMgr->m_nControlsstartx + ((s20 - 0x280) >> 1);
	nY = g_pLocaleMgr->m_nControlsstarty + ((s24 - 0x1e0) >> 1);
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szControls, 9, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0x10e);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (g_DHGameSettings.HasJoystick())
	{
		if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szUseJoystick, g_DHGameSettings.m_bJoystickEnabled, 0x3d, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szCfgJoystick, 0x3f, 1)) return 1;
	}
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szCfgMouse, 0x48, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szCfgCtrls, 0x46, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szDefaultCfgCtrls, 0x47, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szJoystick, 0x22, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0x10e);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddCycle((char*)g_pLocaleMgr->m_szJoystickAxis, g_DHGameSettings.m_b32BitTextures, 0x27, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	pCtrl = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pCtrl)->AddItem((char*)g_pLocaleMgr->m_szXAxis);
	((CDHCycleCtrl*)pCtrl)->AddItem((char*)g_pLocaleMgr->m_szYAxis);
	((CDHCycleCtrl*)pCtrl)->AddItem((char*)g_pLocaleMgr->m_szZAxis);
	((CDHCycleCtrl*)pCtrl)->AddItem((char*)g_pLocaleMgr->m_szZRotation);
	if (m_pCurMenu->AddSlider((char*)g_pLocaleMgr->m_szXAxisDead, g_DHGameSettings.m_nJoyDeadZoneX, 0, 0x64, 0x40, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		CDHCtrl* pSlider;
		pSlider = m_pCurMenu->GetLastCtrl();
		if (DH_AddNumbers((CDHSliderCtrl*)pSlider, 0, 0x64, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		{
			int x, y, w, h;
			((CDHCtrl*)pSlider)->GetRect(&x, &y, &w, &h);
			((CDHCtrl*)pSlider)->SetRect(x, y, w, h);
		}
	}
	if (m_pCurMenu->AddSlider((char*)g_pLocaleMgr->m_szYAxisDead, g_DHGameSettings.m_nJoyDeadZoneY, 0, 0x64, 0x41, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		CDHCtrl* pSlider;
		pSlider = m_pCurMenu->GetLastCtrl();
		if (DH_AddNumbers((CDHSliderCtrl*)pSlider, 0, 0x64, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		{
			int x, y, w, h;
			((CDHCtrl*)pSlider)->GetRect(&x, &y, &w, &h);
			((CDHCtrl*)pSlider)->SetRect(x, y, w, h);
		}
	}
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szInvertY, g_DHGameSettings.m_bInvertJoystickY, 0x44, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szMechMode, g_DHGameSettings.m_bJoyUseWalkMode, 0x45, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szTurnAxis, 0x23, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0x10e);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddCycle((char*)g_pLocaleMgr->m_szJoystickAxis, g_DHGameSettings.m_aAxes[0].m_nMapping, 0x51, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	pCtrl = m_pCtrlDC = (CDHCycleCtrl*)m_pCurMenu->GetLastCtrl();
	for (i = 0; i < g_DHGameSettings.m_nJoyObjects; i++)
	{
		((CDHCycleCtrl*)pCtrl)->AddItem(g_pLTClient->GetStringData(g_DHGameSettings.m_ahJoyObjects[i]));
	}
	if (m_pCurMenu->AddSlider((char*)g_pLocaleMgr->m_szDeadZone, g_DHGameSettings.m_aAxes[0].m_nDeadZone, 1, 0x64, 0x52, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		CDHCtrl* pSlider;
		pSlider = m_pCurMenu->GetLastCtrl();
		if (DH_AddNumbers((CDHSliderCtrl*)pSlider, 0, 0x64, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		{
			int x, y, w, h;
			((CDHCtrl*)pSlider)->GetRect(&x, &y, &w, &h);
			((CDHCtrl*)pSlider)->SetRect(x, y, w, h);
		}
	}
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szInvert, g_DHGameSettings.m_aAxes[0].m_bInvert, 0x54, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x2a);
	m_pCurMenu->SetCurPos(0xc8, 0x82);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szPrev, 0xad, 1)) return 1;
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szNext, 0xac, 1)) return 1;
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szLookAxis, 0x24, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0x10e);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddCycle((char*)g_pLocaleMgr->m_szJoystickAxis, g_DHGameSettings.m_aAxes[1].m_nMapping, 0x55, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	pCtrl = m_pCtrlE0 = (CDHCycleCtrl*)m_pCurMenu->GetLastCtrl();
	for (i = 0; i < g_DHGameSettings.m_nJoyObjects; i++)
	{
		((CDHCycleCtrl*)pCtrl)->AddItem(g_pLTClient->GetStringData(g_DHGameSettings.m_ahJoyObjects[i]));
	}
	if (m_pCurMenu->AddSlider((char*)g_pLocaleMgr->m_szDeadZone, g_DHGameSettings.m_aAxes[1].m_nDeadZone, 1, 0x64, 0x56, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		CDHCtrl* pSlider;
		pSlider = m_pCurMenu->GetLastCtrl();
		if (DH_AddNumbers((CDHSliderCtrl*)pSlider, 0, 0x64, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		{
			int x, y, w, h;
			((CDHCtrl*)pSlider)->GetRect(&x, &y, &w, &h);
			((CDHCtrl*)pSlider)->SetRect(x, y, w, h);
		}
	}
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szInvert, g_DHGameSettings.m_aAxes[1].m_bInvert, 0x58, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x2a);
	m_pCurMenu->SetCurPos(0xc8, 0x82);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szPrev, 0xad, 1)) return 1;
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szNext, 0xac, 1)) return 1;
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szMoveAxis, 0x25, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0x10e);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddCycle((char*)g_pLocaleMgr->m_szJoystickAxis, g_DHGameSettings.m_aAxes[2].m_nMapping, 0x59, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	pCtrl = m_pCtrlE4 = (CDHCycleCtrl*)m_pCurMenu->GetLastCtrl();
	for (i = 0; i < g_DHGameSettings.m_nJoyObjects; i++)
	{
		((CDHCycleCtrl*)pCtrl)->AddItem(g_pLTClient->GetStringData(g_DHGameSettings.m_ahJoyObjects[i]));
	}
	if (m_pCurMenu->AddSlider((char*)g_pLocaleMgr->m_szDeadZone, g_DHGameSettings.m_aAxes[2].m_nDeadZone, 1, 0x64, 0x5a, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		CDHCtrl* pSlider;
		pSlider = m_pCurMenu->GetLastCtrl();
		if (DH_AddNumbers((CDHSliderCtrl*)pSlider, 0, 0x64, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		{
			int x, y, w, h;
			((CDHCtrl*)pSlider)->GetRect(&x, &y, &w, &h);
			((CDHCtrl*)pSlider)->SetRect(x, y, w, h);
		}
	}
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szInvert, g_DHGameSettings.m_aAxes[2].m_bInvert, 0x5c, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x2a);
	m_pCurMenu->SetCurPos(0xc8, 0x82);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szPrev, 0xad, 1)) return 1;
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szNext, 0xac, 1)) return 1;
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szStrafeAxis, 0x26, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0x10e);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddCycle((char*)g_pLocaleMgr->m_szJoystickAxis, g_DHGameSettings.m_aAxes[3].m_nMapping, 0x5d, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	pCtrl = m_pCtrlE8 = (CDHCycleCtrl*)m_pCurMenu->GetLastCtrl();
	for (i = 0; i < g_DHGameSettings.m_nJoyObjects; i++)
	{
		((CDHCycleCtrl*)pCtrl)->AddItem(g_pLTClient->GetStringData(g_DHGameSettings.m_ahJoyObjects[i]));
	}
	if (m_pCurMenu->AddSlider((char*)g_pLocaleMgr->m_szDeadZone, g_DHGameSettings.m_aAxes[3].m_nDeadZone, 1, 0x64, 0x5e, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		CDHCtrl* pSlider;
		pSlider = m_pCurMenu->GetLastCtrl();
		if (DH_AddNumbers((CDHSliderCtrl*)pSlider, 0, 0x64, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		{
			int x, y, w, h;
			((CDHCtrl*)pSlider)->GetRect(&x, &y, &w, &h);
			((CDHCtrl*)pSlider)->SetRect(x, y, w, h);
		}
	}
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szInvert, g_DHGameSettings.m_aAxes[3].m_bInvert, 0x60, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetFont(0x2a);
	m_pCurMenu->SetCurPos(0xc8, 0x82);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szPrev, 0xad, 1)) return 1;
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szNext, 0xac, 1)) return 1;
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szAdvanced, 0xb, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xdf);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szBilinear, g_DHGameSettings.m_bBilinear, 0x2b, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szDetailTextures, g_DHGameSettings.m_bDetailTextures, 0x2a, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szDecals, g_DHGameSettings.m_bDecals, 0x2f, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle((char*)g_pLocaleMgr->m_szMipmapDetail, g_DHGameSettings.m_nMipMapOffset, 0x30, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	pCtrl = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pCtrl)->AddItem((char*)g_pLocaleMgr->m_szHigh);
	((CDHCycleCtrl*)pCtrl)->AddItem((char*)g_pLocaleMgr->m_szMipmapMedium);
	((CDHCycleCtrl*)pCtrl)->AddItem((char*)g_pLocaleMgr->m_szLow);
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	BuildSaveMenus(nX, nY);
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szMouse, 0x10, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xff);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddSlider((char*)g_pLocaleMgr->m_szMouseSmoothing, (int)(g_DHGameSettings.m_nInputRate * 2.5f), 0, 0x64, 0x3b, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		CDHCtrl* pSlider;
		pSlider = m_pCurMenu->GetLastCtrl();
		if (DH_AddNumbers((CDHSliderCtrl*)pSlider, 0, 0x64, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		{
			int x, y, w, h;
			((CDHCtrl*)pSlider)->GetRect(&x, &y, &w, &h);
			((CDHCtrl*)pSlider)->SetRect(x, y, w, h);
		}
	}
	if (m_pCurMenu->AddOnOff((char*)g_pLocaleMgr->m_szInvertMouse, g_DHGameSettings.m_bInvertMouse, 0x3c, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddSlider((char*)g_pLocaleMgr->m_szSensitivity, g_DHGameSettings.m_nMouseSensitivity, 0, 0x64, 0x3a, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		CDHCtrl* pSlider;
		pSlider = m_pCurMenu->GetLastCtrl();
		if (DH_AddNumbers((CDHSliderCtrl*)pSlider, 0, 0x64, 1)) return 1;
		m_pCurMenu->GetLastCtrl();
		{
			int x, y, w, h;
			((CDHCtrl*)pSlider)->GetRect(&x, &y, &w, &h);
			((CDHCtrl*)pSlider)->SetRect(x, y, w, h);
		}
	}
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szResolution2, 0x11, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xdf);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	abModes[0] = g_pGameClientShell->DH_HasRenderMode(0x280, 0x1e0, 0x10);
	abModes[1] = g_pGameClientShell->DH_HasRenderMode(0x280, 0x1e0, 0x18);
	abModes[2] = g_pGameClientShell->DH_HasRenderMode(0x320, 0x258, 0x10);
	abModes[3] = g_pGameClientShell->DH_HasRenderMode(0x320, 0x258, 0x18);
	abModes[4] = g_pGameClientShell->DH_HasRenderMode(0x400, 0x300, 0x10);
	abModes[5] = g_pGameClientShell->DH_HasRenderMode(0x400, 0x300, 0x18);
	abModes[6] = g_pGameClientShell->DH_HasRenderMode(0x500, 0x400, 0x10);
	abModes[7] = g_pGameClientShell->DH_HasRenderMode(0x500, 0x400, 0x18);
	abModes[8] = g_pGameClientShell->DH_HasRenderMode(0x640, 0x4b0, 0x10);
	abModes[9] = g_pGameClientShell->DH_HasRenderMode(0x640, 0x4b0, 0x18);
	if (abModes[0])
	{
		if (m_pCurMenu->AddText("640x480x16", 0x62, 1)) return 1;
	}
	if (abModes[1])
	{
		if (m_pCurMenu->AddText("640x480x32", 0x63, 1)) return 1;
	}
	if (abModes[2])
	{
		if (m_pCurMenu->AddText("800x600x16", 0x64, 1)) return 1;
	}
	if (abModes[3])
	{
		if (m_pCurMenu->AddText("800x600x32", 0x65, 1)) return 1;
	}
	if (abModes[4])
	{
		if (m_pCurMenu->AddText("1024x768x16", 0x66, 1)) return 1;
	}
	if (abModes[5])
	{
		if (m_pCurMenu->AddText("1024x768x32", 0x67, 1)) return 1;
	}
	if (abModes[6])
	{
		if (m_pCurMenu->AddText("1280x1024x16", 0x68, 1)) return 1;
	}
	if (abModes[7])
	{
		if (m_pCurMenu->AddText("1280x1024x32", 0x69, 1)) return 1;
	}
	if (abModes[8])
	{
		if (m_pCurMenu->AddText("1600x1200x16", 0x6a, 1)) return 1;
	}
	if (abModes[9])
	{
		if (m_pCurMenu->AddText("1600x1200x32", 0x6b, 1)) return 1;
	}
	// The 16:9 sizes the driver offers, at 24 bits only (the list's "x32").
	// Their commands are 0x200 on, which no menu uses.
	for (int nWide = 0; nWide < DH_WIDE_MODES; nWide++)
	{
		if (!g_pGameClientShell->DH_HasRenderMode(g_aDHWideModes[nWide][0], g_aDHWideModes[nWide][1], 0x18)) continue;
		char szWide[32];
		sprintf(szWide, "%ux%ux32", (unsigned)g_aDHWideModes[nWide][0], (unsigned)g_aDHWideModes[nWide][1]);
		if (m_pCurMenu->AddText(szWide, 0x200 + nWide, 1)) return 1;
	}
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szTextureDepth2, 0x12, 2);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xdf);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddCycle((char*)g_pLocaleMgr->m_szTextureDepth, g_DHGameSettings.m_b32BitTextures, 0x27, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	pCtrl = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pCtrl)->AddItem((char*)g_pLocaleMgr->m_szBit16);
	((CDHCycleCtrl*)pCtrl)->AddItem((char*)g_pLocaleMgr->m_szBit32);
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;
	if (AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szGameOver, 0x20, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetSize(0x1e);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szToMainMenu, 7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	m_nF0 = (int)m_nMenus;
	nX = nOffX + 0xa;
	nY = nOffY + 0xa;
	if (AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szCustomMenu, 0x21, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x11)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetFont(0x7d)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szBack, 7, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "DEVELOPMENT MENU", 0x14, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x11)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetFont(0x7d)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Main Menu", 0x6f, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Load World", 8, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Tools", 0x6c, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Prop Edit", 0x7e, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("AI Edit", 0xab, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Custom", 0xfe, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("QUIT", 1, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "LOAD WORLD MENU", 0x15, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x11)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetFont(0x7d)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddFileList("Worlds", ".dat", 1, 9, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Back", 7, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "TOOLS MENU", 0x17, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x11)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetFont(0x12c)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Player Clip", g_DHGameSettings.m_bPlayerClip, 0x6d, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Un-Die", 0x6e, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Show Server Object", g_DHGameSettings.m_bShowServerObject, 0x71, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Show Client Object", g_DHGameSettings.m_bShowClientObject, 0x72, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Invert Mouse", g_DHGameSettings.m_bInvertMouse, 0x3c, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Show VarTrack", g_DHGameSettings.m_nVarTrackType, 0x73, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	redi_0 = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)redi_0)->AddItem("None");
	((CDHCycleCtrl*)redi_0)->AddItem("Inventory");
	((CDHCycleCtrl*)redi_0)->AddItem("Dynamic Sfxs");
	((CDHCycleCtrl*)redi_0)->AddItem("Empty");
	if (m_pCurMenu->AddCycle("Select Difficulty", g_DHGameSettings.m_nDevDifficulty, 0x74, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	redi_1 = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)redi_1)->AddItem("Easy");
	((CDHCycleCtrl*)redi_1)->AddItem("Medium");
	((CDHCycleCtrl*)redi_1)->AddItem("Hard");
	if (m_pCurMenu->AddOnOff("Crosshair", g_DHGameSettings.m_bShowCrossHair, 0x38, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("AI Take Damage", g_DHGameSettings.m_bAITakeDamage, 0x75, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Player Take Damage", g_DHGameSettings.m_bPlayerTakeDamage, 0x76, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Player Toggle Person", 0, 0x77, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Teleport Pos", (intptr_t)"0.00 0.00 0.00", 0x79, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Teleport Yaw/Pitch", (intptr_t)"0.00", 0x7a, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Do Teleport", 0x78, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Log AiState", 0, 0x7b, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddSlider("SFX Volume", g_DHGameSettings.m_nSFXVolume, 0, 0x64, 0x34, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	rebx_2 = m_pCurMenu->GetLastCtrl();
	if (DH_AddNumbers((CDHSliderCtrl*)rebx_2, 0, 0x64, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		int x, y, w, h;
		((CDHCtrl*)rebx_2)->GetRect(&x, &y, &w, &h);
		((CDHCtrl*)rebx_2)->SetRect(x, y, w, h);
	}
	if (m_pCurMenu->AddSlider("Music Volume", g_DHGameSettings.m_nMusicVolume, 0, 0x64, 0x36, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	rebx_3 = m_pCurMenu->GetLastCtrl();
	if (DH_AddNumbers((CDHSliderCtrl*)rebx_3, 0, 0x64, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	{
		int x, y, w, h;
		((CDHCtrl*)rebx_3)->GetRect(&x, &y, &w, &h);
		((CDHCtrl*)rebx_3)->SetRect(x, y, w, h);
	}
	if (m_pCurMenu->AddText("New Game", 0xa, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Save Game", 0xc, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Load Game", 0xb, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("VTR Active", g_DHGameSettings.m_bVtrActive, 0x61, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Copy (Euler To Dir)", (intptr_t)"0.00 0.00 0.00", 0x7c, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Copy (Cam Pos/Rot)", 0x7d, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Back", 7, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "AI WORLD MENU", 0x18, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x14)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetFont(0xf9)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetEscapeBack(0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Next", 0xac, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Prev", 0xad, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Done", 7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("World", 0xb6, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Regions", 0xb2, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Ports", 0xb3, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Markers", 0xb4, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Tasks", 0xb5, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("New", 0xae, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Load", 0xaf, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Relead Server", 0xb7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Save", 0xb0, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Name", (intptr_t)"none", 0xb1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "LOAD AIWORLD MENU", 0x19, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x14)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddFileList("\\Worlds\\", ".aiw", 1, 0xb8, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Back", 7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "AI REGIONS MENU", 0x1a, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x14)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetEscapeBack(0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Next", 0xac, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Prev", 0xad, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Done", 7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(g_szDieHardDevBlank, -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("World", 0xb6, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Regions", 0xb2, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Ports", 0xb3, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Markers", 0xb4, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Tasks", 0xb5, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Add New", 0xb9, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Delete", 0xba, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Select", 0, 0xbb, 0)) return 1;
	pLast = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pLast)->AddItem("None");
	if (m_pCurMenu->AddOnOff("Auto-Select", 1, 0xbc, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Show", 1, 0xbd, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Edit", 0xbe, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "AI EDIT REGION MENU", 0x1b, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x14)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Done", 7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Name", (intptr_t)"none", 0xbf, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("From Markers", 0xc0, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("All Occluder Flags Default", 0xca, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Make Ladder", 0, 0xcb, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Make Incline", 0, 0xcc, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Occl From Markers", 0xc3, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Select Occl", 0xc2, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("  Delete Occl", 0xc1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("  Occlude region", 1, 0xc4, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("  Occlude move", 1, 0xc5, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("  Crouch cover", 1, 0xc6, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("  Cover", 1, 0xc7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("  Crouch move", 1, 0xc8, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Delete All Occl", 0xc9, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "AI EDIT PORT MENU", 0x1c, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x14)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Done", 7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Name: none", 0xcd, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("From Markers", 0xce, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Make Door", 0, 0xcf, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("See Trough Only", 0, 0xd0, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("When Door Open Normal", 0, 0xd5, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("When Door Open Reverse", 0, 0xd6, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "AI PORTS MENU", 0x1d, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x14)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetEscapeBack(0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Next", 0xac, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Prev", 0xad, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Done", 7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("World", 0xb6, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Regions", 0xb2, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Ports", 0xb3, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Markers", 0xb4, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Tasks", 0xb5, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Add New", 0xd7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Delete", 0xd8, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Select", 0, 0xd9, 0)) return 1;
	pLast = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pLast)->AddItem("None");
	if (m_pCurMenu->AddOnOff("Auto-Select", 1, 0xda, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Show", 1, 0xdb, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Edit", 0xdc, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "AI MARKERS MENU", 0x1e, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetFont(0x12c)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0x14)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetEscapeBack(0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Next", 0xac, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Prev", 0xad, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Done", 7, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("World", 0xb6, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Regions", 0xb2, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Ports", 0xb3, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Markers", 0xb4, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Tasks", 0xb5, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Add Marker", 0xdd, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Remove Last Marker", 0xde, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Remove All Markers", 0xdf, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Auto Marker To Path", 0, 0xe0, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Auto Marker To Cover", 0, 0xe1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit(">Num Covers", (intptr_t)"5", 0xe2, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Max Cam Dist", (intptr_t)"0", 0xe6, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Save Markers", 0xe4, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Load Markers", 0xe5, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "AI TASKS MENU", 0x1f, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (BuildDevMenu(m_pCurMenu)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (AddMenu(nX, nY, "PROP EDIT MENU", 0x16, 2)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetEscapeBack(0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetSize(0xa)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->SetFont(0x12c)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Prop Type: Unknown", 0x8c, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Prop CanMove", 0, 0x82, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Prop CanBreak", 0, 0x83, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Prop CanFlip", 0, 0x84, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Prop FlipType", 0, 0x85, 1)) return 1;
	rebx_4 = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)rebx_4)->AddItem("LocalAxisAligned");
	((CDHCycleCtrl*)rebx_4)->AddItem("Free");
	if (m_pCurMenu->AddCycle("Prop SurfaceType", 0, 0x86, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (DH_FillSurfaceList((CDHCycleCtrl*)m_pCurMenu->GetLastCtrl())) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Prop HitDebris", 0, 0x87, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (DH_FillDebrisList((CDHCycleCtrl*)m_pCurMenu->GetLastCtrl())) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Prop PieceDebris", 0, 0x88, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (DH_FillDebrisList((CDHCycleCtrl*)m_pCurMenu->GetLastCtrl())) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Prop DieDebris", 0, 0x89, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (DH_FillDebrisList((CDHCycleCtrl*)m_pCurMenu->GetLastCtrl())) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Prop Hitpoints", (intptr_t)"100", 0x8a, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Prop Mass", (intptr_t)"100", 0x8b, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Prop Edit SubObject", 0, 0x8d, 1)) return 1;
	rebx_5 = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)rebx_5)->AddItem("Boxes");
	((CDHCycleCtrl*)rebx_5)->AddItem("KeyPoints");
	if (m_pCurMenu->AddText("Sub New", 0x8e, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Sub Load", 0x8f, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Sub Save", 0x90, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Sub Copy Rotation", 0x91, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Sub Paste Rotation", 0x92, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Sub Copy Scale", 0x93, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Sub Paste Scale", 0x94, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Sub Set Piece 0", 0, 0x95, 1)) return 1;
	pLast = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pLast)->AddItem("None");
	if (m_pCurMenu->AddCycle("Sub Set Piece 1", 0, 0x96, 1)) return 1;
	pLast = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pLast)->AddItem("None");
	if (m_pCurMenu->AddCycle("Sub Set Piece 2", 0, 0x97, 1)) return 1;
	pLast = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pLast)->AddItem("None");
	if (m_pCurMenu->AddCycle("Sub Set Piece 3", 0, 0x98, 1)) return 1;
	pLast = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pLast)->AddItem("None");
	if (m_pCurMenu->AddText("Sub Add", 0x99, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Sub RemoveLast", 0x9a, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Sub RemoveSel", 0x9b, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Piece Edit", 0, 0xa5, 1)) return 1;
	pLast = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pLast)->AddItem("None");
	if (m_pCurMenu->AddEdit("Piece Hitpoints", (intptr_t)"0", 0x9c, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Piece Mass", (intptr_t)"0", 0x9d, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Piece BreakAll", 0, 0x9e, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Piece GroupID", (intptr_t)"0", 0x9f, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Piece Spawn", 0, 0xa0, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Piece Spawn BreakAll", 0, 0xa1, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Piece Spawn Hor", (intptr_t)g_szDieHardDevBlank, 0xa2, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Piece Spawn Ver", (intptr_t)g_szDieHardDevBlank, 0xa3, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Piece Energy Trans", (intptr_t)g_szDieHardDevBlank, 0xa4, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Group Num", (intptr_t)"0", 0xa6, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddCycle("Group Edit", 0, 0xa7, 1)) return 1;
	pLast = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pLast)->AddItem("None");
	if (m_pCurMenu->AddEdit("Group Max Break", (intptr_t)"0", 0xa8, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddEdit("Group Max Break Flipped", (intptr_t)"0", 0xa9, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddOnOff("Update With Anim", 0, 0xaa, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText(" ", -1, 0)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Prop Save/Exit", 0x80, 1)) return 1;
	m_pCurMenu->GetLastCtrl();
	if (m_pCurMenu->AddText("Prop Cancel/Quit", 7, 1)) return 1;
	m_pCurMenu->GetLastCtrl();

	if (bReload)
	{
		SetMenu(1);
		m_bVisible = 1;
		Toggle(1);
	}

	m_n1dc = 1;
	return 0;
}


// ----------------------------------------------------------------------- //
// The unit's globals
int		g_nDieHardNoGame;
