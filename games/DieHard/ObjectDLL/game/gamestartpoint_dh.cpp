// Die Hard's GameStartPoint. Unlike NOLF's it keeps three HSTRINGs and the pitch, yaw and
// roll, saves itself raw, and has no plugin.

#include "gamestartpoint_dh.h"
#include <string.h>

// The class is in gamestartpoint_dh.h, which the server shell reads too

// Cleared by every GameStartPoint's destructor
uint32 g_dwStartPointState;

BEGIN_CLASS(GameStartPoint)
	ADD_STRINGPROP_FLAG(GameType, "", PF_STATICLIST)
	ADD_STRINGPROP_FLAG(PlayerModel, "", PF_STATICLIST)
	ADD_STRINGPROP_FLAG(PhysicsModel, "", PF_STATICLIST)
	ADD_STRINGPROP(TriggerTarget, "")
	ADD_STRINGPROP(TriggerMessage, "")
END_CLASS_DEFAULT_FLAGS(GameStartPoint, GameBase, LTNULL, LTNULL, CF_ALWAYSLOAD)

GameStartPoint::GameStartPoint() : GameBase(OT_NORMAL)
{
	m_dw34 = 0;
	m_dw38 = 0xff;
	m_dw4C = 0;
	m_hstrName = LTNULL;
	m_hstrTriggerTarget = LTNULL;
	m_hstrTriggerMessage = LTNULL;
	m_vPitchYawRoll.Init();
	m_b48 = 0;
}

GameStartPoint::~GameStartPoint()
{
	if (m_hstrName)
	{
		g_pLTServer->FreeString(m_hstrName);
	}
	if (m_hstrTriggerTarget)
	{
		g_pLTServer->FreeString(m_hstrTriggerTarget);
	}
	if (m_hstrTriggerMessage)
	{
		g_pLTServer->FreeString(m_hstrTriggerMessage);
	}

	g_dwStartPointState = 0;
}

// NOLF's own MID_PRECREATE
uint32 GameStartPoint::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	uint32 dwRet = GameBase::EngineMessageFn(messageID, pData, fData);

	switch (messageID)
	{
		case MID_PRECREATE:
		{
			ObjectCreateStruct *pStruct = (ObjectCreateStruct*)pData;

			if (pStruct)
			{
				if (fData == PRECREATE_WORLDFILE)
				{
					ReadProp(pStruct);
				}

				SAFE_STRCPY(pStruct->m_Name, "GameStartPoint");
			}
		}
		break;

		case MID_INITIALUPDATE:
		{
			SetNextUpdate(0.0f, 0);
		}
		break;
	}

	return dwRet;
}

LTBOOL GameStartPoint::ReadProp(ObjectCreateStruct *pStruct)
{
	GenericProp genProp;

	g_pLTServer->GetPropGeneric("GameType", &genProp);

	if (g_pLTServer->GetPropGeneric("Name", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrName = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("TriggerTarget", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrTriggerTarget = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("TriggerMessage", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrTriggerMessage = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	g_pLTServer->GetPropRotationEuler("Rotation", &m_vPitchYawRoll);
	m_b48 = 0;

	return LTTRUE;
}

LTVector GameStartPoint::GetPos()
{
	LTVector vPos;
	if (!m_hObject)
	{
		vPos.x = vPos.y = vPos.z = 0.0f;
		return vPos;
	}
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	return vPos;
}

LTRotation GameStartPoint::GetRotation()
{
	LTRotation rRot;
	if (!m_hObject)
	{
		rRot.Init();
	}
	else
	{
		g_pLTServer->GetObjectRotation(m_hObject, &rRot);
	}
	return rRot;
}

void GameStartPoint::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the offsets differ on x64
	hWrite->WriteRaw((uint8*)&m_dw30 + 1, (uint8*)(&m_dw50) - (uint8*)((uint8*)&m_dw30 + 1));
	hWrite->WriteHString(m_hstrName);
	hWrite->WriteHString(m_hstrTriggerTarget);
	hWrite->WriteHString(m_hstrTriggerMessage);
}

void GameStartPoint::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the offsets differ on x64
	hRead->ReadRawFL((uint8*)&m_dw30 + 1, (uint8*)(&m_dw50) - (uint8*)((uint8*)&m_dw30 + 1));
	hRead->ReadHStringFL(m_hstrName);
	hRead->ReadHStringFL(m_hstrTriggerTarget);
	hRead->ReadHStringFL(m_hstrTriggerMessage);
}
