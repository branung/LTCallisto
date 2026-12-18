// The client's CGameSoundMgr: Die Hard's copy of NOLF's SoundMgr.cpp, on the client's own bute manager, with its changes marked DIEHARD

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "mfcs_string.h"
#include "SoundTypes.h"
#include "DHButeMgr.h"

#include "SoundMgr_dh.h"

// ----------------------------------------------------------------------- //
//
//  ROUTINE:    CGameSoundMgr::CGameSoundMgr
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CGameSoundMgr::CGameSoundMgr()
{
	m_pInterface = LTNULL;
	m_fInnerRadiusPercent = SMGR_DEFAULT_INNERRADIUSPERCENT;
}

// ----------------------------------------------------------------------- //
//
//  ROUTINE:    CGameSoundMgr::~CGameSoundMgr
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CGameSoundMgr::~CGameSoundMgr()
{
}

// ----------------------------------------------------------------------- //
//
//  ROUTINE:    CGameSoundMgr::Init()
//
//	PURPOSE:	Init mgr
//
// ----------------------------------------------------------------------- //

// DIEHARD: NOLF's Init(pInterface, file) split in two: this one keeps the interface and calls the virtual one
LTBOOL CGameSoundMgr::Init(ILTCSBase* pInterface, const char* szAttributeFile)
{
	m_pInterface = pInterface;
	return Init(szAttributeFile);
}

LTBOOL CGameSoundMgr::Init(const char* szAttributeFile)
{
    return (szAttributeFile && Parse(szAttributeFile));
}

// ----------------------------------------------------------------------- //
//
//  ROUTINE:    CGameSoundMgr::PlaySoundFromObject()
//
//	PURPOSE:	Plays sound attached to object.
//
// ----------------------------------------------------------------------- //

HLTSOUND CGameSoundMgr::PlaySoundFromObject(HOBJECT hObject, char *pName, LTFLOAT fRadius,
                                        SoundPriority ePriority, uint32 dwFlags, uint8 nVolume,
										float fPitchShift)
{
    if (!pName || !hObject) return LTNULL;

	PlaySoundInfo psi;
	PLAYSOUNDINFO_INIT(psi);

	// DIEHARD: no PLAYSOUND_REVERB, and ATTACHED is set first
	psi.m_dwFlags = PLAYSOUND_3D | PLAYSOUND_ATTACHED;
	psi.m_dwFlags |= dwFlags;

	if (psi.m_dwFlags & PLAYSOUND_CLIENTLOCAL)
	{
		psi.m_dwFlags &= ~PLAYSOUND_3D;
	}

	if (nVolume < 100)
	{
		psi.m_dwFlags |= PLAYSOUND_CTRL_VOL;
	}

	strncpy(psi.m_szSoundName, pName, _MAX_PATH);
	psi.m_nPriority		= ePriority;
	psi.m_fOuterRadius	= fRadius;
	psi.m_fInnerRadius	= fRadius * m_fInnerRadiusPercent;
	psi.m_nVolume		= nVolume;
	psi.m_hObject		= hObject;
	psi.m_fPitchShift	= fPitchShift;
	psi.m_vPosition		= GetObjectPos(hObject);

	return PlaySound(psi);
}

// ----------------------------------------------------------------------- //
//
//  ROUTINE:    CGameSoundMgr::PlaySoundFromPos()
//
//	PURPOSE:	Plays sound from a specific position
//
// ----------------------------------------------------------------------- //

HLTSOUND CGameSoundMgr::PlaySoundFromPos(LTVector & vPos, char *pName, LTFLOAT fRadius,
                                     SoundPriority ePriority, uint32 dwFlags,
									 uint8 nVolume, float fPitchShift)
{
    if (!pName) return LTNULL;

	PlaySoundInfo psi;
	PLAYSOUNDINFO_INIT(psi);

	psi.m_dwFlags = PLAYSOUND_3D;	// DIEHARD: no PLAYSOUND_REVERB
	psi.m_dwFlags |= dwFlags;

	if (nVolume < 100)
	{
		psi.m_dwFlags |= PLAYSOUND_CTRL_VOL;
	}

	strncpy(psi.m_szSoundName, pName, _MAX_PATH);
	psi.m_nPriority		= ePriority;
	psi.m_fOuterRadius	= fRadius;
	psi.m_fInnerRadius	= fRadius * m_fInnerRadiusPercent;
	psi.m_nVolume		= nVolume;
	psi.m_vPosition		= vPos;
	psi.m_fPitchShift	= fPitchShift;

	return PlaySound(psi);
}
