// Die Hard's bitmap font record: one [Font<n>] record of the font manager's bute file,
// with its name ("Name"), up to two texture pages ("File0", "File1"), whether the pages
// stay loaded ("AlwaysInMem") and a rectangle per character ("Char_<c>": left top right
// bottom [page]). The record reads AlwaysInMem with the tag and key swapped.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "mfcs_string.h"
#include "DHFont.h"

intptr_t	DieHard_GetSurface(intptr_t n);	// CInterfaceSurfMgr::GetSurface
void	DieHard_FreeSurface(intptr_t n);	// CInterfaceSurfMgr::FreeSurface

// The key's string, or LTNULL when it is absent
__forceinline char* DH_GetStringIfExists(CButeMgr* pBute, char* szTag, char* szKey)
{
	char* pStr = LTNULL;
	if (pBute->Exist(szTag, szKey)) pStr = (char*)pBute->GetString(szTag, szKey);
	return pStr;
}

void CDHFont::ParseChar(CButeMgr* pBute, char* szTag, char* szKey, DHFONTCHAR* pChar)
{
	pChar->bValid = LTFALSE;
	if (!pBute->Exist(szTag, szKey)) return;

	CString str = pBute->GetString(szTag, szKey);
	if (str.IsEmpty()) return;
	{
		char szBuf[100];
		int anVals[5];
		strncpy(szBuf, str, 99);

		char* pTok = szBuf;
		int nVals = 0;
		do
		{
			char* pSep;
			if (!(pSep = strchr(pTok, ' ')) && !(pSep = strchr(pTok, ',')))
			{
				if (!strlen(pTok)) break;
			}
			else
			{
				*pSep = '\0';
			}

			anVals[nVals++] = atoi(pTok);
			if (!pSep) break;
			pTok = pSep + 1;
		}
		while (nVals < 5);

		if (nVals >= 4 && nVals <= 5)
		{
			pChar->nLeft = anVals[0];
			pChar->nTop = anVals[1];
			pChar->nRight = anVals[2];
			pChar->nBottom = anVals[3];
			if (nVals == 4)
			{
				pChar->nPage = 0;
			}
			else
			{
				pChar->nPage = anVals[4];
			}
			pChar->bValid = LTTRUE;
		}
	}
}

LTBOOL CDHFont::Init(CButeMgr* pBute, char* szTag, int nId)
{
	char szKey[100];

	m_nId = nId;
	m_szName = DH_GetStringIfExists(pBute, szTag, "Name");
	m_bAlwaysInMem = pBute->GetInt("AlwaysInMem", szTag);

	for (int i = 0; i < DHFONT_MAX_PAGES; i++)
	{
		sprintf(szKey, "File%d", i);
		m_aszFiles[i] = DH_GetStringIfExists(pBute, szTag, szKey);
		m_ahSurfaces[i] = LTNULL;
	}

	int c, nChars;
	for (nChars = c = 0; c < DHFONT_MAX_CHARS; c++)
	{
		sprintf(szKey, "Char_%c", (char)c);
		ParseChar(pBute, szTag, szKey, &m_aChars[c]);
		if (m_aChars[c].bValid)
		{
			m_nAvgWidth += m_aChars[c].nRight - m_aChars[c].nLeft;
			nChars++;
		}
	}

	if (nChars)
	{
		m_nAvgWidth /= nChars;
	}
	else
	{
		m_nAvgWidth = 0;
	}

	return LTTRUE;
}

void CDHFont::LoadSurfaces()
{
	for (int i = 0; i < DHFONT_MAX_PAGES; i++)
	{
		if (m_aszFiles[i])
		{
			m_ahSurfaces[i] = DieHard_GetSurface((intptr_t)m_aszFiles[i]);
		}
	}
}

void CDHFont::FreeSurfaces()
{
	for (int i = 0; i < DHFONT_MAX_PAGES; i++)
	{
		if (m_ahSurfaces[i])
		{
			DieHard_FreeSurface(m_ahSurfaces[i]);
			m_ahSurfaces[i] = LTNULL;
		}
	}
}

intptr_t CDHFont::GetSurface(int nPage)
{
	if (!m_ahSurfaces[nPage]) LoadSurfaces();
	return m_ahSurfaces[nPage];
}
