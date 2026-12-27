// Die Hard's GBM_DisplayError and CGameButeMgr::Parse, NOLF's GameButeMgr.cpp on Die Hard's own bute manager

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHButeMgr.h"

extern ILTClient* g_pLTClient;

#define BUTE_DEBUG_LEVEL		5

// It returns as soon as the console variable is missing
void GBM_DisplayError(const char* szMsg)
{
    if (!g_pLTClient) return;

    HCONSOLEVAR hVar = g_pLTClient->GetConsoleVar("DebugLevel");
	if (!hVar) return;

	if (g_pLTClient->GetVarValueFloat(hVar) >= BUTE_DEBUG_LEVEL)
	{
		g_pLTClient->CPrint((char*)szMsg);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGameButeMgr::Parse()
//
//	PURPOSE:	Parse from a rez file
//
// The file name only: the engine's stream when the client can open it, else the file through stdio
// ----------------------------------------------------------------------- //

LTBOOL CGameButeMgr::Parse(const char* sButeFile)
{
    if (!sButeFile)	return(LTFALSE);

	strcpy(m_szAttributeFile, sButeFile);

	char sConstFile[256];
	strncpy(sConstFile, sButeFile, 255);

	int bRet;

    ILTStream* pDStream;
    if (g_pLTClient && g_pLTClient->OpenFile(sConstFile, &pDStream) == LT_OK)
	{
		unsigned long uLen = pDStream->GetLen();

		// The line reader looks up to two bytes past the end of the data, so it gets two zeros
		char* pData = new char[uLen + 2];
		if (!pData)
		{
			pDStream->Release();
			return(LTFALSE);
		}

		pDStream->Read(pData, uLen);
		pData[uLen] = pData[uLen + 1] = 0;

		if (m_pCryptKey)
		{
			bRet = m_buteMgr.Parse(pData, uLen, m_pCryptKey);
		}
		else
		{
			bRet = m_buteMgr.Parse(pData, uLen);
		}

		pDStream->Release();
		delete pData;

		return (bRet != 0);
	}

	else
	{
		long nLen;
		FILE* pFile = fopen(sConstFile, "rb");
		if (!pFile) return(LTFALSE);

		fseek(pFile, 0, SEEK_END);
		nLen = ftell(pFile);
		fseek(pFile, 0, SEEK_SET);

		char* pData = new char[nLen + 1];
		if (!pData || !fread(pData, nLen, 1, pFile))
		{
			fclose(pFile);
			return(LTFALSE);
		}

		fclose(pFile);

		if (m_pCryptKey)
		{
			bRet = m_buteMgr.Parse(pData, nLen, m_pCryptKey);
		}
		else
		{
			bRet = m_buteMgr.Parse(pData, nLen);
		}

		delete pData;

		return (bRet != 0);
	}
}

