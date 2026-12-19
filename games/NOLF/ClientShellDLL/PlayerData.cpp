// PlayerData.cpp: implementation of the CPlayerData class.
//
//////////////////////////////////////////////////////////////////////

#include "Stdafx.h"
#include "PlayerData.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CPlayerData::CPlayerData()
{

}

CPlayerData::~CPlayerData()
{

}

void CPlayerData::ReadClientData(HMESSAGEREAD hMessage)
{
	ms.ReadClientData(LT2Compat_CSBase(g_pLTClient), hMessage);
	CurRank.Read(LT2Compat_CSBase(g_pLTClient), hMessage);
	GlobalRank.Read(LT2Compat_CSBase(g_pLTClient), hMessage);
}
