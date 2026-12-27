// Die Hard's SecurityMonitor, LobbyMonitor's sibling: a model that, on "ACTIVATE", sends the
// text "Event SecurityMonitor 1" to the objects named by its ScriptName property. It keeps no
// raw save block. Its property array is generated in props_dh.cpp and repeated here for the class macros.

#include "gamebase_dh.h"
#include "iltcommon.h"
#include "iltphysics.h"
#include <string.h>

// Points Die Hard's property reader at the create struct's data
void SetPropSource(uint32 dwUserData);
// Reads a named string property into an HSTRING
void DH_GetPropHString(const char* pName, HSTRING* phStr);
LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, const char* pName, const char* pMsg);

class SecurityMonitor : public GameBase
{
public:
	SecurityMonitor() : GameBase(OT_MODEL)
	{
		m_hstrModel = LTNULL;
		m_hstrSkin = LTNULL;
		m_hstrScriptName = LTNULL;
		m_pScriptName = LTNULL;
	}
	virtual ~SecurityMonitor() {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return GameBase::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);

	void ReadProp(ObjectCreateStruct* pStruct);
	void PostPropRead(ObjectCreateStruct* pStruct);

	char		m_szModel[256];
	char		m_szSkin[256];
	HSTRING		m_hstrModel;	// "ModelFile"
	HSTRING		m_hstrSkin;	// "SkinFile"
	HSTRING		m_hstrScriptName;	// "ScriptName"
	char		m_szEvent[0x34];	// "Event SecurityMonitor 1"
	char*		m_pScriptName;
};

BEGIN_CLASS(SecurityMonitor)
	ADD_STRINGPROP_FLAG(ModelFile, "Props\\Models\\Misc\\sec_monitor\\sec_monitor.ltb", 0x4014)
	ADD_STRINGPROP_FLAG(SkinFile, "Props\\Textures\\Misc\\invalid.dtx", 0x4000)
	ADD_STRINGPROP_FLAG(ScriptName, "", PF_OBJECTLINK)
	ADD_BOOLPROP(Visible, LTTRUE)
	ADD_BOOLPROP(Solid, LTTRUE)
END_CLASS_DEFAULT(SecurityMonitor, GameBase, LTNULL, LTNULL)

static char* s_szActivate = "ACTIVATE";

// MID_UPDATE runs into MID_INITIALUPDATE's code
uint32 SecurityMonitor::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_UPDATE:
		{
			g_pLTServer->SetNextUpdate(m_hObject, 0.1f);
		}

		case MID_INITIALUPDATE:
		{
			LTVector vDims;
			g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, g_pLTServer->GetModelAnimation(m_hObject));

			LTVector vMin(1.0f, 1.0f, 1.0f);
			g_pLTServer->Physics()->SetObjectDims(m_hObject, &vMin, 0);
			g_pLTServer->Physics()->SetObjectDims(m_hObject, &vDims, 1);
			g_pLTServer->SetObjectUserFlags(m_hObject, 0x100000);
			g_pLTServer->SetNextUpdate(m_hObject, 0.1f);
		}
		break;

		case MID_PRECREATE:
		{
			uint32 dwRet = GameBase::EngineMessageFn(messageID, pData, fData);
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;

			if (fData == PRECREATE_WORLDFILE || fData == PRECREATE_STRINGPROP)
			{
				ReadProp(pStruct);
			}

			if (fData == PRECREATE_NORMAL)
			{
				ReadProp(pStruct);
			}

			if (fData != PRECREATE_SAVEGAME)
			{
				PostPropRead(pStruct);
			}

			return dwRet;
		}
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

void SecurityMonitor::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropHString("ModelFile", &m_hstrModel);
	DH_GetPropHString("SkinFile", &m_hstrSkin);
	DH_GetPropHString("ScriptName", &m_hstrScriptName);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}
}

void SecurityMonitor::PostPropRead(ObjectCreateStruct* pStruct)
{
	const char* szModel = g_pLTServer->GetStringData(m_hstrModel);
	const char* szSkin = g_pLTServer->GetStringData(m_hstrSkin);

	char* pModel = m_szModel;
	strncpy(pModel, szModel, 255);
	pModel[255] = '\0';
	char* pSkin = m_szSkin;
	strncpy(pSkin, szSkin, 255);
	pSkin[255] = '\0';

	char* pDst = pStruct->m_Filename;
	strncpy(pDst, pModel, MAX_CS_FILENAME_LEN);
	pDst[MAX_CS_FILENAME_LEN] = '\0';
	pDst = pStruct->m_SkinName;
	strncpy(pDst, pSkin, MAX_CS_FILENAME_LEN);
	pDst[MAX_CS_FILENAME_LEN] = '\0';

	pStruct->m_Flags |= 0x213000;
	pStruct->m_ObjectType = OT_MODEL;

	strcpy(m_szEvent, "Event SecurityMonitor 1");
	m_pScriptName = g_pLTServer->GetStringData(m_hstrScriptName);
}

void SecurityMonitor::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	ConParse parse;
	parse.Init((char*)szMsg);
	ILTCommon* pCommon = g_pLTServer->Common();

	if (!pCommon) return;

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0])
		{
			if (_stricmp(parse.m_Args[0], s_szActivate) == 0)
			{
				SendTriggerMsgToObjects(this, m_pScriptName, m_szEvent);
			}
		}
	}

	GameBase::TriggerMsg(hSender, szMsg);
}
