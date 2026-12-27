// Die Hard's copy of NOLF's Weapon.cpp, with changes marked DIEHARD:. The class is Weapon_dh.h's.

// ----------------------------------------------------------------------- //
//
// MODULE  : Weapon.cpp
//
// PURPOSE : Weapon class - implementation
//
// CREATED : 9/25/97
//
// (c) 1997-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

// Die Hard's headers only. The names NOLF's dropped headers gave are declared below.
// WeaponFXTypes.h is NOLF's shared header of WFX_ flags.
#include "dhweapon.h"	// DIEHARD: Die Hard's GameBase, CWeapon, CWeapons, CProjectile
#include "WeaponFXTypes.h"
#include "iltserver.h"
#include "ltengineobjects.h"

const LTVector g_kvPlayerScubaCameraOffset(0.0, 30.0, 0.0);

#define INVALID_ANI				((HMODELANIM)-1)	// Character.h's

extern LTBOOL g_bInfiniteAmmo;

// DIEHARD: from Die Hard's server utilities
void PostScriptEvent(const char* szEvent);
HCLASS DH_GetClass(char* szClass);
LTBOOL IsPlayer(HOBJECT hObject);
LTBOOL IsAI(HOBJECT hObject);
int GetRandom(int lo, int hi);
float GetRandom(float min, float max);

#define INFINITE_AMMO_AMOUNT 1000

uint16 g_wIgnoreFX = 0;
uint8 g_nRandomWeaponSeed = 255;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::CWeapon
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CWeapon::CWeapon()
{
	// DIEHARD: the animation state is set here as well
	m_fDamageFactor		= 1.0f;
	m_eState			= W_IDLE;
    m_bHave             = LTFALSE;
	m_fRangeAdjust		= 1.0f;
	m_nAmmoInClip		= 0;
	m_nWeaponId			= 0;
	m_fLastIdleTime		= 0.0f;
	m_nAmmoId			= 0;
    m_pParent           = LTNULL;
	m_fIdleDelay		= WEAPON_MIN_IDLE_TIME;
    m_hModelObject      = LTNULL;
	m_bFireQueued		= LTFALSE;
	m_fDH48				= 1.0f;
	m_dwDH08			= 0;
	m_fDH4c				= WEAPON_MIN_IDLE_TIME;
	m_fLifeTime			= -1.0f;
	m_fDH0c				= 0.0f;
	m_fDH40				= 0.5f;
	m_fDH44				= 2.0f;

	m_nSelectAni		= INVALID_ANI;
	m_nDeselectAni		= INVALID_ANI;
	m_nIdle1Ani			= INVALID_ANI;
	m_nIdle2Ani			= INVALID_ANI;
	m_nFireAni			= INVALID_ANI;
	m_nStartFireAni		= INVALID_ANI;
	m_nEndFireAni		= INVALID_ANI;
	m_nReloadAni		= INVALID_ANI;
	m_nCurTracer		= 0;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::~CWeapon
//
//	PURPOSE:	Deallocate memory
//
// ----------------------------------------------------------------------- //

CWeapon::~CWeapon()
{
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::Init
//
//	PURPOSE:	Init object
//
// ----------------------------------------------------------------------- //

LTBOOL CWeapon::Init(CWeapons* pParent, HOBJECT hObj, int nWeaponId, int nAmmoId)
{
    if (!pParent || !hObj) return LTFALSE;

	m_pParent	= pParent;
	m_hObject   = hObj;
	m_nWeaponId	= nWeaponId;
	m_nAmmoId	= nAmmoId;

	m_pWeaponData = g_pWeaponMgr->GetWeapon(m_nWeaponId);
    if (!m_pWeaponData) return LTFALSE;

	m_pAmmoData = g_pWeaponMgr->GetAmmo(m_nAmmoId);
    if (!m_pAmmoData) return LTFALSE;

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::ReloadClip
//
//	PURPOSE:	Fill the clip
//
// ----------------------------------------------------------------------- //

void CWeapon::ReloadClip(LTBOOL bPlayReload, int nNewAmmo)
{
	if (!m_pParent) return;

	int nAmmo = nNewAmmo >= 0 ? nNewAmmo : m_pParent->GetAmmoCount(m_nAmmoId);
	int nShotsPerClip = m_pWeaponData->nShotsPerClip;

	// DIEHARD: a reload already playing is left alone

	if (bPlayReload && m_hModelObject && m_eState == W_RELOADING)
	{
		return;
	}

	// Clip is full...

	if (m_nAmmoInClip == nShotsPerClip)
	{
		return;
	}

	if (nAmmo > 0 && nShotsPerClip > 0 && bPlayReload)
	{
		m_eState = W_RELOADING;
	}

	int nNeeded = nShotsPerClip - m_nAmmoInClip;

	m_nAmmoInClip = nAmmo < nShotsPerClip ? nAmmo : nShotsPerClip;

	// DIEHARD: the clip's ammo comes out of the parent's

	if (!g_bInfiniteAmmo && !m_pWeaponData->bInfiniteAmmo)
	{
		if (nNeeded > m_pParent->GetAmmoCount(m_nAmmoId))
		{
			nNeeded = m_pParent->GetAmmoCount(m_nAmmoId);
		}

		m_pParent->UseAmmo(m_nAmmoId, nNeeded);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::FillClip
//
//	PURPOSE:	DIEHARD: ReloadClip without taking the ammo
//
// ----------------------------------------------------------------------- //

void CWeapon::FillClip(LTBOOL bPlayReload, int nNewAmmo)
{
	if (!m_pParent) return;

	int nAmmo = nNewAmmo >= 0 ? nNewAmmo : m_pParent->GetAmmoCount(m_nAmmoId);
	int nShotsPerClip = m_pWeaponData->nShotsPerClip;

	if (bPlayReload && m_hModelObject && m_eState == W_RELOADING)
	{
		return;
	}

	if (m_nAmmoInClip == nShotsPerClip)
	{
		return;
	}

	if (nAmmo > 0 && nShotsPerClip > 0 && bPlayReload)
	{
		m_eState = W_RELOADING;
	}

	m_nAmmoInClip = nAmmo < nShotsPerClip ? nAmmo : nShotsPerClip;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::UpdateFiring
//
//	PURPOSE:	DIEHARD: the animation state while the trigger is held
//
// ----------------------------------------------------------------------- //

void CWeapon::UpdateFiring()
{
	switch (m_eState)
	{
		case W_IDLE:
		case W_BEGIN_FIRING:
		case W_END_FIRING:
		{
			m_eState = W_BEGIN_FIRING;
			if (!PlayStartFireAni())
			{
				PlayFireAni();
				m_eState = W_FIRING;
			}
		}
		break;

		case W_FIRING:
		case W_FIRING_NOAMMO:
		{
			PlayFireAni();
		}
		break;

		case W_RELOADING:
		{
			if (!PlayReloadAni())
			{
				PlayFireAni();
				m_eState = W_FIRING;
			}
		}
		break;

		case W_SELECT:
		{
			if (!PlaySelectAni())
			{
				PlayStartFireAni();
				m_eState = W_BEGIN_FIRING;
			}
		}
		break;

		case W_DESELECT:
		{
			if (!PlayDeselectAni())
			{
				PlayIdleAni();
				m_eState = W_IDLE;
			}
		}
		break;

		case W_FIRED:
		default : break;
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::UpdateNotFiring
//
//	PURPOSE:	DIEHARD: the animation state while the trigger is up
//
// ----------------------------------------------------------------------- //

void CWeapon::UpdateNotFiring()
{
	switch (m_eState)
	{
		case W_IDLE:
		{
			PlayIdleAni();
		}
		break;

		case W_BEGIN_FIRING:
		case W_FIRING:
		case W_END_FIRING:
		case W_FIRING_NOAMMO:
		{
			m_eState = W_END_FIRING;
			if (PlayEndFireAni()) break;
			m_fLastIdleTime = g_pLTServer->GetTime();
			PlayIdleAni();
			m_eState = W_IDLE;
		}
		break;

		case W_RELOADING:
		{
			if (PlayReloadAni()) break;
			PlayIdleAni();
			m_eState = W_IDLE;
		}
		break;

		case W_SELECT:
		{
			if (PlaySelectAni()) break;
			PlayIdleAni();
			m_eState = W_IDLE;
		}
		break;

		case W_DESELECT:
		{
			if (PlayDeselectAni()) break;
			PlayIdleAni();
			m_eState = W_IDLE;
		}
		break;

		case W_FIRED:
		default : break;
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::UpdateWeapon
//
//  PURPOSE:    Update the weapon (fire if bFire == LTTRUE)
//
// ----------------------------------------------------------------------- //

WeaponState CWeapon::UpdateWeapon(WFireInfo & fireInfo, LTBOOL bFire)
{
	WeaponState eRet = W_IDLE;

	if (bFire)
	{
		fireInfo.nSeed = GetRandom(2,255);
		eRet = Fire(fireInfo);
		UpdateFiring();
	}
	else
	{
		UpdateNotFiring();
	}

	// DIEHARD: a queued shot goes off too

	if (m_bFireQueued)
	{
		fireInfo.nSeed = GetRandom(2,255);
		eRet = Fire(fireInfo);
	}

	return eRet;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::Fire
//
//	PURPOSE:	Fire the weapon
//
// ----------------------------------------------------------------------- //

WeaponState CWeapon::Fire(WFireInfo & info)
{
	if (!info.hFiredFrom || !g_pWeaponMgr || !m_pParent) return W_IDLE;

	g_nRandomWeaponSeed = info.nSeed;


	// Make sure we always have ammo if we should...

    LTBOOL bInfiniteAmmo = (g_bInfiniteAmmo || m_pWeaponData->bInfiniteAmmo);
	int nAmmo = INFINITE_AMMO_AMOUNT;
	if (!bInfiniteAmmo && IsPlayer(info.hFiredFrom) && (!info.bAltFire || m_nWeaponId != 0))
	{
		nAmmo = m_pParent->GetAmmoCount(m_nAmmoId);
	}

	// DIEHARD: weapon 6 keeps two values of the fire info

	if (m_nWeaponId == 6)
	{
		m_dwDH08 = info.bDH54;
		m_fDH0c = info.fDH50;
	}

	AmmoType eAmmoType = m_pAmmoData->eType;

	// Ignore the exit surface, silenced, and alt-fire fx...

	g_wIgnoreFX = WFX_EXITSURFACE | WFX_SILENCED | WFX_ALTFIRESND;

	// See if the weapon is silenced...

	if (GetSilencer())
	{
		g_wIgnoreFX &= ~WFX_SILENCED;	// Do silenced
		g_wIgnoreFX |= WFX_FIRESOUND;	// Don't do fire
	}
	else if (info.bAltFire)
	{
		g_wIgnoreFX &= ~WFX_ALTFIRESND;  // Do alt-fire
		g_wIgnoreFX |= WFX_FIRESOUND | WFX_SHELL;	 // Don't do fire
	}

	// If the player fired this and it is the appropriate weapon type,
	// don't worry about playing the fire sound (the player already played it)...

	if (IsPlayer(info.hFiredFrom))
	{
		// DIEHARD: the badge
		if (m_nWeaponId == 12)
		{
			PostScriptEvent("autoevent PlayerBadge");
		}

		if (eAmmoType == PROJECTILE)
		{
			g_wIgnoreFX |= WFX_FIRESOUND | WFX_ALTFIRESND;
		}
	}

	// See if we should do tracers or not...

	if (m_pAmmoData->pTracerFX)
	{
		++m_nCurTracer;
		if ((m_nCurTracer % m_pAmmoData->pTracerFX->nFrequency) != 0)
		{
			g_wIgnoreFX |= WFX_TRACER;
		}
	}
	else
	{
		g_wIgnoreFX |= WFX_TRACER;
	}

	int nShotsPerClip = m_pWeaponData->nShotsPerClip;

	// DIEHARD: alternate fire makes no effects at all

	if (info.bAltFire)
	{
		g_wIgnoreFX |= 0xffff;
	}

    LTRotation rRot;
    LTVector vU, vR, vF;

    g_pLTServer->GetObjectRotation(info.hFiredFrom, &rRot);
    g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

	// Create a projectile for every vector...

	int nVectorsPerShot = m_pWeaponData->nVectorsPerRound;

	WeaponPath wp;
	info.vOriginalPath = info.vPath;
    LTVector vOriginalPath = info.vPath;

	wp.nWeaponId = m_nWeaponId;
	wp.vU		 = vU;
	wp.vR		 = vR;
	wp.fPerturbR = info.fPerturbR;
	wp.fPerturbU = info.fPerturbU;

	for (int i=0; i < nVectorsPerShot; i++)
	{
		srand(g_nRandomWeaponSeed);
		g_nRandomWeaponSeed = GetRandom(2, 255);

		wp.vPath = vOriginalPath;

		// DIEHARD: weapon 3 perturbs a third as much, and an AI's shot takes the perturb from the fire info
		if (m_nWeaponId == 3)
		{
			g_pWeaponMgr->CalculateWeaponPath(wp, LTTRUE, LTFALSE);
		}
		else
		{
			g_pWeaponMgr->CalculateWeaponPath(wp, LTFALSE, IsAI(info.hFiredFrom));
		}

		info.vPath = wp.vPath;

		// Shoot the weapon...

		if (eAmmoType == PROJECTILE)
		{
			if (!CreateProjectile(rRot, info))
			{
				return W_IDLE;
			}
		}
		else if (eAmmoType == VECTOR || eAmmoType == (AmmoType)2)
		{
			// Don't actually create an object, just use our
			// parent's projectile object to do vector calculations...

			CProjectile* pProj = m_pParent->GetVecProjectile();
			if (pProj)
			{
				pProj->Setup(this, info);
			}
		}
	}

	if (nShotsPerClip > 0)
	{
		m_nAmmoInClip--;
	}

	m_bFireQueued = LTFALSE;

	return W_FIRED;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::CreateProjectile
//
//	PURPOSE:	Create the approprite projectile to fire.
//
// ----------------------------------------------------------------------- //

LTBOOL CWeapon::CreateProjectile(LTRotation & rRot, WFireInfo & info)
{
	if (!m_pAmmoData->pProjectileFX || !(m_pAmmoData->pProjectileFX->szClass[0])) return LTFALSE;

	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);

	theStruct.m_Rotation = rRot;
	theStruct.m_Pos = info.vFirePos;

	// DIEHARD: the projectile is named after its shooter
	sprintf(theStruct.m_Name, "%s_projectile", g_pLTServer->GetObjectName(info.hFiredFrom));

	HCLASS hClass = DH_GetClass(m_pAmmoData->pProjectileFX->szClass);

	if (hClass)
	{
		CProjectile* pProj = (CProjectile*)g_pLTServer->CreateObject(hClass, &theStruct);
		if (pProj)
		{
			pProj->Setup(this, info);
			return LTTRUE;
		}
	}

	return LTFALSE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::Play*Ani
//
//	PURPOSE:	DIEHARD: play one of the weapon's animations on its model.
//				LTTRUE while it is still playing.
//
// ----------------------------------------------------------------------- //

LTBOOL CWeapon::PlaySelectAni()
{
	if (!m_hModelObject || m_nSelectAni == INVALID_ANI) return LTFALSE;

	HMODELANIM hCurAni = g_pLTServer->GetModelAnimation(m_hModelObject);
	uint32 dwState = g_pLTServer->GetModelPlaybackState(m_hModelObject);

	if (hCurAni == m_nSelectAni && (dwState & MS_PLAYDONE)) return LTFALSE;

	if (hCurAni != m_nSelectAni)
	{
		g_pLTServer->SetModelAnimation(m_hModelObject, m_nSelectAni);
	}

	return LTTRUE;
}

LTBOOL CWeapon::PlayDeselectAni()
{
	if (!m_hModelObject || m_nDeselectAni == INVALID_ANI) return LTFALSE;

	HMODELANIM hCurAni = g_pLTServer->GetModelAnimation(m_hModelObject);
	uint32 dwState = g_pLTServer->GetModelPlaybackState(m_hModelObject);

	if (hCurAni == m_nDeselectAni && (dwState & MS_PLAYDONE)) return LTFALSE;

	if (hCurAni != m_nDeselectAni)
	{
		g_pLTServer->SetModelAnimation(m_hModelObject, m_nDeselectAni);
	}

	return LTTRUE;
}

LTBOOL CWeapon::PlayStartFireAni()
{
	if (!m_hModelObject || m_nStartFireAni == INVALID_ANI) return LTFALSE;

	HMODELANIM hCurAni = g_pLTServer->GetModelAnimation(m_hModelObject);
	uint32 dwState = g_pLTServer->GetModelPlaybackState(m_hModelObject);

	if (hCurAni == m_nStartFireAni && (dwState & MS_PLAYDONE)) return LTFALSE;

	if (hCurAni != m_nStartFireAni)
	{
		g_pLTServer->SetModelAnimation(m_hModelObject, m_nStartFireAni);
	}

	return LTTRUE;
}

LTBOOL CWeapon::PlayEndFireAni()
{
	if (!m_hModelObject || m_nEndFireAni == INVALID_ANI) return LTFALSE;

	HMODELANIM hCurAni = g_pLTServer->GetModelAnimation(m_hModelObject);
	uint32 dwState = g_pLTServer->GetModelPlaybackState(m_hModelObject);

	if (hCurAni == m_nEndFireAni && (dwState & MS_PLAYDONE)) return LTFALSE;

	if (hCurAni != m_nEndFireAni)
	{
		g_pLTServer->SetModelAnimation(m_hModelObject, m_nEndFireAni);
	}

	return LTTRUE;
}

LTBOOL CWeapon::PlayFireAni()
{
	if (!m_hModelObject) return LTFALSE;

	m_bFireAniPlaying = LTTRUE;

	HMODELANIM hCurAni = g_pLTServer->GetModelAnimation(m_hModelObject);
	uint32 dwState = g_pLTServer->GetModelPlaybackState(m_hModelObject);

	if (hCurAni != m_nFireAni || (dwState & MS_PLAYDONE))
	{
		g_pLTServer->SetModelAnimation(m_hModelObject, m_nFireAni);
		g_pLTServer->ResetModelAnimation(m_hModelObject);
	}

	return LTTRUE;
}

LTBOOL CWeapon::PlayReloadAni()
{
	if (!m_hModelObject || m_nReloadAni == INVALID_ANI) return LTFALSE;

	HMODELANIM hCurAni = g_pLTServer->GetModelAnimation(m_hModelObject);
	uint32 dwState = g_pLTServer->GetModelPlaybackState(m_hModelObject);

	if (hCurAni == m_nReloadAni && (dwState & MS_PLAYDONE)) return LTFALSE;

	if (hCurAni != m_nReloadAni && (dwState & MS_PLAYDONE))
	{
		g_pLTServer->SetModelAnimation(m_hModelObject, m_nReloadAni);
	}

	return LTTRUE;
}

LTBOOL CWeapon::PlayIdleAni()
{
	if (!m_hModelObject) return LTFALSE;

	m_bFireAniPlaying = LTFALSE;

	HMODELANIM hCurAni = g_pLTServer->GetModelAnimation(m_hModelObject);

	if ((hCurAni == m_nIdle1Ani || hCurAni == m_nIdle2Ani) &&
		!(g_pLTServer->GetModelPlaybackState(m_hModelObject) & MS_PLAYDONE))
	{
		return LTTRUE;
	}

	LTFLOAT fTime = g_pLTServer->GetTime();

	if (fTime > m_fLastIdleTime + m_fIdleDelay)
	{
		m_fLastIdleTime = fTime;
		m_fIdleDelay = GetRandom(WEAPON_MIN_IDLE_TIME, WEAPON_MAX_IDLE_TIME);

		HMODELANIM hAni = m_nIdle1Ani;
		if (m_nIdle2Ani != INVALID_ANI)
		{
			hAni = GetRandom(0, 1) == 0 ? m_nIdle1Ani : m_nIdle2Ani;
		}

		if (hAni == INVALID_ANI)
		{
			hAni = 0;
		}

		g_pLTServer->SetModelAnimation(m_hModelObject, hAni);

		return LTTRUE;
	}

	return LTFALSE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::SetModelObject()
//
//	PURPOSE:	Set the object associated with the weapon model
//
// ----------------------------------------------------------------------- //

void CWeapon::SetModelObject(HOBJECT hObj)
{
	m_hModelObject = hObj;

	if (m_hModelObject)
	{
        g_pLTServer->SetModelLooping(m_hModelObject, LTFALSE);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::InitAnimations()
//
//	PURPOSE:	DIEHARD: look the model's animations up
//
// ----------------------------------------------------------------------- //

void CWeapon::InitAnimations()
{
	if (!m_hModelObject) return;

	m_nSelectAni	= g_pLTServer->GetAnimIndex(m_hModelObject, "Select");
	m_nDeselectAni	= g_pLTServer->GetAnimIndex(m_hModelObject, "Deselect");
	m_nStartFireAni	= g_pLTServer->GetAnimIndex(m_hModelObject, "Start_fire");
	m_nFireAni		= g_pLTServer->GetAnimIndex(m_hModelObject, "Fire");
	m_nEndFireAni	= g_pLTServer->GetAnimIndex(m_hModelObject, "End_fire");
	m_nIdle1Ani		= g_pLTServer->GetAnimIndex(m_hModelObject, "Idle_1");
	m_nIdle2Ani		= g_pLTServer->GetAnimIndex(m_hModelObject, "Idle_2");
	m_nReloadAni	= g_pLTServer->GetAnimIndex(m_hModelObject, "Reload");
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::Select()
//
//	PURPOSE:	Select the weapon
//
// ----------------------------------------------------------------------- //

void CWeapon::Select()
{
	if (!m_nAmmoInClip)
	{
		ReloadClip(LTFALSE);
	}

	m_eState = W_SELECT;

	if (m_hModelObject && m_nSelectAni != INVALID_ANI)
	{
		g_pLTServer->SetModelAnimation(m_hModelObject, m_nSelectAni);
		g_pLTServer->ResetModelAnimation(m_hModelObject);
	}

	m_fLastIdleTime = g_pLTServer->GetTime();
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::Deselect()
//
//	PURPOSE:	Deselect the weapon
//
// ----------------------------------------------------------------------- //

void CWeapon::Deselect()
{
	m_eState = W_DESELECT;

	if (m_hModelObject && m_nDeselectAni != INVALID_ANI)
	{
		g_pLTServer->SetModelAnimation(m_hModelObject, m_nDeselectAni);
		g_pLTServer->ResetModelAnimation(m_hModelObject);
	}

	m_fLastIdleTime = g_pLTServer->GetTime();
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::GetInstDamage()
//
//	PURPOSE:	Get the instant damage done by this weapon
//
// ----------------------------------------------------------------------- //

LTFLOAT CWeapon::GetInstDamage() const
{
	if (!m_pAmmoData) return 0.0f;

	// DIEHARD: no damage factor or AI difficulty adjustment
	return (LTFLOAT) m_pAmmoData->nInstDamage;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::GetProgDamage()
//
//	PURPOSE:	Get the progressive damage done by this weapon
//
// ----------------------------------------------------------------------- //

LTFLOAT CWeapon::GetProgDamage() const
{
	if (!m_pAmmoData) return 0.0f;

	return m_pAmmoData->fProgDamage * m_fDamageFactor;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::CacheFiles
//
//	PURPOSE:	Cache files used by weapon.
//
// ----------------------------------------------------------------------- //

void CWeapon::CacheFiles()
{
	// DIEHARD: only while the server is caching
	if (!g_pWeaponMgr || !(g_pLTServer->GetServerFlags() & SS_CACHING)) return;

	WEAPON* pWeaponData = g_pWeaponMgr->GetWeapon(m_nWeaponId);
	if (pWeaponData)
	{
		pWeaponData->Cache(g_pWeaponMgr);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapon::AddMod
//
//	PURPOSE:	Add the specified mod to the weapon
//
// ----------------------------------------------------------------------- //

LTBOOL CWeapon::AddMod(CModData* pMod)
{
    if (!pMod) return LTFALSE;

	MOD* pM = g_pWeaponMgr->GetMod(pMod->m_nID);
    if (!pM) return LTFALSE;

    LTBOOL bRet = LTFALSE;

	for (int i=0; i < W_MAX_MODS; i++)
	{
		if (m_Mods[i].m_nID == WMGR_INVALID_ID)
		{
			m_Mods[i] = *pMod;

            return LTTRUE;
		}
	}

    return LTFALSE;
}
