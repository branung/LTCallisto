// Die Hard's bitmap font manager: a bute manager over the [Font<n>] records, which the interface manager
// owns and the controls reach by name through DieHard_GetFontByName. NOLF has no such unit.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHFont.h"

extern int g_nDieHardMemoryLevel;

// CGameButeMgr's constructor, out of line in the client; the level load manager's constructor calls it too
CGameButeMgr::CGameButeMgr()
{
	m_buteMgr.Init(GBM_DisplayError);
	m_pCryptKey = LTNULL;
	m_bInRezFile = LTTRUE;
}

CDHFontMgr* g_pDieHardFontMgr;	// Set by Init

CDHFontMgr::CDHFontMgr()
{
	m_FontList.Init(LTTRUE);
}

CDHFontMgr::~CDHFontMgr()
{
	m_FontList.Clear();
	g_pDieHardFontMgr = LTNULL;
}

void CDHFontMgr::Term()
{
	m_FontList.Clear();
	g_pDieHardFontMgr = LTNULL;
}

LTBOOL CDHFontMgr::Init(const char* szAttributeFile)
{
	if (g_pDieHardFontMgr || !szAttributeFile) return LTFALSE;

	g_pDieHardFontMgr = this;
	if (!Parse(szAttributeFile)) return LTFALSE;

	char szTag[100];
	int i = 0;
	while (1)
	{
		sprintf(szTag, "%s%d", "Font", i);
		if (!m_buteMgr.Exist(szTag)) break;

		CDHFont* pFont = new CDHFont;
		if (pFont && pFont->Init(&m_buteMgr, szTag, i))
		{
			m_FontList.AddTail(pFont);
		}
		i++;
	}

	m_buteMgr.Term();

	if (g_nDieHardMemoryLevel > 0)
	{
		LoadSurfaces(true);
	}

	return LTFALSE;
}

CDHFont* CDHFontMgr::GetFont(char* szName)
{
	CDHFont** pCur = m_FontList.GetItem(TLIT_FIRST);
	while (pCur)
	{
		if (*pCur && !strcmp((*pCur)->m_szName, szName))
		{
			return *pCur;
		}
		pCur = m_FontList.GetItem(TLIT_NEXT);
	}
	return LTNULL;
}

// DHMenuMgr_dh.cpp calls it as GetFontArg
CDHFont* CDHFontMgr::GetFont(int nId)
{
	CDHFont** pCur = m_FontList.GetItem(TLIT_FIRST);
	while (pCur)
	{
		if (*pCur && (*pCur)->m_nId == nId)
		{
			return *pCur;
		}
		pCur = m_FontList.GetItem(TLIT_NEXT);
	}
	return LTNULL;
}

void CDHFontMgr::LoadSurfaces(bool bAll)
{
	for (CDHFont** pCur = m_FontList.GetItem(TLIT_FIRST); pCur; pCur = m_FontList.GetItem(TLIT_NEXT))
	{
		CDHFont* pFont = *pCur;
		if (pFont && (pFont->m_bAlwaysInMem || bAll))
		{
			pFont->LoadSurfaces();
		}
	}
}

void CDHFontMgr::FreeSurfaces(bool bAll)
{
	for (CDHFont** pCur = m_FontList.GetItem(TLIT_FIRST); pCur; pCur = m_FontList.GetItem(TLIT_NEXT))
	{
		CDHFont* pFont = *pCur;
		if (pFont && (!pFont->m_bAlwaysInMem || bAll))
		{
			pFont->FreeSurfaces();
		}
	}
}
