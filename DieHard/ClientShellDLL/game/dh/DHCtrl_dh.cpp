// Die Hard's menu control base class. NOLF has no such unit.

#include <windows.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHCtrl.h"

intptr_t DieHard_GetFont(int nFont);

CDHCtrl::~CDHCtrl()
{
}

CDHCtrl::CDHCtrl(int x, int y, int w, int h, char* szText, int nId, int nCommand, int nFont)
{
	m_nX = x;
	m_nY = y;
	m_nWidth = w;
	m_nHeight = h;
	strcpy(m_szText, szText);
	m_bCaptured = LTFALSE;
	m_nId = nId;
	m_nCommand = nCommand;
	m_hFont = DieHard_GetFont(nFont);
	m_dwFlags = 0;
}

void CDHCtrl::SetRect(int x, int y, int w, int h)
{
	m_nX = x;
	m_nY = y;
	m_nWidth = w;
	m_nHeight = h;
}

void CDHCtrl::GetRect(int* px, int* py, int* pw, int* ph)
{
	*px = m_nX;
	*py = m_nY;
	*pw = m_nWidth;
	*ph = m_nHeight;
}

LTBOOL CDHCtrl::HitTest(int x, int y)
{
	if (x > m_nX && x < m_nX + m_nWidth && y > m_nY && y < m_nY + m_nHeight)
	{
		return LTTRUE;
	}
	return LTFALSE;
}

int CDHCtrl::GetId()
{
	return m_nId;
}

intptr_t CDHCtrl::GetCommand()
{
	return m_nCommand;
}

void CDHCtrl::SetCommand(intptr_t nCommand)
{
	m_nCommand = nCommand;
}

void CDHCtrl::OnKeyDown(int nKey, int nRep) {}
void CDHCtrl::OnLButtonUp(int x, int y) {}
void CDHCtrl::OnLButtonDown(int x, int y) {}
void CDHCtrl::V20(int a, int b) {}
void CDHCtrl::V24(int a, int b) {}
void CDHCtrl::V28(int a, int b) {}
void CDHCtrl::V2c(int a, int b) {}
void CDHCtrl::OnMouseMove(int x, int y) {}

LTBOOL CDHCtrl::IsCaptured()
{
	return m_bCaptured;
}

void CDHCtrl::SetMenu(int nMenu) {}
void CDHCtrl::OnLeft(int nMenu) {}
void CDHCtrl::OnRight(int nMenu) {}

void CDHCtrl::OnLoseFocus() {}
void CDHCtrl::OnGetFocus() {}
