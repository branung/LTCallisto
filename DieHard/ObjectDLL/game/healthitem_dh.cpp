// Die Hard's HealthItem, which derives from Die Hard's PickupItem. On "ACTIVATE" it sends its
// activator message 0x3eb with a health amount read from a per difficulty table, plays
// ItemPickup.wav for the player, and calls its PickupItem's slot 12 with the message.

#include "gamebase_dh.h"
#include "pickupitem_dh.h"
#include "iltcommon.h"
#include <string.h>

// Points Die Hard's property reader at the create struct's data
void SetPropSource(uint32 dwUserData);
// Reads a named string property into an HSTRING
void DH_GetPropHString(const char* pName, HSTRING* phStr);
// Called with the object on its first update, to move it to the floor
LTBOOL MoveObjectToFloor(HOBJECT hObj);
LTBOOL IsPlayer(HOBJECT hObject);
// Plays a sound described by a PlaySoundInfo
LTRESULT DH_PlaySound(PlaySoundInfo* pInfo, int bAlert);
// The difficulty
int DH_GetDifficulty();

// The health amounts, one per difficulty
#include "CharacterButes_dh.h"

#define MID_DH_PICKEDUP		0x3eb

class HealthItem : public PickupItem
{
public:
	HealthItem()
	{
		((uint8*)&m_dwFlags)[1] |= 0x10;	// Flag 0x1000, set as a byte
		m_hstrPickupTriggerTarget = LTNULL;
		m_hstrPickupTriggerMessage = LTNULL;
		m_hstrPickupSound = LTNULL;
		m_hstrFilename = LTNULL;
		m_hstrSkin = LTNULL;
	}
	~HealthItem();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	void ReadProp(ObjectCreateStruct* pStruct);
	void PostPropRead(ObjectCreateStruct* pStruct);
	void InitialUpdate();

	HSTRING		m_hstrPickupTriggerTarget;
	HSTRING		m_hstrPickupTriggerMessage;
	HSTRING		m_hstrPickupSound;
	HSTRING		m_hstrFilename;
	HSTRING		m_hstrSkin;
	char		m_szFilename[256];
	char		m_szSkin[256];
};

BEGIN_CLASS(HealthItem)
	ADD_STRINGPROP_FLAG(Filename, "Props\\Models\\Medkit\\med_bottle.ltb", 0x4004)
	ADD_STRINGPROP_FLAG(Skin, "Props\\Textures\\MedKit\\medkit.dtx", 0x4000)
	ADD_STRINGPROP(PickupSound, "")
	ADD_BOOLPROP_FLAG(MoveToFloor, LTTRUE, 0x1)
	ADD_BOOLPROP_FLAG(Rotate, LTFALSE, 0x1)
	ADD_BOOLPROP_FLAG(Bounce, LTFALSE, 0x1)
	ADD_REALPROP_FLAG(RespawnTime, 10.0f, 0x1)
	ADD_BOOLPROP_FLAG(Shadow, LTTRUE, 0x1)
	ADD_BOOLPROP_FLAG(Gravity, LTFALSE, 0x1)
	ADD_STRINGPROP_FLAG(RespawnSound, "Snd\\Powerups\\Respawn.wav", 0x4001)
END_CLASS_DEFAULT(HealthItem, PickupItem, LTNULL, LTNULL)

static char* s_szActivate = "ACTIVATE";

HealthItem::~HealthItem()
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
	if (m_hstrPickupSound)
	{
		g_pLTServer->FreeString(m_hstrPickupSound);
		m_hstrPickupSound = LTNULL;
	}
}

uint32 HealthItem::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	uint32 dwRet;

	switch (messageID)
	{
		case MID_UPDATE:
		{
			dwRet = PickupItem::EngineMessageFn(MID_UPDATE, pData, fData);
			g_pLTServer->SetNextUpdate(m_hObject, 0.1f);
		}
		break;

		case MID_INITIALUPDATE:
		{
			dwRet = PickupItem::EngineMessageFn(MID_INITIALUPDATE, pData, fData);
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				InitialUpdate();
			}
		}
		break;

		case MID_PRECREATE:
		{
			uint32 dwRet = PickupItem::EngineMessageFn(MID_PRECREATE, pData, fData);
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;

			if (fData == PRECREATE_WORLDFILE || fData == PRECREATE_STRINGPROP)
			{
				ReadProp(pStruct);
			}

			if (fData == PRECREATE_NORMAL)
			{
				ReadProp(pStruct);
				m_bMoveToFloor = LTFALSE;
			}

			if (fData != PRECREATE_SAVEGAME)
			{
				PostPropRead(pStruct);
			}

			return dwRet;
		}

		default:
			return PickupItem::EngineMessageFn(messageID, pData, fData);
	}

	return dwRet;
}

uint32 HealthItem::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	return PickupItem::ObjectMessageFn(hSender, messageID, hRead);
}

void HealthItem::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropHString("Filename", &m_hstrFilename);
	DH_GetPropHString("Skin", &m_hstrSkin);
	DH_GetPropHString("PickupTriggerTarget", &m_hstrPickupTriggerTarget);
	DH_GetPropHString("PickupTriggerMessage", &m_hstrPickupTriggerMessage);
	DH_GetPropHString("PickupSound", &m_hstrPickupSound);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}
}

void HealthItem::PostPropRead(ObjectCreateStruct* pStruct)
{
	if (m_hstrFilename)
	{
		const char* szFilename = g_pLTServer->GetStringData(m_hstrFilename);
		const char* szSkin = g_pLTServer->GetStringData(m_hstrSkin);

		char* pFilename = m_szFilename;
		strncpy(pFilename, szFilename, 255);
		pFilename[255] = '\0';
		char* pSkin = m_szSkin;
		strncpy(pSkin, szSkin, 255);
		pSkin[255] = '\0';

		char* pDst = pStruct->m_Filename;
		strncpy(pDst, pFilename, MAX_CS_FILENAME_LEN);
		pDst[MAX_CS_FILENAME_LEN] = '\0';
		pDst = pStruct->m_SkinName;
		strncpy(pDst, pSkin, MAX_CS_FILENAME_LEN);
		pDst[MAX_CS_FILENAME_LEN] = '\0';
	}
	else
	{
		pStruct->m_Filename[0] = '\0';
		pStruct->m_SkinName[0] = '\0';
	}
}

void HealthItem::InitialUpdate()
{
	g_pLTServer->SetObjectUserFlags(m_hObject, 0x100000);
	MoveObjectToFloor(m_hObject);
	g_pLTServer->SetNextUpdate(m_hObject, 0.1f);
}

// Writes the amount with EndMessage already called, and then a float to a null
// message, as retail does
void HealthItem::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	ConParse parse;
	parse.Init((char*)szMsg);
	ILTCommon* pCommon = g_pLTServer->Common();

	if (!pCommon) return;

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0] && _stricmp(parse.m_Args[0], s_szActivate) == 0)
		{
			HMESSAGEWRITE hMessage = g_pLTServer->StartMessageToObject(this, hSender, MID_DH_PICKEDUP);
			int nDifficulty = DH_GetDifficulty();
			g_pLTServer->WriteToMessageFloat(hMessage, (&g_pCharacterSettings->m_vHealthItemAmount.x)[nDifficulty]);
			g_pLTServer->EndMessage(hMessage);
			g_pLTServer->WriteToMessageFloat(LTNULL, -1.0f);

			if (IsPlayer(hSender))
			{
				PlaySoundInfo playSoundInfo;
				memset(&playSoundInfo, 0, sizeof(PlaySoundInfo));
				playSoundInfo.m_dwFlags = PLAYSOUND_GETHANDLE | PLAYSOUND_TIME;
				strncpy(playSoundInfo.m_szSoundName, "Sound\\Actions\\ItemPickup.wav", _MAX_PATH);
				playSoundInfo.m_nPriority = 6;
				DH_PlaySound(&playSoundInfo, 2);
			}

			PickedUp(hMessage);
		}
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

// PickupItem's state, raw, again
void HealthItem::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	PickupItem::Save(hWrite, dwSaveFlags);
	hWrite->WriteRaw(&m_nSaveMarker + 1, 0x1b);
}

void HealthItem::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	PickupItem::Load(hRead, dwLoadFlags);
	hRead->ReadRawFL(&m_nSaveMarker + 1, 0x1b);
}
