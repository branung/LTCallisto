// Die Hard's HUD, the interface manager's member

#ifndef __DHHUD_DH_H__
#define __DHHUD_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHHudElement_dh.h"
#include "dh_ltdrawprim.h"	// DHTEXTURE, a Jupiter texture handle

#define DHHUD_NUM_ELEMENTS	34

class CDHHud
{
public:
	CDHHud();
	~CDHHud();

	LTBOOL	Init();
	void	SetScreen(int nWidth, int nHeight);
	LTBOOL	Draw(HSURFACE hScreen);
	void	DrawStats();
	void	DrawHealth();
	void	DrawStamina();
	void	DrawMorale();
	LTBOOL	DrawWeapons();
	LTBOOL	DrawItems();
	LTBOOL	DrawLists();
	LTBOOL	DrawPrimaryList();
	LTBOOL	DrawSecondaryList();
	LTBOOL	DrawHudText(char* szText, int x, int y, int nAlign);
	void	SetMode(int nMode);
	void	DrawCrosshair(HSURFACE hScreen, int nWidth, int nHeight);
	void	DrawChat(HSURFACE hScreen, int nWidth, int nHeight);
	void	DrawFill(HSURFACE hScreen, int nWidth, int nHeight);
	void	CheckScreen(int nWidth, int nHeight);

	__forceinline void DrawShifted(int nElement, int nOffset, LTRect* pRect)
	{
		m_apElements[nElement]->SetY(m_apElements[nElement]->m_nHomeY + nOffset);
		m_apElements[nElement]->Draw(m_hScreen, pRect);
	}

	HSURFACE		m_hScreen;
	int				m_nScreenWidth;
	int				m_nScreenHeight;
	int				m_nMode;	// 0 none, 1 the primary list, 2 the secondary list
	int				m_n10;
	int				m_n14;
	int				m_an18[6];
	int				m_an30[4];
	int				m_nLastHealth;
	int				m_nLastStamina;
	int				m_nLastMorale;
	float			m_fHealthFlash;
	float			m_fStaminaFlash;
	float			m_fMoraleFlash;
	int				m_an58[12];
	uint8			m_nCursorSel;
	uint8			m_nCursor;
	uint8			m_b8a;
	uint8			m_Pad8b[0xf0 - 0x8b];
	LTBOOL			m_bChatWindow;
	LTBOOL			m_bFill;
	CDHHudElement*	m_apElements[DHHUD_NUM_ELEMENTS];
	HSURFACE		m_hInvBack;
	HSURFACE		m_hFill;
	HSURFACE		m_hDrop;
	HSURFACE		m_hChatWindow;
	HSURFACE		m_hPistolCursor;
	HSURFACE		m_hSmgCursor;
	HSURFACE		m_hM16Cursor;
	HSURFACE		m_hAugCursor;
	HSURFACE		m_hM60Cursor;
	HSURFACE		m_hUseCursor;
	HSURFACE		m_hBlankCursor;
	HSURFACE		m_hLeft;
	HSURFACE		m_hRight;
	DHTEXTURE		m_hCrosshair;
};

#endif // __DHHUD_DH_H__
