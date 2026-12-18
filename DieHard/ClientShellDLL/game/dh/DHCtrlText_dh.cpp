// Die Hard's menu text item: a menu's title and its plain entries, which play
// Interface\sound\focus_button.wav when they gain the selection. NOLF has no such unit.

#include <windows.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHCtrl.h"

extern ILTClient* g_pLTClient;

int		DieHard_DrawString(intptr_t a, int b, int c, intptr_t d, int e);
void	DieHard_PlayInterfaceSound(char* pName);

// Every text item's constructor copies the sound's name here
char g_szDieHardFocusSound[100];

CDHCtrlText::CDHCtrlText(int x, int y, int w, int h, char* szText, int nCommand, int nFont)
	: CDHCtrl(x, y, w, h, szText, nCommand, 0, nFont)
{
	m_bFocused = LTFALSE;
	m_nTextCommand = nCommand;
	strcpy(g_szDieHardFocusSound, "Interface\\sound\\focus_button.wav");
}

void CDHCtrlText::Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected)
{
	if (m_nTextCommand != -1)
	{
		if (bSelected)
		{
			g_pLTClient->SetOptimized2DColor(0xff4040);
			g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
			if (!m_bFocused)
			{
				DieHard_PlayInterfaceSound(g_szDieHardFocusSound);
				m_bFocused = LTTRUE;
			}
		}
		else
		{
			g_pLTClient->SetOptimized2DColor(0xfff6);
			g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
			m_bFocused = LTFALSE;
		}
	}
	else
	{
		g_pLTClient->SetOptimized2DColor(0xfff6);
		g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	}

	DieHard_DrawString(m_hFont, m_nX, m_nY, (intptr_t)m_szText, 0x80000000);
	g_pLTClient->SetOptimized2DColor(0xffffff);
	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ALPHA);
}
