// Die Hard's copy of NOLF's Explosion.cpp, with Die Hard's edits marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : Explosion.cpp
//
// PURPOSE : Explosion - Definition
//
// CREATED : 11/25/97
//
// (c) 1997-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhstdafx.h"	// DIEHARD: Die Hard's GameBase.h and Destructible.h, not NOLF's stdafx.h
#include "WeaponMgr_dh.h"	// DIEHARD: Die Hard's AMMO and CWeaponMgr (and FXButeMgr.h)
#include "DamageTypes.h"
#include "FXButeMgr.h"
#include "Timer.h"
#include "iltserver.h"
#include "SharedFXStructs_dh.h"	// DIEHARD: Die Hard's EXPLOSIONCREATESTRUCT
#include "SFXMsgIds.h"
// DIEHARD: Die Hard's headers only

// DIEHARD: Die Hard's property reader
void SetPropSource(uint32 dwUserData);
LTBOOL GetPropString(const char* pName, char* pBuf);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);

// DIEHARD: NOLF's members, after a byte that marks the start of the raw save block.
// Setup also keeps the weapon and the position it was given, which go into the area damage.
// There is no bounding box virtual and no ObjectMessageFn: the trigger text comes through GameBase's TriggerMsg.
#include "Explosion_dh.h"

class CExplosionPlugin : public IObjectPlugin
{
	public:

        virtual LTRESULT PreHook_EditStringList(
			const char* szRezPath,
			const char* szPropName,
			char** aszStrings,
            uint32* pcStrings,
            const uint32 cMaxStrings,
            const uint32 cMaxStringLength);

	private:

		CFXButeMgrPlugin	m_FXButeMgrPlugin;
};

// DIEHARD: the server's ILTPhysics, set by the constructor and read by the filter
static ILTPhysics* s_pPhysicsLT;

#define MIN_RADIUS_PERCENT				0.25f

BEGIN_CLASS(Explosion)

	ADD_STRINGPROP_FLAG(ImpactFXName, "", PF_STATICLIST)
	ADD_STRINGPROP_FLAG(DamageType, "EXPLODE", PF_STATICLIST)
	ADD_REALPROP_FLAG(DamageRadius, 200.0f, PF_RADIUS)
	ADD_REALPROP_FLAG(MaxDamage, 200.0f, 0)
    ADD_BOOLPROP_FLAG(RemoveWhenDone, LTTRUE, 0)

// CF_HIDDEN, with no plugin
END_CLASS_DEFAULT_FLAGS(Explosion, GameBase, NULL, NULL, CF_HIDDEN)

// DIEHARD: no FLAG_SOLID test, and the main world through ILTPhysics
bool ExplosionFilterFn(HOBJECT hObj, void *pUserData)
{
	if (s_pPhysicsLT->IsWorldObject(hObj) == LT_YES || (OT_WORLDMODEL == g_pLTServer->GetObjectType(hObj)))
	{
		return LTTRUE;
	}

	return LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::Explosion()
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

Explosion::Explosion() : GameBase()
{
	m_fDamageRadius			= 200.0f;
	m_fMaxDamage			= 200.0f;
	m_eDamageType			= DT_UNSPECIFIED;

	// For now these aren't used with DEdit created Explosions...

	m_fProgDamage			= 0.0f;
	m_fProgDamageDuration	= 0.0f;
	m_fProgDamageRadius		= 0.0f;
	m_fProgDamageLifetime	= 0.0f;
	m_eProgDamageType		= DT_UNSPECIFIED;
	m_hFiredFrom			= LTNULL;

    m_bRemoveWhenDone       = LTTRUE;

	m_vPos.Init();

	s_pPhysicsLT			= g_pLTServer->Physics();	// DIEHARD

	m_nImpactFXId			= FXBMGR_INVALID_ID;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::Setup()
//
//	PURPOSE:	Setup the Explosion
//
// ----------------------------------------------------------------------- //

// DIEHARD: two more arguments, the weapon and the position. The radius of weapon 6's explosion is 500.
void Explosion::Setup(HOBJECT hFiredFrom, uint8 nAmmoId, int nWeaponId, LTVector* pPos)
{
	if (!hFiredFrom) return;

	AMMO* pAmmo = g_pWeaponMgr->GetAmmo(nAmmoId);
	if (!pAmmo) return;

    m_bRemoveWhenDone = LTTRUE;

    m_fDamageRadius = (LTFLOAT) pAmmo->nAreaDamageRadius;
    m_fMaxDamage    = (LTFLOAT) pAmmo->nAreaDamage;
	m_eDamageType	= pAmmo->eAreaDamageType;

    m_fProgDamageRadius     = (LTFLOAT) pAmmo->fProgDamageRadius;
	m_fProgDamageLifetime	= pAmmo->fProgDamageLifetime;
	m_fProgDamage			= pAmmo->fProgDamage;
	m_fProgDamageDuration	= pAmmo->fProgDamageDuration;
	m_eProgDamageType		= pAmmo->eProgDamageType;

	m_nWeaponId = nWeaponId;

	if (pPos)
	{
		m_vSourcePos = *pPos;
	}
	else
	{
		m_vSourcePos.Init(100000000000.0f, 100000000000.0f, 100000000000.0f);
	}

	if (m_nWeaponId == 6)
	{
		m_fDamageRadius = 500.0f;
	}

	Start(hFiredFrom);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::Start()
//
//	PURPOSE:	Start the Explosion
//
// ----------------------------------------------------------------------- //

void Explosion::Start(HOBJECT hFiredFrom)
{
	if (!m_hObject) return;

    g_pLTServer->GetObjectPos(m_hObject, &m_vPos);

	// Do special fx (on the client) if applicable...

	if (m_nImpactFXId != FXBMGR_INVALID_ID)
	{
        LTRotation rRot;
        g_pLTServer->GetObjectRotation(m_hObject, &rRot);

		EXPLOSIONCREATESTRUCT cs;
		cs.nImpactFX	 = m_nImpactFXId;
		cs.rRot			 = rRot;
		cs.vPos			 = m_vPos;
		cs.fDamageRadius = m_fDamageRadius;

        HMESSAGEWRITE hMessage = g_pLTServer->StartInstantSpecialEffectMessage(&m_vPos);
        g_pLTServer->WriteToMessageByte(hMessage, SFX_EXPLOSION_ID);
        cs.Write(g_pLTServer, hMessage);
        g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
	}

	m_hFiredFrom = hFiredFrom;

	if (m_hFiredFrom)
	{
		g_pLTServer->CreateInterObjectLink(m_hObject, m_hFiredFrom);
	}


	// Do Area damage to the objects caught in the blast...

	if (m_fDamageRadius > 0.0f && m_fMaxDamage > 0.0f)
	{
		AreaDamageObjectsInSphere();
	}

	// Progressively damage the objects caught in the blast...

	if (m_fProgDamageRadius > 0.0f)
	{
		ProgDamageObjectsInSphere();
	}

	if (m_fProgDamageLifetime > 0.0f && m_fProgDamageRadius > 0.0f)
	{
		// Process the progressive damage every frame...

		m_ProgDamageTimer.Start(m_fProgDamageLifetime);
        SetNextUpdate(0.001f);
	}
	else
	{
		if (m_bRemoveWhenDone)
		{
            g_pLTServer->RemoveObject(m_hObject);
		}
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::DoDamage()
//
//	PURPOSE:	Do the damage...
//
// ----------------------------------------------------------------------- //

void Explosion::Update()
{
	// Do progressive damage to the objects caught in the blast...

	ProgDamageObjectsInSphere();

	if (m_ProgDamageTimer.Stopped())
	{
		if (m_bRemoveWhenDone)
		{
            g_pLTServer->RemoveObject(m_hObject);
		}

		if (m_hFiredFrom)
		{
			g_pLTServer->BreakInterObjectLink(m_hObject, m_hFiredFrom);
		}
	}
	else
	{
        SetNextUpdate(0.001f);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::EngineMessageFn
//
//	PURPOSE:	Handle engine messages
//
// ----------------------------------------------------------------------- //

// DIEHARD: properties are read on any PRECREATE but a saved game, and Save and Load are GameBase's
uint32 Explosion::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_UPDATE :
		{
			Update();
		}
		break;

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				SetNextUpdate(0.0f);
			}
		}
		break;

		case MID_PRECREATE :
		{
			if (fData != PRECREATE_SAVEGAME)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}

			CacheFiles();
		}
		break;

		case MID_LINKBROKEN :
		{
			HOBJECT hLink = (HOBJECT)pData;
			if (hLink == m_hFiredFrom)
			{
                m_hFiredFrom = LTNULL;
			}
		}
		break;

		default : break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::TriggerMsg
//
//	PURPOSE:	Handle trigger messages
//
// ----------------------------------------------------------------------- //

// DIEHARD: NOLF's ObjectMessageFn START/ON became "EXPLODE"
void Explosion::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (_stricmp(szMsg, "EXPLODE") == 0)
	{
		Start();
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::ReadProp
//
//	PURPOSE:	Read object properties
//
// ----------------------------------------------------------------------- //

// DIEHARD: through Die Hard's property reader
void Explosion::ReadProp(ObjectCreateStruct *pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropReal("DamageRadius", &m_fDamageRadius);
	DH_GetPropReal("MaxDamage", &m_fMaxDamage);
	DH_GetPropBool("RemoveWhenDone", &m_bRemoveWhenDone);

	char szImpactFX[100];
	char szDamageType[100];
	GetPropString("ImpactFXName", szImpactFX);
	GetPropString("DamageType", szDamageType);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}

	IMPACTFX* pImpactFX = g_pFXButeMgr->GetImpactFX(szImpactFX);
	m_nImpactFXId = pImpactFX ? pImpactFX->nId : 0;

	m_eDamageType = StringToDamageType(szDamageType);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::AreaDamageObject()
//
//	PURPOSE:	Damage the object...
//
// ----------------------------------------------------------------------- //

// DIEHARD: one intersect, from the explosion to the object, for every object.
// The damage carries the weapon and the source position.
// Glass and CProp objects take the damage a second time, unconditionally.
void Explosion::AreaDamageObject(HOBJECT hObj)
{
	if (!hObj) return;

	HOBJECT hDamager = m_hFiredFrom ? m_hFiredFrom : m_hObject;

    LTVector vObjPos;
    g_pLTServer->GetObjectPos(hObj, &vObjPos);

    LTVector vDir = vObjPos - m_vPos;
    LTFLOAT fDist = vDir.Mag();

	if (fDist > m_fDamageRadius) return;

	IntersectInfo iInfo;
	IntersectQuery qInfo;

	qInfo.m_Flags	  = INTERSECT_OBJECTS | IGNORE_NONSOLID;
	qInfo.m_FilterFn  = ExplosionFilterFn;
	qInfo.m_From	  = m_vPos;
	qInfo.m_To		  = vObjPos;

	if (!g_pLTServer->IntersectSegment(&qInfo, &iInfo))
	{
		DamageStruct damage;
		damage.hDamager = hDamager;
		damage.vDir		= vDir;

        LTFLOAT fMinRadius  = m_fDamageRadius * MIN_RADIUS_PERCENT;

        LTFLOAT fMultiplier = 1.0f;

		if (fDist > fMinRadius)
		{
            LTFLOAT fPercent = (fDist - fMinRadius) / (m_fDamageRadius - fMinRadius);
			fPercent = fPercent > 1.0f ? 1.0f : (fPercent < 0.0f ? 0.0f : fPercent);

			fMultiplier = (1.0f - fPercent);
		}

		damage.eType	= m_eDamageType;
		damage.nNode	= m_nWeaponId;
		damage.vPos		= m_vSourcePos;
		damage.fDamage	= m_fMaxDamage;

		damage.fDamage *= fMultiplier;

		damage.DoDamage(this, hObj, m_hObject);
	}

	HCLASS hObjClass = g_pLTServer->GetObjectClass(hObj);

	if (hObjClass == g_pLTServer->GetClass("Glass"))
	{
		DamageStruct damage;
		damage.hDamager = hDamager;
		damage.vDir		= vDir;

        LTFLOAT fMinRadius  = m_fDamageRadius * MIN_RADIUS_PERCENT;

        LTFLOAT fMultiplier = 1.0f;

		if (fDist > fMinRadius)
		{
            LTFLOAT fPercent = (fDist - fMinRadius) / (m_fDamageRadius - fMinRadius);
			fPercent = fPercent > 1.0f ? 1.0f : (fPercent < 0.0f ? 0.0f : fPercent);

			fMultiplier = (1.0f - fPercent);
		}

		damage.eType	= m_eDamageType;
		damage.fDamage	= m_fMaxDamage;

		damage.fDamage *= fMultiplier;

		damage.DoDamage(this, hObj, m_hObject);
	}

	if (hObjClass == g_pLTServer->GetClass("CProp"))
	{
		DamageStruct damage;
		damage.hDamager = hDamager;
		damage.vDir		= vDir;

        LTFLOAT fMinRadius  = m_fDamageRadius * MIN_RADIUS_PERCENT;

        LTFLOAT fMultiplier = 1.0f;

		if (fDist > fMinRadius)
		{
            LTFLOAT fPercent = (fDist - fMinRadius) / (m_fDamageRadius - fMinRadius);
			fPercent = fPercent > 1.0f ? 1.0f : (fPercent < 0.0f ? 0.0f : fPercent);

			fMultiplier = (1.0f - fPercent);
		}

		damage.eType	= m_eDamageType;
		damage.fDamage	= m_fMaxDamage;

		damage.fDamage *= fMultiplier;

		damage.DoDamage(this, hObj, m_hObject);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::ProgDamageObject()
//
//	PURPOSE:	Damage the object...
//
// ----------------------------------------------------------------------- //

// DIEHARD: one intersect for every object, as AreaDamageObject
void Explosion::ProgDamageObject(HOBJECT hObj)
{
	if (!hObj) return;

	HOBJECT hDamager = m_hFiredFrom ? m_hFiredFrom : m_hObject;

    LTVector vObjPos;
    g_pLTServer->GetObjectPos(hObj, &vObjPos);

    LTVector vDir = vObjPos - m_vPos;
    LTFLOAT fDist = vDir.Mag();

	if (fDist <= m_fProgDamageRadius)
	{
		IntersectInfo iInfo;
		IntersectQuery qInfo;

		qInfo.m_Flags	  = INTERSECT_OBJECTS | IGNORE_NONSOLID;
		qInfo.m_FilterFn  = ExplosionFilterFn;
		qInfo.m_From	  = m_vPos;
		qInfo.m_To		  = vObjPos;

		if (!g_pLTServer->IntersectSegment(&qInfo, &iInfo))
		{
			DamageStruct damage;
			damage.hDamager		= hDamager;
			damage.vDir			= vDir;
			damage.eType		= m_eProgDamageType;
			damage.fDuration	= m_fProgDamageDuration;
			damage.fDamage		= m_fProgDamage;
			damage.hContainer	= m_hObject;

			damage.DoDamage(this, hObj, m_hObject);
		}
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::ProgDamageObjectsInSphere()
//
//	PURPOSE:	Progressively damage all the objects in our radius
//
// ----------------------------------------------------------------------- //

// DIEHARD: at most 1001 objects
void Explosion::ProgDamageObjectsInSphere()
{
    ObjectList* pList = g_pLTServer->FindObjectsTouchingSphere(&m_vPos,
		m_fProgDamageRadius);
	if (!pList) return;

	ObjectLink* pLink = pList->m_pFirstLink;
	int nCount = 0;
	while (pLink && nCount++ <= 1000)
	{
		ProgDamageObject(pLink->m_hObject);
		pLink = pLink->m_pNext;
	}

    g_pLTServer->RelinquishList(pList);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::AreaDamageObjectsInSphere()
//
//	PURPOSE:	Area damage all the objects in our radius
//
// ----------------------------------------------------------------------- //

// DIEHARD: at most 1001 objects. Each object's class is asked for and unused.
void Explosion::AreaDamageObjectsInSphere()
{
    ObjectList* pList = g_pLTServer->FindObjectsTouchingSphere(&m_vPos, m_fDamageRadius);
	if (!pList) return;

	ObjectLink* pLink = pList->m_pFirstLink;
	int nCount = 0;
	while (pLink && nCount++ <= 1000)
	{
		HCLASS hClass = g_pLTServer->GetObjectClass(pLink->m_hObject);
		AreaDamageObject(pLink->m_hObject);
		pLink = pLink->m_pNext;
	}

    g_pLTServer->RelinquishList(pList);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::CacheFiles()
//
//	PURPOSE:	Cache impact fx resources
//
// ----------------------------------------------------------------------- //

void Explosion::CacheFiles()
{
	// Only cache if necessary...

	if (m_nImpactFXId == FXBMGR_INVALID_ID) return;

	IMPACTFX* pImpactFX = g_pFXButeMgr->GetImpactFX(m_nImpactFXId);
	if (pImpactFX)
	{
		pImpactFX->Cache(g_pFXButeMgr);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::Save
//
//	PURPOSE:	Save the object
//
// ----------------------------------------------------------------------- //

// DIEHARD: the members raw, after GameBase's Save
void Explosion::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// The block by its members, because their offsets move on x64
	hWrite->WriteRaw(&m_bSaveMark + 1, (uint8*)&m_dw80 - (&m_bSaveMark + 1));
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Explosion::Load
//
//	PURPOSE:	Load the object
//
// ----------------------------------------------------------------------- //

void Explosion::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	hRead->ReadRawFL(&m_bSaveMark + 1, (uint8*)&m_dw80 - (&m_bSaveMark + 1));
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CExplosionPlugin::PreHook_EditStringList
//
//	PURPOSE:	Requests a state change
//
// ----------------------------------------------------------------------- //
LTRESULT CExplosionPlugin::PreHook_EditStringList(const char* szRezPath,
												 const char* szPropName,
												 char** aszStrings,
                                                 uint32* pcStrings,
                                                 const uint32 cMaxStrings,
                                                 const uint32 cMaxStringLength)
{
	// See if we can handle the property...

	if (_strcmpi("ImpactFXName", szPropName) == 0)
	{
		m_FXButeMgrPlugin.PreHook_EditStringList(szRezPath, szPropName,
			aszStrings, pcStrings, cMaxStrings, cMaxStringLength);

		if (!m_FXButeMgrPlugin.PopulateStringList(aszStrings, pcStrings,
			 cMaxStrings, cMaxStringLength)) return LT_UNSUPPORTED;

		return LT_OK;
	}
	else if (_strcmpi("DamageType", szPropName) == 0)
	{
	   if (!aszStrings || !pcStrings) return LT_UNSUPPORTED;
		_ASSERT(aszStrings && pcStrings);

		// Add an entry for each supported damage type

		for (int i=0; i < c_nDTInfoArraySize; i++)
		{
			if (!DTInfoArray[i].bGadget)
			{
				_ASSERT(cMaxStrings > (*pcStrings) + 1);

				uint32 dwNameLen = strlen(DTInfoArray[i].pName);

				if (dwNameLen < cMaxStringLength &&
					((*pcStrings) + 1) < cMaxStrings)
				{
					strcpy(aszStrings[(*pcStrings)++], DTInfoArray[i].pName);
				}
			}
		}

		return LT_OK;
	}

	return LT_UNSUPPORTED;
}
