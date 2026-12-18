// The text element the server drives, which NOLF does not have.
// The interface manager holds ten, and each shows up to fifty lines one at a time, for a share of its duration in proportion to their length, placed by one of ten screen anchors and one of nine text anchors.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHFont.h"

extern ILTClient* g_pLTClient;

void	DieHard_GetScreenDims(uint32* pWidth, uint32* pHeight);	// in ShellGlue.cpp
void	DieHard_GetCameraPos(LTVector* pPos);	// in ShellGlue.cpp
int		DieHard_IsCameraHeld();				// in ShellGlue.cpp: the camera is held

// The interface manager as the element reaches it
#include "InterfaceMgr_dh.h"
extern CInterfaceMgr* g_pInterfaceMgr;

#include "TextElement_dh.h"

CDHTextElement::CDHTextElement()
{
	m_nTextAnchor = 6;
	m_nScreenAnchor = 6;
	m_nLines = 0;
	strcpy(m_szFont, "font1");
	m_fDuration = 0.0f;
	m_nX = 0;
	m_nY = 0;
	m_bActive = LTFALSE;
	m_n3324 = 0;
	m_n3328 = 1;
	memset(m_a3330, 0, sizeof(m_a3330));
	m_n3ab0 = 2;
}

// One line, from the interface manager's own callers.
void CDHTextElement::Set(char* szText, int nScreenAnchor, int nTextAnchor, float x, float y, char* szFont, float fDuration, int nColor)
{
	m_hObject = LTNULL;
	m_bActive = LTTRUE;
	m_nLines = 1;
	strcpy(m_aszLines[0], szText);
	m_nTextAnchor = nTextAnchor;
	m_nScreenAnchor = nScreenAnchor;
	m_fDuration = fDuration;
	m_fX = x;
	m_fY = y;
	m_nColor = nColor;
	strcpy(m_szFont, szFont);
	m_pFont = g_pInterfaceMgr->m_FontMgr.GetFont(m_szFont);
	m_nCurLine = 0;
	UpdatePosition();
}

// Places the current line: the screen anchor (corners, edge middles and center clockwise from the top left, then the 640 x 480 frame's point (120, 100)) plus the text anchor (the same eight and the center, as offsets of the line's own size) plus the element's offset, rounded.
// Then times the line by its share of the characters.
void CDHTextElement::UpdatePosition()
{
	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	uint32 nScreenWidth, nScreenHeight;
	g_pLTClient->GetSurfaceDims(hScreen, &nScreenWidth, &nScreenHeight);

	int nTextWidth, nTextHeight;
	g_pInterfaceMgr->MeasureString((intptr_t)m_pFont, m_aszLines[m_nCurLine], &nTextWidth, &nTextHeight);

	float fScreenWidth = (float)nScreenWidth;
	float fScreenHeight = (float)nScreenHeight;
	float fTextWidth = (float)nTextWidth;
	float fTextHeight = (float)nTextHeight;

	float afScreen[10][2] =
	{
		{ 0.0f, 0.0f },
		{ fScreenWidth * 0.5f, 0.0f },
		{ fScreenWidth, 0.0f },
		{ fScreenWidth, fScreenHeight * 0.5f },
		{ fScreenWidth, fScreenHeight },
		{ fScreenWidth * 0.5f, fScreenHeight },
		{ 0.0f, fScreenHeight },
		{ 0.0f, fScreenHeight * 0.5f },
		{ fScreenWidth * 0.5f, fScreenHeight * 0.5f },
		{ (fScreenWidth - 640.0f) * 0.5f + 120.0f, (fScreenHeight - 480.0f) * 0.5f + 100.0f },
	};

	float afText[9][2] =
	{
		{ 0.0f, 0.0f },
		{ fTextWidth * -0.5f, 0.0f },
		{ -fTextWidth, 0.0f },
		{ -fTextWidth, fTextHeight * -0.5f },
		{ -fTextWidth, -fTextHeight },
		{ fTextWidth * -0.5f, -fTextHeight },
		{ 0.0f, -fTextHeight },
		{ 0.0f, fTextHeight * -0.5f },
		{ fTextWidth * -0.5f, fTextHeight * -0.5f },
	};

	m_nX = (int)(afScreen[m_nScreenAnchor][0] + afText[m_nTextAnchor][0] + m_fX + 0.5f);
	m_nY = (int)(afScreen[m_nScreenAnchor][1] + afText[m_nTextAnchor][1] + m_fY + 0.5f);

	int nTotal = 0;
	for (int i = 0; i < m_nLines; i++)
	{
		nTotal += strlen(m_aszLines[i]);
	}

	float fTime = g_pLTClient->GetTime();
	m_fNextTime = (float)strlen(m_aszLines[m_nCurLine]) * m_fDuration / nTotal + fTime;
}

// The server's text message: an object to stay near, the lines, the two anchors, the offset, the font and the duration.
// The lines are joined and broken again at spaces to fit the screen's width less 350.
void CDHTextElement::Read(HMESSAGEREAD hMessage)
{
	m_hObject = g_pLTClient->ReadFromMessageObject(hMessage);
	m_nLines = g_pLTClient->ReadFromMessageByte(hMessage);

	int i;
	for (i = 0; i < m_nLines; i++)
	{
		HSTRING hStr = g_pLTClient->ReadFromMessageHString(hMessage);
		strcpy(m_aszLines[i], g_pLTClient->GetStringData(hStr));
		g_pLTClient->FreeString(hStr);
	}

	m_nScreenAnchor = g_pLTClient->ReadFromMessageByte(hMessage);
	m_nTextAnchor = g_pLTClient->ReadFromMessageByte(hMessage);

	LTVector vOffset;
	g_pLTClient->ReadFromMessageVector(hMessage, &vOffset);
	m_fX = vOffset.x;
	m_fY = vOffset.y;

	HSTRING hFont = g_pLTClient->ReadFromMessageHString(hMessage);
	strcpy(m_szFont, g_pLTClient->GetStringData(hFont));
	g_pLTClient->FreeString(hFont);

	m_fDuration = g_pLTClient->ReadFromMessageFloat(hMessage);
	m_nCurLine = 0;
	m_bActive = LTTRUE;
	m_pFont = g_pInterfaceMgr->m_FontMgr.GetFont(m_szFont);

	char szText[1024];
	strcpy(szText, m_aszLines[0]);
	for (i = 1; i < m_nLines; i++)
	{
		strcat(szText, " ");
		strcat(szText, m_aszLines[i]);
	}
	m_nLines = 0;

	uint32 nScreenWidth, nScreenHeight;
	DieHard_GetScreenDims(&nScreenWidth, &nScreenHeight);
	int nMaxWidth = nScreenWidth - 350;

	char* pStart = szText;
	char* pLast = pStart;
	char* pSearch = szText;
	while (1)
	{
		char* pSpace = strchr(pSearch, ' ');
		if (!pSpace) goto done;

		*pSpace = '\0';
		int nWidth, nHeight;
		g_pInterfaceMgr->MeasureString((intptr_t)m_pFont, pStart, &nWidth, &nHeight);
		if (nWidth <= nMaxWidth)
		{
			*pSpace = ' ';
			pLast = pSpace;
			pSearch = pSpace + 1;
		}
		else
		{
			*pLast = '\0';
			strcpy(m_aszLines[m_nLines], pStart);
			*pLast = ' ';
			pSearch = pLast + 1;
			*pSpace = ' ';
			m_nLines++;
			pStart = pSearch;
			pLast = pSearch;
		}
	}

done:
	strcpy(m_aszLines[m_nLines], pStart);
	m_nLines++;

	UpdatePosition();
}

// Whether the element shows: while active, and when it follows an object,
// while the camera is within 800 units of it (or held elsewhere).
LTBOOL CDHTextElement::IsShown()
{
	if (!m_bActive) return LTFALSE;
	if (!m_hObject || DieHard_IsCameraHeld()) return LTTRUE;

	LTVector vCamPos;
	DieHard_GetCameraPos(&vCamPos);
	LTVector vPos;
	g_pLTClient->GetObjectPos(m_hObject, &vPos);
	if (vPos.DistSqr(vCamPos) > 640000.0f) return LTFALSE;

	return LTTRUE;
}

void CDHTextElement::Update()
{
	m_bActive = LTFALSE;
	m_hObject = LTNULL;
}

// Draws the current line, moving to the next one when its time is up.
void CDHTextElement::Draw()
{
	if (!m_bActive) return;

	if (g_pLTClient->GetTime() > m_fNextTime)
	{
		if (++m_nCurLine >= m_nLines)
		{
			m_bActive = LTFALSE;
			return;
		}
		UpdatePosition();
	}

	switch (m_nColor)
	{
		case 0:
			g_pLTClient->SetOptimized2DColor(0xf0ff);
		break;

		case 1:
			g_pLTClient->SetOptimized2DColor(0xff0000);
		break;
	}

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	g_pInterfaceMgr->DrawString((intptr_t)m_pFont, m_nX, m_nY, m_aszLines[m_nCurLine], 0x80000000);
	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ALPHA);

	if (m_nColor)
	{
		g_pLTClient->SetOptimized2DColor(0xf0ff);
	}
}
