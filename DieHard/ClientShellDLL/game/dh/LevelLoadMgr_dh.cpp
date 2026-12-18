// Die Hard's loading screen manager, a bute manager over Attributes\levelloads.txt. The screen draws the
// background, the current screenshot, a bar scaled by the progress, the record's elements as far as the
// progress reaches, and a text line. The record named "endgame" draws nothing.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHArray.h"
#include "DHButeMgr.h"

// An int in retail that carries a pointer, so pointer sized here
#ifndef intptr_t
#include <stdint.h>
#endif

extern ILTClient* g_pLTClient;

// The shell glue the screen draws through
intptr_t	DieHard_GetSurface(intptr_t n);	// CInterfaceSurfMgr::GetSurface
void	DieHard_FreeSurfaceByName(intptr_t n);	// CInterfaceSurfMgr::FreeSurface(char*)
void	DieHard_DrawSurfaceCentred(intptr_t nId, int x, int y);
void	DieHard_ScaleSurfaceCentred(HSURFACE hSurf, int x, int y, int nWidth, int nHeight);
int		DieHard_DrawText(int nFont, int b, int c, intptr_t d);
#define DieHard_DrawText(nFont, x, y, szText)	DieHard_DrawText(nFont, x, y, (intptr_t)(szText))

extern int g_nDieHardMemoryLevel;				// surfaces are loaded at parse time while set, and per level only while clear

#include "LevelLoadMgr_dh.h"

CLevelLoadButeMgr*	g_pLevelLoadButeMgr;	// set by Init
CLevelLoadMgr*		g_pLevelLoadMgr;

CLevelLoadButeMgr::CLevelLoadButeMgr()
	: m_Graphics(0x40), m_Elements(0x40), m_LevelLoads(0x40)
{
	// The counts start at zero, because the shell's first BuildMenus reads m_nNumLevelLoads before
	// Init has parsed the table
	m_nNumLevelLoads = 0;
	m_nNumGraphics = 0;
	m_nNumElements = 0;
	m_bActive = LTFALSE;
}

LTBOOL CLevelLoadButeMgr::Init(const char* szAttributeFile)
{
	if (g_pLevelLoadButeMgr || !szAttributeFile) return LTFALSE;

	g_pLevelLoadButeMgr = this;
	if (!Parse(szAttributeFile)) return LTFALSE;

	LLELEMENT el;
	char szTag[32];
	char szKey[32];
	char szScreenshot[100];
	LEVELLOAD ll;

	m_szBackground = (char*)m_buteMgr.GetString("General", "background");
	m_vScreenshotPos = m_buteMgr.GetVector("General", "ScreenshotPos");
	m_vLoadbarPos = m_buteMgr.GetVector("General", "LoadbarPos");
	m_vLoadbarSize = m_buteMgr.GetVector("General", "LoadbarSize");

	if (g_nDieHardMemoryLevel)
	{
		DieHard_GetSurface((intptr_t)m_szBackground);
	}

	m_nNumGraphics = 0;
	while (1)
	{
		sprintf(szKey, "File%d", m_nNumGraphics);
		if (!m_buteMgr.Exist("Graphics", szKey)) break;

		szAttributeFile = m_buteMgr.GetString("Graphics", szKey);
		if (g_nDieHardMemoryLevel)
		{
			DieHard_GetSurface((intptr_t)szAttributeFile);
		}
		m_Graphics.Add((char*)szAttributeFile);
		m_nNumGraphics++;
	}

	m_nNumElements = 0;
	while (1)
	{
		sprintf(szKey, "el%d", m_nNumElements);
		if (!m_buteMgr.Exist("Elements", szKey)) break;

		LTVector vEl = m_buteMgr.GetVector("Elements", szKey);
		el.x = (int)vEl.x;
		el.y = (int)vEl.y;
		el.nGraphic = (int)vEl.z;
		m_Elements.Add(el);
		m_nNumElements++;
	}

	m_nNumLevelLoads = 0;
	while (1)
	{
		sprintf(szTag, "LevelLoad%d", m_nNumLevelLoads);
		if (!m_buteMgr.Exist(szTag)) break;

		ll.szName = (char*)m_buteMgr.GetString(szTag, "name");
		ll.nSize = m_buteMgr.GetInt(szTag, "size");
		ll.bStartsCine = m_buteMgr.GetInt(szTag, "starts_cine");
		m_buteMgr.GetIntList(szTag, "elements", ll.anElements, &ll.nNumElements, LL_MAX_ELEMENTS);
		ll.aszScreenshots[0] = (char*)m_buteMgr.GetString(szTag, "screenshot");

		for (ll.nNumScreenshots = 1; ll.nNumScreenshots < LL_MAX_SCREENSHOTS + 1; ll.nNumScreenshots++)
		{
			sprintf(szScreenshot, "screenshot%d", ll.nNumScreenshots + 1);
			ll.aszScreenshots[ll.nNumScreenshots] = (char*)m_buteMgr.GetString(szTag, szScreenshot);
			if (!ll.aszScreenshots[ll.nNumScreenshots]) break;
		}

		ll.szMusic = (char*)m_buteMgr.GetString(szTag, "music");
		ll.nStart = m_buteMgr.GetInt(szTag, "start");
		ll.nEnd = m_buteMgr.GetInt(szTag, "end");
		m_LevelLoads.Add(ll);
		m_nNumLevelLoads++;
	}

	m_buteMgr.Term();
	return LTTRUE;
}

LEVELLOAD* CLevelLoadButeMgr::GetLevelLoad(char* szName)
{
	for (int i = 0; i < m_LevelLoads.GetSize(); i++)
	{
		if (!_stricmp(m_LevelLoads[i].szName, szName))
		{
			return &m_LevelLoads[i];
		}
	}

	return &m_LevelLoads[0];
}

LEVELLOAD* CLevelLoadButeMgr::GetLevelLoad(int nIndex)
{
	if (nIndex >= 0 && nIndex < m_LevelLoads.GetSize())
	{
		return &m_LevelLoads[nIndex];
	}

	return &m_LevelLoads[0];
}

LLELEMENT* CLevelLoadButeMgr::GetElement(int nIndex)
{
	if (nIndex < 0 || nIndex >= m_Elements.GetSize()) return LTNULL;
	return &m_Elements[nIndex];
}

char** CLevelLoadButeMgr::GetGraphic(int nIndex)
{
	if (nIndex < 0 || nIndex >= m_Graphics.GetSize()) return LTNULL;
	return &m_Graphics[nIndex];
}

CLevelLoadMgr::CLevelLoadMgr()
{
	g_pLevelLoadMgr = this;
}

CLevelLoadMgr::~CLevelLoadMgr()
{
	g_pLevelLoadMgr = LTNULL;
}

LTBOOL CLevelLoadButeMgr::InitScreen()
{
	if (!Init("Attributes\\levelloads.txt")) return LTFALSE;

	m_bActive = LTFALSE;

	HLTCOLOR hColor = g_pLTClient->SetupColor1(1.0f, 1.0f, 1.0f, LTTRUE);
	m_hLoadBar = g_pLTClient->CreateSurface(2, 2);

	LTRect rcBar;
	rcBar.left = 0;
	rcBar.top = 0;
	rcBar.right = 2;
	rcBar.bottom = 2;
	g_pLTClient->FillRect(m_hLoadBar, &rcBar, (HLTCOLOR)0xff4040);
	g_pLTClient->OptimizeSurface(m_hLoadBar, hColor);

	return LTTRUE;
}

LTBOOL CLevelLoadButeMgr::TermScreen()
{
	g_pLTClient->DeleteSurface(m_hLoadBar);
	return LTTRUE;
}

void CLevelLoadButeMgr::LoadGraphic(int nElement)
{
	LLELEMENT* pEl = GetElement(nElement);
	if (!pEl) return;

	char** pszGraphic = GetGraphic(pEl->nGraphic);
	if (!pszGraphic) return;

	DieHard_GetSurface((intptr_t)*pszGraphic);
}

void CLevelLoadButeMgr::FreeGraphic(int nElement)
{
	LLELEMENT* pEl = GetElement(nElement);
	if (!pEl) return;

	char** pszGraphic = GetGraphic(pEl->nGraphic);
	if (!pszGraphic) return;

	DieHard_FreeSurfaceByName((intptr_t)*pszGraphic);
}

void CLevelLoadButeMgr::LoadSurfaces()
{
	if (g_nDieHardMemoryLevel) return;

	DieHard_GetSurface((intptr_t)m_szBackground);

	for (int i = 0; i < LL_MAX_SCREENSHOTS; i++)
	{
		if (!m_pCurrent->aszScreenshots[i]) break;
		DieHard_GetSurface((intptr_t)m_pCurrent->aszScreenshots[i]);
	}

	LoadGraphic(m_pCurrent->nStart);
	LoadGraphic(m_pCurrent->nEnd);

	int nCount = m_pCurrent->nNumElements;
	int nShown = (int)((m_fProgress + 0.1f) * nCount);
	if (nShown > nCount) nShown = nCount;

	for (int j = nShown - 1; j >= 0; j--)
	{
		LoadGraphic(m_pCurrent->anElements[j]);
	}
}

void CLevelLoadButeMgr::FreeSurfaces()
{
	if (g_nDieHardMemoryLevel) return;

	DieHard_FreeSurfaceByName((intptr_t)m_szBackground);

	for (int i = 0; i < LL_MAX_SCREENSHOTS; i++)
	{
		if (!m_pCurrent->aszScreenshots[i]) break;
		DieHard_FreeSurfaceByName((intptr_t)m_pCurrent->aszScreenshots[i]);
	}

	FreeGraphic(m_pCurrent->nStart);
	FreeGraphic(m_pCurrent->nEnd);

	int nCount = m_pCurrent->nNumElements;
	int nShown = (int)((m_fProgress + 0.1f) * nCount);
	if (nShown > nCount) nShown = nCount;

	for (int j = nShown - 1; j >= 0; j--)
	{
		FreeGraphic(m_pCurrent->anElements[j]);
	}
}

LTBOOL CLevelLoadButeMgr::Start(char* szLevel)
{
	m_pCurrent = GetLevelLoad(szLevel);
	m_dwFlags &= ~1;
	LoadSurfaces();

	m_nProgress = 0;
	m_fProgress = 0.0f;
	m_bActive = LTTRUE;
	m_dwFlags = 1;

	g_pLTClient->SetLoadProgress(2, 0);

	m_szText[0] = '\0';
	m_nScreenshot = 0;
	m_fScreenshotStep = 1.0f / (float)m_pCurrent->nNumScreenshots;

	// Jupiter's engine does not draw the screen from its first file open, so it is drawn here
	g_pLTClient->DHPort_LoadScreenStarted();

	return LTTRUE;
}

void CLevelLoadButeMgr::SetProgress(int nProgress)
{
	if (nProgress == -1)
	{
		if (m_bActive)
		{
			m_dwFlags |= 1;
			m_bActive = LTFALSE;
			FreeSurfaces();
		}
	}
	else if (m_nProgress != nProgress)
	{
		m_dwFlags |= 1;
		m_nProgress = nProgress;
		m_fProgress = (float)nProgress / m_pCurrent->nSize + 0.005f;
		if (m_fProgress > 1.0f)
		{
			m_fProgress = 1.0f;
		}
	}
}

void CLevelLoadButeMgr::SetText(char* szText)
{
	strcpy(m_szText, szText);
}

LTBOOL CLevelLoadButeMgr::IsActive()
{
	return m_bActive;
}

void CLevelLoadButeMgr::DrawElement(int nElement)
{
	LLELEMENT* pEl = GetElement(nElement);
	if (!pEl) return;

	if (pEl->nGraphic == 0)
	{
		if (m_dwFlags & 2) return;
		m_dwFlags |= 2;
	}

	char** pszGraphic = GetGraphic(pEl->nGraphic);
	if (!pszGraphic) return;

	DieHard_DrawSurfaceCentred((intptr_t)*pszGraphic, pEl->x, pEl->y);
}

void CLevelLoadButeMgr::Draw()
{
	if (!(m_dwFlags & 1)) return;

	g_pLTClient->SetOptimized2DColor((HLTCOLOR)0xffffff);
	if (!_stricmp(m_pCurrent->szName, "endgame")) return;

	g_pLTClient->SetLoadProgress(3, 0);

	// The screen's 640x480 frame scales about the screen's center, as the menu's does.
	// The text below stays where it was.
	{
	uint32 nScreenWidth = 0, nScreenHeight = 0;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &nScreenWidth, &nScreenHeight);
	CDHHudDrawScale loadScale(DH_GetMenuScale(), (int)nScreenWidth / 2, (int)nScreenHeight / 2);

	DieHard_DrawSurfaceCentred((intptr_t)m_szBackground, 0, 0);
	DieHard_DrawSurfaceCentred((intptr_t)m_pCurrent->aszScreenshots[m_nScreenshot],
		(int)m_vScreenshotPos.x, (int)m_vScreenshotPos.y);
	DieHard_ScaleSurfaceCentred(m_hLoadBar, (int)m_vLoadbarPos.x, (int)m_vLoadbarPos.y,
		(int)(m_vLoadbarSize.x * m_fProgress), (int)m_vLoadbarSize.y);

	DrawElement(m_pCurrent->nStart);
	DrawElement(m_pCurrent->nEnd);

	int nCount = m_pCurrent->nNumElements;
	int nShown = (int)((m_fProgress + 0.1f) * nCount);
	if (nShown > nCount) nShown = nCount;

	m_dwFlags &= ~2;
	for (int j = nShown - 1; j >= 0; j--)
	{
		DrawElement(m_pCurrent->anElements[j]);
	}
	}

	if (m_szText[0])
	{
		DieHard_DrawText(1, 2, 2, m_szText);
	}

	if ((float)(m_nScreenshot + 1) * m_fScreenshotStep < m_fProgress)
	{
		m_nScreenshot++;
		if (m_nScreenshot >= m_pCurrent->nNumScreenshots)
		{
			m_nScreenshot = m_pCurrent->nNumScreenshots - 1;
		}
	}

	g_pLTClient->SetLoadProgress(4, 0);
}

