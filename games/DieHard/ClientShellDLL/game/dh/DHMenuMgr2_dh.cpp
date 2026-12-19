// The second unit of Die Hard's menu manager: the menu builders, the commands and the menu sprites.
// NOLF has no such unit.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltcursor.h"
#include "DHMenu.h"
#include "DHFont.h"

extern ILTClient* g_pLTClient;

// Die Hard's PlayerShared.h: the camera offset, which each unit that includes it gets a copy of

#include "SFXMgr_dh.h"

#include "GameClientShell_dh.h"

// The option setters the options menus call, each taking the new value
#include "GameSettings_dh.h"
extern CDHGameSettings g_DHGameSettings;

// One entry per movement axis pair (left/right, look up/down, forward/reverse, strafe), in that order.
// It is a view of the settings' m_aAxes, not an array of its own.
struct DHAXIS
{
	int		bConflict;
	uint16	nKey;
	uint16	nSens;
	uint16	n8;
	uint16	nA;
	uint16	nC;
	uint16	nE;
};
#define g_aDieHardAxes ((DHAXIS*)g_DHGameSettings.m_aAxes)

void WriteConsoleInt(char* sKey, int nValue);

extern CGameClientShell* g_pGameClientShell;

extern HWND g_hMainWnd;
extern int		g_bDieHardNoCursorClip;	// No cursor clip while set
extern int		g_nDieHardMemoryLevel;

// The developer menu's blank entry between groups
#define g_szDieHardDevBlank ""

// Fills pMenu with the developer menu: AI test, region, spawn and trigger
// controls (the strings are retail's). Each add is followed by a fetch of the
// control just added, used only for the list's items.
int CDHMenuMgr::BuildDevMenu(CDHMenu* pMenu)
{
	CDHMenu* pOld = m_pCurMenu;
	m_pCurMenu = pMenu;
	CDHCtrl* pCtrl;

	if (pMenu->Reset(0, 0)) return 1;
	if (pMenu->SetSize(0x14)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->SetEscapeBack(0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Next", 0xac, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Prev", 0xad, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Done", 7, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText(g_szDieHardDevBlank, -1, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("World", 0xb6, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Regions", 0xb2, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Ports", 0xb3, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Markers", 0xb4, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Tasks", 0xb5, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText(g_szDieHardDevBlank, -1, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddOnOff("Test AI World", 0, 0xe7, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddCycle("Test Type", 0, 0xe8, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	((CDHCycleCtrl*)pCtrl)->AddItem("Local All");
	((CDHCycleCtrl*)pCtrl)->AddItem("Local One");
	((CDHCycleCtrl*)pCtrl)->AddItem("Global All");
	((CDHCycleCtrl*)pCtrl)->AddItem("Global Two");
	if (pMenu->AddEdit("Start Reg", (intptr_t)"0", 0xe9, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddEdit("End Reg", (intptr_t)"0", 0xea, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddEdit("Total Reps", (intptr_t)"100", 0xeb, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddOnOff("Cache Paths", 1, 0xec, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText(g_szDieHardDevBlank, -1, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Spawn Hostage", 0xf0, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Spawn Terrorist", 0xf1, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddOnOff("Show Scripts", 0, 0xf3, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Copy Camera Location", 0xf8, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Copy Marker Path", 0xf9, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Select Object", 0xf4, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddEdit("Msg", (intptr_t)"TRIGGER", 0xf5, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (pMenu->AddText("Send Msg", 0xf6, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();

	m_pCurMenu = pOld;
	return 0;
}

// Builds the three pages of save slots (menus 0xc, 0xd and 0xe, slots 0, 10
// and 20), each with its page buttons, a header, two images, a control image
// and a back button. The arguments are only stored, and their slots then
// hold the menu position.
int CDHMenuMgr::BuildSaveMenus(int nX, int nY)
{
	m_n5ec = nX;
	m_n5f0 = nY;

	uint32 nHeight, nWidth;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &nWidth, &nHeight);
	nX = g_pLocaleMgr->m_nLoadgamestartx + ((nWidth - 640) >> 1);
	nY = g_pLocaleMgr->m_nLoadgamestarty + ((nHeight - 480) >> 1);
	uint32 nOffX = (nWidth - 640) >> 1;
	uint32 nOffY = (nHeight - 480) >> 1;
	CDHCtrl* pCtrl;

	// Page 1.
	m_pCurMenu = GetMenu(0xc);
	if (!m_pCurMenu) AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szKeyboard, 0xc, 2);
	else m_pCurMenu->Reset(nX, nY);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xff);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (AddSaveSlots(0x4a, 0)) return 1;
	m_pCurMenu->SetFont(0x2a);
	m_pCurMenu->SetCurPos(0xc8, 0x96);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szNext, 0xac, 1)) return 1;
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;

	// Page 2.
	m_pCurMenu = GetMenu(0xd);
	if (!m_pCurMenu) AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szKeyboard, 0xd, 2);
	else m_pCurMenu->Reset(nX, nY);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xff);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (AddSaveSlots(0x4a, 10)) return 1;
	m_pCurMenu->SetFont(0x2a);
	m_pCurMenu->SetCurPos(0xc8, 0x96);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szNext, 0xac, 1)) return 1;
	m_pCurMenu->SetCurPos(0, 0x96);
	m_pCurMenu->SetFont(0x2a);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szPrev, 0xad, 1)) return 1;
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;

	// Page 3.
	m_pCurMenu = GetMenu(0xe);
	if (!m_pCurMenu) AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szKeyboard, 0xe, 2);
	else m_pCurMenu->Reset(nX, nY);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xff);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (AddSaveSlots(0x4a, 20)) return 1;
	m_pCurMenu->SetCurPos(0, 0x96);
	m_pCurMenu->SetFont(0x2a);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szPrev, 0xad, 1)) return 1;
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(2);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;

	return 0;
}

// The save game slots: +0 is tested before a slot's control is enabled, +4 is its text
#include "SaveMgr_dh.h"

#include "SaveMgr_dh.h"
extern CDHSaveMgr* g_pDHSaveMgr;

CDHCtrl*	DieHard_FindMenuCtrl(int nMenu, int nId);
LTBOOL		DieHard_ToggleFirstPerson(int nArg);
void		DieHard_SendRunThread(char* pStr);
void		DieHard_RestoreSavedPos();
void		DieHard_CopyForwardFromAngles(char* pArgs);
void		DieHard_CopyPlayerTeleport();
void		DieHard_SetSavedAngles(char* pArgs);
void		DieHard_SetSavedPos(char* pArgs);

// Builds menus 5 and 6, each with a header, a list of the five save slots and
// the same page buttons, images and back button as the save pages. Menu 6 adds
// slots 6 and 5 above its list, and disables every unused slot; menu 5 does not.
// Menu 6's position is recomputed from the screen dimensions.
int CDHMenuMgr::BuildSaveLoadMenus()
{
	uint32 nHeight, nWidth;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &nWidth, &nHeight);
	uint32 nOffX = (nWidth - 640) >> 1;
	uint32 nOffY = (nHeight - 480) >> 1;
	int nX = g_pLocaleMgr->m_nLoadgamestartx + nOffX;
	int nY = g_pLocaleMgr->m_nLoadgamestarty + nOffY;
	CDHCtrl* pCtrl;
	DHSAVESLOT* pSlot;

	// Menu 5.
	m_pCurMenu = GetMenu(5);
	if (!m_pCurMenu) AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szSaveGameMenu, 5, 2);
	else m_pCurMenu->Reset(nX, nY);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xdf);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szQuickSave, 0x10, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetCurPos(0, 0x14);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szSavedGames, -1, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetCurPos(0, 0x28);
	m_nFC = m_pCurMenu->GetLastCtrl()->m_nIndex + 1;
	for (int i = 0; i < 5; i++)
	{
		pSlot = g_pDHSaveMgr->GetSlot(i);
		if (m_pCurMenu->AddText(pSlot->m_szName, 0x13, 1)) return 1;
		pCtrl = m_pCurMenu->GetLastCtrl();
	}
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(1);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;

	// Menu 6.
	nX = g_pLocaleMgr->m_nLoadgamestartx + ((nWidth - 640) >> 1);
	nY = g_pLocaleMgr->m_nLoadgamestarty + ((nHeight - 480) >> 1);
	m_pCurMenu = GetMenu(6);
	if (!m_pCurMenu) AddMenu(nX, nY, (char*)g_pLocaleMgr->m_szLoadGameMenu, 6, 2);
	else m_pCurMenu->Reset(nX, nY);
	m_pCurMenu->SetSize(0xf);
	m_pCurMenu->SetFont(0xdf);
	m_pCurMenu->SetPos(g_pLocaleMgr->m_nRightmenustartx + nOffX, g_pLocaleMgr->m_nRightmenustarty + nOffY);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szQuickLoad, -1, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	pSlot = g_pDHSaveMgr->GetSlot(6);
	m_pCurMenu->SetCurPos(0, 0x14);
	if (m_pCurMenu->AddText(pSlot->m_szName, 0x11, 1)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (!pSlot->m_bUsed) pCtrl->m_dwFlags = 1;
	m_pCurMenu->SetCurPos(0, 0x28);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szAutoSave, -1, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	pSlot = g_pDHSaveMgr->GetSlot(5);
	m_pCurMenu->SetCurPos(0, 0x3c);
	if (m_pCurMenu->AddText(pSlot->m_szName, 0x12, 1)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	pCtrl = m_pCurMenu->GetLastCtrl();
	if (!pSlot->m_bUsed) pCtrl->m_dwFlags = 1;
	m_pCurMenu->SetCurPos(0, 0x50);
	if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szSavedGames, -1, 0)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->SetCurPos(0, 0x64);
	m_n100 = m_pCurMenu->GetLastCtrl()->m_nIndex + 1;
	for (int j = 0; j < 5; j++)
	{
		pSlot = g_pDHSaveMgr->GetSlot(j);
		if (m_pCurMenu->AddText(pSlot->m_szName, 0x14, 1)) return 1;
		pCtrl = m_pCurMenu->GetLastCtrl();
		pCtrl = m_pCurMenu->GetLastCtrl();
		if (!pSlot->m_bUsed) pCtrl->m_dwFlags = 1;
	}
	m_pCurMenu->SetPos(nOffX, nOffY);
	m_pCurMenu->SetFont(0x2c);
	m_pCurMenu->SetSize(0x11);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nOptionsstartx + g_pLocaleMgr->m_nBacktextx, g_pLocaleMgr->m_nOptionsstarty + g_pLocaleMgr->m_nBacktexty);
	if (m_pCurMenu->AddText("A", 7, g_pLocaleMgr->m_nFontBacktext)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgrounda, nOffX, nOffY);
	m_pCurMenu->AddImage(g_pLocaleMgr->m_nFontBackgroundb, nOffX + 0x140, nOffY);
	m_pCurMenu->AddCtrlImage(g_pLocaleMgr->m_nFontBack, g_pLocaleMgr->m_nExitx + nOffX, g_pLocaleMgr->m_nExity + nOffY, 7);
	m_pCurMenu->AddInt(0);
	m_pCurMenu->AddInt(1);
	m_pCurMenu->SetFont(0x6e);
	m_pCurMenu->SetCurPos(g_pLocaleMgr->m_nResumetextx, g_pLocaleMgr->m_nResumetexty);
	if (m_pCurMenu->AddText("A", 2, g_pLocaleMgr->m_nFontResumetext)) return 1;
	pCtrl = m_pCurMenu->GetLastCtrl();
	m_pCurMenu->GetLastCtrl()->m_dwFlags = 1;

	return 0;
}

int CDHMenuMgr::CloseServerMenu()
{
	SetMenu(1);
	if (m_bVisible) Toggle(LTFALSE);
	return 0;
}

// Builds a menu from a server message (title, position, size, font and
// flags) into slot m_nF0, replacing what was there, and shows it as menu 0x21.
int CDHMenuMgr::BuildServerMenu(HMESSAGEREAD hMessage)
{
	HSTRING hTitle = g_pLTClient->ReadFromMessageHString(hMessage);
	char* szTitle = g_pLTClient->GetStringData(hTitle);

	LTVector vPos, vUnused;
	g_pLTClient->ReadFromMessageVector(hMessage, &vPos);
	g_pLTClient->ReadFromMessageVector(hMessage, &vUnused);

	uint8 nStyle = g_pLTClient->ReadFromMessageByte(hMessage);
	m_b5d7 = g_pLTClient->ReadFromMessageByte(hMessage);
	uint32 nSize = g_pLTClient->ReadFromMessageDWord(hMessage);
	uint32 nFont = g_pLTClient->ReadFromMessageDWord(hMessage);
	uint8 n1d8 = g_pLTClient->ReadFromMessageByte(hMessage);
	m_b5d6 = g_pLTClient->ReadFromMessageByte(hMessage);
	uint8 b1dc = g_pLTClient->ReadFromMessageByte(hMessage);
	g_pLTClient->ReadFromMessageByte(hMessage);

	CDHMenu* pOld = m_apMenus[m_nF0];
	LTBOOL bActive = (pOld == m_pActive);
	if (pOld) delete pOld;

	CDHMenu* pMenu = new CDHMenu;
	m_apMenus[m_nF0] = pMenu;
	m_pCurMenu = pMenu;
	if (bActive) m_pActive = pMenu;
	if (!pMenu) return 1;

	int nWidth, nHeight;
	DieHard_GetScreenDims((uint32*)&nWidth, (uint32*)&nHeight);
	vPos.x = ((float)nWidth - 410.0f) * 0.5f;
	if (m_pCurMenu->Init((int)vPos.x, (int)vPos.y, szTitle, 0x21, nStyle)) return 1;

	m_pCurMenu->SetSize(nSize);
	m_pCurMenu->SetFont(nFont);
	m_pCurMenu->SetEscapeBack(n1d8);
	m_pCurMenu->m_b1dc = b1dc;
	m_pCurMenu->m_b1e0 = 0;
	g_pLTClient->FreeString(hTitle);

	m_n1e0 = 0;
	SetMenu(0x21);
	if (!m_bVisible) Toggle(LTFALSE);
	return 0;
}

// Adds one item, read from a server message, to the menu being built: a
// type byte and two or three strings. At most ten.
int CDHMenuMgr::AddServerMenuItem(HMESSAGEREAD hMessage)
{
	if (m_n1e0 >= 10) return 1;

	uint8 nType = g_pLTClient->ReadFromMessageByte(hMessage);
	HSTRING hText = g_pLTClient->ReadFromMessageHString(hMessage);
	HSTRING hItem = g_pLTClient->ReadFromMessageHString(hMessage);
	HSTRING hItem2 = LTNULL;
	if (nType == 1) hItem2 = g_pLTClient->ReadFromMessageHString(hMessage);

	char* szText = g_pLTClient->GetStringData(hText);
	char* szItem = g_pLTClient->GetStringData(hItem);
	char* szItem2 = LTNULL;
	if (nType == 1) szItem2 = g_pLTClient->GetStringData(hItem2);

	if (szItem) strcpy(m_aszItem[m_n1e0], szItem);
	else m_aszItem[m_n1e0][0] = '\0';

	if (szItem2) strcpy(m_aszItem2[m_n1e0], szItem2);
	else m_aszItem2[m_n1e0][0] = '\0';

	if (m_b5d6 && m_n1e0 == 0)
	{
		if (m_pCurMenu->AddText((char*)g_pLocaleMgr->m_szBack, 7, m_b5d7)) return 1;
		if (m_pCurMenu->AddText(" ", -1, m_b5d7)) return 1;
	}

	int nRet;
	if (nType == 1) nRet = m_pCurMenu->AddOnOff(szText, 0, m_n1e0 + 0xff, m_b5d7);
	else nRet = m_pCurMenu->AddText(szText, m_n1e0 + 0xff, m_b5d7);
	if (nRet) return 1;

	m_anItemType[m_n1e0] = nType;
	m_n1e0++;

	g_pLTClient->FreeString(hText);
	g_pLTClient->FreeString(hItem);
	g_pLTClient->FreeString(hItem2);
	return 0;
}

// Starts szWorld at GameStartPoint0 (the second argument is not read).
int CDHMenuMgr::StartWorld(char* szWorld, int nUnused)
{
	g_DHGameSettings.m_nDifficulty = g_DHGameSettings.m_nDevDifficulty;
	g_pGameClientShell->LoadWorld(szWorld, "GameStartPoint0", g_DHGameSettings.m_nDevDifficulty, 1);
	g_DHGameSettings.m_nGameState = 2;
	if (m_bVisible) Toggle(LTFALSE);
	return 0;
}

// Starts map1 at GameStartPoint0.
int CDHMenuMgr::StartNewGame(int nDifficulty)
{
	g_DHGameSettings.m_nGameState = 2;
	g_DHGameSettings.m_nDifficulty = nDifficulty;
	SetMenu(1);
	// DHStartWorld names another world for NEW GAME to start, as the unreachable development menu's Load World did
	{
		HCONSOLEVAR hStart = g_pLTClient->GetConsoleVar("DHStartWorld");
		const char* szStart = hStart ? g_pLTClient->GetVarValueString(hStart) : LTNULL;
		if (szStart && szStart[0] && strcmp(szStart, "0"))
		{
			static char s_szStart[_MAX_PATH];
			strncpy(s_szStart, szStart, sizeof(s_szStart) - 1);
			g_pGameClientShell->LoadWorld(s_szStart, "GameStartPoint0", g_DHGameSettings.m_nDifficulty, 1);
			if (m_bVisible) Toggle(LTFALSE);
			return 0;
		}
	}
	g_pGameClientShell->LoadWorld("map1", "GameStartPoint0", g_DHGameSettings.m_nDifficulty, 1);
	if (m_bVisible) Toggle(LTFALSE);
	return 0;
}

// Closes the game window (WM_CLOSE): the quit confirmation's "Y".
int CDHMenuMgr::QuitGame()
{
	// The engine recreates its window, so a WM_CLOSE to the boot handle went nowhere.
	// The engine's own shutdown is what WM_CLOSE reached in retail.
	g_pLTClient->Shutdown();
	return 0;
}

int CDHMenuMgr::OnScreenModeChosen(int n)
{
	if (g_pGameClientShell->SetScreenMode(n)) return 1;
	Term();
	BuildMenus(LTTRUE);
	Toggle(LTTRUE);
	return 0;
}

// An option control changed: nCmd is the control's command, nValue its value.
int CDHMenuMgr::OnOptionChanged(int nCmd, int nValue)
{
	switch (nCmd)
	{
		case 0x27:
			return g_DHGameSettings.Set32BitTextures(nValue);

		case 0x30:
		{
			g_DHGameSettings.m_nMipMapOffset = nValue;
			char szCmd[100];
			sprintf(szCmd, "MipmapOffset %d", nValue);
			g_pLTClient->RunConsoleString(szCmd);
			g_DHGameSettings.Save();
			g_pLTClient->RunConsoleString("RebindTextures");
			break;
		}

		case 0x2a:
			g_DHGameSettings.m_bDetailTextures = nValue;
			WriteConsoleInt("DetailTextures", nValue);
			break;

		case 0x2b:
			g_DHGameSettings.m_bBilinear = nValue;
			WriteConsoleInt("Bilinear", nValue);
			break;

		case 0x2c:
			g_DHGameSettings.m_bFastLight = nValue;
			WriteConsoleInt("FastLight", nValue);
			break;

		case 0x2d:
			g_DHGameSettings.m_bDynamicLight = nValue;
			WriteConsoleInt("DynamicLight", nValue);
			break;

		case 0x2f:
		{
			g_DHGameSettings.m_bDecals = nValue;
			if (!nValue) g_pGameClientShell->m_sfxMgr.RemoveAllMarks();
			g_pGameClientShell->m_sfxMgr.SetShowMarks(nValue);

			HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xfa);
			g_pLTClient->WriteToMessageByte(hMessage, nValue);
			g_pLTClient->EndMessage(hMessage);
			return 0;
		}

		case 0x38:
			return g_DHGameSettings.SetShowCrossHair(nValue);

		case 0x3c:
			return g_DHGameSettings.SetInvertMouse(nValue);

		case 0x3d:
			g_DHGameSettings.SetJoystickEnabled(!g_DHGameSettings.IsJoystickEnabled());
			break;

		case 0x61:
			return g_DHGameSettings.SetVtrActive(nValue);

		case 0x6d:
			return g_DHGameSettings.SetPlayerClip(nValue);

		case 0x71:
			return g_DHGameSettings.SetShowServerObject(nValue);

		case 0x72:
			return g_DHGameSettings.SetShowClientObject(nValue);

		case 0x73:
			return g_DHGameSettings.SetVarTrackType(nValue);

		case 0x74:
			return g_DHGameSettings.SetDevDifficulty(nValue);

		case 0x75:
			return g_DHGameSettings.SetAITakeDamage(nValue);

		case 0x76:
			return g_DHGameSettings.SetPlayerTakeDamage(nValue);
	}

	return 0;
}

// A key was chosen for axis nSlot: marks every other axis already on that key
// and clears its list, and shows each other axis's own key.
void CDHMenuMgr::OnAxisKeyChosen(uint16 nKey, int nSlot)
{
	g_aDieHardAxes[0].bConflict = 0;
	g_aDieHardAxes[2].bConflict = 0;
	g_aDieHardAxes[1].bConflict = 0;
	g_aDieHardAxes[3].bConflict = 0;

	if (g_aDieHardAxes[0].nKey == nKey && nSlot != 0) g_aDieHardAxes[0].bConflict = 1;
	if (g_aDieHardAxes[1].nKey == nKey && nSlot != 1) g_aDieHardAxes[1].bConflict = 1;
	if (g_aDieHardAxes[2].nKey == nKey && nSlot != 2) g_aDieHardAxes[2].bConflict = 1;
	if (g_aDieHardAxes[3].nKey == nKey && nSlot != 3) g_aDieHardAxes[3].bConflict = 1;

	if (g_aDieHardAxes[0].bConflict) m_pCtrlDC->SelectItem(0);
	else if (nSlot != 0) m_pCtrlDC->SelectItem(g_aDieHardAxes[0].nKey);

	if (g_aDieHardAxes[2].bConflict) m_pCtrlE4->SelectItem(0);
	else if (nSlot != 2) m_pCtrlE4->SelectItem(g_aDieHardAxes[2].nKey);

	if (g_aDieHardAxes[1].bConflict) m_pCtrlE0->SelectItem(0);
	else if (nSlot != 1) m_pCtrlE0->SelectItem(g_aDieHardAxes[1].nKey);

	if (g_aDieHardAxes[3].bConflict) m_pCtrlE8->SelectItem(0);
	else if (nSlot != 3) m_pCtrlE8->SelectItem(g_aDieHardAxes[3].nKey);
}

// Hands the four axes to the settings, sensitivity inverted.
// Turn and look are bound analog where possible.
void CDHMenuMgr::ApplyAxes()
{
	g_DHGameSettings.BindAxes();
}

// A menu control was used: nMenu is its menu, nCtrl its id and nValue its
// value. Id 2 on any menu closes the menus. Each menu's ids either change
// menu, set an option or start something; the answer is the call's own.
// Menu 5's id 0x10 closes the menus on QuickSave's answer alone, with no m_bVisible test.
int CDHMenuMgr::HandleCommand(int nMenu, int nCtrl, intptr_t nValue)
{
	if (nCtrl == 2) return Toggle(LTFALSE);

	switch (nMenu)
	{
		case 1:
			switch (nCtrl)
			{
				case 0:		return SetMenu(2);
				case 1:		return SetMenu(3);
				case 10:	return SetMenu(4);
				case 11:	return SetMenu(6);
				case 12:	return SetMenu(5);
				case 0xfd:	return SetMenu(0x14);
			}
			break;

		case 2:
			switch (nCtrl)
			{
				// Auto's step follows the resolution, so the HUD scale rows are read again
				case 3:		DH_LoadHUDScaleRows(GetMenu(7)); return SetMenu(7);
				case 4:		return SetMenu(8);
				case 5:		return SetMenu(9);
				case 6:		return SetMenu(0xa);
				case 7:		return SetMenu(1);
			}
			break;

		case 10:
			switch (nCtrl)
			{
				case 7:		return SetMenu(2);
				case 0x31:	return g_DHGameSettings.SetAutoPickup(nValue);
				case 0x32:	return g_DHGameSettings.SetAutoReload(nValue);
			}
			break;

		case 32:
			if (nCtrl == 7) return SetMenu(1);
			break;

		case 33:
			if (nCtrl >= 0xff && nCtrl < 0x163)
			{
				int i = nCtrl - 0xff;
				char* szCmd = LTNULL;
				if (m_anItemType[i] == 0)
					szCmd = m_aszItem[i];
				else if (m_anItemType[i] == 1)
					szCmd = nValue ? m_aszItem2[i] : m_aszItem[i];
				DieHard_SendRunThread(szCmd);
			}
			if (nCtrl == 7) return SetMenu(0x14);
			break;

		case 20:
			switch (nCtrl)
			{
				case 1:		return QuitGame();
				case 7:		return SetMenu(1);
				case 8:		return SetMenu(0x15);
				case 0x6c:	return SetMenu(0x17);
				case 0x6f:	return SetMenu(1);
				case 0xfe:	return SetMenu(0x21);
			}
			break;

		case 21:
			switch (nCtrl)
			{
				case 7:		return SetMenu(0x14);
				case 9:
					g_DHGameSettings.m_nGameState = 1;
					SetMenu(0x14);
					return StartWorld((char*)nValue, g_DHGameSettings.m_nDifficulty);
			}
			break;

		case 23:
			switch (nCtrl)
			{
				case 7:		return SetMenu(0x14);
				case 0xa:	return SetMenu(4);
				case 0xb:	return SetMenu(6);
				case 0xc:	return SetMenu(5);
				case 0x34:	g_DHGameSettings.SetSFXVolume(nValue); break;
				case 0x36:	g_DHGameSettings.SetMusicVolume(nValue); break;
				case 0x38:
				case 0x3c:
				case 0x61:
				case 0x6d:
				case 0x71:
				case 0x72:
				case 0x73:
				case 0x74:
				case 0x75:
				case 0x76:	return OnOptionChanged(nCtrl, nValue);
				case 0x6e:	g_DHGameSettings.m_nGameState = 1; break;
				case 0x77:	return DieHard_ToggleFirstPerson(nValue);
				case 0x78:	DieHard_RestoreSavedPos(); break;
				case 0x79:	DieHard_SetSavedPos((char*)nValue); break;
				case 0x7a:	DieHard_SetSavedAngles((char*)nValue); break;
				case 0x7c:	DieHard_CopyForwardFromAngles((char*)nValue); break;
				case 0x7d:	DieHard_CopyPlayerTeleport(); break;
			}
			break;

		case 4:
			switch (nCtrl)
			{
				case 7:		return SetMenu(1);
				case 0xd:
					g_DHGameSettings.SetAutoPickup(LTTRUE);
					g_DHGameSettings.SetAutoReload(LTTRUE);
					DieHard_FindMenuCtrl(10, 0x31)->SetCommand(g_DHGameSettings.m_bAutoPickup);
					DieHard_FindMenuCtrl(10, 0x32)->SetCommand(g_DHGameSettings.m_bAutoReload);
					return StartNewGame(0);
				case 0xe:	return StartNewGame(1);
				case 0xf:	return StartNewGame(2);
			}
			break;

		case 6:
			switch (nCtrl)
			{
				case 7:		return SetMenu(1);
				case 0x11:
					if (g_pGameClientShell->LoadQuickSave() && m_bVisible) Toggle(LTFALSE);
					break;
				case 0x12:
					if (g_pGameClientShell->LoadAutoSave() && m_bVisible) Toggle(LTFALSE);
					break;
				case 0x14:
					if (g_pGameClientShell->LoadSlot(GetMenu(6)->GetClicked()->m_nIndex - m_n100) && m_bVisible) Toggle(LTFALSE);
					break;
				case 0xfd:	return SetMenu(0x14);
			}
			break;

		case 5:
			switch (nCtrl)
			{
				case 7:		return SetMenu(1);
				case 0x10:
					if (g_pGameClientShell->QuickSave()) Toggle(LTFALSE);
					break;
				case 0x13:
				{
					CDHCtrl* pCtrl = GetMenu(5)->GetClicked();
					if (pCtrl->IsCaptured()) break;
					int nSlot = pCtrl->m_nIndex - m_nFC;
					if (!g_pDHSaveMgr->GetSlot(nSlot)->m_bUsed)
					{
						g_pGameClientShell->SaveToSlot(nSlot, nValue);
						Toggle(LTFALSE);
						break;
					}
					m_n110 = nSlot;
					m_n10c = nValue;
					return SetMenu(0x27);
				}
				case 0xfd:	return SetMenu(0x14);
			}
			break;

		case 39:
			switch (nCtrl)
			{
				case 0x4e:
					g_pGameClientShell->SaveToSlot(m_n110, m_n10c);
					m_n110 = -1;
					m_n10c = 0;
					SetMenu(5);
					Toggle(LTFALSE);
					break;
				case 0x4f:	return SetMenu(5);
			}
			break;

		case 7:
			switch (nCtrl)
			{
				case 7:		return SetMenu(2);
				case 0x26:	return SetMenu(0x11);
				case 0x27:	return SetMenu(0x12);
				case 0x28:	return 0;
				case 0x29:	return SetMenu(0xb);
				case 0x50:	g_DHGameSettings.m_bShowSubtitles = nValue; break;
				// The menu's sprites are placed for the scale on entering a menu, so they are made again for the new one
				case DH_CMD_HUDSCALE_MODE:
				case DH_CMD_HUDSCALE_SIZE:
				{
					int nResult = DH_HUDScaleCommand(GetMenu(7), nCtrl, (int)nValue);
					RemoveSprites();
					CreateSprites();
					return nResult;
				}
			}
			break;

		case 8:
			switch (nCtrl)
			{
				case 7:		return SetMenu(2);
				case 0x33:
					g_DHGameSettings.m_nSoundFiltering = nValue;
					g_DHGameSettings.Save();
					break;
				case 0x34:	g_DHGameSettings.SetSFXVolume(nValue); break;
				case 0x36:	g_DHGameSettings.SetMusicVolume(nValue); break;
			}
			break;

		case 9:
			switch (nCtrl)
			{
				case 7:		return SetMenu(2);
				case 0x38:	return OnOptionChanged(nCtrl, nValue);
				case 0x3d:	return OnOptionChanged(nCtrl, nValue);
				case 0x3e:	return OnOptionChanged(nCtrl, nValue);
				case 0x3f:
					if (g_DHGameSettings.IsJoystickEnabled()) return SetMenu(0x23);
					break;
				case 0x46:	return SetMenu(0xc);
				case 0x47:
					g_DHGameSettings.InitDefaults();
					return SetMenu(0xc);
				case 0x48:	return SetMenu(0x10);
				case 0x49:	return 0;
			}
			break;

		case 35:
			switch (nCtrl)
			{
				case 7:		return SetMenu(9);
				case 0x51:
					OnAxisKeyChosen(nValue, 0);
					g_DHGameSettings.m_aAxes[0].m_nMapping = nValue;
					ApplyAxes();
					break;
				case 0x52:	g_DHGameSettings.m_aAxes[0].m_nDeadZone = nValue; ApplyAxes(); break;
				case 0x53:	g_DHGameSettings.m_aAxes[0].m_n08 = nValue; ApplyAxes(); break;
				case 0x54:	g_DHGameSettings.m_aAxes[0].m_bInvert = nValue; ApplyAxes(); break;
				case 0xac:	return SetMenu(0x24);
				case 0xad:	return SetMenu(0x26);
			}
			break;

		case 36:
			switch (nCtrl)
			{
				case 7:		return SetMenu(9);
				case 0x55:
					OnAxisKeyChosen(nValue, 1);
					g_DHGameSettings.m_aAxes[1].m_nMapping = nValue;
					ApplyAxes();
					break;
				case 0x56:	g_DHGameSettings.m_aAxes[1].m_nDeadZone = nValue; ApplyAxes(); break;
				case 0x57:	g_DHGameSettings.m_aAxes[1].m_n08 = nValue; ApplyAxes(); break;
				case 0x58:	g_DHGameSettings.m_aAxes[1].m_bInvert = nValue; ApplyAxes(); break;
				case 0xac:	return SetMenu(0x25);
				case 0xad:	return SetMenu(0x23);
			}
			break;

		case 37:
			switch (nCtrl)
			{
				case 7:		return SetMenu(9);
				case 0x59:
					OnAxisKeyChosen(nValue, 2);
					g_DHGameSettings.m_aAxes[2].m_nMapping = nValue;
					ApplyAxes();
					break;
				case 0x5a:	g_DHGameSettings.m_aAxes[2].m_nDeadZone = nValue; ApplyAxes(); break;
				case 0x5b:	g_DHGameSettings.m_aAxes[2].m_n08 = nValue; ApplyAxes(); break;
				case 0x5c:	g_DHGameSettings.m_aAxes[2].m_bInvert = nValue; ApplyAxes(); break;
				case 0xac:	return SetMenu(0x26);
				case 0xad:	return SetMenu(0x24);
			}
			break;

		case 38:
			switch (nCtrl)
			{
				case 7:		return SetMenu(9);
				case 0x5d:
					OnAxisKeyChosen(nValue, 3);
					g_DHGameSettings.m_aAxes[3].m_nMapping = nValue;
					ApplyAxes();
					break;
				case 0x5e:	g_DHGameSettings.m_aAxes[3].m_nDeadZone = nValue; ApplyAxes(); break;
				case 0x5f:	g_DHGameSettings.m_aAxes[3].m_n08 = nValue; ApplyAxes(); break;
				case 0x60:	g_DHGameSettings.m_aAxes[3].m_bInvert = nValue; ApplyAxes(); break;
				case 0xac:	return SetMenu(0x23);
				case 0xad:	return SetMenu(0x25);
			}
			break;

		case 34:
			switch (nCtrl)
			{
				case 7:		return SetMenu(9);
				case 0x40:	g_DHGameSettings.m_nJoyDeadZoneX = nValue; g_DHGameSettings.ApplyJoystick(); break;
				case 0x41:	g_DHGameSettings.m_nJoyDeadZoneY = nValue; g_DHGameSettings.ApplyJoystick(); break;
				case 0x42:	g_DHGameSettings.m_nJoySensitivityX = nValue; g_DHGameSettings.ApplyJoystick(); break;
				case 0x43:	g_DHGameSettings.m_nJoySensitivityY = nValue; g_DHGameSettings.ApplyJoystick(); break;
				case 0x44:	g_DHGameSettings.m_bInvertJoystickY = nValue; g_DHGameSettings.ApplyJoystick(); break;
				case 0x45:	g_DHGameSettings.m_bJoyUseWalkMode = nValue; g_DHGameSettings.ApplyJoystick(); break;
			}
			break;

		case 11:
			switch (nCtrl)
			{
				case 7:		return SetMenu(7);
				case 0x2a:
				case 0x2b:
				case 0x2c:
				case 0x2d:
				case 0x2f:
				case 0x30:	return OnOptionChanged(nCtrl, nValue);
			}
			break;

		case 17:
			switch (nCtrl)
			{
				case 7:		return SetMenu(7);
				case 0x62:	return OnScreenModeChosen(0);
				case 0x63:	return OnScreenModeChosen(1);
				case 0x64:	return OnScreenModeChosen(2);
				case 0x65:	return OnScreenModeChosen(3);
				case 0x66:	return OnScreenModeChosen(4);
				case 0x67:	return OnScreenModeChosen(5);
				case 0x68:	return OnScreenModeChosen(6);
				case 0x69:	return OnScreenModeChosen(7);
				case 0x6a:	return OnScreenModeChosen(8);
				case 0x6b:	return OnScreenModeChosen(9);
				default:
					if (nCtrl >= 0x200 && nCtrl < 0x200 + DH_WIDE_MODES) return OnScreenModeChosen(10 + nCtrl - 0x200);
					break;
			}
			break;

		case 18:
			switch (nCtrl)
			{
				case 7:		return SetMenu(7);
				case 0x27:	return OnOptionChanged(nCtrl, nValue);
			}
			break;

		case 12:
			switch (nCtrl)
			{
				case -1:	break;
				case 7:		return SetMenu(9);
				case 0xac:	return SetMenu(0xd);
				default:	((CDHBindingCtrl*)m_pActive->GetClicked())->StartCapture(); break;
			}
			break;

		case 13:
			switch (nCtrl)
			{
				case -1:	break;
				case 7:		return SetMenu(9);
				case 0xac:	return SetMenu(0xe);
				case 0xad:	return SetMenu(0xc);
				default:	((CDHBindingCtrl*)m_pActive->GetClicked())->StartCapture(); break;
			}
			break;

		case 14:
			switch (nCtrl)
			{
				case 7:		return SetMenu(9);
				case 0xad:	return SetMenu(0xd);
			}
			break;

		case 16:
			switch (nCtrl)
			{
				case 7:		return SetMenu(9);
				case 0x3a:	g_DHGameSettings.SetMouseSensitivity(nValue); break;
				case 0x3b:
					g_DHGameSettings.m_nInputRate = (int)((float)nValue * 0.4f);
					g_DHGameSettings.Save();
					break;
				case 0x3c:	return OnOptionChanged(nCtrl, nValue);
			}
			break;

		case 3:
			switch (nCtrl)
			{
				case 0x4e:	return QuitGame();
				case 0x4f:	return SetMenu(1);
			}
			break;
	}

	return 0;
}

void CDHMenuMgr::SetVisible(LTBOOL bVisible)
{
	m_bVisible = bVisible;

	if (bVisible)
	{
		g_pLTClient->SetInputState(LTFALSE);
		g_pLTClient->RunConsoleString("CursorCenter 0");
		g_pLTClient->Cursor()->SetCursorMode((CursorMode)1);

		if (!g_bDieHardNoCursorClip)
		{
			uint32 nWidth = 0;
			uint32 nHeight = 0;
			HSURFACE hScreen = g_pLTClient->GetScreenSurface();
			g_pLTClient->GetSurfaceDims(hScreen, &nWidth, &nHeight);

			RECT rcClip;
			rcClip.top = 0;
			rcClip.bottom = nHeight;
			rcClip.right = nWidth;
			rcClip.left = 0;
			ClipCursor(&rcClip);
		}
	}
	else
	{
		g_pLTClient->SetInputState(LTTRUE);
		g_pLTClient->RunConsoleString("CursorCenter 1");
		g_pLTClient->Cursor()->SetCursorMode((CursorMode)0);
	}

	UpdateSprites();
}

// Three positions, initialized mid unit
LTVector g_avDieHardMenuPos[3] =
{
	LTVector(-480.0f, -355.0f, 725.0f),
	LTVector(295.0f, -175.0f, 650.0f),
	LTVector(295.0f, -225.0f, 650.0f)
};

void CDHMenuMgr::UpdateSprites()
{
	if (m_bVisible) CreateSprites();
	else RemoveSprites();
}

void CDHMenuMgr::OnMenuEnter()
{
	CreateSprites();
}

void CDHMenuMgr::OnMenuExit()
{
	RemoveSprites();
}

// The menus' three sprites
char* g_aszDieHardMenuSprites[3] =
{
	"Interface\\menu\\sprites\\logo.spr",
	"Interface\\menu\\sprites\\lobby.spr",
	"Interface\\menu\\sprites\\floor1.spr"
};

// Creates each menu sprite and removes it at once, so its files are loaded
// before the menus need them; the handles go to a local array and are not
// kept.
void CDHMenuMgr::PrecacheSprites()
{
	if (!g_nDieHardMemoryLevel) return;

	ObjectCreateStruct ocs;
	ocs.Clear();
	ocs.m_Flags |= FLAG_VISIBLE | FLAG_FOGDISABLE | FLAG_NOLIGHT;
	ocs.m_Flags2 = 0;
	ocs.m_Pos.Init();
	ocs.m_ObjectType = OT_SPRITE;
	ocs.m_Rotation.Init();

	HLOCALOBJ ahObjects[3];
	for (int i = 0; i < 3; i++)
	{
		strncpy(ocs.m_Filename, g_aszDieHardMenuSprites[i], MAX_CS_FILENAME_LEN);
		ocs.m_Filename[MAX_CS_FILENAME_LEN] = '\0';
		ahObjects[i] = g_pLTClient->CreateObject(&ocs);
		g_pLTClient->RemoveObject(ahObjects[i]);
	}
}

// Creates the menus' sprites in front of the menu camera, one for each of the
// active menu's integers (an index into g_avDieHardMenuPos and the sprite
// list), and keeps the handles in m_ahObjects. Each position is the camera's
// plus its forward vector times the offset's z, scaled by the screen width
// over 640; its right vector times x; and its up vector times y, scaled by
// the aspect ratio over 4:3. The fonts' surfaces are loaded first when the
// memory level is 0.
void CDHMenuMgr::CreateSprites()
{
	if (m_n5e4) return;

	if (!g_nDieHardMemoryLevel) g_pDieHardFontMgr->LoadSurfaces(true);

	CDHMenu* pMenu = m_pActive;
	volatile int nObjects = pMenu->m_nInts;
	m_n5e4 = 1;
	m_nObjects = nObjects;

	ObjectCreateStruct ocs;
	ocs.Clear();
	ocs.m_ObjectType = OT_NORMAL;

	LTVector vCamPos;
	LTRotation rCamRot;
	g_pLTClient->GetObjectPos(g_pGameClientShell->m_568.m_hInterfaceCamera, &vCamPos);
	g_pLTClient->GetObjectRotation(g_pGameClientShell->m_568.m_hInterfaceCamera, &rCamRot);

	LTVector vUp, vRight, vForward;
	g_pLTClient->GetRotationVectors(&rCamRot, &vUp, &vRight, &vForward);

	uint32 nWidth, nHeight;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &nWidth, &nHeight);
	// Retail sets the sprites back in proportion to the screen width, which keeps them the same size in pixels.
	// Dividing by the menu scale brings them closer by the scale, about the screen's center, as the 2D menu is drawn.
	// Hor+ widescreen widens the interface camera's xFov, which would shrink the sprites and pull them in.
	// Laying them out for the 4:3 width of the screen's height undoes both. Without Hor+ this is retail's layout.
	float fLayoutWidth = (float)nWidth;
	HCONSOLEVAR hWide = g_pLTClient->GetConsoleVar("WidescreenFOV");
	if (hWide && g_pLTClient->GetVarValueFloat(hWide) != 0.0f && nWidth * 3 > nHeight * 4)
		fLayoutWidth = (float)nHeight * 4.0f / 3.0f;
	float fDepthScale = fLayoutWidth * 0.00156240235f / DH_GetMenuScale();
	float fUpScale = (fLayoutWidth / (float)nHeight) * 0.75f;

	for (int i = 0; i < nObjects; i++)
	{
		int nSprite = pMenu->m_anInts[i];

		LTVector vPos = vUp * g_avDieHardMenuPos[nSprite].y * fUpScale + (vRight * g_avDieHardMenuPos[nSprite].x + (vForward * g_avDieHardMenuPos[nSprite].z * fDepthScale + vCamPos));
		ocs.m_Flags = 0;
		ocs.m_Pos = vPos;
		ocs.m_Rotation.Init();
		ocs.m_ObjectType = OT_SPRITE;
		SAFE_STRCPY(ocs.m_Filename, g_aszDieHardMenuSprites[nSprite]);
		ocs.m_Flags |= FLAG_VISIBLE | FLAG_FOGDISABLE | FLAG_NOLIGHT;
		ocs.m_Flags2 = g_nDieHardMemoryLevel ? 0 : 0x8000;

		m_ahObjects[i] = g_pLTClient->CreateObject(&ocs);
	}

	m_n5e4 = 1;
}

// Removes the sprites CreateSprites made, and frees the fonts' surfaces when the
// memory level is 0.
void CDHMenuMgr::RemoveSprites()
{
	if (!m_n5e4) return;

	if (!g_nDieHardMemoryLevel) g_pDieHardFontMgr->FreeSurfaces(false);

	for (int i = 0; i < m_nObjects; i++)
	{
		g_pLTClient->RemoveObject(m_ahObjects[i]);
		m_ahObjects[i] = LTNULL;
	}

	m_n5e4 = 0;
	m_nObjects = 0;
}
