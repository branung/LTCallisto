// Die Hard's copy of NOLF's Steam.cpp, with changes marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : Steam.cpp
//
// PURPOSE : Steam implementation
//
// CREATED : 10/19/99
//
// (c) 1999-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

// DIEHARD: Die Hard's headers only, for its GameBase, DamageStruct, STEAMCREATESTRUCT and CTimer.
// The class is declared below.
#include "dhstdafx.h"
#include "SharedFXStructs_dh.h"
#include "Timer_dh.h"
#include "ltengineobjects.h"
#include "SFXMsgIds.h"

// NOLF's SharedFXStructs.h property block, which Die Hard's Steam keeps
#define ADD_STEAM_PROPS() \
	ADD_REALPROP_FLAG(Range, 200.0f, 0) \
	ADD_REALPROP_FLAG(VolumeRadius, 10.0f, 0) \
	ADD_REALPROP_FLAG(ParticleVelocity, 75.0f, 0) \
	ADD_REALPROP_FLAG(ParticleRadius, 10000.0f, 0) \
	ADD_STRINGPROP_FLAG(Particle, "SFX\\Impact\\Spr\\Smoke.spr", PF_FILENAME) \
	ADD_REALPROP_FLAG(CreateDelta, 0.2f, 0) \
	ADD_LONGINTPROP_FLAG(NumParticles, 2, 0) \
	ADD_REALPROP_FLAG(StartAlpha, 0.5f, 0) \
	ADD_REALPROP_FLAG(EndAlpha, 0.0f, 0) \
	ADD_REALPROP_FLAG(StartScale, 1.0f, 0) \
	ADD_REALPROP_FLAG(EndScale, 2.0f, 0) \
	ADD_VECTORPROP_VAL(MinDriftVel, 0.0f, 0.0f ,0.0f) \
	ADD_VECTORPROP_VAL(MaxDriftVel, 0.0f, 20.0f ,0.0f) \
	ADD_COLORPROP(Color1, 255, 255 ,255) \
	ADD_COLORPROP(Color2, 255, 255 ,255) \
	ADD_REALPROP_FLAG(SoundRadius, 300.0f, PF_RADIUS) \
	ADD_STRINGPROP_FLAG(SoundName, "Snd\\Event\\steam.wav", PF_FILENAME)

// DIEHARD: Die Hard's USRFLG_VISIBLE is bit 16, not NOLF's bit 0
#undef USRFLG_VISIBLE
#define USRFLG_VISIBLE (1<<16)

// DIEHARD: Die Hard's property reader
void SetPropSource(uint32 dwUserData);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);

// DIEHARD: the effect's struct comes first, then the byte that marks the raw save block and NOLF's members.
// Damage is dealt every half second, not every frame, and Save and Load are GameBase's.
#include "Steam_dh.h"

BEGIN_CLASS(Steam)
	ADD_REALPROP_FLAG(Lifetime, -1.0f, 0)
    ADD_BOOLPROP_FLAG(StartActive, LTFALSE, 0)
	ADD_REALPROP_FLAG(Damage, 0.0f, 0)
	ADD_STEAM_PROPS()
END_CLASS_DEFAULT(Steam, GameBase, NULL, NULL)

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::Steam()
//
//	PURPOSE:	Initialize object
//
// ----------------------------------------------------------------------- //

Steam::Steam() : GameBase(OT_NORMAL)
{
	m_fDamage		= 0.0f;
	m_fLifetime		= -1.0f;
    m_bStartActive  = LTFALSE;
    m_bOn           = LTFALSE;
	m_fNextDamageTime = 0.0f;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::~Steam()
//
//	PURPOSE:	Deallocate object
//
// ----------------------------------------------------------------------- //

Steam::~Steam()
{
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::EngineMessageFn()
//
//	PURPOSE:	Handle engine messages
//
// ----------------------------------------------------------------------- //

// DIEHARD: properties on every PRECREATE. Save and Load are GameBase's.
uint32 Steam::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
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
				pStruct->m_Flags |= FLAG_FORCECLIENTUPDATE | FLAG_FULLPOSITIONRES;
			}

			ReadProps(pStruct);
		}
		break;

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				InitialUpdate();
			}
		}
		break;

		default : break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::ReadProp
//
//	PURPOSE:	Set property value
//
// ----------------------------------------------------------------------- //

// DIEHARD: through Die Hard's property reader
void Steam::ReadProps(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropReal("Damage", &m_fDamage);
	DH_GetPropReal("Lifetime", &m_fLifetime);
	DH_GetPropBool("StartActive", &m_bStartActive);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}

	m_SteamStruct.ReadProps(pStruct);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::InitialUpdate
//
//	PURPOSE:	Initialize the object
//
// ----------------------------------------------------------------------- //

void Steam::InitialUpdate()
{
	// Tell the clients about us...

	CreateSFXMsg();

	if (m_bStartActive)
	{
		TurnOn();
	}
	else
	{
		SetNextUpdate(0.0f);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::Update
//
//	PURPOSE:	Update the damage
//
// ----------------------------------------------------------------------- //

// DIEHARD: half a second's damage at a time, and updates every tenth of a second
void Steam::Update()
{
	if (m_fDamage > 0.0f)
	{
		// Do damage...
		LTFLOAT fTime = g_pLTServer->GetTime();
		if (m_fNextDamageTime < fTime)
		{
			LTFLOAT fLast = m_fNextDamageTime;
			m_fNextDamageTime = fTime + 0.5f;
			DoDamage((m_fNextDamageTime - fLast) * m_fDamage);
		}
	}

	// See if we are timed...

	if (m_fLifetime > 0.0f)
	{
		if (m_Timer.Stopped())
		{
			TurnOff();
			return;
		}
	}

    SetNextUpdate(0.1f);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::DoDamage
//
//	PURPOSE:	Damage objects (if necessary)
//
// ----------------------------------------------------------------------- //

void Steam::DoDamage(LTFLOAT fDamageAmount)
{
	if (fDamageAmount <= 0.0f || m_SteamStruct.fRange <= 0.0f) return;

    LTRotation rRot;
    g_pLTServer->GetObjectRotation(m_hObject, &rRot);

    LTVector vU, vR, vF;
    g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

    LTVector vPos;
    g_pLTServer->GetObjectPos(m_hObject, &vPos);

	// See if there is an object to damage...

	IntersectQuery IQuery;
	IntersectInfo IInfo;

	IQuery.m_From	= vPos;
	IQuery.m_To		= vPos + (vF * m_SteamStruct.fRange);
	IQuery.m_Flags	= INTERSECT_OBJECTS | IGNORE_NONSOLID;

    if (g_pLTServer->IntersectSegment(&IQuery, &IInfo))
	{
		if (IInfo.m_hObject)
		{
			DamageStruct damage;

			damage.eType	= DT_BURN;
			damage.fDamage	= fDamageAmount;
			damage.hDamager = m_hObject;
			damage.vDir		= vF;

			damage.DoDamage(this, IInfo.m_hObject);
		}
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::CreateSFXMsg
//
//	PURPOSE:	Create our special fx message
//
// ----------------------------------------------------------------------- //

void Steam::CreateSFXMsg()
{
    HMESSAGEWRITE hMessage = g_pLTServer->StartSpecialEffectMessage(this);
    g_pLTServer->WriteToMessageByte(hMessage, SFX_STEAM_ID);
    m_SteamStruct.Write(g_pLTServer, hMessage);
    g_pLTServer->EndMessage(hMessage);
}


// --------------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::TriggerMsg()
//
//	PURPOSE:	Trigger function to turn Steam on/off
//
// --------------------------------------------------------------------------- //

void Steam::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (_stricmp(szMsg, "ON") == 0)
	{
		TurnOn();
	}
	else if (_stricmp(szMsg, "OFF") == 0)
	{
		TurnOff();
	}

	GameBase::TriggerMsg(hSender, szMsg);
}


// --------------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::TurnOff()
//
//	PURPOSE:	Turn Steam off
//
// --------------------------------------------------------------------------- //

// DIEHARD: the object is hidden as well as flagged
void Steam::TurnOff()
{
	if (!m_bOn) return;

    uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
    g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags & ~USRFLG_VISIBLE);
    g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) & ~FLAG_VISIBLE);
    SetNextUpdate(0.0f);

    m_bOn = LTFALSE;
}


// --------------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::TurnOn()
//
//	PURPOSE:	Turn Steam on
//
// --------------------------------------------------------------------------- //

// DIEHARD: the object is shown as well as flagged
void Steam::TurnOn()
{
	if (m_bOn) return;

    uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
	dwUsrFlags |= USRFLG_VISIBLE;
    g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags);
    g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) | FLAG_VISIBLE);

	// If we do damage, make sure we do updates...

	if (m_fDamage > 0.0f || m_fLifetime > 0.0f)
	{
		if (m_fLifetime > 0.0f)
		{
			m_Timer.Start(m_fLifetime);
		}

        SetNextUpdate(0.001f);
	}

    m_bOn = LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::Save
//
//	PURPOSE:	Save the object
//
// ----------------------------------------------------------------------- //

// DIEHARD: the members raw, without the struct
void Steam::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// The block's size comes from its members, because the offsets move on x64
	hWrite->WriteRaw(&m_bSaveMark + 1, (uint8*)&m_dwbc - (&m_bSaveMark + 1));
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Steam::Load
//
//	PURPOSE:	Load the object
//
// ----------------------------------------------------------------------- //

void Steam::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	hRead->ReadRawFL(&m_bSaveMark + 1, (uint8*)&m_dwbc - (&m_bSaveMark + 1));
}
