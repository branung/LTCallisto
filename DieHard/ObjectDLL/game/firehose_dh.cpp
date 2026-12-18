// FireHose, a model object NOLF does not have that keeps itself updating every 0.01 s
// and wakes on "Activate" and "Deactivate".

#include "gamebase_dh.h"
#include "iltcommon.h"
#include <string.h>

// Points Die Hard's property reader at the create struct's data
void SetPropSource(uint32 dwUserData);

class FireHose : public GameBase
{
public:
	FireHose() : GameBase(OT_NORMAL) {}
	virtual ~FireHose() {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return GameBase::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);

	uint32		m_dw24;
};

BEGIN_CLASS(FireHose)
	ADD_BOOLPROP(Visible, LTTRUE)
END_CLASS_DEFAULT(FireHose, GameBase, LTNULL, LTNULL)

uint32 FireHose::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_UPDATE:
		{
			g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
			return 1;
		}

		case MID_INITIALUPDATE:
		{
			SetNextUpdate(0.01f, 0);
			return 1;
		}

		case MID_PRECREATE:
		{
			uint32 dwRet = GameBase::EngineMessageFn(messageID, pData, fData);
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;

			if (fData == PRECREATE_WORLDFILE || fData == PRECREATE_STRINGPROP)
			{
				if (pStruct->m_UserData)
				{
					SetPropSource(pStruct->m_UserData);
				}
			}

			if (fData == PRECREATE_NORMAL)
			{
				if (pStruct->m_UserData)
				{
					SetPropSource(pStruct->m_UserData);
				}
			}

			if (fData != PRECREATE_SAVEGAME)
			{
				pStruct->m_Flags |= FLAG_FORCECLIENTUPDATE | FLAG_FULLPOSITIONRES;
				pStruct->m_ObjectType = OT_MODEL;
			}

			return dwRet;
		}

		default:
			return GameBase::EngineMessageFn(messageID, pData, fData);
	}
}

void FireHose::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	ConParse parse;
	parse.Init((char*)szMsg);
	ILTCommon* pCommon = g_pLTServer->Common();

	if (!pCommon) return;

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0])
		{
			if (_stricmp(parse.m_Args[0], "Activate") == 0)
			{
				g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
			}
			else if (_stricmp(parse.m_Args[0], "Deactivate") == 0)
			{
				g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
			}
		}
	}

	GameBase::TriggerMsg(hSender, szMsg);
}


