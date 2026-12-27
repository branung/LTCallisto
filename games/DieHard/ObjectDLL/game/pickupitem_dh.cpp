// Die Hard's PickupItem: NOLF's PickupItem.cpp with most of it gone.
// - No respawn: PickedUp reads the respawn time and removes the object.
// - No game types, no team filter, no client special effect.
// - Properties through Die Hard's reader, so a property list can set them
//   (SetPropSource).
// - ObjectTouch is empty.
// The property array is props_dh.cpp's, and the one here builds the same list.

#include "gamebase_dh.h"
#include "pickupitem_dh.h"
#include "iltcommon.h"
#include "iltphysics.h"

// Points Die Hard's property reader at the create struct's data
void SetPropSource(uint32 dwUserData);
// Die Hard's property reader
void DH_GetPropHString(const char* pName, HSTRING* phStr);
LTBOOL DH_GetPropBool(const char* pName, LTBOOL* pVal);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
// Reads the object's flags and then sets them
void SetObjectFlagsChecked(HOBJECT hObj, uint32 dwFlags);
// NOLF's ServerUtilities SendTriggerMsgToObjects, HSTRING form
LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, HSTRING hName, HSTRING hMsg);

#include "dh/ServerSoundMgr.h"

#define MID_PICKEDUP	0x3ee

BEGIN_CLASS(PickupItem)
	ADD_STRINGPROP_FLAG(Filename, "", 0x4014)
	ADD_STRINGPROP_FLAG(Skin, "", 0x4000)
	ADD_BOOLPROP_FLAG(Visible, LTTRUE, 0x0)
	ADD_BOOLPROP_FLAG(Shadow, LTTRUE, 0x0)
	ADD_BOOLPROP_FLAG(Solid, LTFALSE, 0x1)
	ADD_BOOLPROP_FLAG(Gravity, LTFALSE, 0x0)
	ADD_BOOLPROP_FLAG(MoveToFloor, LTTRUE, 0x0)
	ADD_STRINGPROP_FLAG(PickupTriggerTarget, "", 0x2000)
	ADD_STRINGPROP_FLAG(PickupTriggerMessage, "", 0x0)
	ADD_BOOLPROP_FLAG(Rotate, LTFALSE, 0x0)
	ADD_BOOLPROP_FLAG(Bounce, LTFALSE, 0x0)
	ADD_REALPROP_FLAG(RespawnTime, 10.0f, 0x0)
	ADD_STRINGPROP_FLAG(RespawnSound, "Snd\\Powerups\\Respawn.wav", 0x4000)
	ADD_STRINGPROP_FLAG(PickupSound, "Snd\\Powerups\\Pickup.wav", 0x4000)
END_CLASS_DEFAULT_FLAGS(PickupItem, GameBase, LTNULL, LTNULL, CF_HIDDEN)

PickupItem::PickupItem() : GameBase(OT_MODEL)
{
	m_bRotate					= LTFALSE;
	m_bBounce					= LTFALSE;
	m_dwFlags					= 0;
	m_hstrPickupTriggerTarget	= LTNULL;
	m_hstrPickupTriggerMessage	= LTNULL;
	m_hstrSoundFile				= LTNULL;
	m_hstrRespawnSoundFile		= LTNULL;
	m_hPlayerObj				= LTNULL;
	m_fRespawnDelay				= 10.0f;
	m_dwUserFlags				= 0x600;
	m_bMoveToFloor				= LTTRUE;
}

PickupItem::~PickupItem()
{
	if (m_hstrPickupTriggerTarget)
	{
		g_pLTServer->FreeString(m_hstrPickupTriggerTarget);
		m_hstrPickupTriggerTarget = LTNULL;
	}
	if (m_hstrPickupTriggerMessage)
	{
		g_pLTServer->FreeString(m_hstrPickupTriggerMessage);
		m_hstrPickupTriggerMessage = LTNULL;
	}
	if (m_hstrSoundFile)
	{
		g_pLTServer->FreeString(m_hstrSoundFile);
		m_hstrSoundFile = LTNULL;
	}
	if (m_hstrRespawnSoundFile)
	{
		g_pLTServer->FreeString(m_hstrRespawnSoundFile);
		m_hstrRespawnSoundFile = LTNULL;
	}
}

uint32 PickupItem::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_TOUCHNOTIFY:
		{
			ObjectTouch((HOBJECT)pData);
		}
		break;

		case MID_UPDATE:
		{
			Update();
		}
		break;

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				InitialUpdate();
			}

			CacheFiles();
		}
		break;

		case MID_PRECREATE:
		{
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;

			if (fData != PRECREATE_WORLDFILE && fData == PRECREATE_STRINGPROP)
			{
				ReadProp(pStruct);

				if (!pStruct) break;

				// A spawned item never respawns.
				m_fRespawnDelay = 0.0f;
				pStruct->m_Flags |= FLAG_VISIBLE | FLAG_TOUCH_NOTIFY;
			}
			else
			{
				ReadProp(pStruct);
			}

			if (pStruct)
			{
				pStruct->m_Flags |= FLAG_TOUCH_NOTIFY;
				m_dwFlags |= pStruct->m_Flags;
			}
		}
		break;

		default : break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

uint32 PickupItem::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	switch(messageID)
	{
		case MID_PICKEDUP:
		{
			PickedUp((HMESSAGEWRITE)hRead);
		}
		break;

		default: break;
	}

	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

LTBOOL PickupItem::ReadProp(ObjectCreateStruct *pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropHString("PickupTriggerTarget", &m_hstrPickupTriggerTarget);
	DH_GetPropHString("PickupTriggerMessage", &m_hstrPickupTriggerMessage);
	DH_GetPropHString("PickupSound", &m_hstrSoundFile);
	DH_GetPropHString("RespawnSound", &m_hstrRespawnSoundFile);
	DH_GetPropBool("Rotate", &m_bRotate);
	DH_GetPropBool("Bounce", &m_bBounce);
	DH_GetPropReal("RespawnTime", &m_fRespawnDelay);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}

	return LTTRUE;
}

LTBOOL PickupItem::InitialUpdate()
{
	g_pLTServer->SetNextUpdate(m_hObject, 0.0f);

	uint32 dwUserFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
	g_pLTServer->SetObjectUserFlags(m_hObject, m_dwUserFlags | dwUserFlags);

	uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
	SetObjectFlagsChecked(m_hObject, m_dwFlags | dwFlags);

	// The dims of the current animation, after a unit pass.
	LTVector vDims;
	g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, g_pLTServer->GetModelAnimation(m_hObject));

	LTVector vUnit(1.0f, 1.0f, 1.0f);
	g_pLTServer->Physics()->SetObjectDims(m_hObject, &vUnit, 0);
	g_pLTServer->Physics()->SetObjectDims(m_hObject, &vDims, 1);

	return LTTRUE;
}

LTBOOL PickupItem::Update()
{
	g_pLTServer->SetNextUpdate(m_hObject, 0.0f);

	// If we aren't visible it must be time to respawn...

	if (!(g_pLTServer->GetObjectFlags(m_hObject) & FLAG_VISIBLE))
	{
		SetObjectFlagsChecked(m_hObject, m_dwFlags | FLAG_VISIBLE);

		if (m_hstrRespawnSoundFile)
		{
			LTVector vPos;
			g_pLTServer->GetObjectPos(m_hObject, &vPos);
			g_pServerSoundMgr->PlaySoundFromPos(vPos, g_pLTServer->GetStringData(m_hstrRespawnSoundFile),
				600.0f, SOUNDPRIORITY_MISC_HIGH);
		}
	}

	return LTTRUE;
}

// The respawn time is read and dropped: the item always goes.
void PickupItem::PickedUp(HMESSAGEWRITE hMessage)
{
	SetObjectFlagsChecked(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) & ~FLAG_VISIBLE & ~FLAG_TOUCH_NOTIFY);

	if (m_hstrSoundFile)
	{
		if (m_hPlayerObj)
		{
			g_pServerSoundMgr->PlaySoundFromObject(m_hPlayerObj, g_pLTServer->GetStringData(m_hstrSoundFile),
				600.0f, SOUNDPRIORITY_MISC_HIGH, PLAYSOUND_CLIENTLOCAL);
		}
		else
		{
			LTVector vPos;
			g_pLTServer->GetObjectPos(m_hObject, &vPos);
			g_pServerSoundMgr->PlaySoundFromPos(vPos, g_pLTServer->GetStringData(m_hstrSoundFile),
				600.0f, SOUNDPRIORITY_MISC_HIGH);
		}
	}

	SetPlayerObj(LTNULL);

	if (m_hstrPickupTriggerTarget && m_hstrPickupTriggerMessage)
	{
		SendTriggerMsgToObjects(this, m_hstrPickupTriggerTarget, m_hstrPickupTriggerMessage);
	}


	g_pLTServer->RemoveObject(m_hObject);
}

void PickupItem::SetPlayerObj(HOBJECT hObj)
{
	if (m_hPlayerObj)
	{
		g_pLTServer->BreakInterObjectLink(m_hObject, m_hPlayerObj);
	}

	m_hPlayerObj = hObj;

	if (m_hPlayerObj)
	{
		g_pLTServer->CreateInterObjectLink(m_hObject, m_hPlayerObj);
	}
}

void PickupItem::CacheFiles()
{
	if (m_hstrSoundFile)
	{
		char* pFile = g_pLTServer->GetStringData(m_hstrSoundFile);
		if (pFile && pFile[0])
		{
			g_pLTServer->CacheFile(FT_SOUND, pFile);
		}
	}

	if (m_hstrRespawnSoundFile)
	{
		char* pFile = g_pLTServer->GetStringData(m_hstrRespawnSoundFile);
		if (pFile && pFile[0])
		{
			g_pLTServer->CacheFile(FT_SOUND, pFile);
		}
	}
}

// The members from m_nSaveMarker's next byte to m_dw54 as one raw block,
// which every member after the byte keeps four bytes wide on x64, then the object and the strings.
void PickupItem::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	hWrite->WriteRaw(&m_nSaveMarker + 1, 0x1b);
	hWrite->WriteObject(m_hPlayerObj);
	hWrite->WriteHString(m_hstrPickupTriggerTarget);
	hWrite->WriteHString(m_hstrPickupTriggerMessage);
	hWrite->WriteHString(m_hstrSoundFile);
	hWrite->WriteHString(m_hstrRespawnSoundFile);
}

void PickupItem::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	hRead->ReadRawFL(&m_nSaveMarker + 1, 0x1b);
	hRead->ReadObjectFL(m_hPlayerObj);
	hRead->ReadHStringFL(m_hstrPickupTriggerTarget);
	hRead->ReadHStringFL(m_hstrPickupTriggerMessage);
	hRead->ReadHStringFL(m_hstrSoundFile);
	hRead->ReadHStringFL(m_hstrRespawnSoundFile);
}
