// Die Hard's copy of NOLF's Projectile.cpp, rewritten where Die Hard differs and marked DIEHARD:.
// The class layout is Projectile_dh.h's.

// ----------------------------------------------------------------------- //
//
// MODULE  : Projectile.cpp
//
// PURPOSE : Projectile class - implementation
//
// CREATED : 9/25/97
//
// (c) 1997-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

// DIEHARD: Die Hard's headers only. The names NOLF's dropped headers gave are declared below.
#include "dhweapon.h"	// DIEHARD: Die Hard's GameBase, CWeapon, CProjectile, CWeaponMgr
#include "CVarTrack_dh.h"	// DIEHARD: GetFloat re-reads the variable
#include "ltengineobjects.h"
#include "iltserver.h"
// DIEHARD: not NOLF's Explosion.h, whose Setup takes two arguments, but Die Hard's Explosion
#define __EXPLOSION_H__
#include "Explosion_dh.h"
#include "ClientWeaponSFX.h"
#include "WeaponFXTypes.h"
#include "SFXMsgIds.h"
#include "iltmodel.h"
#include "ilttransform.h"
#include "iltphysics.h"

const LTVector g_kvPlayerScubaCameraOffset(0.0, 30.0, 0.0);

// What the dropped headers declared. MID_DAMAGE is ObjectMsgs.h's value.
#define MID_DAMAGE					1001
// From ServerUtilities
LTBOOL IsKindOf(HOBJECT hObject, const char* szClass);
LTBOOL IsKindOf(HOBJECT hObject, HOBJECT hObject2);
LTBOOL IsAI(HOBJECT hObject);
LTBOOL IsPlayer(HOBJECT hObject);
void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, HSTRING hMsg);
// From CommonUtilities
int GetRandom(int lo, int hi);
// From SurfaceFunctions.h
LTBOOL IsMoveable(HOBJECT hObj);
SurfaceType GetSurfaceType(IntersectInfo & iInfo);
SurfaceType GetSurfaceType(CollisionInfo & iInfo);
SurfaceType GetSurfaceType(HPOLY hPoly);
SurfaceType GetSurfaceType(HOBJECT hObj);


BEGIN_CLASS(CProjectile)
END_CLASS_DEFAULT_FLAGS(CProjectile, GameBase, NULL, NULL, CF_HIDDEN)

extern uint16 g_wIgnoreFX;
extern uint8  g_nRandomWeaponSeed;

// DIEHARD: from the AI glue, what a TerroristAI shooter is aiming at
HOBJECT DH_GetWeaponTarget(HOBJECT hObj);

// DIEHARD: Die Hard's sky surface is 6, not NOLF's ST_SKY
#define DH_ST_SKY	((SurfaceType)6)
// DIEHARD: and its invisible surface is 3
#define DH_ST_INVISIBLE	3

static bool DoVectorFilterFn(HOBJECT hObj, void *pUserData);

// DIEHARD: DoVector's helpers elsewhere in the module
class CharacterAI;
struct DHAIGoal;
LTBOOL IsTerroristAI(HOBJECT hObject);
LTFLOAT DH_GetShotAccuracy(HOBJECT hObj);
LTBOOL DH_AIIsDead(CharacterAI* pAI);
LTBOOL DH_AIUpdateGoal(CharacterAI* pAI, DHAIGoal* pGoal, LTVector* pvDest);
LTBOOL DH_SimpleModelIsOn(HOBJECT hObj);
LTBOOL DH_CanHear(HOBJECT hListener, HOBJECT hSource);
void DH_SendNoise(HOBJECT hObj, LTVector* pvPos);

// DIEHARD: HandleVectorImpact's fire position test is a radius test (NearlyEquals), not NOLF's Equals

// DIEHARD: Die Hard's SURFACE (SurfaceMgr.h) names the shoot-through fields
typedef SURFACE DHSurfaceView;

// DIEHARD: Die Hard's CProp, whose DH_TestHit DoVector calls
#include "prop_dh.h"

// DIEHARD: set by UpdateDoVectorValues when it has placed the next segment's start itself.
// DoVector then skips its own step once. The name is a guess.
static bool s_bDHVectorMoved;

#define MAX_MODEL_NODES			9999
#define UPDATE_DELTA			0.001f
#define MAX_VECTOR_LOOP			20

// DIEHARD: Die Hard's user flags
#define DH_USRFLG_MOVEABLE				(1<<17)
#define DH_USRFLG_IGNORE_PROJECTILES	(1<<22)

// DIEHARD: a third console variable, "MissileSpeed", initialized by Setup
static CVarTrack g_vtMissileSpeed;
static CVarTrack g_vtInvisibleMaxThickness;

CVarTrack g_vtNetFriendlyFire;

// DIEHARD: Die Hard's Explosion::Setup takes the weapon and the position too, declared above

// DIEHARD: CPlayerObj's client handle and the CSimpleModel that follows the player.
// They are read by name, through playerobj_dh.h, because their offsets move on x64.
#include "character_dh.h"
class CPlayerAttachments;
class Steam;
#include "playerobj_dh.h"
class DHPlayerObj : public CPlayerObj
{
public:
	HCLIENT GetClient() const { return m_hClient; }
	HOBJECT GetScriptModel() const { return m_hScriptModel; }
};

// DIEHARD: the physics interface, cached by the constructor and read by HandleTouch
static ILTPhysics* s_pPhysicsLT;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::CProjectile
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CProjectile::CProjectile() : GameBase(OT_MODEL)
{
	AddAggregate(&m_damage);

	m_dwDH64c				= 0;	// DIEHARD
    m_hObject               = LTNULL;
	m_fVelocity				= 0.0f;
	m_fInstDamage			= 0.0f;
	m_fProgDamage			= 0.0f;
	m_fMass					= INFINITE_MASS; //0.0f;
	m_fLifeTime				= 5.0f;
	m_fRange				= 10000.0f;
    m_bSilenced             = LTFALSE;
	m_bDH684				= LTFALSE;	// DIEHARD

	m_vDims.Init(1.0f, 1.0f, 1.0f);
	m_vFirePos.Init();
	m_vFlashPos.Init();

    m_hFiredFrom            = LTNULL;
	m_eInstDamageType		= DT_BULLET;
	m_eProgDamageType		= DT_UNSPECIFIED;
	m_nWeaponId				= 0;
	m_nAmmoId				= 0;

	m_fStartTime			= 0.0f;
    m_bObjectRemoved        = LTFALSE;

    m_bDetonated            = LTFALSE;

	m_dwFlags = FLAG_FORCECLIENTUPDATE | FLAG_POINTCOLLIDE | FLAG_NOSLIDING |
		FLAG_TOUCH_NOTIFY | FLAG_NOLIGHT | FLAG_RAYHIT;

	// DIEHARD: no damage types are excluded
	m_dwCantDamageTypes		= 0;

    m_pAmmoData         = LTNULL;
    m_pWeaponData       = LTNULL;

	m_bProcessInvImpact = LTFALSE;
	m_vInvisVel.Init();
	m_vInvisNewPos.Init();

	m_bNumCallsToAddImpact = 0;

	m_pFireInfo = &m_FireInfoCopy;			// DIEHARD: not in retail

	s_pPhysicsLT = g_pLTServer->Physics();	// DIEHARD
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::EngineMessageFn
//
//	PURPOSE:	Handle engine messages
//
// ----------------------------------------------------------------------- //

uint32 CProjectile::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_UPDATE:
		{
			Update();
		}
		break;

		case MID_PRECREATE:
		{
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
			if (pStruct)
			{
				pStruct->m_Flags = m_dwFlags;

				// This will be set in Setup()...
				// DIEHARD: Die Hard's placeholder model
				SAFE_STRCPY(pStruct->m_Filename, "Props\\Models\\Misc\\Invalid.ltb");

				pStruct->m_NextUpdate = UPDATE_DELTA;
			}
		}
		break;

		case MID_INITIALUPDATE:
		{
			InitialUpdate((int)fData);
		}
		break;

		case MID_TOUCHNOTIFY:
		{
			HandleTouch((HOBJECT)pData);
		}
		break;

		case MID_LINKBROKEN :
		{
			HOBJECT hLink = (HOBJECT)pData;
			if (hLink)
			{
				if (hLink == m_hFiredFrom)
				{
                    m_hFiredFrom = LTNULL;
				}
			}
		}
		break;

		// DIEHARD: no MID_SAVEOBJECT or MID_LOADOBJECT case, because Save and Load override GameBase's

		default : break;
	}


	return GameBase::EngineMessageFn(messageID, pData, fData);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::ObjectMessageFn
//
//	PURPOSE:	Handle object-to-object messages
//
// ----------------------------------------------------------------------- //

uint32 CProjectile::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
    uint32 dwRet = GameBase::ObjectMessageFn(hSender, messageID, hRead);

	switch(messageID)
	{
		case MID_DAMAGE:
		{
			if (m_damage.IsDead())
			{
                Detonate(LTNULL);
			}
		}
		break;

		default : break;
	}

	return dwRet;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::Setup
//
//	PURPOSE:	Set up a projectile with the information needed
//
// ----------------------------------------------------------------------- //

void CProjectile::Setup(CWeapon* pWeapon, WFireInfo & info)
{
	if (!pWeapon || !info.hFiredFrom || !g_pWeaponMgr) return;

	if (!g_vtMissileSpeed.IsInitted())
	{
        g_vtMissileSpeed.Init(g_pLTServer, "MissileSpeed", LTNULL, 1.0f);
	}
	if (!g_vtInvisibleMaxThickness.IsInitted())
	{
        g_vtInvisibleMaxThickness.Init(g_pLTServer, "InvisibleMaxThickness", LTNULL, 33.0f);
	}
	if (!g_vtNetFriendlyFire.IsInitted())
	{
        g_vtNetFriendlyFire.Init(g_pLTServer, "NetFriendlyFire", LTNULL, 0.0f);
	}

	m_FireInfoCopy		= info;				// DIEHARD: retail stores &info

	m_vDir				= info.vPath;
	m_vDir.Norm();

	m_hFiredFrom		= info.hFiredFrom;
	m_nWeaponId			= pWeapon->GetId();
	m_fLifeTime			= pWeapon->GetLifeTime();
	m_fInstDamage		= pWeapon->GetInstDamage();
	m_fProgDamage		= pWeapon->GetProgDamage();

	m_pWeaponData		= pWeapon->GetWeaponData();
	if (!m_pWeaponData) return;

	// DIEHARD: the ammo comes from the weapon's list, the second type for the alternate fire,
	// not from the weapon's current ammo.
	m_nAmmoId			= !info.bAltFire ? m_pWeaponData->aAmmoTypes[0] : m_pWeaponData->aAmmoTypes[1];
	m_pAmmoData			= g_pWeaponMgr->GetAmmo(m_nAmmoId);
	if (!m_pAmmoData) return;

	m_eInstDamageType	= m_pAmmoData->eInstDamageType;
	m_eProgDamageType	= m_pAmmoData->eProgDamageType;

	if (info.bOverrideVelocity)
	{
		m_fVelocity = info.fOverrideVelocity;
	}
	else if (info.bAltFire)
	{
        m_fVelocity = (LTFLOAT) (m_pAmmoData->pProjectileFX ? m_pAmmoData->pProjectileFX->nAltVelocity : 0);
	}
	else
	{
        m_fVelocity = (LTFLOAT) (m_pAmmoData->pProjectileFX ? m_pAmmoData->pProjectileFX->nVelocity : 0);
	}

    m_fRange            = (LTFLOAT) m_pWeaponData->nRange;

	// DIEHARD: weapon 0's alternate fire reaches 50 units
	if (info.bAltFire && m_nWeaponId == 0)
	{
		m_fRange = 50.0f;
	}

	// DIEHARD: a thrown velocity, 700 per unit of the fire info's strength, kept between 600 and 2000
	if (info.bDH54)
	{
		m_bDH684 = LTTRUE;

		LTFLOAT fVelocity = info.fDH50 * 700.0f;
		if (fVelocity > 2000.0f) fVelocity = 2000.0f;
		if (fVelocity < 600.0f) fVelocity = 600.0f;
		m_fVelocity = fVelocity;
	}

	m_bSilenced			= !!(pWeapon->GetSilencer());

	AmmoType eAmmoType  = m_pAmmoData->eType;

	m_vFirePos			= info.vFirePos;
	m_vFlashPos			= info.vFlashPos;

	m_dwDH64c			= info.dwDH58;	// DIEHARD
	m_bNumCallsToAddImpact = 0;

	// See if we start inside the test object...

	if (!TestInsideObject(info.hTestObj, eAmmoType))
	{
		if (eAmmoType == PROJECTILE)
		{
			DoProjectile();
		}
		else if (eAmmoType == VECTOR)
		{
			DoVector();
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::TestInsideObject
//
//	PURPOSE:	Test to see if the projectile is inside the test object
//
// ----------------------------------------------------------------------- //

LTBOOL CProjectile::TestInsideObject(HOBJECT hTestObj, AmmoType eAmmoType)
{
    if (!hTestObj) return LTFALSE;

	// See if we are inside the test object...

    LTVector vTestPos, vTestDims;
    g_pLTServer->GetObjectPos(hTestObj, &vTestPos);
    g_pLTServer->GetObjectDims(hTestObj, &vTestDims);

	if (m_vFirePos.x < vTestPos.x - vTestDims.x ||
		m_vFirePos.x > vTestPos.x + vTestDims.x ||
		m_vFirePos.y < vTestPos.y - vTestDims.y ||
		m_vFirePos.y > vTestPos.y + vTestDims.y ||
		m_vFirePos.z < vTestPos.z - vTestDims.z ||
		m_vFirePos.z > vTestPos.z + vTestDims.z)
	{
        return LTFALSE;
	}


	// We're inside the object, so we automatically hit the object...

	if (eAmmoType == PROJECTILE)
	{
		Detonate(hTestObj);
	}
	else
	{
		// DIEHARD: no hit node lookup for characters
		if (eAmmoType == VECTOR)
		{
			ImpactDamageObject(m_hFiredFrom, hTestObj, (uint32)-1);
		}

        LTVector vNormal(0, 1, 0);
		AddImpact(hTestObj, m_vFlashPos, vTestPos, vNormal, GetSurfaceType(hTestObj));
	}

	RemoveObject();

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::InitialUpdate()
//
//	PURPOSE:	Do first update
//
// ----------------------------------------------------------------------- //

void CProjectile::InitialUpdate(int nInfo)
{
    g_pLTServer->SetNetFlags(m_hObject, NETFLAG_POSUNGUARANTEED);

	if (nInfo == INITIALUPDATE_SAVEGAME) return;

    uint32 dwUserFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
    g_pLTServer->SetObjectUserFlags(m_hObject, dwUserFlags | DH_USRFLG_MOVEABLE);

	m_damage.Init(m_hObject);
	m_damage.SetMass(m_fMass);
	m_damage.SetHitPoints(1.0f);
	m_damage.SetMaxHitPoints(1.0f);
	m_damage.SetArmorPoints(0.0f);
	m_damage.SetMaxArmorPoints(0.0f);
    m_damage.SetCanHeal(LTFALSE);
    m_damage.SetCanRepair(LTFALSE);
    m_damage.SetApplyDamagePhysics(LTFALSE);

	// DIEHARD: the types replace the defaults
	m_damage.SetCantDamageTypes(m_dwCantDamageTypes);

    g_pLTServer->SetNextUpdate(m_hObject, UPDATE_DELTA);
    g_pLTServer->SetObjectDims(m_hObject, &m_vDims);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::Update()
//
//	PURPOSE:	Do update
//
// ----------------------------------------------------------------------- //

void CProjectile::Update()
{
	// Process moving us through an invisible object if necessary.  This is
	// done here since the position/velocity can't be updated in the touch
	// notify (since the engine is in the process of updating it)...

	if (m_bProcessInvImpact)
	{
		m_bProcessInvImpact = LTFALSE;
	    g_pLTServer->SetVelocity(m_hObject, &m_vInvisVel);
		g_pLTServer->SetObjectPos(m_hObject, &m_vInvisNewPos);
	}

    g_pLTServer->SetNextUpdate(m_hObject, UPDATE_DELTA);

	// If we didn't hit anything, blow up...

    if (g_pLTServer->GetTime() >= (m_fStartTime + m_fLifeTime))
	{
        Detonate(LTNULL);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::HandleTouch()
//
//	PURPOSE:	Handle touch notify message
//
// ----------------------------------------------------------------------- //

void CProjectile::HandleTouch(HOBJECT hObj)
{
	if (m_bObjectRemoved) return;

	// Don't process any touches until this has been cleared...

	if (m_bProcessInvImpact) return;

	 // Let it get out of our bounding box...

	if (hObj == m_hFiredFrom) return;

	// DIEHARD: no hit boxes, and no sky or invisible surface handling

	// Don't hit our own type of projectiles (for multi-projectile weapons
	// and projectiles that stick to objects)...

	if (IsKindOf(hObj, m_hObject))
	{
        CProjectile* pObj = (CProjectile*)g_pLTServer->HandleToObject(hObj);
		if (pObj)
		{
			if (pObj->GetFiredFrom() == m_hFiredFrom)
			{
				return;
			}
		}
	}

	// See if we want to impact on this object...

    uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(hObj);
	if (dwUsrFlags & DH_USRFLG_IGNORE_PROJECTILES) return;

    LTBOOL bIsWorld = (LT_YES == s_pPhysicsLT->IsWorldObject(hObj));

	// Don't impact on non-solid objects...

    uint32 dwFlags = g_pLTServer->GetObjectFlags(hObj);
	if (!bIsWorld && !(dwFlags & FLAG_SOLID)) return;

	HandleImpact(hObj);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::HandleImpact()
//
//	PURPOSE:	Allow sub-classes to handle impacts...Default is to
//				go boom.
//
// ----------------------------------------------------------------------- //

void CProjectile::HandleImpact(HOBJECT hObj)
{
	Detonate(hObj);
}


//
//	ROUTINE:	CProjectile::Detonate()
//
//	PURPOSE:	Handle blowing up the projectile
//
// ----------------------------------------------------------------------- //

// DIEHARD: Die Hard's Detonate is NOLF's without the cinematic test, the world model case or the
// anti-tunnel segment. Only the main world's last collision gives the surface and the normal, the
// rotation is aligned before the position is worked out, and the plane test reads the collision's
// normal. A CProp hit by weapon 9 takes no damage, weapon 6 fired by the player is heard by the AIs,
// and the damage carries the position and the weapon id.
void CProjectile::Detonate(HOBJECT hObj)
{
	if (m_bDetonated) return;

    m_bDetonated = LTTRUE;

	SurfaceType eType = ST_UNKNOWN;

    LTVector vPos;
    g_pLTServer->GetObjectPos(m_hObject, &vPos);

	// Determine the normal of the surface we are impacting on...

    LTVector vNormal(0.0f, 1.0f, 0.0f);

	if (hObj)
	{
        if (LT_YES == s_pPhysicsLT->IsWorldObject(hObj))
		{
			CollisionInfo info;
            g_pLTServer->GetLastCollision(&info);

			if (info.m_hPoly != INVALID_HPOLY)
			{
				eType = GetSurfaceType(info.m_hPoly);
			}

			vNormal = info.m_Plane.m_Normal;

            LTRotation rRot;
            g_pLTServer->AlignRotation(&rRot, &vNormal, LTNULL);
            g_pLTServer->SetObjectRotation(m_hObject, &rRot);

			// Calculate where we really hit the plane...

            LTVector vVel, vP0, vP1;
            g_pLTServer->GetVelocity(m_hObject, &vVel);

			vP1 = vPos;
            vVel *= g_pLTServer->GetFrameTime();
			vP0 = vP1 - vVel;
			vP1 += vVel;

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
		}
	}
	else
	{
		// Since hObj was null, this means the projectile's lifetime was up,
		// so we just blew-up in the air.

		eType = ST_AIR;
	}


	if (eType == ST_UNKNOWN)
	{
		eType = GetSurfaceType(hObj);
	}


	AddImpact(hObj, m_vFlashPos, vPos, vNormal, eType);

	if (!IsKindOf(hObj, "CProp") || m_nWeaponId != 9)
	{
		if (m_nWeaponId == 6 && IsPlayer(m_hFiredFrom))
		{
			DH_SendNoise(m_hFiredFrom ? m_hFiredFrom : m_hObject, &vPos);
		}

		// Handle impact damage...

		if (hObj)
		{
			HOBJECT hDamager = m_hFiredFrom ? m_hFiredFrom : m_hObject;
			ImpactDamageObject(hDamager, hObj, LTNULL, &vPos, m_nWeaponId);
		}
	}

	// Remove projectile from world...

	RemoveObject();
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::AddImpact()
//
//	PURPOSE:	Add an impact object.
//
// ----------------------------------------------------------------------- //

// DIEHARD: the fire info's three extra fields (m_dwDH24, m_dwDH64c and the
// shooter's weapon target) go into the struct; a CProp suppresses the exit
// mark as a moveable object does; no CharFireInfo for the shooter.
void CProjectile::AddImpact(HOBJECT hObj, LTVector vFirePos, LTVector vImpactPos,
                            LTVector vSurfaceNormal, SurfaceType eType)
{
	// Create the client side weapon fx...

	CLIENTWEAPONFX fxStruct;

	fxStruct.hFiredFrom		= m_hFiredFrom;
	fxStruct.vSurfaceNormal	= vSurfaceNormal;
	fxStruct.vFirePos		= vFirePos;
	fxStruct.vPos			= vImpactPos + (m_vDir * -1.0f);
	fxStruct.hObj			= hObj;
	fxStruct.nWeaponId		= m_pWeaponData->nId;
	fxStruct.nAmmoId		= m_pAmmoData->nId;
	fxStruct.nSurfaceType	= eType;
	fxStruct.wIgnoreFX		= g_wIgnoreFX;
	fxStruct.dwDH34			= m_dwDH24;							// DIEHARD
	fxStruct.dwDH38			= m_dwDH64c;						// DIEHARD
	fxStruct.hDH3c			= DH_GetWeaponTarget(m_hFiredFrom);	// DIEHARD

	// Always use the flash position for the first call to AddImpact...

	if (m_bNumCallsToAddImpact == 0)
	{
		fxStruct.vFirePos = m_vFlashPos;
	}

	// If we do multiple calls to AddImpact, make sure we only do some
	// effects once :)

	g_wIgnoreFX |= WFX_SHELL | WFX_LIGHT | WFX_MUZZLE;


	// Allow exit surface fx on the next call to AddImpact...

	g_wIgnoreFX &= ~WFX_EXITSURFACE;


	if (IsMoveable(hObj))
	{
		// Well, don't do too many exit marks...The server will add one
		// if necessary...

		g_wIgnoreFX |= WFX_EXITMARK;
	}


	// If this is a player object, get the client id...

	if (IsPlayer(m_hFiredFrom))
	{
        DHPlayerObj* pPlayer = (DHPlayerObj*) g_pLTServer->HandleToObject(m_hFiredFrom);
		if (pPlayer)
		{
            fxStruct.nShooterId = (uint8) g_pLTServer->GetClientID(pPlayer->GetClient());
		}
	}

	if (IsKindOf(hObj, "CProp"))
	{
		g_wIgnoreFX |= WFX_EXITMARK;	// DIEHARD
	}

	CreateClientWeaponFX(fxStruct, m_pFireInfo);	// DIEHARD: and the fire info

	// Do the area and progressive (over time) damage...

	if ((m_pAmmoData->nAreaDamage > 0.0f && eType != DH_ST_SKY) ||
		 m_pAmmoData->fProgDamageLifetime > 0.0f)
	{
		AddExplosion(vImpactPos, vSurfaceNormal);
	}

	m_bNumCallsToAddImpact++;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::AddExplosion()
//
//	PURPOSE:	Add an explosion
//
// ----------------------------------------------------------------------- //

void CProjectile::AddExplosion(LTVector vPos, LTVector vNormal)
{
    HCLASS hClass = g_pLTServer->GetClass("Explosion");
	if (!hClass) return;

	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);
	theStruct.m_Pos = vPos;

    LTRotation rRot;
    g_pLTServer->AlignRotation(&rRot, &vNormal, &vNormal);
    theStruct.m_Rotation = rRot;

    Explosion* pExplosion = (Explosion*)g_pLTServer->CreateObject(hClass, &theStruct);
	if (pExplosion)
	{
		pExplosion->Setup(m_hFiredFrom, m_nAmmoId, m_nWeaponId, &vPos);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::AddSpecialFX()
//
//	PURPOSE:	Add client-side special fx
//
// ----------------------------------------------------------------------- //

void CProjectile::AddSpecialFX()
{
	if (!g_pWeaponMgr) return;

	// If this is a player object, get the client id...

    uint8 nShooterId = -1;
	if (IsPlayer(m_hFiredFrom))
	{
        DHPlayerObj* pPlayer = (DHPlayerObj*) g_pLTServer->HandleToObject(m_hFiredFrom);
		if (pPlayer)
		{
            nShooterId = (uint8) g_pLTServer->GetClientID(pPlayer->GetClient());
		}
	}


	// Create a special fx...

    HMESSAGEWRITE hMessage = g_pLTServer->StartSpecialEffectMessage(this);
    g_pLTServer->WriteToMessageByte(hMessage, SFX_PROJECTILE_ID);
    g_pLTServer->WriteToMessageByte(hMessage, m_pWeaponData->nId);
    g_pLTServer->WriteToMessageByte(hMessage, m_pAmmoData->nId);
    g_pLTServer->WriteToMessageByte(hMessage, nShooterId);
    g_pLTServer->EndMessage(hMessage);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::RemoveObject()
//
//	PURPOSE:	Remove the object, and do clean up (isle 4)
//
// ----------------------------------------------------------------------- //

// DIEHARD: GameBase's virtual, which just removes the object
void CProjectile::Remove()
{
	if (m_bObjectRemoved) return;

	g_pLTServer->RemoveObject(m_hObject);
	m_bObjectRemoved = LTTRUE;
}
// ----------------------------------------------------------------------- //
//
//	ROUTINE:	DoVectorPolyFilterFn()
//
//	PURPOSE:	Handle filtering out unwanted polies
//
// ----------------------------------------------------------------------- //

LTBOOL DoVectorPolyFilterFn(HPOLY hPoly, void *pUserData)
{
	// Don't filter for now...

    return LTTRUE;

	// Make sure we hit a surface type we care about...

	SurfaceType eSurfType = GetSurfaceType(hPoly);

	if (eSurfType == ST_INVISIBLE)
	{
        return LTFALSE;
	}

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	DoVectorFilterFn()
//
//	PURPOSE:	Filter the attacker out of IntersectSegment
//				calls (so you don't shot yourself).  Also handle
//				AIs of the same alignment not shooting eachother
//
// ----------------------------------------------------------------------- //

// DIEHARD: Die Hard's filter reads the object's user flags. The surface byte 1 or 3, or the kind
// byte 0x400 or 0x700, is passed through. Then pUserData is a NULL terminated list of objects to
// ignore, where NOLF's was the one attacker and a run of character tests.
bool DoVectorFilterFn(HOBJECT hObj, void *pUserData)
{
	uint32 dwFlags = g_pLTServer->GetObjectUserFlags(hObj);
	uint32 dwType = dwFlags & 0xff;
	if (dwType == 1 || dwType == 3) return LTFALSE;

	uint32 dwKind = dwFlags & 0xff00;
	if (dwKind == 0x400 || dwKind == 0x700) return LTFALSE;

	HOBJECT* phIgnore = (HOBJECT*)pUserData;
	if (phIgnore)
	{
		while (*phIgnore)
		{
			if (hObj == *phIgnore) return LTFALSE;
			phIgnore++;
		}
	}

	return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::DoProjectile
//
//	PURPOSE:	Do projectile stuff...
//
// ----------------------------------------------------------------------- //

void CProjectile::DoProjectile()
{
	if (!m_pAmmoData || !m_pAmmoData->pProjectileFX) return;

	// Set up the model...

	ObjectCreateStruct createStruct;
	createStruct.Clear();

	SAFE_STRCPY(createStruct.m_Filename, m_pAmmoData->pProjectileFX->szModel);
	SAFE_STRCPY(createStruct.m_SkinNames[0], m_pAmmoData->pProjectileFX->szSkin);

    g_pLTServer->Common()->SetObjectFilenames(m_hObject, &createStruct);
    g_pLTServer->ScaleObject(m_hObject, &(m_pAmmoData->pProjectileFX->vModelScale));

    uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
	// DIEHARD: and bit 17
    g_pLTServer->SetObjectFlags(m_hObject, dwFlags | FLAG_VISIBLE | (1<<17));


	// Start your engines...

    m_fStartTime = g_pLTServer->GetTime();


	// Make the flash position the same as the fire position...

	m_vFlashPos	= m_vFirePos;


	// If we have a fired from object, make a link to it...

	if (m_hFiredFrom)
	{
        g_pLTServer->CreateInterObjectLink(m_hObject, m_hFiredFrom);
	}


	// Set our force ignore limit and mass...

	g_pLTServer->SetBlockingPriority(m_hObject, 0);
	g_pLTServer->SetForceIgnoreLimit(m_hObject, 0.0f);
    g_pLTServer->SetObjectMass(m_hObject, m_fMass);


	// Make sure we are pointing in the direction we are traveling...

    LTRotation rRot;
    g_pLTServer->AlignRotation(&rRot, &m_vDir, LTNULL);
    g_pLTServer->SetObjectRotation(m_hObject, &rRot);


	// Make sure we have the correct flags set...

    dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
	dwFlags |= m_pAmmoData->pProjectileFX->dwObjectFlags;
    g_pLTServer->SetObjectFlags(m_hObject, dwFlags);


	// And away we go...

    LTVector vVel;
	// DIEHARD: scaled by MissileSpeed
	vVel = m_vDir * (g_vtMissileSpeed.GetFloat(1.0f) * m_fVelocity);
    g_pLTServer->SetVelocity(m_hObject, &vVel);


	// Special case of 0 life time...

	if (m_fLifeTime <= 0.0f)
	{
        Detonate(LTNULL);
	}
	else
	{
		AddSpecialFX();
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::DoVector
//
//	PURPOSE:	Do vector stuff
//
// ----------------------------------------------------------------------- //

// DIEHARD: Die Hard's DoVector is not NOLF's. The filter's user data is a NULL terminated list of
// objects to pass through: the shooter, a player shooter's script model, then each object the vector
// went through, 15 at most. After a hit the next segment starts a hair past the impact point, unless
// UpdateDoVectorValues moved it. What it goes through: a CProp whose hit boxes miss, a Clip, a trigger,
// a Glass whose user flag byte is 1, a volume brush, a polygrid, a ladder, and AIs the shot does not
// reach. A GameBase hit by weapon 7 gets "CLIP" and stops the vector. Weapon 9 never traces at all.
void CProjectile::DoVector()
{
	IntersectInfo iInfo;
	IntersectQuery qInfo;

    LTVector vTo, vFrom, vOriginalFrom;
	vFrom = m_vFirePos;
	vOriginalFrom = vFrom;
	vTo	= vFrom + (m_vDir * m_fRange);

	qInfo.m_Flags = INTERSECT_OBJECTS | INTERSECT_HPOLY;

    LTBOOL bDone = LTFALSE;

	int nLoopCount = 0; // No infinite loops thanks.

	HOBJECT hIgnore[16];
	hIgnore[0] = m_hFiredFrom;
	hIgnore[1] = LTNULL;
	if (IsPlayer(m_hFiredFrom))
	{
		hIgnore[1] = ((DHPlayerObj*)g_pLTServer->HandleToObject(m_hFiredFrom))->GetScriptModel();
		hIgnore[2] = LTNULL;
	}

	int nIgnore = 1;
	CharacterAI* pAI;
	LTBOOL bTerrorist = IsTerroristAI(m_hFiredFrom);

	m_dwDH24 = 0;
	m_dwDH28 = 0;
	s_bDHVectorMoved = false;

	if (m_nWeaponId != 9)
	{
		do
		{
			// Make sure we don't loop forever...

			if (nLoopCount++ > MAX_VECTOR_LOOP)
			{
				g_pLTServer->CPrint("ERROR in CProjectile::DoVector() - Infinite loop encountered!!!");
				bDone = LTTRUE;
			}

			qInfo.m_FilterFn	 = DoVectorFilterFn;
			qInfo.m_pUserData	 = hIgnore;

			if (nLoopCount > 1)
			{
				if (s_bDHVectorMoved)
				{
					s_bDHVectorMoved = false;
				}
				else
				{
					iInfo.m_Point += m_vDir * 0.00001f;
					vFrom = iInfo.m_Point;
				}
			}

			qInfo.m_From = vFrom;
			qInfo.m_To   = vTo;

			if (g_pLTServer->IntersectSegment(&qInfo, &iInfo))
			{
			g_pLTServer->GetObjectClass(iInfo.m_hObject);

			if (IsKindOf(iInfo.m_hObject, "CProp"))
			{
				CProp* pProp = (CProp*)g_pLTServer->HandleToObject(iInfo.m_hObject);
				if (!pProp) goto Done;
				if (pProp->DH_TestHit(&iInfo, &vFrom)) goto HitFromStart;
				goto PassThrough;
			}

			if (IsKindOf(iInfo.m_hObject, "Clip")) goto PassThrough;
			if (IsKindOf(iInfo.m_hObject, "CTrigger")) goto PassThrough;
			if (IsKindOf(iInfo.m_hObject, "Glass") &&
				(uint8)g_pLTServer->GetObjectUserFlags(iInfo.m_hObject) == 1) goto PassThrough;
			if (IsKindOf(iInfo.m_hObject, "VolumeBrush")) goto PassThrough;
			if (IsKindOf(iInfo.m_hObject, "PolyGrid")) goto PassThrough;

			if (IsKindOf(iInfo.m_hObject, "GameBase") && m_nWeaponId == 7)
			{
				HSTRING hStr = g_pLTServer->CreateString("CLIP");
				SendTriggerMsgToObject(this, iInfo.m_hObject, hStr);
				g_pLTServer->FreeString(hStr);
				goto Done;
			}

			if (IsKindOf(iInfo.m_hObject, "Ladder") && nIgnore < 15) goto Add;

			if (bTerrorist)
			{
				if (IsAI(iInfo.m_hObject))
				{
					LTFLOAT fAccuracy = DH_GetShotAccuracy(m_hFiredFrom);
					if (!DH_CanHear(iInfo.m_hObject, m_hFiredFrom) && nIgnore < 15) goto Add;
					pAI = (CharacterAI*)g_pLTServer->HandleToObject(iInfo.m_hObject);
					if (!pAI) goto Done;
					if ((fAccuracy == 0.0f || DH_AIIsDead(pAI)) && nIgnore < 15) goto Add;
					if (DH_AIUpdateGoal(pAI, (DHAIGoal*)&iInfo, &vFrom)) goto HitFromStart;
					if (nIgnore < 15) goto Add;
				}

				if (IsPlayer(iInfo.m_hObject) || DH_SimpleModelIsOn(iInfo.m_hObject))
				{
					LTFLOAT fAccuracy = DH_GetShotAccuracy(m_hFiredFrom);
					if (fAccuracy == 0.0f) goto PassThrough;
					if (fAccuracy == 500.0f) m_fInstDamage = 101.0f;
				}
			}
			else
			{
				if (IsAI(iInfo.m_hObject))
				{
					pAI = (CharacterAI*)g_pLTServer->HandleToObject(iInfo.m_hObject);
					if (!pAI) goto Done;
					if (DH_AIIsDead(pAI) && nIgnore < 15) goto Add;
					if (!DH_AIUpdateGoal(pAI, (DHAIGoal*)&iInfo, &vFrom)) goto PassThrough;
					HandleVectorImpact(iInfo, vOriginalFrom, vTo);
					if (!m_dwDH24) goto Done;
					goto PassThrough;
				}
			}

			if (HandleVectorImpact(iInfo, vFrom, vTo)) goto Done;
			continue;

PassThrough:
			if (nIgnore >= 15) goto Done;
Add:
			hIgnore[nIgnore++] = iInfo.m_hObject;
			hIgnore[nIgnore] = LTNULL;
			}
			else // Didn't hit anything...
			{
				bDone = LTTRUE;
			}
		}
		while (!bDone);
	}


	// Didn't hit anything so just impact at the end pos...

	{
		LTVector vUp(0.0f, 1.0f, 0.0f);
		AddImpact(LTNULL, m_vFlashPos, vTo, vUp, DH_ST_SKY);
	}

Done:
	// Okay, we're all done now...bye, bye...

	RemoveObject();
	return;

HitFromStart:
	HandleVectorImpact(iInfo, vOriginalFrom, vTo);
	goto Done;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::HandleVectorImpact
//
//	PURPOSE:	Handle a vector hitting something
//
// ----------------------------------------------------------------------- //

// DIEHARD: Die Hard's HandleVectorImpact. Surface types are compared by their low byte, and an
// unknown one is replaced by the object's user flags, whose kind byte 0x700 stops the vector at once.
// Kind 0x500 is not damaged. Weapon 8 sends "Axed", surface 2 sets m_dwDH24 and lets the vector go
// on, an always shoot through surface passes a thickness of 1, and the test segment's filter takes
// DoVector's list, here only the shooter.
LTBOOL CProjectile::HandleVectorImpact(IntersectInfo & iInfo, LTVector & vFrom,
                                     LTVector & vTo)
{
	// Get the surface type...

	SurfaceType eSurfType = GetSurfaceType(iInfo);


	// See if we hit an invisible surface...

	if ((uint8)eSurfType == DH_ST_INVISIBLE)
	{
		if (!CalcInvisibleImpact(iInfo, eSurfType))
		{
			SURFACE* pSurf = g_pSurfaceMgr->GetSurface(eSurfType);
            if (!pSurf) return LTTRUE;

			return UpdateDoVectorValues(*pSurf, 0.0f, iInfo.m_Point, vFrom, vTo);
		}
	}

	if ((uint8)eSurfType == 0)
	{
		eSurfType = (SurfaceType)g_pLTServer->GetObjectUserFlags(iInfo.m_hObject);
	}

	if ((eSurfType & 0xff00) == 0x700) return LTTRUE;


	// See if we hit an object that should be damaged...

    LTBOOL bHitWorld = (LT_YES == s_pPhysicsLT->IsWorldObject(iInfo.m_hObject));

	if (!bHitWorld && (eSurfType & 0xff00) != 0x500)
	{
		// The plane goes as the rotation the damage carries, and both are four floats in Jupiter too
		static_assert(sizeof(iInfo.m_Plane) == sizeof(LTRotation), "LTPlane and LTRotation are 16 bytes");
		ImpactDamageObject(m_hFiredFrom, iInfo.m_hObject, (LTRotation*)&iInfo.m_Plane, &iInfo.m_Point, (uint32)-1);
	}


	// If the fire position is the initial fire position, use the flash
	// position when building the impact special fx...

    LTVector vFirePos = (vFrom.NearlyEquals(m_vFirePos, 0.001f) ? m_vFlashPos : vFrom);

	AddImpact(iInfo.m_hObject, vFirePos, iInfo.m_Point, iInfo.m_Plane.m_Normal, eSurfType);

	if (m_nWeaponId == 8)
	{
		DH_SendAxed(iInfo.m_hObject);
	}

	if ((uint8)eSurfType == 2)
	{
		m_dwDH24 = LTTRUE;
		return LTFALSE;
	}


	// See if we can shoot through the surface...

	SURFACE* pSurf = g_pSurfaceMgr->GetSurface(eSurfType);
    if (!pSurf) return LTTRUE;  // Done.

	DHSurfaceView* pDHSurf = (DHSurfaceView*)pSurf;
	if (pDHSurf->bCanShootThrough)
	{
		int nMaxThickness = pDHSurf->nMaxShootThroughThickness;
		if (nMaxThickness == 0)
		{
			// Special case of always being able to shoot through surface...

			// Calculate new values for next DoVector iteration...

			return UpdateDoVectorValues(*pSurf, 1.0f, iInfo.m_Point, vFrom, vTo);
		}

		// Test if object/wall intersected is thin enough to be shot
		// through...

		// Test object case first...

		if (!bHitWorld && iInfo.m_hObject)
		{
			// Test to see if we can shoot through the object...

            LTVector vDims;
            g_pLTServer->GetObjectDims(iInfo.m_hObject, &vDims);

			if (vDims.x*2.0f >= nMaxThickness &&  vDims.y*2.0f >= nMaxThickness &&
				vDims.z*2.0f >= nMaxThickness)
			{
				// Can't shoot through this object...
                return LTTRUE;
			}
		}

		// Determine if we shot through the wall/object...

		IntersectInfo iTestInfo;
		IntersectQuery qTestInfo;
		HOBJECT hIgnore[16];

        qTestInfo.m_From = iInfo.m_Point + (m_vDir * (LTFLOAT)(nMaxThickness + 1));
		qTestInfo.m_To   = iInfo.m_Point - m_vDir;

		qTestInfo.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;

		hIgnore[0] = m_hFiredFrom;
		hIgnore[1] = LTNULL;
		qTestInfo.m_FilterFn  = DoVectorFilterFn;
		qTestInfo.m_pUserData = hIgnore;

        if (g_pLTServer->IntersectSegment(&qTestInfo, &iTestInfo))
		{
			// Calculate new values for next DoVector iteration...

            LTVector vThickness = iTestInfo.m_Point - iInfo.m_Point;
			return UpdateDoVectorValues(*pSurf, vThickness.Mag(), iTestInfo.m_Point, vFrom, vTo);
		}
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::UpdateVectorValues
//
//	PURPOSE:	Update our DoVector values
//
// ----------------------------------------------------------------------- //

// DIEHARD: Die Hard's. The dampening and perturb fields are Die Hard's SURFACE's, the perturb is
// scaled by 0.001, the "same position" test is a squared distance of 1, and a shot that went through
// a surface restarts past its far side and tells DoVector not to step again.
LTBOOL CProjectile::UpdateDoVectorValues(SURFACE & surf, LTFLOAT fThickness,
                                        LTVector vImpactPos, LTVector & vFrom, LTVector & vTo)
{
	DHSurfaceView* pSurf = (DHSurfaceView*)&surf;

	// See if we've traveled the distance...

    LTVector vDistTraveled = vImpactPos - m_vFirePos;
    LTFLOAT fDist = m_fRange - vDistTraveled.Mag();
    if (fDist < 1.0f) return LTTRUE;

	// Just dampen based on the bute file values, don't worry about the
	// surface thinkness...

	m_fInstDamage *= pSurf->fBulletDamageDampen;
	fDist *= pSurf->fBulletRangeDampen;

	int nPerturb = pSurf->nMaxShootThroughPerturb;

	if (nPerturb)
	{
        LTRotation rRot;
        g_pLTServer->AlignRotation(&rRot, &m_vDir, LTNULL);

        LTVector vU, vR, vF;
        g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

        LTFLOAT fRPerturb = ((LTFLOAT)GetRandom(-nPerturb, nPerturb))*0.001f;
        LTFLOAT fUPerturb = ((LTFLOAT)GetRandom(-nPerturb, nPerturb))*0.001f;

		m_vDir += (vR * fRPerturb);
		m_vDir += (vU * fUPerturb);

		m_vDir.Norm();
	}

	// Make sure we move the from position...

	if (vFrom.NearlyEquals(vImpactPos, 1.0f))
	{
		vFrom += m_vDir;
	}
	else
	{
		s_bDHVectorMoved = true;
		vFrom = vImpactPos + (m_vDir * (fThickness + 1.0f));
	}

	vTo = vFrom + (m_vDir * fDist);

    return LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::CalcInvisibleImpact
//
//	PURPOSE:	Update the impact value so it ignores invisible surfaces
//
// ----------------------------------------------------------------------- //

LTBOOL CProjectile::CalcInvisibleImpact(IntersectInfo & iInfo, SurfaceType & eSurfType)
{
	// Since we hit an invisible surface try and find a solid surface that
	// is the real surface of impact.  NOTE:  We assume that the solid
	// surface will have a normal facing basically the opposite direction...

	IntersectInfo iTestInfo;
	IntersectQuery qTestInfo;
	HOBJECT hIgnore[16];	// DIEHARD: DoVector's filter list

	qTestInfo.m_From = iInfo.m_Point + (m_vDir * g_vtInvisibleMaxThickness.GetFloat());
	qTestInfo.m_To   = iInfo.m_Point - m_vDir;

	qTestInfo.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;

	hIgnore[0] = m_hFiredFrom;
	hIgnore[1] = LTNULL;
	qTestInfo.m_FilterFn  = DoVectorFilterFn;
	qTestInfo.m_pUserData = hIgnore;

    if (g_pLTServer->IntersectSegment(&qTestInfo, &iTestInfo))
	{
		eSurfType = GetSurfaceType(iTestInfo);

		// If we hit another invisible surface, we're done...

		if ((uint8)eSurfType != DH_ST_INVISIBLE)
		{
			iInfo = iTestInfo;
            return LTTRUE;
		}
	}

    return LTFALSE;
}





// NOLF's CProjectile::HandlePotentialHitBoxImpact is not compiled, because nothing calls it


// ----------------------------------------------------------------------- //
// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::ImpactDamageObject
//
//	PURPOSE:	Handle impact damage to an object
//
// ----------------------------------------------------------------------- //

// DIEHARD: three arguments, passed on with two null pointers to the five argument version
void CProjectile::ImpactDamageObject(HOBJECT hDamager, HOBJECT hObj, uint32 dwDH)
{
	ImpactDamageObject(hDamager, hObj, LTNULL, LTNULL, dwDH);
}

// DIEHARD: NOLF's body, with the rotation and the position Die Hard's DamageStruct carries,
// each (-1, ...) when not given, and the node (dwDH) for both kinds of damage. No player summary.
void CProjectile::ImpactDamageObject(HOBJECT hDamager, HOBJECT hObj, LTRotation* pRot, LTVector* pPos, uint32 dwDH)
{
	DamageStruct damage;

	// The rotation is stored over vDir2 and the float after it, which holds while the two are 16 contiguous bytes
	static_assert(sizeof(LTRotation) == 16, "LTRotation is four floats");
	static_assert(offsetof(DamageStruct, eType) - offsetof(DamageStruct, vDir2) == 16,
		"vDir2 and the float after it are 16 contiguous bytes");
	damage.hDamager = hDamager;
	damage.vDir		= m_vDir;
	*(LTRotation*)&damage.vDir2 = pRot ? *pRot : LTRotation(-1.0f, -1.0f, -1.0f, -1.0f);
	damage.vPos		= pPos ? *pPos : LTVector(-1.0f, -1.0f, -1.0f);

	// Do Instant damage...

	if (m_fInstDamage > 0.0f)
	{
		damage.eType	= m_eInstDamageType;
		damage.fDamage	= m_fInstDamage;
		damage.nNode	= dwDH;

		damage.DoDamage(this, hObj);
	}

	// Do Progressive damage...(if the progressive damage is supposed to
	// happen over time, it will be done in the explosion object)....

	if (m_fProgDamage > 0.0f && m_pAmmoData->fProgDamageLifetime <= 0.0f)
	{
		damage.eType	 = m_eProgDamageType;
		damage.fDamage	 = m_fProgDamage;
		damage.fDuration = m_pAmmoData->fProgDamageDuration;
		damage.nNode	 = dwDH;

		damage.DoDamage(this, hObj);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::Save
//
//	PURPOSE:	Save the object
//
// ----------------------------------------------------------------------- //

// DIEHARD: GameBase's virtual, and one raw block to the end of the object
void CProjectile::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);

	// The block by its members, because their offsets move on x64
	hWrite->WriteRaw((uint8*)&m_dwSaveStart + 1, (uint8*)&m_dwDH6f4 - ((uint8*)&m_dwSaveStart + 1));
	hWrite->WriteObject(m_hFiredFrom);
	hWrite->WriteWord(m_pWeaponData ? m_pWeaponData->nId : -1);
	hWrite->WriteWord(m_pAmmoData ? m_pAmmoData->nId : -1);
}



// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CProjectile::Load
//
//	PURPOSE:	Load the object
//
// ----------------------------------------------------------------------- //

// DIEHARD
void CProjectile::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);

	hRead->ReadRawFL((uint8*)&m_dwSaveStart + 1, (uint8*)&m_dwDH6f4 - ((uint8*)&m_dwSaveStart + 1));
	hRead->ReadObjectFL(m_hFiredFrom);

	uint16 nWeaponId, nAmmoId;
	hRead->ReadWordFL(nWeaponId);
	hRead->ReadWordFL(nAmmoId);

	m_pWeaponData = g_pWeaponMgr->GetWeapon(nWeaponId);
	m_pAmmoData	  = g_pWeaponMgr->GetAmmo(nAmmoId);

	// DIEHARD: not in retail, which leaves no fire info after a load and reads it when the projectile hits.
	// The save does not hold it; the second ammo type means the alternate fire, as Setup has it.
	m_FireInfoCopy.hFiredFrom = m_hFiredFrom;
	m_FireInfoCopy.bAltFire = m_pWeaponData && m_pWeaponData->aAmmoTypes[0] != m_pWeaponData->aAmmoTypes[1]
		&& m_nAmmoId == m_pWeaponData->aAmmoTypes[1];
}

LTBOOL IsGameBase(HOBJECT hObj);


// DIEHARD: not in NOLF. HandleVectorImpact calls it for the object a vector of weapon 8 hit,
// and a GameBase gets the auto event "Axed". The name is a guess.
void CProjectile::DH_SendAxed(HOBJECT hObj)
{
	if (hObj && IsGameBase(hObj))
	{
		GameBase* pObj = (GameBase*)g_pLTServer->HandleToObject(hObj);
		pObj->SendAutoEvent("Axed");
	}
}
