// Camera, NOLF's camera on Die Hard's GameBase, with a "FOV" property, "fov" and "time" script properties
// and LISTENON and LISTENOFF triggers. Its live state is a user flag.

#include "gamebase_dh.h"
#include <string.h>

// Die Hard's property reader (proplist_dh.cpp).
void SetPropSource(uint32 dwSource);
LTBOOL DH_GetPropBool(const char* pName, LTBOOL* pVal);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
LTBOOL DH_GetPropByte(const char* pName, uint8* pVal);

#define DH_SFX_CAMERA_ID		13			// NOLF's SFX_CAMERA_ID
#define DH_USRFLG_CAMERA_LIVE	0x40000		// as the client reads it (ShellCamera_dh.cpp)
#define DH_MID_SFX_MESSAGE		0xe7

// The player's client, read by name through CCharacter, because its 32-bit offset is wrong on x64
#include "character_dh.h"
#include "playerobj_dh.h"
struct DHCameraPlayerView : public CPlayerObj
{
};

class Camera : public GameBase
{
public:
	Camera();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return GameBase::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual LTBOOL DH_SetProps(DHPropList* pPropList);
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	LTBOOL	ReadProps(ObjectCreateStruct* pStruct);
	void	InitialUpdate(int nInfo);
	void	CreateSFXMsg();
	void	Update();
	void	TurnOff();
	void	TurnOn();
	void	SetFOV(LTFLOAT fFOV, LTFLOAT fTime);

	uint8	m_bSaveMark;				// the raw save block starts after it
	LTFLOAT	m_fActiveTime;
	LTFLOAT	m_fTurnOffTime;
	uint8	m_nCameraType;
	LTBOOL	m_bAllowPlayerMovement;
	LTBOOL	m_bOneTime;
	LTBOOL	m_bStartActive;
	LTBOOL	m_bIsListener;
	LTFLOAT	m_fFOV;
	uint32	m_dw48;						// not saved, not read here
};

// The count of live cameras, NOLF's Camera::sm_nActiveCamera, which the player's update and the AI glue read
LTBOOL g_bDHNoClientViewPos;

// The last camera turned on, cleared when the count drops to 0
HOBJECT g_hDHActiveCamera;

BEGIN_CLASS(Camera)
	ADD_REALPROP(ActiveTime, -1.0f)
	ADD_BOOLPROP(AllowPlayerMovement, LTFALSE)
	ADD_BOOLPROP(OneTime, LTTRUE)
	ADD_LONGINTPROP(Type, 1)
	ADD_BOOLPROP(StartActive, LTFALSE)
	ADD_BOOLPROP(IsListener, LTFALSE)
	ADD_REALPROP(FOV, 90.0f)
END_CLASS_DEFAULT(Camera, GameBase, LTNULL, LTNULL)

Camera::Camera() : GameBase(OT_NORMAL)
{
	m_bAllowPlayerMovement	= LTFALSE;
	m_fActiveTime			= 1.0f;
	m_bOneTime				= LTTRUE;
	m_nCameraType			= 1;
	m_bStartActive			= LTFALSE;
	m_fTurnOffTime			= 0.0f;
	m_bIsListener			= LTFALSE;
	m_fFOV					= 0.0f;
}

uint32 Camera::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_UPDATE:
		{
			Update();
		}
		break;

		case MID_INITIALUPDATE:
		{
			InitialUpdate((int)fData);
		}
		break;

		case MID_PRECREATE:
		{
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
			if (pStruct)
			{
				pStruct->m_Flags |= FLAG_GOTHRUWORLD | FLAG_FORCECLIENTUPDATE | FLAG_FULLPOSITIONRES;
			}

			if (fData != PRECREATE_SAVEGAME)
			{
				ReadProps(pStruct);
			}
		}
		break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

LTBOOL Camera::ReadProps(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropBool("AllowPlayerMovement", &m_bAllowPlayerMovement);
	DH_GetPropReal("ActiveTime", &m_fActiveTime);
	DH_GetPropBool("OneTime", &m_bOneTime);
	DH_GetPropByte("Type", &m_nCameraType);
	DH_GetPropBool("StartActive", &m_bStartActive);
	DH_GetPropBool("IsListener", &m_bIsListener);
	DH_GetPropReal("FOV", &m_fFOV);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}

	return LTTRUE;
}

// The object's name is compared with "buildingcam", and the answer is not used
void Camera::InitialUpdate(int nInfo)
{
	char szName[100];
	g_pLTServer->GetObjectName(m_hObject, szName, 100);
	_stricmp("buildingcam", szName);

	if (nInfo == INITIALUPDATE_SAVEGAME) return;

	if (m_bStartActive)
	{
		TurnOn();
	}

	CreateSFXMsg();
}

void Camera::CreateSFXMsg()
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartSpecialEffectMessage(this);
	g_pLTServer->WriteToMessageByte(hMessage, DH_SFX_CAMERA_ID);
	g_pLTServer->WriteToMessageByte(hMessage, (uint8)m_bAllowPlayerMovement);
	g_pLTServer->WriteToMessageByte(hMessage, (uint8)m_nCameraType);
	g_pLTServer->WriteToMessageByte(hMessage, (uint8)m_bIsListener);
	g_pLTServer->WriteToMessageFloat(hMessage, m_fFOV);
	g_pLTServer->EndMessage(hMessage);
}

void Camera::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);

	if (_stricmp(szMsg, "ON") == 0)
	{
		TurnOn();
	}
	else if (_stricmp(szMsg, "OFF") == 0)
	{
		TurnOff();
	}
	else if (_stricmp(szMsg, "LISTENON") == 0)
	{
		m_bIsListener = LTTRUE;
	}
	else if (_stricmp(szMsg, "LISTENOFF") == 0)
	{
		m_bIsListener = LTFALSE;
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

void Camera::Update()
{
	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	ObjArray <HOBJECT, 32> objArray;	// NOLF's MAX_OBJECT_ARRAY_SIZE
	g_pLTServer->FindNamedObjects("player", objArray, LTNULL);

	int numObjects = objArray.NumObjects();

	for (int i = 0; i < numObjects; i++ )
	{
		DHCameraPlayerView* pPlayer = (DHCameraPlayerView*) g_pLTServer->HandleToObject(objArray.GetObject(i));
		if (pPlayer)
		{
			HCLIENT hClient = pPlayer->m_hClient;
			if (hClient)
			{
				g_pLTServer->SetClientViewPos(hClient, &vPos);
			}
		}
	}

	if (m_fActiveTime > 0.0f && g_pLTServer->GetTime() > m_fTurnOffTime)
	{
		TurnOff();
	}
	else
	{
		g_pLTServer->SetNextUpdate(m_hObject, 0.001f);
	}
}

void Camera::TurnOff()
{
	if (g_pLTServer->GetObjectUserFlags(m_hObject) & DH_USRFLG_CAMERA_LIVE)
	{
		if (--g_bDHNoClientViewPos == 0)
		{
			g_hDHActiveCamera = LTNULL;
		}

		uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
		g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags & ~DH_USRFLG_CAMERA_LIVE);
		g_pLTServer->SetNextUpdate(m_hObject, 0.0f);

		if (m_bOneTime)
		{
			g_pLTServer->RemoveObject(m_hObject);
		}
	}
}

void Camera::TurnOn()
{
	if (!(g_pLTServer->GetObjectUserFlags(m_hObject) & DH_USRFLG_CAMERA_LIVE))
	{
		g_bDHNoClientViewPos++;
		g_hDHActiveCamera = m_hObject;

		uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
		dwUsrFlags |= DH_USRFLG_CAMERA_LIVE;
		g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags);

		if (m_fActiveTime > 0.0f)
		{
			m_fTurnOffTime = g_pLTServer->GetTime() + m_fActiveTime;
		}

		g_pLTServer->SetNextUpdate(m_hObject, 0.001f);
	}
}

void Camera::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the 32-bit offsets move on x64
	hWrite->WriteRaw(&m_bSaveMark + 1, (uint8*)(&m_dw48) - (uint8*)(&m_bSaveMark + 1));
}

void Camera::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the 32-bit offsets move on x64
	hRead->ReadRawFL(&m_bSaveMark + 1, (uint8*)(&m_dw48) - (uint8*)(&m_bSaveMark + 1));
	CreateSFXMsg();
}

// Sends every client the camera's field of view and the time to reach it
void Camera::SetFOV(LTFLOAT fFOV, LTFLOAT fTime)
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, DH_MID_SFX_MESSAGE);
	g_pLTServer->WriteToMessageByte(hMessage, DH_SFX_CAMERA_ID);
	g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
	g_pLTServer->WriteToMessageByte(hMessage, 1);
	g_pLTServer->WriteToMessageFloat(hMessage, fFOV);
	g_pLTServer->WriteToMessageFloat(hMessage, fTime);
	g_pLTServer->EndMessage2(hMessage, 2);	// 2, as aiglue_dh.cpp's special effect message, because MESSAGE_GUARANTEED is 0x80 here
}

// "fov" (and "time", 1 second when absent) from a script.
LTBOOL Camera::DH_SetProps(DHPropList* pPropList)
{
	DHPropItem* pItem = pPropList->Find("fov");
	if (pItem)
	{
		LTFLOAT fFOV = pItem->GetReal();
		pItem = pPropList->Find("time");
		SetFOV(fFOV, pItem ? pItem->GetReal() : 1.0f);
	}

	return GameBase::DH_SetProps(pPropList);
}


