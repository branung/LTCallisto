// Die Hard's menu slider: an integer between a minimum and a maximum, drawn as a bar and a knob
// in the "slider" font, with a label per value. NOLF has no such unit.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHMenu.h"

extern ILTClient* g_pLTClient;

int		DieHard_DrawString(intptr_t a, int b, int c, intptr_t d, int e);
int		DieHard_DrawStringSolid(intptr_t a, int b, int c, intptr_t d);
intptr_t	DieHard_GetFontByName(char* pName);

extern bool g_bDieHardMouseMenus;

#include "InterfaceMgr_dh.h"
extern CInterfaceMgr* g_pInterfaceMgr;

// As DHCtrls_dh.cpp's: the 2D state every control's Draw sets and restores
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

// Fills a slider's labels with the numbers nFrom..nTo in steps of nStep, for the menu builder
int DH_AddNumbers(CDHSliderCtrl* pSlider, int nFrom, int nTo, int nStep)
{
	char szNum[100];
	for (int i = nFrom; i <= nTo; i += nStep)
	{
		sprintf(szNum, "%d", i);
		pSlider->AddItem(szNum);
	}
	return 0;
}

CDHSliderCtrl::CDHSliderCtrl(int x, int y, int w, int h, char* szText, int nValue, int nMin, int nMax, int nId, int nFont)
	: CDHCtrl(x, y, w, h, szText, nId, 0, nFont)
{
	m_nValue = nValue;
	m_nItems = 0;
	memset(m_aszItems, 0, sizeof(m_aszItems));
	m_nMin = nMin;
	m_nMax = nMax;
	m_bDragging = LTFALSE;
	m_n71c = 0;
}

void CDHSliderCtrl::AddItem(char* szText)
{
	if (m_nItems < DHSLIDER_MAX_ITEMS)
	{
		strcpy(m_aszItems[m_nItems], szText);
		m_nItems++;
	}
}

void CDHSliderCtrl::Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected)
{
	DH_BeginCtrlText(bSelected);
	// A grayed slider, dimmed: HUD Size in Auto
	if (m_dwFlags & DH_CTRL_GRAYED) g_pLTClient->SetOptimized2DColor(0x5a5a5a);
	float fMin = (float)m_nMin;
	int nPos = (int)(((float)m_nValue - fMin) / ((float)m_nMax - fMin) * 77.0f);
	intptr_t hSlider = DieHard_GetFontByName("slider");
	DieHard_DrawString(m_hFont, m_nX, m_nY, (intptr_t)m_szText, 0x80000000);
	DieHard_DrawString(m_hFont, m_nX + 240, m_nY, (intptr_t)m_aszItems[m_nValue], 0x80000000);
	DieHard_DrawStringSolid(hSlider, m_nX + 140, m_nY + 4, (intptr_t)"A");
	DieHard_DrawStringSolid(hSlider, m_nX + nPos + 140, m_nY - 3, (intptr_t)"B");
	DH_EndCtrlText();
}

void CDHSliderCtrl::SetFromMouse(int x, int y)
{
	int nMin = m_nMin;
	int nMax = m_nMax;
	float fFrac = (float)(x - m_nX - 143) / 77.0f;
	m_nValue = (int)(fFrac * (nMax - nMin) + nMin);
	if (m_nValue < nMin) m_nValue = nMin;
	if (m_nValue > nMax) m_nValue = nMax;
}

void CDHSliderCtrl::OnLeft(int nMenu)
{
	m_nValue--;
	if (m_nValue < m_nMin) m_nValue = m_nMin;
	CDHMenuMgr* pMenuMgr = &g_pInterfaceMgr->m_MenuMgr;
	pMenuMgr->HandleCommand(nMenu, m_nId, GetCommand());
}

void CDHSliderCtrl::OnRight(int nMenu)
{
	m_nValue++;
	if (m_nValue > m_nMax) m_nValue = m_nMax;
	CDHMenuMgr* pMenuMgr = &g_pInterfaceMgr->m_MenuMgr;
	pMenuMgr->HandleCommand(nMenu, m_nId, GetCommand());
}

void CDHSliderCtrl::OnMouseMove(int x, int y)
{
	if (m_bDragging) SetFromMouse(x, y);
}

void CDHSliderCtrl::OnLButtonUp(int x, int y)
{
	g_bDieHardMouseMenus = true;
	m_bDragging = LTFALSE;
	SetFromMouse(x, y);
}

void CDHSliderCtrl::OnLButtonDown(int x, int y)
{
	g_bDieHardMouseMenus = false;
	m_bDragging = LTTRUE;
	SetFromMouse(x, y);
}

void CDHSliderCtrl::OnLoseFocus()
{
	m_bDragging = LTFALSE;
}

void CDHSliderCtrl::SetMenu(int nMenu)
{
	CDHMenuMgr* pMenuMgr = &g_pInterfaceMgr->m_MenuMgr;
	pMenuMgr->HandleCommand(nMenu, m_nId, GetCommand());
}
