// Die Hard's copy of NOLF's ProjectileFX.cpp, with its changes marked DIEHARD.
// Die Hard drops the detail level, the flying sound and the multiplayer projectile, and weapon 6's projectile is removed without detonating.

#define __PARTICLE_TRAIL_FX_H__		// DIEHARD: the trail's class as dh/ParticleTrailFX_dh.cpp has it, below
class CParticleTrailFX;				// for dh/ProjectileFX.h's bank
#include "dhfx.h"	// DIEHARD: this directory's effect headers, ahead of NOLF's
#include "stdafx.h"
#include "ProjectileFX.h"

// DIEHARD: the particle trail's view, with both constructors out of line
struct PTCREATESTRUCT : public SFXCREATESTRUCT
{
    PTCREATESTRUCT();

    uint8   nType;
};

class CParticleTrailFX : public CSpecialFX
{
	public :

		CParticleTrailFX();

        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();

	private :

        LTVector m_vLastPos;
        LTVector m_vColor1;
        LTVector m_vColor2;
        LTVector m_vDriftOffset;

        LTFLOAT  m_fSegmentTime;
        LTFLOAT  m_fFadeTime;
        LTFLOAT  m_fLifeTime;
        LTFLOAT  m_fStartTime;
        LTFLOAT  m_fOffsetTime;

		int		m_nNumPerPuff;
        uint8   m_nType;
};
#include "SFXMsgIds.h"
#include "ClientUtilities.h"
#include "iltphysics.h"
#include "WeaponFXTypes.h"
#include "SurfaceFunctions.h"
#include "DHWeapon.h"	// DIEHARD: Die Hard's AMMO record

// DIEHARD: the shell's accessors, in ShellGlue.cpp
LTBOOL DieHard_HaveClientShell();
class CMoveMgr;
CMoveMgr* DieHard_GetMoveMgr();			// the move manager, whose object is its first member

// DIEHARD: Die Hard's values.
// The user flag that lets a projectile pass is bit 22, and GetSurfaceType's result is compared as a byte against 6 (sky) and 3 (invisible).
#define DH_USRFLG_IGNORE_PROJECTILES	(1<<22)
#define DH_ST_INVISIBLE		3
#define DH_ST_SKY			6

// DIEHARD: the client's frame time
extern LTFLOAT g_fDieHardFrameTime;

// DIEHARD: Die Hard's AddLocalImpactFX
void DieHard_AddLocalImpactFX(HLOCALOBJ hObj, LTVector & vFirePos, LTVector & vImpactPoint,
	LTVector & vNormal, SurfaceType eType, LTVector & vPath, uint8 nWeaponId, uint8 nAmmoId,
	uint16 wIgnoreFX, HOBJECT hUserFlagsObj, LTBOOL bDieHard);

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::Init
//
//	PURPOSE:	Init the projectile system fx
//
// ----------------------------------------------------------------------- //

// DIEHARD: the destructor and the constructor are out of line here, where NOLF has them inline in the header
CProjectileFX::~CProjectileFX()
{
	RemoveFX();
}

CProjectileFX::CProjectileFX() : CSpecialFX()
{
	m_nWeaponId		= WMGR_INVALID_ID;
	m_nAmmoId		= WMGR_INVALID_ID;
	m_nFX			= 0;

    m_pSmokeTrail   = LTNULL;
    m_hFlare        = LTNULL;
    m_hLight        = LTNULL;
    m_hFlyingSound  = LTNULL;

	m_nShooterId	= -1;
    m_bLocal        = LTFALSE;

	m_fStartTime	= 0.0f;
    m_bDetonated    = LTFALSE;
    m_bAltFire      = LTFALSE;

    m_pProjectileFX = LTNULL;
}

LTBOOL CProjectileFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage)
{
    if (!CSpecialFX::Init(hServObj, hMessage)) return LTFALSE;
    if (!hMessage) return LTFALSE;

	PROJECTILECREATESTRUCT proj;

	proj.hServerObj = hServObj;
    proj.nWeaponId  = g_pLTClient->ReadFromMessageByte(hMessage);
    proj.nAmmoId    = g_pLTClient->ReadFromMessageByte(hMessage);
    proj.nShooterId = g_pLTClient->ReadFromMessageByte(hMessage);

	return Init(&proj);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::Init
//
//	PURPOSE:	Init the projectile fx
//
// ----------------------------------------------------------------------- //

LTBOOL CProjectileFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	PROJECTILECREATESTRUCT* pCS = (PROJECTILECREATESTRUCT*)psfxCreateStruct;

	m_nWeaponId		= pCS->nWeaponId;
	m_nAmmoId		= pCS->nAmmoId;
	m_nShooterId	= pCS->nShooterId;
	m_bLocal		= pCS->bLocal;
	m_bAltFire		= pCS->bAltFire;

	DHAMMO* pAmmo = (DHAMMO*)g_pWeaponMgr->GetAmmo(m_nAmmoId);
	if (!pAmmo || !pAmmo->pProjectileFX)
	{
        return LTFALSE;
	}

	m_pProjectileFX = pAmmo->pProjectileFX;
	m_nFX = m_pProjectileFX->nFlags;

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::CreateObject
//
//	PURPOSE:	Create the various fx
//
// DIEHARD: no detail level, flying sound or multiplayer projectile
// ----------------------------------------------------------------------- //

LTBOOL CProjectileFX::CreateObject(ILTClient* pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE) || !m_hServerObject) return LTFALSE;

    LTVector vPos;
    LTRotation rRot;
	m_pClientDE->GetObjectPos(m_hServerObject, &vPos);
	m_pClientDE->GetObjectRotation(m_hServerObject, &rRot);

	if (m_nFX & PFX_SMOKETRAIL)
	{
		CreateSmokeTrail(vPos, rRot);
	}

	if (m_nFX & PFX_LIGHT)
	{
		CreateLight(vPos, rRot);
	}

	if (m_nFX & PFX_FLARE)
	{
		CreateFlare(vPos, rRot);
	}

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::Update
//
//	PURPOSE:	Update the weapon fx
//
// DIEHARD: no multiplayer test, and weapon 6's projectile does not detonate
// ----------------------------------------------------------------------- //

LTBOOL CProjectileFX::Update()
{
    if (!m_pClientDE) return LTFALSE;

	if (m_hServerObject && m_bLocal)
	{
		if (!MoveServerObj())
		{
			if (m_nWeaponId != 6)
			{
                Detonate(LTNULL);
			}

			// Remove the "server" object...

			m_pClientDE->DeleteObject(m_hServerObject);
            m_hServerObject = LTNULL;
            m_bWantRemove = LTTRUE;
		}
	}


	// Update fx positions...

    LTRotation rRot;
    LTVector vPos;

	if (m_hServerObject)
	{
		m_pClientDE->GetObjectPos(m_hServerObject, &vPos);
		m_pClientDE->GetObjectRotation(m_hServerObject, &rRot);
	}


	// See if it is time to go away...

	if (m_bWantRemove)
	{
		RemoveFX();
        return LTFALSE;
	}


	if (m_pSmokeTrail)
	{
		m_pSmokeTrail->Update();
	}


	if (m_hFlare)
	{
		m_pClientDE->SetObjectPos(m_hFlare, &vPos);
		m_pClientDE->SetObjectRotation(m_hFlare, &rRot);
	}

	if (m_hLight)
	{
		m_pClientDE->SetObjectPos(m_hLight, &vPos);
		m_pClientDE->SetObjectRotation(m_hLight, &rRot);
	}

	if (m_hFlyingSound)
	{
		m_pClientDE->SetSoundPosition(m_hFlyingSound, &vPos);
	}


	// Update this here so m_vLastServPos is updated after we use it...

	CSpecialFX::Update();

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::MoveServerObj
//
//	PURPOSE:	Update mover
//
// DIEHARD: the step is the larger of the frame time and m_fUpdateDelta
// ----------------------------------------------------------------------- //

LTBOOL CProjectileFX::MoveServerObj()
{
    if (!m_pClientDE || !m_bLocal || !m_hServerObject || !g_pWeaponMgr) return LTFALSE;

    ILTClientPhysics* pPhysicsLT = (ILTClientPhysics *)m_pClientDE->Physics();
    if (!pPhysicsLT) return LTFALSE;

    LTFLOAT fTime = m_pClientDE->GetTime();

	// If we didn't hit anything we're done...

	if (fTime >= (m_fStartTime + m_pProjectileFX->fLifeTime))
	{
        return LTFALSE;
	}

    LTFLOAT fFrameTime = LTMAX(g_fDieHardFrameTime, m_fUpdateDelta);

	// Zero out the acceleration to start with.

    LTVector zeroVec;
	zeroVec.Init();
	pPhysicsLT->SetAcceleration(m_hServerObject, &zeroVec);

    LTBOOL bRet = LTTRUE;
	MoveInfo info;

	info.m_hObject  = m_hServerObject;
	info.m_dt		= fFrameTime;
	pPhysicsLT->UpdateMovement(&info);

	// DIEHARD: summed in retail's order
	if (info.m_Offset.x*info.m_Offset.x + info.m_Offset.z*info.m_Offset.z + info.m_Offset.y*info.m_Offset.y > 0.01f)
	{
        LTVector vDiff, vNewPos, vCurPos;
		m_pClientDE->GetObjectPos(m_hServerObject, &vCurPos);
		vNewPos = vCurPos + info.m_Offset;
		pPhysicsLT->MoveObject(m_hServerObject, &vNewPos, 0);

		vDiff = vCurPos - vNewPos;
		if (VEC_MAGSQR(vDiff) < 5.0f)
		{
            bRet = LTFALSE;
		}
	}
	else
	{
        bRet = LTFALSE;
	}

	return bRet;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::CreateSmokeTrail
//
//	PURPOSE:	Create a smoke trail special fx
//
// DIEHARD: a plain new, of the smoke type, not the bank
// ----------------------------------------------------------------------- //

void CProjectileFX::CreateSmokeTrail(LTVector & vPos, LTRotation & rRot)
{
	if (!DieHard_HaveClientShell() || !m_hServerObject) return;

	//  Particle smoke trail...

	PTCREATESTRUCT pt;

	pt.hServerObj = m_hServerObject;
	pt.nType	  = 1;

	m_pSmokeTrail = new CParticleTrailFX;
	if (!m_pSmokeTrail) return;

	m_pSmokeTrail->Init(&pt);
	m_pSmokeTrail->CreateObject(m_pClientDE);
 }


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::CreateFlare
//
//	PURPOSE:	Create a flare special fx
//
// ----------------------------------------------------------------------- //

void CProjectileFX::CreateFlare(LTVector & vPos, LTRotation & rRot)
{
	if (!m_pClientDE || !m_hServerObject) return;

	ObjectCreateStruct createStruct;
	createStruct.Clear();

	if (!m_pProjectileFX->szFlareSprite[0]) return;

	SAFE_STRCPY(createStruct.m_Filename, m_pProjectileFX->szFlareSprite);
	createStruct.m_ObjectType = OT_SPRITE;
	createStruct.m_Flags = FLAG_VISIBLE;
	VEC_COPY(createStruct.m_Pos, vPos);
    createStruct.m_Rotation = rRot;

	m_hFlare = m_pClientDE->CreateObject(&createStruct);
	if (!m_hFlare) return;

    LTFLOAT fScale = m_pProjectileFX->fFlareScale;
    LTVector vScale(fScale, fScale, 1.0f);
	m_pClientDE->SetObjectScale(m_hFlare, &vScale);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::CreateLight
//
//	PURPOSE:	Create a light special fx
//
// ----------------------------------------------------------------------- //

void CProjectileFX::CreateLight(LTVector & vPos, LTRotation & rRot)
{
	if (!m_pClientDE || !m_hServerObject) return;

	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

	createStruct.m_ObjectType = OT_LIGHT;
	createStruct.m_Flags = FLAG_VISIBLE | FLAG_DONTLIGHTBACKFACING;
	VEC_COPY(createStruct.m_Pos, vPos);

	m_hLight = m_pClientDE->CreateObject(&createStruct);
	if (!m_hLight) return;

    LTVector vColor = m_pProjectileFX->vLightColor;
    LTFLOAT fRadius = (LTFLOAT) m_pProjectileFX->nLightRadius;

	m_pClientDE->SetLightColor(m_hLight, vColor.x, vColor.y, vColor.z);
	m_pClientDE->SetLightRadius(m_hLight, fRadius);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::RemoveFX
//
//	PURPOSE:	Remove all fx
//
// DIEHARD: the trail is deleted, not returned to a bank
// ----------------------------------------------------------------------- //

void CProjectileFX::RemoveFX()
{
	if (!DieHard_HaveClientShell() || !m_pClientDE) return;

	if (m_pSmokeTrail)
	{
		delete m_pSmokeTrail;
        m_pSmokeTrail = LTNULL;
	}

	if (m_hFlare)
	{
		m_pClientDE->DeleteObject(m_hFlare);
        m_hFlare = LTNULL;
	}

	if (m_hLight)
	{
		m_pClientDE->DeleteObject(m_hLight);
        m_hLight = LTNULL;
	}

	if (m_hFlyingSound)
	{
		m_pClientDE->KillSound(m_hFlyingSound);
        m_hFlyingSound = LTNULL;
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::HandleTouch()
//
//	PURPOSE:	Handle touch notify message
//
// ----------------------------------------------------------------------- //

void CProjectileFX::HandleTouch(CollisionInfo *pInfo, float forceMag)
{
	if (!m_pClientDE || !pInfo || !pInfo->m_hObject || !DieHard_HaveClientShell()) return;

	 // Let it get out of our bounding box...

	CMoveMgr* pMoveMgr = DieHard_GetMoveMgr();
	if (pMoveMgr)
	{
		// Don't colide with the move mgr object...

		HLOCALOBJ hMoveObj = *(HLOCALOBJ*)pMoveMgr;
		if (pInfo->m_hObject == hMoveObj) return;

		// Don't colide with the player object...

		HLOCALOBJ hPlayerObj = m_pClientDE->GetClientObject();
		if (pInfo->m_hObject == hPlayerObj) return;
	}


	// See if we want to impact on this object...

    uint32 dwUsrFlags;
	m_pClientDE->GetObjectUserFlags(pInfo->m_hObject, &dwUsrFlags);
	if (dwUsrFlags & DH_USRFLG_IGNORE_PROJECTILES) return;

    LTBOOL bIsWorld = IsMainWorld(pInfo->m_hObject);

	// Don't impact on non-solid objects...

    uint32 dwFlags = m_pClientDE->GetObjectFlags(pInfo->m_hObject);
	if (!bIsWorld && !(dwFlags & FLAG_SOLID)) return;


	// See if we hit the sky...

	if (bIsWorld)
	{
		SurfaceType eType = (SurfaceType)(GetSurfaceType(pInfo->m_hPoly) & 0xff);

		if (eType == DH_ST_SKY)
		{
            m_bWantRemove = LTTRUE;
			return;
		}
		else if (eType == DH_ST_INVISIBLE)
		{
			// Keep going, ignore this object...
			return;
		}
	}

	Detonate(pInfo);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectileFX::Detonate()
//
//	PURPOSE:	Handle blowing up the projectile
//
// DIEHARD: Die Hard's AddLocalImpactFX
// ----------------------------------------------------------------------- //

void CProjectileFX::Detonate(CollisionInfo* pInfo)
{
	if (!m_pClientDE || m_bDetonated) return;

    m_bDetonated = LTTRUE;

	SurfaceType eType = ST_UNKNOWN;

    LTVector vPos;
	m_pClientDE->GetObjectPos(m_hServerObject, &vPos);

	// Determine the normal of the surface we are impacting on...

    LTVector vNormal;
	VEC_SET(vNormal, 0.0f, 1.0f, 0.0f);

	if (pInfo)
	{
		if (pInfo->m_hObject)
		{
			eType = GetSurfaceType(pInfo->m_hObject);
		}
		// HPOLY is a handle struct on Jupiter
		else if (pInfo->m_hPoly != INVALID_HPOLY)
		{
			eType = GetSurfaceType(pInfo->m_hPoly);

			VEC_COPY(vNormal, pInfo->m_Plane.m_Normal);

            LTRotation rRot;
            m_pClientDE->AlignRotation(&rRot, &vNormal, LTNULL);
			m_pClientDE->SetObjectRotation(m_hServerObject, &rRot);

			// Calculate where we really hit the plane...

            LTVector vVel, vP0, vP1;
			m_pClientDE->Physics()->GetVelocity(m_hServerObject, &vVel);

			VEC_COPY(vP1, vPos);
			VEC_MULSCALAR(vVel, vVel, g_fDieHardFrameTime);
			VEC_SUB(vP0, vP1, vVel);

            LTFLOAT fDot1 = VEC_DOT(pInfo->m_Plane.m_Normal, vP0) - pInfo->m_Plane.m_Dist;
            LTFLOAT fDot2 = VEC_DOT(pInfo->m_Plane.m_Normal, vP1) - pInfo->m_Plane.m_Dist;

			if (fDot1 < 0.0f && fDot2 < 0.0f || fDot1 > 0.0f && fDot2 > 0.0f)
			{
				VEC_COPY(vPos, vP1);
			}
			else
			{
                LTFLOAT fPercent = -fDot1 / (fDot2 - fDot1);
				VEC_LERP(vPos, vP0, vP1, fPercent);
			}
		}
	}
	else
	{
		// Since pInfo was null, this means the projectile's lifetime was up,
		// so we just blow-up in the air.

		eType = ST_AIR;
	}


    HOBJECT hObj = !!pInfo ? pInfo->m_hObject : LTNULL;
	DieHard_AddLocalImpactFX(hObj, m_vFirePos, vPos, vNormal, eType, m_vPath,
					   m_nWeaponId, m_nAmmoId, 0, LTNULL, LTFALSE);

    m_bWantRemove = LTTRUE;
}
