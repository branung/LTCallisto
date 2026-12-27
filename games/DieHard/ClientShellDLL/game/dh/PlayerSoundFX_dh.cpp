// Die Hard's copy of NOLF's PlayerSoundFX.cpp, with its changes marked DIEHARD
// ----------------------------------------------------------------------- //
//
// MODULE  : PlayerSoundFX.cpp
//
// PURPOSE : Player sound special FX - Implementation
//
// CREATED : 7/28/98 (was WeaponSoundFX)
//
// (c) 1998-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

// DIEHARD: the class has its constructor and destructor out of line here
#include "dhfx.h"	// DIEHARD: this directory's effect headers and Die Hard's USRFLG_VISIBLE
#include "stdafx.h"
#include "iltclient.h"
#include "ClientUtilities.h"
#include "WeaponMgr.h"

CPlayerSoundFX::CPlayerSoundFX() : CSpecialFX()
{
	VEC_INIT(m_vPos);	// DIEHARD: z, y, x, as the chained macro stores them
	m_nClientId	= 0;
	m_nType		= 0;
	m_nWeaponId	= 0;
}

CPlayerSoundFX::~CPlayerSoundFX()
{
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPlayerSoundFX::Init
//
//	PURPOSE:	Init the fx
//
// ----------------------------------------------------------------------- //

LTBOOL CPlayerSoundFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	PLAYERSOUNDCREATESTRUCT* pPSCS = (PLAYERSOUNDCREATESTRUCT*)psfxCreateStruct;

	m_vPos		= pPSCS->vPos;
	m_nClientId = pPSCS->nClientId;
	m_nType		= pPSCS->nType;
	m_nWeaponId	= pPSCS->nWeaponId;

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPlayerSoundFX::CreateObject
//
//	PURPOSE:	Create object associated with the CPlayerSoundFX
//
// ----------------------------------------------------------------------- //

// DIEHARD: every sound is a weapon sound, played with bLocal 0
LTBOOL CPlayerSoundFX::CreateObject(ILTClient *pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE)) return LTFALSE;

    uint32 dwId;
    if (m_pClientDE->GetLocalClientID(&dwId) != LT_OK) return LTFALSE;

	// Don't play sounds for this client...

    if (int(dwId) == m_nClientId) return LTFALSE;

	WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(m_nWeaponId);
	if (!pWeapon) return LTFALSE;

	PlayWeaponSound(pWeapon, m_vPos, (PlayerSoundId)m_nType);

    return LTFALSE;  // Delete me, I'm done :)
}
