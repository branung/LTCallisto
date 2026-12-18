// Die Hard's copy of NOLF's SoundFX.cpp, with its changes marked DIEHARD
// ----------------------------------------------------------------------- //
//
// MODULE  : SoundFX.cpp
//
// PURPOSE : Sound fx - Implementation
//
// CREATED : 6/20/2000
//
// (c) 2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhfx.h"	// DIEHARD: this directory's effect headers and Die Hard's USRFLG_VISIBLE
#include "SoundFX.h"	// DIEHARD: this directory's copy, ahead of NOLF's
#include "stdafx.h"
#include "SoundFX.h"
#include "iltclient.h"

// Update's answer, whether the sound handle is set, as a comparison because a cast truncates the pointer
#define DH_HANDLE_SET(h)	(LTBOOL)((h) != LTNULL)

// DIEHARD: the create struct's and the class's constructors are out of line
SNDCREATESTRUCT::SNDCREATESTRUCT()
{
	vPos.Init();
	fRadius		= 0.0f;
	fPitchShift	= 1.0f;
	bLocal		= LTFALSE;
	bLoop		= LTFALSE;
	pSndName	= LTNULL;
	nVolume		= SMGR_DEFAULT_VOLUME;
	ePriority	= SOUNDPRIORITY_MISC_LOW;
}

CSoundFX::CSoundFX() : CSpecialFX()
{
	m_hSnd = LTNULL;
}

// DIEHARD: out of line
void CSoundFX::Stop()
{
	if (m_hSnd)
	{
		g_pLTClient->KillSoundLoop(m_hSnd);
		m_hSnd = LTNULL;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSoundFX::Init
//
//	PURPOSE:	Init the fx
//
// ----------------------------------------------------------------------- //

LTBOOL CSoundFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	m_cs = *(SNDCREATESTRUCT*)psfxCreateStruct;

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSoundFX::CreateObject
//
//	PURPOSE:	Create object associated with the CSoundFX
//
// ----------------------------------------------------------------------- //

LTBOOL CSoundFX::CreateObject(ILTClient *pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE)) return LTFALSE;

	if (!m_cs.pSndName || !(*m_cs.pSndName)) return LTFALSE;

	// If we're non-looping we're done...

    return (m_cs.bLoop);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSoundFX::Update
//
//	PURPOSE:	See if we should go away or not...
//
// ----------------------------------------------------------------------- //

LTBOOL CSoundFX::Update()
{
	// Stay around as long as we have a valid sound...
	return DH_HANDLE_SET(m_hSnd);
}



// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSoundFX::Play
//
//	PURPOSE:	Play the sound
//
// ----------------------------------------------------------------------- //

void CSoundFX::Play()
{
 	if (!m_cs.pSndName || !(*m_cs.pSndName)) return;

	// Make sure we're not playing...

	// DIEHARD: Stop's body, inline here although Stop is out of line
	if (m_hSnd)
	{
		g_pLTClient->KillSoundLoop(m_hSnd);
		m_hSnd = LTNULL;
	}

	uint32	dwFlags = 0;

	if (m_cs.fPitchShift != 1.0)
	{
		dwFlags |= PLAYSOUND_CTRL_PITCH;
	}

	if (m_cs.bLoop)
	{
		dwFlags |= PLAYSOUND_LOOP;	// DIEHARD: no PLAYSOUND_GETHANDLE
	}


	if (m_cs.bLocal)
	{
		m_hSnd = g_pClientSoundMgr->PlaySoundLocal(m_cs.pSndName, m_cs.ePriority,
			dwFlags, m_cs.nVolume, m_cs.fPitchShift);
	}
	else
	{
 		m_hSnd = g_pClientSoundMgr->PlaySoundFromPos(m_cs.vPos, m_cs.pSndName, 
				m_cs.fRadius, m_cs.ePriority, dwFlags,
				m_cs.nVolume, m_cs.fPitchShift);
	}
}


