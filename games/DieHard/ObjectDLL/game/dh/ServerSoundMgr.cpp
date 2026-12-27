// Die Hard's copy of NOLF's ServerSoundMgr.cpp, with changes marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : ServerSoundMgr.cpp
//
// PURPOSE : ServerSoundMgr implementation - Controls sound on the server
//
// CREATED : 7/10/00
//
// (c) 2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhbute.h"	// DIEHARD: Die Hard's CButeMgr and CGameButeMgr (not stdafx.h)
#include "ServerSoundMgr.h"

// Global pointer to server sound mgr...

CServerSoundMgr*  g_pServerSoundMgr = LTNULL;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerSoundMgr::CServerSoundMgr
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CServerSoundMgr::CServerSoundMgr()
{
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerSoundMgr::~CServerSoundMgr
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CServerSoundMgr::~CServerSoundMgr()
{
	g_pServerSoundMgr = LTNULL;	// DIEHARD: Term's body inline
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerSoundMgr::Init()
//
//	PURPOSE:	Init mgr
//
// ----------------------------------------------------------------------- //

// DIEHARD: the file name only, and m_pInterface is set here
LTBOOL CServerSoundMgr::Init(const char* szAttributeFile)
{
	g_pServerSoundMgr = this;
	m_pInterface = g_pLTServer;

    return CGameSoundMgr::Init(szAttributeFile);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerSoundMgr::Term()
//
//	PURPOSE:	Clean up.
//
// ----------------------------------------------------------------------- //

void CServerSoundMgr::Term()
{
    g_pServerSoundMgr = LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerSoundMgr::CacheSounds()
//
//	PURPOSE:	Cache the appropriate sounds...
//
// ----------------------------------------------------------------------- //

void CServerSoundMgr::CacheSounds(const char* pTag, const char* pAttributeBase)
{
	if (!pTag || !pAttributeBase || !g_pLTServer) return;

	// Cache all the sounds...

	CString strRet;
	int nCurSound = 0;

	char aAttName[100];
	sprintf(aAttName, "%s%d", pAttributeBase, nCurSound);

	while (m_buteMgr.Exist(pTag, aAttName))
	{
		strRet = m_buteMgr.GetString(pTag, aAttName);

		if (strRet.GetLength() > 0)
		{
            g_pLTServer->CacheFile(FT_SOUND, strRet.GetBuffer(0));
		}

		nCurSound++;
		sprintf(aAttName, "%s%d", pAttributeBase, nCurSound);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerSoundMgr::PlaySoundDirect()
//
//	PURPOSE:	Allows the game to *basically* bypass the sound mgr and
//				call directly into the engine sound code.  This is mainly
//				for backwards compatibility.
//
// ----------------------------------------------------------------------- //

HLTSOUND CServerSoundMgr::PlaySoundDirect(PlaySoundInfo & psi)
{
	return PlaySound(psi);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerSoundMgr::PlaySound()
//
//	PURPOSE:	Play the sound associated with the sound info...
//
// ----------------------------------------------------------------------- //

// DIEHARD: retail plays the sound through DH_PlaySound, which alerts the AIs as well.
// This is NOLF's body.
HLTSOUND CServerSoundMgr::PlaySound(PlaySoundInfo & psi)
{
	HLTSOUND hSnd = LTNULL;

	// Play the sound...

	LTRESULT hResult = g_pLTServer->PlaySound(&psi);

	if (hResult == LT_OK)
	{
		hSnd = psi.m_hSound;
	}
	else
	{
		_ASSERT(LTFALSE);
		m_pInterface->CPrint("ERROR in CServerSoundMgr::PlaySound() - Couldn't play sound '%s'", psi.m_szSoundName);
		return LTNULL;
	}

	return hSnd;
}
