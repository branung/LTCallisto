// Die Hard's copy of NOLF's WeaponItems.cpp, with changes marked DIEHARD:.
// The weapon layouts are WeaponMgr_dh.h's, and WeaponItem and PickupItem are WeaponItems_dh.h's.

// ----------------------------------------------------------------------- //
//
// MODULE  : WeaponItems.cpp
//
// PURPOSE : Weapon items - Implementation
//
// CREATED : 10/7/97
//
// REVISED : 10/22/99 - jrg
//
// (c) 1997-2001 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhstdafx.h"	// DIEHARD: Die Hard's headers
#include "WeaponMgr_dh.h"	// DIEHARD: Die Hard's weapon and ammo layouts
#include "WeaponItems_dh.h"	// DIEHARD: Die Hard's WeaponItem and PickupItem
#include "CVarTrack_dh.h"
#include "iltserver.h"
#include "iltcommon.h"

#define UPDATE_DELTA	0.1f

// DIEHARD: Die Hard's property reader
void SetPropSource(uint32 dwUserData);
LTBOOL GetPropString(const char* szName, char* szBuf);
void DH_GetPropLong(const char* pName, int* pVal);
LTBOOL DH_GetPropVector(const char* pName, LTVector* pVal);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);

// Moves the object to the floor, on its first update
LTBOOL MoveObjectToFloor(HOBJECT hObj);
LTBOOL IsPlayer(HOBJECT hObject);
// Whether the object is a GameBase
LTBOOL IsGameBase(HOBJECT hObject);
// Plays a sound described by a PlaySoundInfo
LTRESULT DH_PlaySound(PlaySoundInfo* pInfo, int bAlert);
// Whether the player's current weapon is weapon 13, the radio
LTBOOL DH_PlayerHoldsRadio();
float GetRandom(float min, float max);
// The SDK's quaternion slerp
void quat_Slerp(float *pDest, const float *pQ1, const float *pQ2, float t);

// The server shell, whose m_bDropPending WeaponItem tests
#include "gameservershell_dh.h"

// DIEHARD: the message the item sends its activator
#define MID_DH_WEAPONPICKEDUP	0x3ed

// DIEHARD: the item's flags
#define DH_WEAPONITEM_FLAGS		0x1011100
#define DH_FLAG_FIXROTATION		0x100

static char* s_szActivate = "ACTIVATE";
static char* s_szTouchNotify = "TOUCHNOTIFY";

BEGIN_CLASS(WeaponItem)
	// Hidden property overrides...
	ADD_STRINGPROP_FLAG(Filename, "", PF_DIMS | PF_FILENAME | PF_HIDDEN)
	ADD_STRINGPROP_FLAG(Skin, "", PF_FILENAME | PF_HIDDEN)
	ADD_BOOLPROP_FLAG(Rotate, 0, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(PickupSound, "", PF_HIDDEN)

	ADD_REALPROP(RespawnTime, 30.0f)
	ADD_STRINGPROP_FLAG(WeaponType, "", PF_STATICLIST)
	ADD_LONGINTPROP(AmmoAmount, -1)
	// DIEHARD: no WeaponTypeId or IsLevelPowerup
END_CLASS_DEFAULT_FLAGS_PLUGIN(WeaponItem, PickupItem, NULL, NULL, 0, CWeaponItemPlugin)

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	WeaponItem::WeaponItem
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

WeaponItem::WeaponItem() : PickupItem()
{
	m_nAmmo		= -1;
	m_dwFlags |= DH_WEAPONITEM_FLAGS;
	m_nWeaponId = 0;
	m_nAmmoId	= 0;

    m_bBounce = LTFALSE;
	m_bGravity = LTFALSE;
	m_vVelocity.Init();
	m_bFixRotation = LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	WeaponItem::EngineMessageFn
//
//	PURPOSE:	Handle engine messages
//
// ----------------------------------------------------------------------- //

// DIEHARD: a touch is passed to TriggerMsg as "TOUCHNOTIFY".
// The update settles the item's rotation over m_fRotDuration.
uint32 WeaponItem::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_UPDATE:
		{
            uint32 dwRet = PickupItem::EngineMessageFn(MID_UPDATE, pData, fData);

			if (m_bFixRotation)
			{
				fData = (g_pLTServer->GetTime() - m_fRotStartTime) / m_fRotDuration;
				if (fData > 1.0f)
				{
					m_bFixRotation = LTFALSE;
					fData = 1.0f;
					g_pLTServer->SetNextUpdate(m_hObject, 0.0f);
				}

				LTRotation rRot;
				quat_Slerp(rRot.m_Quat, m_rRotStart.m_Quat, m_rRotEnd.m_Quat, fData);
				g_pLTServer->SetObjectRotation(m_hObject, &rRot);
				g_pLTServer->SetNextUpdate(m_hObject, UPDATE_DELTA);
			}
			else
			{
				g_pLTServer->SetNextUpdate(m_hObject, 0.0f);
			}

			return dwRet;
		}
		break;

		case MID_PRECREATE:
		{
            uint32 dwRet = PickupItem::EngineMessageFn(MID_PRECREATE, pData, fData);

			if (fData == PRECREATE_WORLDFILE || fData == PRECREATE_STRINGPROP)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}

			if (fData == PRECREATE_NORMAL)
			{
				ReadProp((ObjectCreateStruct*)pData);
				m_bMoveToFloor = LTFALSE;
			}

			if (fData != PRECREATE_SAVEGAME)
			{
				PostPropRead((ObjectCreateStruct*)pData);
			}

			return dwRet;
		}
		break;

		case MID_INITIALUPDATE:
		{
            uint32 dwRet = PickupItem::EngineMessageFn(MID_INITIALUPDATE, pData, fData);

			if (fData != INITIALUPDATE_SAVEGAME)
			{
				InitialUpdate();
			}

			return dwRet;
		}

		case MID_TOUCHNOTIFY:
		{
			TriggerMsg((HOBJECT)pData, s_szTouchNotify);
		}
		break;

		default : break;
	}

	return PickupItem::EngineMessageFn(messageID, pData, fData);
}

// ----------------------------------------------------------------------- //

uint32 WeaponItem::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	return PickupItem::ObjectMessageFn(hSender, messageID, hRead);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	WeaponItem::TriggerMsg
//
//	PURPOSE:	Picked up by the activator
//
// ----------------------------------------------------------------------- //

// DIEHARD: Die Hard's pickup. Nothing happens while the player holds weapon 13.
// In the touch pickup mode a touch or an activation picks the item up, and a touch also fires the "Activated" auto event.
// Otherwise only an activation does. The activator gets message 0x3ed with the weapon, the ammo and the amount.
void WeaponItem::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	ConParse parse;
	parse.Init((char*)szMsg);
	ILTCommon* pCommon = g_pLTServer->Common();

	if (!pCommon) return;

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0])
		{
			if (DH_PlayerHoldsRadio()) return;

			if (g_pGameServerShell->m_bDropPending)
			{
				if (_stricmp(parse.m_Args[0], s_szTouchNotify) == 0 || _stricmp(parse.m_Args[0], s_szActivate) == 0)
				{
					HMESSAGEWRITE hMessage = g_pLTServer->StartMessageToObject(this, hSender, MID_DH_WEAPONPICKEDUP);
					g_pLTServer->WriteToMessageByte(hMessage, m_nWeaponId);
					g_pLTServer->WriteToMessageByte(hMessage, m_nAmmoId);
					g_pLTServer->WriteToMessageFloat(hMessage, (LTFLOAT)m_nAmmo);
					g_pLTServer->EndMessage(hMessage);

					if (IsPlayer(hSender))
					{
						PlaySoundInfo playSoundInfo;
						memset(&playSoundInfo, 0, sizeof(PlaySoundInfo));
						playSoundInfo.m_dwFlags = PLAYSOUND_GETHANDLE | PLAYSOUND_TIME;
						strncpy(playSoundInfo.m_szSoundName, "Sound\\Actions\\Pickup.wav", _MAX_PATH);
						playSoundInfo.m_nPriority = 6;
						DH_PlaySound(&playSoundInfo, 2);

						if (_stricmp(parse.m_Args[0], s_szTouchNotify) == 0 && IsGameBase(m_hObject))
						{
							GameBase* pObj = (GameBase*)g_pLTServer->HandleToObject(m_hObject);
							pObj->SendAutoEvent("Activated");
						}
					}
				}
			}
			else if (_stricmp(parse.m_Args[0], s_szActivate) == 0)
			{
				HMESSAGEWRITE hMessage = g_pLTServer->StartMessageToObject(this, hSender, MID_DH_WEAPONPICKEDUP);
				g_pLTServer->WriteToMessageByte(hMessage, m_nWeaponId);
				g_pLTServer->WriteToMessageByte(hMessage, m_nAmmoId);
				g_pLTServer->WriteToMessageFloat(hMessage, (LTFLOAT)m_nAmmo);
				g_pLTServer->EndMessage(hMessage);

				if (IsPlayer(hSender))
				{
					PlaySoundInfo playSoundInfo;
					memset(&playSoundInfo, 0, sizeof(PlaySoundInfo));
					playSoundInfo.m_dwFlags = PLAYSOUND_GETHANDLE | PLAYSOUND_TIME;
					strncpy(playSoundInfo.m_szSoundName, "Sound\\Actions\\Pickup.wav", _MAX_PATH);
					playSoundInfo.m_nPriority = 6;
					DH_PlaySound(&playSoundInfo, 2);
				}
			}
		}
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	WeaponItem::ReadProp
//
//	PURPOSE:	Set property value
//
// ----------------------------------------------------------------------- //

void WeaponItem::ReadProp(ObjectCreateStruct *pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropVector("Velocity", &m_vVelocity);
	DH_GetPropBool("Gravity", &m_bGravity);
	DH_GetPropLong("AmmoAmount", &m_nAmmo);
	DH_GetPropBool("MoveToFloor", &m_bMoveToFloor);
	DH_GetPropLong("FixRotation", (int*)&m_bFixRotation);

	if (m_bFixRotation)
	{
		pStruct->m_Flags |= DH_FLAG_FIXROTATION;
	}

	GenericProp genProp;
	if (GetPropString("WeaponType", genProp.m_String))
	{
		WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(genProp.m_String);
		if (pWeapon)
		{
			m_nWeaponId = pWeapon->nId;
			m_nAmmoId = pWeapon->nDefaultAmmoType;
		}
	}

	if (GetPropString("AmmoType", genProp.m_String))
	{
		AMMO* pAmmo = g_pWeaponMgr->GetAmmo(genProp.m_String);
		if (pAmmo)
		{
			m_nAmmoId = pAmmo->nId;
		}
	}

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	WeaponItem::PostPropRead()
//
//	PURPOSE:	Update Properties
//
// ----------------------------------------------------------------------- //

// DIEHARD: the weapon's hand held model and skin
void WeaponItem::PostPropRead(ObjectCreateStruct *pStruct)
{
	WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(m_nWeaponId);
	if (!pWeapon || !pStruct) return;

	SAFE_STRCPY(pStruct->m_Filename, pWeapon->szHHModel);
	SAFE_STRCPY(pStruct->m_SkinName, pWeapon->szHHSkin);

	if (m_hstrSoundFile)
	{
        g_pLTServer->FreeString(m_hstrSoundFile);
        m_hstrSoundFile = LTNULL;
	}

	m_bBounce = LTFALSE;
	m_bRotate = LTFALSE;

	if (m_bGravity)
	{
		pStruct->m_Flags |= FLAG_GRAVITY;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	WeaponItem::InitialUpdate
//
//	PURPOSE:	Handle inital update
//
// ----------------------------------------------------------------------- //

void WeaponItem::InitialUpdate()
{
	if (m_bFixRotation)
	{
		g_pLTServer->GetObjectRotation(m_hObject, &m_rRotStart);
		g_pLTServer->SetupEuler(&m_rRotEnd, 0.0f, GetRandom(0.0f, MATH_CIRCLE), 0.0f);
		m_fRotStartTime = g_pLTServer->GetTime();
		m_fRotDuration = 0.5f;
	}

	WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(m_nWeaponId);
	if (!pWeapon) return;

	AMMO* pAmmo = g_pWeaponMgr->GetAmmo(m_nAmmoId);
	if (!pAmmo) return;

    LTVector vDims;
    g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, g_pLTServer->GetModelAnimation(m_hObject));

    LTVector vScale;
	vScale = pWeapon->vHHScale;
    g_pLTServer->ScaleObject(m_hObject, &vScale);

	// DIEHARD: the components assigned one by one
	LTVector vNewDims;
	vNewDims.x = vScale.x * vDims.x;
	vNewDims.y = vScale.y * vDims.y;
	vNewDims.z = vScale.z * vDims.z;
    g_pLTServer->SetObjectDims(m_hObject, &vNewDims);

    g_pLTServer->SetNextUpdate(m_hObject, UPDATE_DELTA);

	if (m_nAmmo < 0)
	{
		m_nAmmo = pAmmo->nSpawnedAmount;
	}

	if (m_bMoveToFloor)
	{
		MoveObjectToFloor(m_hObject);
	}

	g_pLTServer->SetVelocity(m_hObject, &m_vVelocity);
	g_pLTServer->SetObjectUserFlags(m_hObject, 0x100000);
}

// ----------------------------------------------------------------------- //

// DIEHARD: empty, because pickup goes through TriggerMsg
void WeaponItem::ObjectTouch(HOBJECT hObject)
{
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponItemPlugin::PreHook_EditStringList
//
//	PURPOSE:	Requests a state change
//
// ----------------------------------------------------------------------- //
LTRESULT CWeaponItemPlugin::PreHook_EditStringList(const char* szRezPath, const char* szPropName, char** aszStrings, uint32* pcStrings, const uint32 cMaxStrings, const uint32 cMaxStringLength)
{
	// See if we can handle the property...

	if (_strcmpi("WeaponType", szPropName) == 0)
	{
		m_WeaponMgrPlugin.PreHook_EditStringList(szRezPath, szPropName,
			aszStrings, pcStrings, cMaxStrings, cMaxStringLength);

		m_WeaponMgrPlugin.PopulateStringList(aszStrings, pcStrings, cMaxStrings, cMaxStringLength);

		return LT_OK;
	}

	return LT_UNSUPPORTED;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	WeaponItem::Save
//
//	PURPOSE:	Save the object
//
// ----------------------------------------------------------------------- //

void WeaponItem::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	PickupItem::Save(hWrite, dwSaveFlags);

	// The block's size comes from its members, because the offsets move on x64
	hWrite->WriteRaw((uint8*)&m_nSaveMarker2 + 1, (uint8*)(&m_dw9c) - (uint8*)((uint8*)&m_nSaveMarker2 + 1));
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	WeaponItem::Load
//
//	PURPOSE:	Load the object
//
// ----------------------------------------------------------------------- //

void WeaponItem::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	PickupItem::Load(hRead, dwLoadFlags);

	// The block's size comes from its members, because the offsets move on x64
	hRead->ReadRawFL((uint8*)&m_nSaveMarker2 + 1, (uint8*)(&m_dw9c) - (uint8*)((uint8*)&m_nSaveMarker2 + 1));
}
