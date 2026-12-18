// Die Hard's scrolling credits, the interface manager's member, loaded from Attributes\Credits.txt.
// NOLF's CCredits pages through fading cards; this one scrolls a list of lines.
// The server is sent "CreditsDone" at the end.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltstream.h"
#include "DHArray.h"
#include "DHCtrl.h"

extern ILTClient* g_pLTClient;

// One line of the credits, which the parser fills from <FONT n>, <COLOR r g b> and <LAST> tags
struct DHCREDITLINE
{
	char*		szText;					// LTNULL for a blank line (15 units)
	DHCOLOR3	color;
	int			nFont;
	LTBOOL		bLast;	// The line the scroll stops on, centered
};

// The interface manager pieces the credits draw through
class CDHFont;
#include "DHFont.h"

#include "InterfaceMgr_dh.h"

#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

#include "Credits_dh.h"

CDHCredits::CDHCredits()
{
	m_bActive = LTFALSE;
	m_fY = 0.0f;
	m_nHeight = 0;
	m_fSpeed = 60.0f;
	m_nMode = 0;
	m_bStopped = LTFALSE;
	m_bStopped2 = LTFALSE;
	m_bVisible = LTTRUE;
}

CDHCredits::~CDHCredits()
{
	m_bActive = LTFALSE;
	m_fY = 0.0f;
	m_nHeight = 0;
	m_fSpeed = 60.0f;
	m_nMode = 0;
	m_bStopped = LTFALSE;
	m_bStopped2 = LTFALSE;
	m_bVisible = LTTRUE;
}

void CDHCredits::Reset(LTBOOL bUnused)
{
	m_bActive = LTFALSE;
	m_fY = 0.0f;
	m_nHeight = 0;
	m_fSpeed = 60.0f;
	m_nMode = 0;
	m_bStopped = LTFALSE;
	m_bStopped2 = LTFALSE;
	m_bVisible = LTTRUE;
}

inline uint32 DH_StreamLen(ILTStream* pStream)
{
	uint32 nLen;
	pStream->GetLen(&nLen);
	return nLen;
}

int CDHCredits::Init(char* szFile)
{
	Reset(LTTRUE);

	char szPath[_MAX_PATH];
	sprintf(szPath, "%s%s", "attributes\\", szFile);

	ILTStream* pStream;
	g_pLTClient->OpenFile(szPath, &pStream);
	if (!pStream) return 1;

	uint32 nLen = DH_StreamLen(pStream);

	char* pBuf = (char*)malloc(nLen + 10);
	int nRet;
	if (!pBuf)
	{
		nRet = 1;
	}
	else
	{
		if (pStream->Read(pBuf, nLen) != LT_OK) return 1;
		Parse(pBuf, nLen);
		free(pBuf);
		nRet = 0;
	}

	pStream->Release();
	return nRet;
}

void CDHCredits::SetScreen(int nWidth, int nHeight)
{
	if (m_Lines.GetSize() <= 0) return;

	if (m_nWidth != nWidth) m_nWidth = nWidth;
	if (m_nHeight != nHeight) m_nHeight = nHeight;

	if (m_bActive)
	{
		Draw();
		Update();
	}
}

void CDHCredits::Draw()
{
	float fY = 0.0f;
	int nWidth = 0;
	int nHeight = 0;
	CInterfaceMgr* pIM = &g_pGameClientShell->m_InterfaceMgr;

	if (!m_bVisible) return;

	for (int i = 0; i < m_Lines.GetSize(); i++)
	{
		DHCREDITLINE line = m_Lines[i];
		if (!line.szText)
		{
			fY += 15.0f;
			continue;
		}

		intptr_t hFont = pIM->m_FontMgr.GetFontArg(line.nFont);
		pIM->MeasureString(hFont, line.szText, &nWidth, &nHeight);

		float fLineY = fY + m_fY;
		if (fLineY > -480.0f && fLineY < (float)m_nHeight)
		{
			DrawLine(line.szText, m_nWidth / 2, (int)fLineY, 1, line.color, line.nFont);
		}

		if (line.bLast)
		{
			if (fLineY <= (float)(m_nHeight / 2 - nHeight / 2))
			{
				m_bStopped = LTTRUE;
				m_bStopped2 = LTTRUE;
			}
		}

		fY += (float)(nHeight + 3);
	}

	if (-fY > m_fY)
	{
		Done();
		Reset(LTFALSE);
	}
}

void CDHCredits::DrawLine(char* szText, int x, int y, int nAlign, DHCOLOR3 color, int nFont)
{
	int nWidth, nHeight;
	if (!szText) return;

	CInterfaceMgr* pIM = &g_pGameClientShell->m_InterfaceMgr;
	intptr_t hFont = pIM->m_FontMgr.GetFontArg(nFont);

	if (nAlign)
	{
		pIM->MeasureString(hFont, szText, &nWidth, &nHeight);
		if (!strcmp(szText, "A\r"))
		{
			nWidth = nWidth / 2 - 4;
		}

		if (nAlign == 1)
		{
			x += nWidth / -2;
		}
		else if (nAlign == 2)
		{
			x -= nWidth;
		}
	}

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	g_pLTClient->SetOptimized2DColor(SETRGB(color.r, color.g, color.b));
	pIM->DrawString(hFont, x, y, szText, 0x80000000);
	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ALPHA);
	g_pLTClient->SetOptimized2DColor(0xffffff);
}

void CDHCredits::HandleMessage(HMESSAGEREAD hMessage)
{
	int nStart = g_pLTClient->ReadFromMessageByte(hMessage);
	int nMode = g_pLTClient->ReadFromMessageByte(hMessage);
	if (nStart == 1)
	{
		// Shown. Only a level or a save loading shows them in retail, and opening or closing
		// the menu hides them, so a pause after the last load left the ending's credits scrolling unseen.
		m_bVisible = LTTRUE;
		m_bActive = LTTRUE;
		m_nMode = nMode;
		m_fY = (float)m_nHeight;
	}
	else
	{
		Reset(LTFALSE);
	}
}

void CDHCredits::Start(LTBOOL bStart, int nMode)
{
	if (bStart == LTTRUE)
	{
		m_bActive = LTTRUE;
		m_nMode = nMode;
		m_fY = (float)m_nHeight;
	}
	else
	{
		Reset(LTFALSE);
	}
}

void CDHCredits::Update()
{
	if (m_bActive && !m_bStopped && !m_bStopped2)
	{
		m_fY = m_fY - g_pLTClient->GetFrameTime() * m_fSpeed;
	}
}

void CDHCredits::Done()
{
	HSTRING hString = g_pLTClient->CreateString("CreditsDone");
	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xfb);
	g_pLTClient->WriteToMessageHString(hMessage, hString);
	g_pLTClient->EndMessage2(hMessage, 0);
	g_pLTClient->FreeString(hString);
}
