// The character bute manager. Retail's client made it and handed it to the server in the
// game info, and every AI spawn, the AI's heights and the difficulty tables read it. The
// server makes it here from the client's own unit, as it makes the client's other managers.

#include "dh_port.h"
#include <stddef.h>

// The client's unit
#include "../../ClientShellDLL/game/dh/CharacterButeMgr_dh.cpp"

// CGameButeMgr's constructor, out of line for GCC only, because MSVC emits the header's
// inline copy in every unit that calls it and an out of line one beside those is LNK2005
#ifndef _MSC_VER
CGameButeMgr::CGameButeMgr()
{
	m_buteMgr.Init(GBM_DisplayError);
	m_pCryptKey = LTNULL;
	m_bInRezFile = LTTRUE;
}
#endif

#include "gameinfo_dh.h"

// The server's lookups: the first record that matches, or none
CAIAnimButes* CCharacterButeSettings::FindModel(const char* szName)
{
	CTList<CAIAnimButes*>* pList = &static_cast<CCharacterButeMgr*>(this)->m_AIButesList;
	CAIAnimButes** ppModel = pList->GetItem(TLIT_FIRST);
	while (ppModel)
	{
		if (*ppModel && !strcmp((*ppModel)->m_szName, szName)) return *ppModel;
		ppModel = pList->GetItem(TLIT_NEXT);
	}
	return LTNULL;
}

CAIAnimButes* CCharacterButeSettings::GetModel(int nId)
{
	CTList<CAIAnimButes*>* pList = &static_cast<CCharacterButeMgr*>(this)->m_AIButesList;
	CAIAnimButes** ppModel = pList->GetItem(TLIT_FIRST);
	while (ppModel)
	{
		if (*ppModel && (*ppModel)->m_nId == nId) return *ppModel;
		ppModel = pList->GetItem(TLIT_NEXT);
	}
	return LTNULL;
}

// The manager, made and initialized once, as the client did at its start
CCharacterButeSettings *DHPort_MakeCharacterButeMgr()
{
	static CCharacterButeMgr *s_pMgr = LTNULL;
	if (!s_pMgr)
	{
		s_pMgr = new CCharacterButeMgr;
		if (!s_pMgr->Init("Attributes\\character.txt"))
			g_pLTServer->CPrint("DIEHARD PORT: CCharacterButeMgr did not initialise from Attributes\\character.txt");
	}
	return s_pMgr;
}
