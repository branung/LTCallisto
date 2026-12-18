// Die Hard's menu class: a list of controls laid out in columns, two tables of decorative surfaces,
// and keyboard and mouse selection. NOLF has no such unit.

#include <windows.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHMenu.h"

extern ILTClient* g_pLTClient;

// The flag bits that keep a control from being selected: 1, hidden, in retail.
// A grayed control is drawn but passed over.
#define DH_CTRL_UNSELECTABLE	(1 | DH_CTRL_GRAYED)

// The interface manager pieces the menu draws through
class CDHFont;
#include "DHFont.h"

#include "InterfaceMgr_dh.h"

#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

// The settings, which the menu tells with 1 when a control takes the input and 0 when it lets it go
#include "GameSettings_dh.h"
extern CDHGameSettings g_DHGameSettings;

extern bool g_bDieHardMouseMenus;	// The mouse picks controls while set

// The control the selection walk is on, a global in retail
CDHCtrl* g_pDieHardMenuCtrl;

CDHMenu::CDHMenu()
{
	m_b1dc = 1;
	m_b1e0 = 1;

	int i;
	for (i = 0; i < DHMENU_MAX_IMAGES; i++)
	{
		m_aImages[i].nSurface = -1;
	}
	for (i = 0; i < DHMENU_MAX_IMAGES; i++)
	{
		m_aCtrlImages[i].nSurface = -1;
	}
	for (i = 0; i < DHMENU_MAX_INTS; i++)
	{
		m_anInts[i] = -1;
	}
	m_nInts = 0;
}

CDHMenu::~CDHMenu()
{
	Term();
}

void CDHMenu::SetCurPos(int x, int y)
{
	m_nCurX = x;
	m_nCurY = y;
}

void CDHMenu::SetPos(int x, int y)
{
	m_nCurX = 0;
	m_nCurY = 0;
	m_nX = x;
	m_nY = y;
}

int CDHMenu::Reset(int x, int y)
{
	Term();
	m_nX = x;
	m_nY = y;
	return Init(x, y, m_szName, m_nId, 2);
}

int CDHMenu::Init(int x, int y, char* szName, int nId, int nStyle)
{
	m_nId = nId;
	strcpy(m_szName, szName);
	m_nX = x;
	m_nY = y;
	m_pSelected = LTNULL;
	m_pClicked = LTNULL;
	m_nCurX = 0;
	m_nCurY = 0;
	m_nFont = 200;
	m_nSize = 10;
	m_nSpacing = 20;

	if (nId > 2 && szName)
	{
		if (AddCtrl(new CDHCtrlText(m_nX, m_nY, m_nFont, 10, szName, -1, nStyle)))
		{
			return 1;
		}
	}

	m_nSpacing = 0;
	m_nTopY = m_nCurY;
	m_nCurX = 0;
	m_pCaptured = LTNULL;
	m_n1d8 = 1;
	m_nInts = 0;
	return 0;
}

int CDHMenu::GetEscapeBack()
{
	return m_n1d8;
}

int CDHMenu::SetEscapeBack(int n)
{
	m_n1d8 = n;
	return 0;
}

int CDHMenu::SetSize(int n)
{
	m_nSize = n;
	return 0;
}

int CDHMenu::SetFont(int n)
{
	m_nFont = n;
	return 0;
}

void CDHMenu::Term()
{
	for (int i = 0; i < m_Ctrls.GetSize(); i++)
	{
		delete m_Ctrls[i];
	}
	m_Ctrls.SetSize(0);

	ClearImages();
}

void CDHMenu::Draw(ILTClient* pLTClient, intptr_t nArg)
{
	CInterfaceMgr* pIM = &g_pGameClientShell->m_InterfaceMgr;
	g_pLTClient->SetOptimized2DColor((HLTCOLOR)0xffffff);

	int i;
	for (i = 0; i < DHMENU_MAX_IMAGES; i++)
	{
		if (m_aImages[i].nSurface != -1)
		{
			intptr_t hSurf = pIM->m_FontMgr.GetFontArg(m_aImages[i].nSurface);
			pIM->DrawStringSolid(hSurf, m_aImages[i].x, m_aImages[i].y, (char*)"A");
		}
	}

	for (i = 0; i < DHMENU_MAX_IMAGES; i++)
	{
		if (m_aCtrlImages[i].nSurface == -1) continue;

		CDHCtrl* pCtrl = m_aCtrlImages[i].pCtrl;
		if (pCtrl && (pCtrl->m_dwFlags & 1)) continue;

		LTBOOL bSel = m_pSelected ? (m_pSelected == pCtrl) : LTFALSE;
		if (bSel)
		{
			g_pLTClient->SetOptimized2DColor((HLTCOLOR)0xfff6);
		}
		else
		{
			g_pLTClient->SetOptimized2DColor((HLTCOLOR)0x302e);
		}
		g_pLTClient->SetOptimized2DBlend((LTSurfaceBlend)2);

		intptr_t hSurf = pIM->m_FontMgr.GetFontArg(m_aCtrlImages[i].nSurface);
		pIM->DrawString(hSurf, m_aCtrlImages[i].x, m_aCtrlImages[i].y, (char*)"A", 0);

		g_pLTClient->SetOptimized2DColor((HLTCOLOR)0xffffff);
		g_pLTClient->SetOptimized2DBlend((LTSurfaceBlend)0);
	}

	for (i = 0; i < m_Ctrls.GetSize(); i++)
	{
		if (!(m_Ctrls[i]->m_dwFlags & 1))
		{
			m_Ctrls[i]->Draw(pLTClient, nArg, m_Ctrls[i] == m_pSelected);
		}
	}

	g_pLTClient->EndOptimized2D();
}

CDHCtrl* CDHMenu::FindCtrl(int nId)
{
	for (int i = 0; i < m_Ctrls.GetSize(); i++)
	{
		if (m_Ctrls[i]->GetId() == nId)
		{
			return m_Ctrls[i];
		}
	}

	return LTNULL;
}

int CDHMenu::AddCtrl(CDHCtrl* pCtrl)
{
	int x, y, w, h;
	pCtrl->GetRect(&x, &y, &w, &h);
	x += m_nCurX;
	y += m_nCurY;
	pCtrl->SetRect(x, y, w, h);

	pCtrl->m_nIndex = m_Ctrls.GetSize();
	m_Ctrls.Add(pCtrl);
	m_nCurY += m_nSpacing + h;

	uint32 nScreenWidth, nScreenHeight;
	DieHard_GetScreenDims(&nScreenWidth, &nScreenHeight);

	if (m_nCurY >= 450)
	{
		m_nCurY = m_nTopY;
		if (m_nId >= 0x16)
		{
			m_nCurX += 325;
		}
		else
		{
			m_nCurX += 125;
		}
	}

	return 0;
}

int CDHMenu::AddText(char* szText, int nId, int nStyle)
{
	return AddCtrl(new CDHCtrlText(m_nX, m_nY, m_nFont, m_nSize, szText, nId, nStyle));
}

int CDHMenu::AddOnOff(char* szText, int nId, int a3, int a4)
{
	return AddCtrl(new CDHOnOffCtrl(m_nX, m_nY, m_nFont, m_nSize, szText, nId,
		(intptr_t)g_pLocaleMgr->m_szYes, (intptr_t)g_pLocaleMgr->m_szNo, a3, a4));	// The layout record's fields have the owner's pointer type
}

int CDHMenu::AddBinding(char* szText, int nId, int a3)
{
	return AddCtrl(new CDHBindingCtrl(m_nX, m_nY, m_nFont, m_nSize, szText, nId, a3));
}

int CDHMenu::AddCycle(char* szText, int nId, int a3, int a4)
{
	return AddCtrl(new CDHCycleCtrl(m_nX, m_nY, m_nFont, m_nSize, szText, nId, a3, a4));
}

int CDHMenu::AddSlider(char* szText, int nId, int a3, int a4, int a5, int a6)
{
	return AddCtrl(new CDHSliderCtrl(m_nX, m_nY, m_nFont, m_nSize, szText, nId, a3, a4, a5, a6));
}

int CDHMenu::AddEdit(char* szText, intptr_t nId, int a3, int a4)
{
	return AddCtrl(new CDHEditCtrl(m_nX, m_nY, m_nFont, m_nSize, szText, nId, a3, a4));
}

void CDHMenu::AddImage(int nSurface, int x, int y)
{
	for (int i = 0; i < DHMENU_MAX_IMAGES; i++)
	{
		if (m_aImages[i].nSurface == -1)
		{
			m_aImages[i].nSurface = nSurface;
			m_aImages[i].x = x;
			m_aImages[i].y = y;
			return;
		}
	}
}

void CDHMenu::AddCtrlImage(int nSurface, int x, int y, int nCtrlId)
{
	for (int i = 0; i < DHMENU_MAX_IMAGES; i++)
	{
		if (m_aCtrlImages[i].nSurface == -1)
		{
			m_aCtrlImages[i].nSurface = nSurface;
			m_aCtrlImages[i].x = x;
			m_aCtrlImages[i].y = y;
			m_aCtrlImages[i].pCtrl = FindCtrl(nCtrlId);
			return;
		}
	}
}

void CDHMenu::AddInt(int n)
{
	if (m_nInts < DHMENU_MAX_INTS)
	{
		m_anInts[m_nInts] = n;
		m_nInts++;
	}
}

void CDHMenu::ClearImages()
{
	int i;
	for (i = 0; i < DHMENU_MAX_IMAGES; i++)
	{
		m_aImages[i].nSurface = -1;
	}
	for (i = 0; i < DHMENU_MAX_IMAGES; i++)
	{
		m_aCtrlImages[i].nSurface = -1;
	}
	m_nInts = 0;
}

CDHCtrl* CDHMenu::GetLastCtrl()
{
	return m_Ctrls[m_Ctrls.GetSize() - 1];
}

void CDHMenu::SetSelected(CDHCtrl* pCtrl)
{
	if (pCtrl && pCtrl->GetId() != -1 && !(pCtrl->m_dwFlags & DH_CTRL_UNSELECTABLE))
	{
		m_pSelected = pCtrl;
	}
	else
	{
		m_pSelected = LTNULL;
	}
}

void CDHMenu::SelectNext()
{
	int nCount = m_Ctrls.GetSize();
	if (nCount < 1) return;

	if (nCount < 2)
	{
		SetSelected(m_Ctrls[0]);
		return;
	}

	int nCur = 0;
	if (m_pSelected)
	{
		for (int i = 1; i < nCount; i++)
		{
			if (m_Ctrls[i] == m_pSelected)
			{
				nCur = i;
			}
		}
	}

	int nStart = nCur;
	while (1)
	{
		nCur++;
		if (nCur >= nCount) nCur = 0;

		g_pDieHardMenuCtrl = m_Ctrls[nCur];
		if (nCur == nStart) break;
		if (g_pDieHardMenuCtrl->m_dwFlags & DH_CTRL_UNSELECTABLE) continue;
		if (g_pDieHardMenuCtrl->GetId() == -1) continue;
		break;
	}

	SetSelected(g_pDieHardMenuCtrl);
}

void CDHMenu::SelectPrev()
{
	int nCount = m_Ctrls.GetSize();
	if (nCount < 1) return;

	if (nCount < 2)
	{
		SetSelected(m_Ctrls[0]);
		return;
	}

	int nLast = nCount - 1;
	int nCur = nLast;
	if (m_pSelected)
	{
		for (int i = 1; i < nCount; i++)
		{
			if (m_Ctrls[i] == m_pSelected)
			{
				nCur = i;
			}
		}
	}

	int nStart = nCur;
	while (1)
	{
		nCur--;
		if (nCur < 0) nCur = nLast;

		g_pDieHardMenuCtrl = m_Ctrls[nCur];
		if (nCur == nStart) break;
		if (g_pDieHardMenuCtrl->m_dwFlags & DH_CTRL_UNSELECTABLE) continue;
		if (g_pDieHardMenuCtrl->GetId() == -1) continue;
		break;
	}

	SetSelected(g_pDieHardMenuCtrl);
}

void CDHMenu::OnKeyDown(int nKey, int nRep)
{
	if (m_pCaptured)
	{
		m_pCaptured->OnKeyDown(nKey, nRep);
		if (!m_pCaptured->IsCaptured())
		{
			m_pCaptured = LTNULL;
			g_DHGameSettings.SetCapturing(0);
		}
		return;
	}

	if (m_pSelected)
	{
		m_pSelected->OnKeyDown(nKey, nRep);
		if (m_pSelected->IsCaptured())
		{
			m_pCaptured = m_pSelected;
			g_DHGameSettings.SetCapturing(1);
		}
		else
		{
			g_DHGameSettings.SetCapturing(0);
			m_pCaptured = LTNULL;
		}
	}

	switch ((char)nKey)
	{
		case VK_RETURN:
			m_pClicked = m_pSelected;
			break;

		case VK_LEFT:
			if (m_pSelected) m_pSelected->OnLeft(m_nId);
			break;

		case VK_UP:
			SelectPrev();
			break;

		case VK_RIGHT:
			if (m_pSelected) m_pSelected->OnRight(m_nId);
			break;

		case VK_DOWN:
			SelectNext();
			break;
	}
}

void CDHMenu::OnLButtonUp(int x, int y)
{
	if (m_pCaptured)
	{
		m_pCaptured->OnLButtonDown(x, y);
		return;
	}

	CDHCtrl* pCtrl = GetCtrlAt(x, y);
	if (m_pSelected)
	{
		m_pSelected->OnLButtonUp(x, y);
	}

	if (m_pClicked != pCtrl)
	{
		m_pClicked = LTNULL;
		return;
	}

	if (pCtrl && pCtrl->IsCaptured())
	{
		m_pCaptured = pCtrl;
		g_DHGameSettings.SetCapturing(1);
	}
	else
	{
		g_DHGameSettings.SetCapturing(0);
		m_pCaptured = LTNULL;
	}
}

void CDHMenu::OnLButtonDown(int x, int y)
{
	if (m_pCaptured)
	{
		m_pCaptured->OnLButtonDown(x, y);
		return;
	}

	if (m_pSelected)
	{
		m_pSelected->OnLButtonDown(x, y);
	}
	m_pClicked = GetCtrlAt(x, y);
}

CDHCtrl* CDHMenu::GetCtrlAt(int x, int y)
{
	if (!g_bDieHardMouseMenus) return m_pSelected;

	for (int i = 0; i < m_Ctrls.GetSize(); i++)
	{
		if (m_Ctrls[i]->m_dwFlags & DH_CTRL_UNSELECTABLE) continue;
		if (m_Ctrls[i]->HitTest(x, y))
		{
			return m_Ctrls[i];
		}
	}

	return LTNULL;
}

void CDHMenu::OnMouseMove(int x, int y)
{
	if (!g_bDieHardMouseMenus)
	{
		if (m_pSelected) m_pSelected->OnMouseMove(x, y);
		return;
	}
	else if (m_pCaptured)
	{
		m_pCaptured->OnMouseMove(x, y);
	}
	else
	{
		CDHCtrl* pCtrl = GetCtrlAt(x, y);
		if (pCtrl == m_pSelected)
		{
			if (m_pSelected) m_pSelected->OnMouseMove(x, y);
		}
		else
		{
			if (m_pSelected) m_pSelected->OnLoseFocus();
			SetSelected(pCtrl);
			if (m_pSelected) m_pSelected->OnGetFocus();
		}
	}
}

void CDHMenu::SetMenuAll()
{
	for (int i = 0; i < m_Ctrls.GetSize(); i++)
	{
		m_Ctrls[i]->SetMenu(m_nId);
	}
}

int CDHMenu::GetId()
{
	return m_nId;
}

CDHCtrl* CDHMenu::GetClicked()
{
	return m_pClicked;
}

int CDHMenu::GetClickedId()
{
	int nId = -1;
	if (m_pClicked) nId = m_pClicked->GetId();
	return nId;
}

intptr_t CDHMenu::GetClickedCommand()
{
	if (m_pClicked) return m_pClicked->GetCommand();
	return 0;
}

// ----------------------------------------------------------------------- //
// The unit's globals
bool	g_bDieHardMouseMenus = true;
float	g_fDieHardMenuToggleTime = -1.0f;
