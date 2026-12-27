// Die Hard's own menu system: the menu (DHMenu_dh.cpp) and the menu manager (DHMenuMgr_dh.cpp, DHMenuMgr2_dh.cpp).
// NOLF's folder system is not used for these.

#ifndef __DHMENU_H__
#define __DHMENU_H__

#include "DHArray.h"
#include "DHCtrl.h"

// ----------------------------------------------------------------------- //
// The layout record the menus are built from
// ----------------------------------------------------------------------- //

#include "LocaleMgr_dh.h"
extern CDHLocaleMgr* g_pLocaleMgr;

void DieHard_GetScreenDims(uint32* pWidth, uint32* pHeight);

// ----------------------------------------------------------------------- //
// The controls, CDHCtrl and the classes the menu builds, are DHCtrl.h's
// ----------------------------------------------------------------------- //

// ----------------------------------------------------------------------- //
// The menu
// ----------------------------------------------------------------------- //

#define DHMENU_MAX_IMAGES	10
#define DHMENU_MAX_INTS		5

struct DHMENUIMAGE
{
	int		nSurface;			// -1 when free
	int		x;
	int		y;
};

struct DHMENUCTRLIMAGE
{
	int		nSurface;			// -1 when free
	int		x;
	int		y;
	CDHCtrl* pCtrl;	// Hidden with it; highlighted when selected
};

class CDHMenu
{
public:
	CDHMenu();
	virtual ~CDHMenu();

	void	SetCurPos(int x, int y);
	void	SetPos(int x, int y);
	int		Reset(int x, int y);
	int		Init(int x, int y, char* szName, int nId, int nStyle);
	int		GetEscapeBack();
	int		SetEscapeBack(int n);
	int		SetSize(int n);
	int		SetFont(int n);
	void	Term();
	void	Draw(ILTClient* pLTClient, intptr_t nArg);	// The manager passes g_pLTClient
	CDHCtrl* FindCtrl(int nId);
	int		AddCtrl(CDHCtrl* pCtrl);
	int		AddText(char* szText, int nId, int nStyle);
	int		AddOnOff(char* szText, int nId, int a3, int a4);
	int		AddBinding(char* szText, int nId, int a3);
	int		AddCycle(char* szText, int nId, int a3, int a4);
	int		AddSlider(char* szText, int nId, int a3, int a4, int a5, int a6);
	int		AddEdit(char* szText, intptr_t nId, int a3, int a4);
	void	AddImage(int nSurface, int x, int y);
	void	AddCtrlImage(int nSurface, int x, int y, int nCtrlId);
	void	AddInt(int n);
	void	ClearImages();
	CDHCtrl* GetLastCtrl();
	void	SetSelected(CDHCtrl* pCtrl);
	void	SelectNext();
	void	SelectPrev();
	void	OnKeyDown(int nKey, int nRep);
	void	OnLButtonUp(int x, int y);
	void	OnLButtonDown(int x, int y);
	CDHCtrl* GetCtrlAt(int x, int y);
	void	OnMouseMove(int x, int y);
	void	SetMenuAll();
	int		GetId();
	CDHCtrl* GetClicked();
	int		GetClickedId();
	intptr_t	GetClickedCommand();

	LTBOOL	IsSelected(CDHCtrl* pCtrl)
	{
		if (!m_pSelected) return LTFALSE;
		return m_pSelected == pCtrl;
	}

	int				m_nId;
	char			m_szName[100];
	int				m_nX;
	int				m_nY;
	int				m_nCurX;
	int				m_nCurY;
	int				m_nFont;	// 200
	int				m_nSize;	// 10
	int				m_nSpacing;	// 20
	int				m_nTopY;
	DHMENUIMAGE		m_aImages[DHMENU_MAX_IMAGES];
	DHMENUCTRLIMAGE	m_aCtrlImages[DHMENU_MAX_IMAGES];
	int				m_anInts[DHMENU_MAX_INTS];
	int				m_nInts;
	CDHArray<CDHCtrl*>	m_Ctrls;
	CDHCtrl*		m_pSelected;
	CDHCtrl*		m_pClicked;
	CDHCtrl*		m_pCaptured;
	int				m_n1d8;
	int				m_b1dc;
	int				m_b1e0;
};

// ----------------------------------------------------------------------- //
// The menu manager, the interface manager's member. Its code is in two units:
// DHMenuMgr_dh.cpp (construction, the menu list, input, and the function that
// builds every menu) and DHMenuMgr2_dh.cpp (the command handler and the rest).
// ----------------------------------------------------------------------- //

#define DHMENUMGR_MAX_MENUS	50

class CDHMenuMgr
{
public:
	CDHMenuMgr();
	virtual ~CDHMenuMgr();

	int		AddMenu(int x, int y, char* szName, int nId, int nStyle);
	void	UpdateItems();
	int		SetMenu(int nId);
	CDHMenu* GetMenu(int nId);
	void	Term();
	LTBOOL	IsVisible();
	void	Draw(intptr_t nArg);
	int		Toggle(LTBOOL bForce);
	void	OnKeyDown(int nKey, int nRep);
	void	OnLButtonUp(int x, int y);
	void	OnLButtonDown(int x, int y);
	void	OnMouseMove(int x, int y);
	int		AddFileList(char* szDir, char* szExt, LTBOOL bStripExt, int nId, LTBOOL bLevelLoads);
	int		AddSaveSlots(int nId, int nStart);
	void	Init();
	int		BuildMenus(LTBOOL bReload);

	// In DHMenuMgr2_dh.cpp
	int		BuildDevMenu(CDHMenu* pMenu);
	int		BuildSaveMenus(int n5ec, int n5f0);
	int		BuildSaveLoadMenus();
	int		CloseServerMenu();
	int		BuildServerMenu(HMESSAGEREAD hMessage);
	int		AddServerMenuItem(HMESSAGEREAD hMessage);
	int		StartWorld(char* szWorld, int nUnused);
	int		StartNewGame(int nDifficulty);
	int		QuitGame();
	int		OnScreenModeChosen(int n);
	int		OnOptionChanged(int nCmd, int nValue);
	void	OnAxisKeyChosen(uint16 nKey, int nSlot);
	void	ApplyAxes();
	int		HandleCommand(int nMenu, int nCtrl, intptr_t nValue);
	void	SetVisible(LTBOOL bVisible);
	void	UpdateSprites();
	void	OnMenuEnter();
	void	OnMenuExit();
	void	PrecacheSprites();
	void	CreateSprites();
	void	RemoveSprites();

	CDHMenu*	m_apMenus[DHMENUMGR_MAX_MENUS];
	CDHMenu*	m_pCurMenu;	// The menu being built
	CDHMenu*	m_pActive;
	CDHCtrl*	m_pCtrlD4;
	CDHCtrl*	m_pCtrlD8;
	CDHCycleCtrl*	m_pCtrlDC;	// The four key lists
	CDHCycleCtrl*	m_pCtrlE0;
	CDHCycleCtrl*	m_pCtrlE4;
	CDHCycleCtrl*	m_pCtrlE8;
	int			m_nMenus;
	int			m_nF0;	// The slot a server-built menu goes in
	LTBOOL		m_bVisible;
	int			m_nF8;
	int			m_nFC;	// The first slot control's index on menu 5
	int			m_n100;	// The same on menu 6
	uint8		m_Pad104[0x10c - 0x104];
	intptr_t	m_n10c;	// The value of a save into a used slot, kept for menu 39
	int			m_n110;	// That slot (-1 when none)
	char		m_szSelectSound[100];
	char		m_szExitSound[100];
	int			m_n1dc;
	int			m_n1e0;
	char		m_aszItem[10][50];	// From the server
	char		m_aszItem2[10][50];
	uint8		m_anItemType[10];
	uint8		m_b5d6;
	uint8		m_b5d7;
	HLOCALOBJ	m_ahObjects[3];	// Rendered over the menus
	int			m_n5e4;
	int			m_nObjects;
	int			m_n5ec;
	int			m_n5f0;
};

#endif // __DHMENU_H__
