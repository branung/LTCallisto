// Die Hard's grenade and nail projectiles, from NOLF's ProjectileTypes.cpp.
// NOLF's lipstick grenades, the coin and the proximity grenade console variables are gone.

// ----------------------------------------------------------------------- //
//
// MODULE  : ProjectileTypes.cpp
//
// PURPOSE : Projectile classs - implementation
//
// CREATED : 10/3/97
//
// (c) 1997-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

// No automatic inlining in this unit
#pragma auto_inline(off)
// Die Hard's headers only. The names NOLF's dropped headers gave are declared below.
#include "dhstdafx.h"
#include "ContainerCodes_dh.h"	// DIEHARD: GetContainerCode and IsLiquid out of line
#include "dhweapon.h"	// DIEHARD: Die Hard's weapon layouts
#include "ProjectileTypes_dh.h"
#include "CVarTrack_dh.h"
#include "DamageTypes.h"
#include "iltphysics.h"

const LTVector g_kvPlayerScubaCameraOffset(0.0, 30.0, 0.0);

// What the dropped headers declared
float GetRandom(float min, float max);
// SurfaceFunctions.h's
LTBOOL IsMoveable(HOBJECT hObj);
SurfaceType GetSurfaceType(CollisionInfo & iInfo);
// Spawner.h's
BaseClass *SpawnObject( char *pszSpawn, const LTVector& vPos, const LTRotation& rRot );

#define DEFAULT_GRENADE_DAMPEN_PERCENT	0.35f
#define DEFAULT_GRENADE_MIN_VELOCITY	10.0f

// DIEHARD: Die Hard's user flag for objects that projectiles ignore
#define DH_USRFLG_IGNORE_PROJECTILES	(1<<22)

// Plays a sound described by a PlaySoundInfo
LTRESULT DH_PlaySound(PlaySoundInfo* pInfo, int bAlert);

static CVarTrack g_vtGrenadeDampenPercent;
static CVarTrack g_vtGrenadeMinVelMag;

static CVarTrack g_vtSpearStickPercentage;

// DIEHARD: CSpear::HandleImpact stores the physics interface here for its IsWorldObject test
static ILTPhysics* s_pPhysicsLT;

#pragma auto_inline(on)
CTList<CGrenade*> g_lstGrenades;
#pragma auto_inline(off)

BEGIN_CLASS(CGrenade)
END_CLASS_DEFAULT_FLAGS(CGrenade, CProjectile, NULL, NULL, CF_HIDDEN)

BEGIN_CLASS(CSpear)
END_CLASS_DEFAULT_FLAGS(CSpear, CProjectile, NULL, NULL, CF_HIDDEN)

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGrenade::CGrenade
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

// DIEHARD: point collision physics off, and the grenade always spins, where NOLF's spins only in single player.
// The bounce sound handle is gone.
CGrenade::CGrenade() : CProjectile()
{
	m_dwFlags &= ~FLAG_POINTCOLLIDE;

	m_vDims.Init(5.0f, 5.0f, 5.0f);

    m_bSpinGrenade  = LTTRUE;
    m_bUpdating     = LTTRUE;

	m_fPitch	= 0.0f;
	m_fYaw		= 0.0f;
	m_fRoll		= 0.0f;
	m_fPitchVel	= 0.0f;
	m_fYawVel	= 0.0f;
	m_fRollVel	= 0.0f;

	m_cBounces = 0;

	m_eContainerCode = CC_NO_CONTAINER;
	m_eLastHitSurface = ST_UNKNOWN;

	m_bRotatedToRest = LTFALSE;

	ResetRotationVel();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGrenade::~CGrenade
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CGrenade::~CGrenade()
{
	// Just to be safe...
	g_lstGrenades.Remove(this);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGrenade::Detonate
//
//	PURPOSE:	Go boom
//
// ----------------------------------------------------------------------- //

void CGrenade::Detonate(HOBJECT hObj)
{
	// We're blowing up, take us out of the grenade list
	g_lstGrenades.Remove(this);

	CProjectile::Detonate(hObj);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGrenade::HandleImpact
//
//	PURPOSE:	Handle bouncing off of things
//
// ----------------------------------------------------------------------- //

// DIEHARD: a fixed dampening of 0.75 on any surface, and a rest after the third bounce.
// The bounce sound plays through DH_PlaySound after the velocity is set and is never stopped.
void CGrenade::HandleImpact(HOBJECT hObj)
{
	if (!g_vtGrenadeDampenPercent.IsInitted())
	{
        g_vtGrenadeDampenPercent.Init(g_pLTServer, "GrenadeDampenPercent", LTNULL, DEFAULT_GRENADE_DAMPEN_PERCENT);
	}

	if (!g_vtGrenadeMinVelMag.IsInitted())
	{
        g_vtGrenadeMinVelMag.Init(g_pLTServer, "GrenadeMinVelMag", LTNULL, DEFAULT_GRENADE_MIN_VELOCITY);
	}


    LTVector vVel;
    g_pLTServer->GetVelocity(m_hObject, &vVel);

    LTVector vPos;
    g_pLTServer->GetObjectPos(m_hObject, &vPos);


	// See if we are impacting on liquid...

    LTBOOL bEnteringLiquid = LTFALSE;
    uint16 code;
    if (g_pLTServer->GetContainerCode(hObj, &code))
	{
		if (IsLiquid((ContainerCode)code))
		{
            bEnteringLiquid = LTTRUE;
		}
	}


	CollisionInfo info;
    g_pLTServer->GetLastCollision(&info);


	// Do the bounce, if the object we hit isn't liquid...

	if (!bEnteringLiquid)
	{
		vVel += (info.m_vStopVel * 2.0f);
	}


	// Dampen the grenade's new velocity based on the surface type...

    LTFLOAT fDampenPercent = g_vtGrenadeDampenPercent.GetFloat();

	m_eLastHitSurface = GetSurfaceType(info);
	SURFACE* pSurf = g_pSurfaceMgr->GetSurface(m_eLastHitSurface);

	fDampenPercent = 0.75f;

	vVel *= (1.0f - fDampenPercent);


	// See if we should come to a rest...

    LTVector vTest = vVel;
	vTest.y = 0.0f;

	if (vTest.Mag() < g_vtGrenadeMinVelMag.GetFloat() || m_cBounces > 2)
	{
		// If we're on the ground (or an object), stop movement...

		CollisionInfo standingInfo;
        g_pLTServer->GetStandingOn(m_hObject, &standingInfo);

		CollisionInfo* pInfo = standingInfo.m_hObject ? &standingInfo : &info;

		if (pInfo->m_hObject)
		{
			// Don't stop on walls...

			if (pInfo->m_Plane.m_Normal.y > 0.75f)
			{
				vVel.Init();

				// Turn off gravity, solid, and touch notify....

                uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
				dwFlags &= ~(FLAG_GRAVITY | FLAG_TOUCH_NOTIFY | FLAG_SOLID);

                g_pLTServer->SetObjectFlags(m_hObject, dwFlags);

				// Rotate to rest...

				RotateToRest();
			}
		}
	}


	// Reset rotation velocities due to the bounce...

	ResetRotationVel(&vVel, pSurf);


	// We need to subtact this out because the engine will add it back in,
	// kind of a kludge but necessary...

	vVel -= info.m_vStopVel;


    g_pLTServer->SetVelocity(m_hObject, &vVel);

	m_cBounces++;

	if (pSurf && ShouldPlayBounceSound(pSurf))
	{
		PlaySoundInfo playSoundInfo;
		memset(&playSoundInfo, 0, sizeof(PlaySoundInfo));

		playSoundInfo.m_hObject = m_hObject;
		playSoundInfo.m_vPosition = vPos;
		playSoundInfo.m_dwFlags = PLAYSOUND_3D | PLAYSOUND_ATTACHED | PLAYSOUND_GETHANDLE;
		playSoundInfo.m_fInnerRadius = 500.0f;
		playSoundInfo.m_fOuterRadius = 800.0f;
		strncpy(playSoundInfo.m_szSoundName, (char*)GetBounceSound(pSurf), _MAX_PATH);
		playSoundInfo.m_nPriority = 1;

		DH_PlaySound(&playSoundInfo, 1);
	}
}

// ----------------------------------------------------------------------- //

// DIEHARD: the grenade impact sound
static inline char* DHGrenadeImpactSnd(SURFACE* pSurface)
{
	return pSurface->szGrenadeImpactSnd;
}

LTBOOL CGrenade::ShouldPlayBounceSound(SURFACE* pSurface)
{
	return DHGrenadeImpactSnd(pSurface) != LTNULL;
}

// ----------------------------------------------------------------------- //

const char* CGrenade::GetBounceSound(SURFACE* pSurface)
{
	return DHGrenadeImpactSnd(pSurface);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGrenade::UpdateGrenade()
//
//	PURPOSE:	Update the grenade...
//
// ----------------------------------------------------------------------- //

// DIEHARD: no bounce sound to stop at the end
void CGrenade::UpdateGrenade()
{
	// Update my container code...

    LTVector vPos;
    g_pLTServer->GetObjectPos(m_hObject, &vPos);
    m_eContainerCode = GetContainerCode(g_pLTServer, vPos);


	// Update grenade spin...

	if (m_bSpinGrenade && m_bUpdating)
	{
		if (m_fPitchVel != 0 || m_fYawVel != 0 || m_fRollVel != 0)
		{
            LTFLOAT fDeltaTime = g_pLTServer->GetFrameTime();

			m_fPitch += m_fPitchVel * fDeltaTime;
			m_fYaw   += m_fYawVel * fDeltaTime;
			m_fRoll  += m_fRollVel * fDeltaTime;

            LTRotation rRot;
            g_pLTServer->SetupEuler(&rRot, m_fPitch, m_fYaw, m_fRoll);
            g_pLTServer->SetObjectRotation(m_hObject, &rRot);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGrenade::RotateToRest()
//
//	PURPOSE:	Rotate the grenade to its rest position...
//
// ----------------------------------------------------------------------- //

// DIEHARD: the grenade comes to rest on its side, and only a spinning grenade stops updating
void CGrenade::RotateToRest()
{
	// Record this grenade for AI's to be wary of

	if ( !m_bRotatedToRest )
	{
		g_lstGrenades.Add(this);
	}

	// At rest

	m_bRotatedToRest = LTTRUE;

	// Spin it if necessary

	if (m_bSpinGrenade)
	{
		LTRotation rRot;
		g_pLTServer->SetupEuler(&rRot, 0.0f, 0.0f, MATH_HALFPI);
		g_pLTServer->SetObjectRotation(m_hObject, &rRot);

		m_bUpdating = LTFALSE;
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGrenade::ResetRotationVel()
//
//	PURPOSE:	Update the grenade...
//
// ----------------------------------------------------------------------- //

void CGrenade::ResetRotationVel(LTVector* pvNewVel, SURFACE* pSurf)
{
	if (!m_bSpinGrenade) return;

	// (TO DO: base this on new velocity and surface hardness?)

    LTFLOAT fVal  = MATH_CIRCLE/2.0f;
    LTFLOAT fVal2 = MATH_CIRCLE;
	m_fPitchVel	 = GetRandom(-fVal, fVal);
	m_fYawVel	 = GetRandom(-fVal2, fVal2);
	m_fRollVel   = GetRandom(-fVal2, fVal2);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGrenade::EngineMessageFn
//
//	PURPOSE:	Handle engine messages
//
// ----------------------------------------------------------------------- //

uint32 CGrenade::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_UPDATE:
		{
			UpdateGrenade();
		}
		break;

		default : break;
	}

	return CProjectile::EngineMessageFn(messageID, pData, fData);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGrenade::Save
//
//	PURPOSE:	Save the object
//
// ----------------------------------------------------------------------- //

// DIEHARD: one raw block, from one byte past the marker
void CGrenade::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	CProjectile::Save(hWrite, dwSaveFlags);

	// The block's size comes from its members, which are all 4 bytes, so it is the same on x64
	hWrite->WriteRaw(&m_nSaveMarker + 1, (uint8*)&m_dwDH72c - (&m_nSaveMarker + 1));
}



// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CGrenade::Load
//
//	PURPOSE:	Load the object
//
// ----------------------------------------------------------------------- //

// DIEHARD: the same block.
// A grenade at rest is not put back on the grenade list.
void CGrenade::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	CProjectile::Load(hRead, dwLoadFlags);

	hRead->ReadRawFL(&m_nSaveMarker + 1, (uint8*)&m_dwDH72c - (&m_nSaveMarker + 1));
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSpear::~CSpear
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CSpear::~CSpear()
{
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSpear::HandleImpact
//
//	PURPOSE:	Handle bouncing off of things
//
// ----------------------------------------------------------------------- //

// DIEHARD: the spear is Die Hard's nail. A nail that sticks spawns a "Nail" object at the impact point.
// It sticks only in the main world, never in characters or bodies, and breaks against anything movable.
// The surface is still looked up, and then unused.
void CSpear::HandleImpact(HOBJECT hObj)
{
	if (!g_vtSpearStickPercentage.IsInitted())
	{
        g_vtSpearStickPercentage.Init(g_pLTServer, "SpearStickPercent", LTNULL, 0.9f);
	}

	if (!m_pAmmoData || !m_pAmmoData->pProjectileFX)
	{
		CProjectile::HandleImpact(hObj);
		return;
	}


	s_pPhysicsLT = g_pLTServer->Physics();

	CollisionInfo info;
    g_pLTServer->GetLastCollision(&info);

    LTVector vPos, vVel, vCurVel, vP0, vP1;
    g_pLTServer->GetObjectPos(m_hObject, &vPos);

    LTRotation rRot;
    g_pLTServer->GetObjectRotation(m_hObject, &rRot);


	enum SpearAction
	{
		eSpearActionBreak,
		eSpearActionStickWorld
	};

	SpearAction eSpearAction = eSpearActionStickWorld;

	// Randomly break even if we could sometimes stick...

	if (GetRandom(0.0f, 1.0f) > g_vtSpearStickPercentage.GetFloat())
	{
		eSpearAction = eSpearActionBreak;
	}

	if (LT_YES == s_pPhysicsLT->IsWorldObject(hObj))
	{
 		// Calculate where we really hit the world...

		g_pLTServer->GetVelocity(m_hObject, &vVel);

		vP1 = vPos;
        vCurVel = vVel * g_pLTServer->GetFrameTime();
		vP0 = vP1 - vCurVel;
		vP1 += vCurVel;

        LTFLOAT fDot1 = VEC_DOT(info.m_Plane.m_Normal, vP0) - info.m_Plane.m_Dist;
        LTFLOAT fDot2 = VEC_DOT(info.m_Plane.m_Normal, vP1) - info.m_Plane.m_Dist;

		if (fDot1 < 0.0f && fDot2 < 0.0f || fDot1 > 0.0f && fDot2 > 0.0f)
		{
			vPos = vP1;
		}
		else
		{
            LTFLOAT fPercent = -fDot1 / (fDot2 - fDot1);
			VEC_LERP(vPos, vP0, vP1, fPercent);
		}

		// Set our new "real" pos...

        g_pLTServer->SetObjectPos(m_hObject, &vPos);

		eSpearAction = eSpearActionStickWorld;
	}
	else if (IsMoveable(hObj))
	{
		eSpearAction = eSpearActionBreak;
	}

	SurfaceType eSurf = GetSurfaceType(info);
	SURFACE* pSurf = g_pSurfaceMgr->GetSurface(eSurf);
	if (eSpearActionBreak == eSpearAction)
	{
		CProjectile::HandleImpact(hObj);
		return;
	}

	// Create the nail...

	char szSpawn[512];
	sprintf(szSpawn, "Nail Filename %s; Skin %s; LifeTime 15",
		"SFX\\Projectiles\\Models\\nails.ltb", "SFX\\Projectiles\\Textures\\nails.dtx");

	LTVector vScale = m_pAmmoData->pProjectileFX->vModelScale;

	// Make sure the spear sticks out a little ways...

	vVel.Norm();
	vPos -= (vVel * vScale.z/2.0f);

	if (eSpearActionStickWorld == eSpearAction)
	{
		g_pLTServer->AlignRotation(&rRot, &vVel, LTNULL);
	}

	BaseClass* pClass = SpawnObject(szSpawn, vPos, rRot);

	if (pClass)
	{
		g_pLTServer->ScaleObject(pClass->m_hObject, &vScale);

		LTVector vDims;
		g_pLTServer->GetObjectDims(pClass->m_hObject, &vDims);
		vDims.x *= vScale.x;
		vDims.y *= vScale.y;
		vDims.z *= vScale.z;

		g_pLTServer->SetObjectDims(pClass->m_hObject, &vDims);

		// We don't want other projectiles to impact on us...

		uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(pClass->m_hObject);
		dwUsrFlags |= DH_USRFLG_IGNORE_PROJECTILES;
		g_pLTServer->SetObjectUserFlags(pClass->m_hObject, dwUsrFlags);
	}

	CProjectile::HandleImpact(hObj);
}
