// Die Hard's copy of NOLF's GameButeMgr.cpp, with Die Hard's edits marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : GameButeMgr.cpp
//
// PURPOSE : GameButeMgr - Implementation
//
// CREATED : 03/30/99
//
// ----------------------------------------------------------------------- //

#include "dhbute.h"	// DIEHARD: Die Hard's CButeMgr and CGameButeMgr (not stdafx.h)

#define BUTE_DEBUG_LEVEL		5

// DIEHARD: asks g_pBaseLT first and prints through it.
// It returns as soon as the console variable is missing.
void GBM_DisplayError(const char* szMsg)
{
    if (!g_pBaseLT || !g_pLTServer) return;

    HCONVAR hVar = g_pLTServer->GetGameConVar("DebugLevel");
	if (!hVar) return;

	if (g_pLTServer->GetVarValueFloat(hVar) >= BUTE_DEBUG_LEVEL)
	{
        if (g_pBaseLT)
		{
            g_pBaseLT->CPrint((char*)szMsg);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGameButeMgr::Parse()
//
//	PURPOSE:	Parse from a rez file
//
// ----------------------------------------------------------------------- //

// DIEHARD: the file name only. The engine's stream when g_pBaseLT can open it, else the file through stdio.
// CButeMgr parses a buffer.
LTBOOL CGameButeMgr::Parse(const char* sButeFile)
{
    if (!sButeFile)	return(LTFALSE);

	strcpy(m_szAttributeFile, sButeFile);

	char sConstFile[256];
	strncpy(sConstFile, sButeFile, 255);

	int bRet;
    ILTStream* pDStream;

    if (g_pBaseLT && g_pBaseLT->OpenFile(sConstFile, &pDStream) == LT_OK)
	{
		unsigned long uLen = pDStream->GetLen();

		// The line reader looks up to two bytes past the end of the data, so it gets two zeros there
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
	// DIEHARD: the stdio path, left at the function's indentation
	long nLen;
	FILE* pFile = fopen(sConstFile, "rb");
	if (!pFile) return(LTFALSE);

	fseek(pFile, 0, SEEK_END);
	nLen = ftell(pFile);
	fseek(pFile, 0, SEEK_SET);

	char* pData = new char[nLen + 2];
	if (!pData)
	{
		fclose(pFile);
		return(LTFALSE);
	}
	if (!fread(pData, nLen, 1, pFile))
	{
		fclose(pFile);
		return(LTFALSE);
	}
	pData[nLen] = pData[nLen + 1] = 0;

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
