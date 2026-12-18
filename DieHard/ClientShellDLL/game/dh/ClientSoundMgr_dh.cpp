// Die Hard's copy of NOLF's ClientSoundMgr.cpp on the client's own CGameSoundMgr, edited where Die Hard
// differs (DIEHARD marks). There is no "SoundEnable" test, no "SoundPlayOnlyIfHeard" variable and no
// unfiltered sound filter, and Init(pInterface, file) and Term are virtual.

#include <windows.h>
#undef PlaySound	// mmsystem.h's PlaySoundA
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "mfcs_string.h"
#include "SoundTypes.h"
#include "DHButeMgr.h"

extern ILTClient* g_pLTClient;

#define SMGR_DEFAULT_VOLUME					100

// The client's CGameSoundMgr
#include "SoundMgr_dh.h"

#include "ClientSoundMgr_dh.h"

CClientSoundMgr*  g_pClientSoundMgr = LTNULL;

CClientSoundMgr::CClientSoundMgr()
{
}

// DIEHARD: Term's one store inline, then the base destructor
CClientSoundMgr::~CClientSoundMgr()
{
	Term();
}

// DIEHARD: no "SoundPlayOnlyIfHeard" variable
LTBOOL CClientSoundMgr::Init(ILTCSBase *pInterface, const char* szAttributeFile)
{
	g_pClientSoundMgr = this;

	return CGameSoundMgr::Init(pInterface, szAttributeFile);
}

void CClientSoundMgr::Term()
{
    g_pClientSoundMgr = LTNULL;
}

// DIEHARD: no "SoundEnable" test and no unfiltered filter; the flags take 0x2000
HLTSOUND CClientSoundMgr::PlayInterfaceSound(char *pName, uint32 dwFlags)
{
	if (!pName) return LTNULL;

	PlaySoundInfo psi;
	PLAYSOUNDINFO_INIT(psi);

	psi.m_dwFlags = PLAYSOUND_LOCAL;
	psi.m_dwFlags |= dwFlags | 0x2000;

	strncpy(psi.m_szSoundName, pName, _MAX_PATH);
	psi.m_nPriority	= SOUNDPRIORITY_MISC_MEDIUM;

    return PlaySound(psi);
}

// DIEHARD: no "SoundEnable" test
HLTSOUND CClientSoundMgr::PlaySoundLocal(char *pName, SoundPriority ePriority,
	uint32 dwFlags, uint8 nVolume, float fPitchShift)
{
    if (!pName) return LTNULL;

	PlaySoundInfo psi;
	PLAYSOUNDINFO_INIT(psi);

	psi.m_dwFlags = PLAYSOUND_LOCAL;
	psi.m_dwFlags |= dwFlags;

	if (nVolume < 100)
	{
		psi.m_dwFlags |= PLAYSOUND_CTRL_VOL;
	}

	strncpy(psi.m_szSoundName, pName, _MAX_PATH);
	psi.m_nPriority		= ePriority;
	psi.m_nVolume		= nVolume;
	psi.m_fPitchShift	= fPitchShift;

    return PlaySound(psi);
}

// DIEHARD: no "SoundEnable" test, no audibility test and no error print
HLTSOUND CClientSoundMgr::PlaySound(PlaySoundInfo & psi)
{
	if (g_pLTClient->PlaySound(&psi) == LT_OK)
	{
		return psi.m_hSound;
	}

	return LTNULL;
}

LTVector CClientSoundMgr::GetObjectPos(HOBJECT hObj)
{
	LTVector vPos;
	vPos.Init();

	if (hObj)
	{
		g_pLTClient->GetObjectPos(hObj, &vPos);
	}

	return vPos;
}
