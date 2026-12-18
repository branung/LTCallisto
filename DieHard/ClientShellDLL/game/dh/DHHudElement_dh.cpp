// The credits' text parser and the HUD's sliding surface element, neither of which NOLF has

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHArray.h"
#include "DHCtrl.h"
#include "DHButeMgr.h"

extern ILTClient* g_pLTClient;

// The text helpers the parser calls (Footsteps_dh.cpp)
int		DH_ReadTextLine(char** ppData, char* szOut, int* pnLeft, int* pnLines);
int		DH_ParseInt(char* szText, int* pnOut);	// Atoi, answers TRUE
int		DH_ParseVector(char* szText, LTVector* pvOut);

// ----------------------------------------------------------------------- //
//	The credits' text (Credits_dh.cpp's class)
// ----------------------------------------------------------------------- //

struct DHCREDITLINE
{
	char*		szText;
	DHCOLOR3	color;
	int			nFont;
	LTBOOL		bLast;
};

#include "Credits_dh.h"

// The credits file's lines: <FONT n>, <COLOR r g b> and <LAST n> tags set the font,
// color and stop flag of the line they open and of every line after it. The text goes
// through the bute manager's string pool, so it lives as long as the module.
void CDHCredits::Parse(char* pBuf, int nLen)
{
	char* pData = pBuf;
	int nLeft = nLen;
	int nLines = 0;
	uint8 r = 0xff, g = 0xff, b = 0xff;
	int nFont = 0;
	LTBOOL bLast = LTFALSE;
	char szLine[1000];

	m_Lines.m_nSize = 0;

	do
	{
		if (!DH_ReadTextLine(&pData, szLine, &nLeft, &nLines) || nLeft <= 0) break;

		char* pText = szLine;
		char* pTag;
		char* pEnd;

		if ((pTag = strstr(szLine, "<FONT")) != NULL)
		{
			if ((pEnd = strchr(pTag, '>')) != NULL) *pEnd = 0;
			nFont = (int)atof(pTag + 6);
			pText = pEnd + 1;
		}

		if ((pTag = strstr(pText, "<COLOR")) != NULL)
		{
			if ((pEnd = strchr(pTag, '>')) != NULL) *pEnd = 0;
			LTVector vColor;
			DH_ParseVector(pTag + 7, &vColor);
			r = (uint8)vColor.x;
			g = (uint8)vColor.y;
			b = (uint8)vColor.z;
			pText = pEnd + 1;
		}

		if ((pTag = strstr(pText, "<LAST")) != NULL)
		{
			if ((pEnd = strchr(pTag, '>')) != NULL) *pEnd = 0;
			int n;
			DH_ParseInt(pTag + 6, &n);
			bLast = n;
			pText = pEnd + 1;
		}

		DHCREDITLINE line;
		line.szText = (char*)g_ButeMgrStrings.Add(pText);
		line.nFont = nFont;
		line.color.r = r;
		line.color.g = g;
		line.color.b = b;
		line.bLast = bLast;
		m_Lines.Add(line);
	}
	while (nLeft > 0);
}

// ----------------------------------------------------------------------- //
//	The HUD element (DHHud_dh.cpp's class)
// ----------------------------------------------------------------------- //

#include "DHHudElement_dh.h"

CDHHudElement::CDHHudElement()
{
	Reset(LTFALSE);
}

// The home position is left as it was
void CDHHudElement::Reset(LTBOOL bFree)
{
	if (bFree && m_hSurface)
	{
		g_pLTClient->DeleteSurface(m_hSurface);
	}

	m_hSurface		= LTNULL;
	m_nX			= 0;
	m_nY			= 0;
	m_nTargetX		= 0;
	m_nTargetY		= 0;
	m_nWidth		= 0;
	m_nHeight		= 0;
	m_dwTransColor	= 0;
	m_bVisible		= LTTRUE;
	m_fSpeed		= 10.0f;
}

// A bitmap, or a blank surface of the size given; the size is also where it starts and its home.
// TRUE on failure, as the interface's other Inits.
LTBOOL CDHHudElement::Init(char* szFile, int nWidth, int nHeight)
{
	Reset(LTTRUE);

	if (szFile)
	{
		m_hSurface = g_pLTClient->CreateSurfaceFromBitmap(szFile);
	}
	else
	{
		if (nWidth <= 0 || nHeight <= 0) return LTTRUE;
		m_hSurface = g_pLTClient->CreateSurface(nWidth, nHeight);
	}

	if (!m_hSurface) return LTTRUE;

	m_nX = nWidth;
	m_nHomeX = nWidth;
	m_nY = nHeight;
	m_nHomeY = nHeight;
	m_dwTransColor = 0x80000000;

	g_pLTClient->GetSurfaceDims(m_hSurface, (uint32*)&m_nWidth, (uint32*)&m_nHeight);
	g_pLTClient->OptimizeSurface(m_hSurface, m_dwTransColor);

	return LTFALSE;
}

// Steps the position towards the target by fStep units on each axis
LTBOOL CDHHudElement::Update(HSURFACE hDest, LTRect* pSrc, float fStep)
{
	if (m_nX != m_nTargetX)
	{
		if (m_nX > m_nTargetX)
		{
			m_nX -= (int)fStep;
			if (m_nX < m_nTargetX) m_nX = m_nTargetX;
		}
		else
		{
			m_nX += (int)fStep;
			if (m_nX > m_nTargetX) m_nX = m_nTargetX;
		}
	}

	if (m_nY != m_nTargetY)
	{
		if (m_nY > m_nTargetY)
		{
			m_nY -= (int)fStep;
			if (m_nY < m_nTargetY) m_nY = m_nTargetY;
		}
		else
		{
			m_nY += (int)fStep;
			if (m_nY > m_nTargetY) m_nY = m_nTargetY;
		}
	}

	return LTFALSE;
}

void CDHHudElement::Draw(HSURFACE hDest, LTRect* pSrc)
{
	Update(hDest, pSrc, (g_pLTClient->GetFrameTime() * 60.0f) * m_fSpeed);

	if (m_bVisible == LTTRUE && m_hSurface)
	{
		// HUD scaling: at scale 1 this is retail's call below
		DH_HudBlit(hDest, m_hSurface, pSrc, m_nX, m_nY, m_dwTransColor);
	}
}

void CDHHudElement::SetPos(int x, int y)
{
	m_nTargetX = x;
	m_nX = x;
	m_nTargetY = y;
	m_nY = y;
}

void CDHHudElement::SetHome(int x, int y, LTBOOL bNow)
{
	if (bNow)
	{
		m_nX = x;
		m_nY = y;
		m_nTargetX = x;
		m_nTargetY = y;
	}

	m_nHomeX = x;
	m_nHomeY = y;
}

LTBOOL CDHHudElement::IsHome()
{
	return m_nX == m_nHomeX && m_nY == m_nHomeY;
}
