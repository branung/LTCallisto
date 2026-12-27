// Die Hard's LobbyMonitor, FireHoseBox's twin: a model whose skin steps through
// lobby_monitor01..06.dtx, one step per "ACTIVATE" unless "lock"ed. It keeps both file
// names as text and saves itself raw, as FireHoseBox does.

#include "gamebase_dh.h"
#include "iltcommon.h"
#include "iltphysics.h"
#include <string.h>

// Points Die Hard's property reader at the create struct's data
void SetPropSource(uint32 dwUserData);
// Reads a named string property into an HSTRING
void DH_GetPropHString(const char* pName, HSTRING* phStr);

#define LOBBYMONITOR_SCREEN1	"Props\\Textures\\Misc\\lobby_monitor\\lobby_monitor01.dtx"

class LobbyMonitor : public GameBase
{
public:
	LobbyMonitor() : GameBase(OT_MODEL)
	{
		m_hstrModel = LTNULL;
		m_hstrSkin = LTNULL;
		m_nScreen = 0;
		m_bLocked = LTFALSE;
	}
	virtual ~LobbyMonitor() {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return GameBase::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	void ReadProp(ObjectCreateStruct* pStruct);
	void PostPropRead(ObjectCreateStruct* pStruct);
	void SetSkin(const char* szSkin);

	HSTRING		m_hstrModel;	// "ModelFile"
	HSTRING		m_hstrSkin;	// "SkinFile", read, then replaced
	uint8		m_b2c;
	char		m_szModel[256];
	char		m_szSkin[256];
	LTBOOL		m_bLocked;	// "lock"/"unlock"
	int			m_nScreen;	// 1..7 picks the skin
	uint32		m_dw238;
};

BEGIN_CLASS(LobbyMonitor)
	ADD_STRINGPROP_FLAG(ModelFile, "Props\\Models\\Misc\\LobbyMonitor\\lobby_monitor.ltb", 0x4014)
	ADD_STRINGPROP_FLAG(SkinFile, "Props\\Textures\\Misc\\invalid.dtx", 0x4000)
	ADD_BOOLPROP(Visible, LTTRUE)
	ADD_BOOLPROP(Solid, LTTRUE)
END_CLASS_DEFAULT(LobbyMonitor, GameBase, LTNULL, LTNULL)

static char* s_szActivate = "ACTIVATE";

uint32 LobbyMonitor::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_UPDATE:
		{
			if (m_nScreen == 1)
			{
				char* pSkin = m_szSkin;
				strncpy(pSkin, "Props\\Textures\\Misc\\lobby_monitor\\lobby_monitor02.dtx", 255);
				pSkin[255] = '\0';
				g_pLTServer->SetModelFilenames(m_hObject, m_szModel, pSkin);
			}
			else if (m_nScreen == 2)
			{
				char* pSkin = m_szSkin;
				strncpy(pSkin, "Props\\Textures\\Misc\\lobby_monitor\\lobby_monitor03.dtx", 255);
				pSkin[255] = '\0';
				g_pLTServer->SetModelFilenames(m_hObject, m_szModel, pSkin);
			}
			else if (m_nScreen == 3)
			{
				char* pSkin = m_szSkin;
				strncpy(pSkin, "Props\\Textures\\Misc\\lobby_monitor\\lobby_monitor04.dtx", 255);
				pSkin[255] = '\0';
				g_pLTServer->SetModelFilenames(m_hObject, m_szModel, pSkin);
			}
			else if (m_nScreen == 4)
			{
				char* pSkin = m_szSkin;
				strncpy(pSkin, "Props\\Textures\\Misc\\lobby_monitor\\lobby_monitor02.dtx", 255);
				pSkin[255] = '\0';
				g_pLTServer->SetModelFilenames(m_hObject, m_szModel, pSkin);
			}
			else if (m_nScreen == 5)
			{
				char* pSkin = m_szSkin;
				strncpy(pSkin, "Props\\Textures\\Misc\\lobby_monitor\\lobby_monitor05.dtx", 255);
				pSkin[255] = '\0';
				g_pLTServer->SetModelFilenames(m_hObject, m_szModel, pSkin);
			}
			else if (m_nScreen == 6)
			{
				char* pSkin = m_szSkin;
				strncpy(pSkin, "Props\\Textures\\Misc\\lobby_monitor\\lobby_monitor06.dtx", 255);
				pSkin[255] = '\0';
				g_pLTServer->SetModelFilenames(m_hObject, m_szModel, pSkin);
			}
			else if (m_nScreen == 7)
			{
				char* pSkin = m_szSkin;
				strncpy(pSkin, LOBBYMONITOR_SCREEN1, 255);
				pSkin[255] = '\0';
				g_pLTServer->SetModelFilenames(m_hObject, m_szModel, pSkin);
			}

			g_pLTServer->SetNextUpdate(m_hObject, 0.0f);
		}
		break;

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

void LobbyMonitor::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropHString("ModelFile", &m_hstrModel);
	DH_GetPropHString("SkinFile", &m_hstrSkin);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}
}

void LobbyMonitor::PostPropRead(ObjectCreateStruct* pStruct)
{
	const char* szModel = g_pLTServer->GetStringData(m_hstrModel);

	char* pModel = m_szModel;
	strncpy(pModel, szModel, 255);
	pModel[255] = '\0';
	char* pSkin = m_szSkin;
	strncpy(pSkin, LOBBYMONITOR_SCREEN1, 255);
	pSkin[255] = '\0';

	char* pDst = pStruct->m_Filename;
	strncpy(pDst, pModel, MAX_CS_FILENAME_LEN);
	pDst[MAX_CS_FILENAME_LEN] = '\0';
	pDst = pStruct->m_SkinName;
	strncpy(pDst, pSkin, MAX_CS_FILENAME_LEN);
	pDst[MAX_CS_FILENAME_LEN] = '\0';

	// SOLID, RAYHIT, TOUCH_NOTIFY and GOTHRUWORLD by GameBase's flag name table
	pStruct->m_Flags |= 0x213000;
	pStruct->m_ObjectType = OT_MODEL;
}

void LobbyMonitor::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	ConParse parse;
	parse.Init((char*)szMsg);
	ILTCommon* pCommon = g_pLTServer->Common();

	if (!pCommon) return;

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0])
		{
			if (_stricmp(parse.m_Args[0], s_szActivate) == 0 && !m_bLocked)
			{
				m_nScreen++;
				g_pLTServer->SetNextUpdate(m_hObject, 0.001f);
			}
			else if (_stricmp(parse.m_Args[0], "lock") == 0)
			{
				m_bLocked = LTTRUE;
			}
			else if (_stricmp(parse.m_Args[0], "unlock") == 0)
			{
				m_bLocked = LTFALSE;
			}
		}
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

// The raw block first, then GameBase's, the other way round from FireHoseBox
void LobbyMonitor::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	// By its members, because the offsets differ on x64
	hWrite->WriteRaw(&m_b2c + 1, (uint8*)(&m_dw238) - (uint8*)(&m_b2c + 1));
	GameBase::Save(hWrite, dwSaveFlags);
}

void LobbyMonitor::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	// By its members, because the offsets differ on x64
	hRead->ReadRawFL(&m_b2c + 1, (uint8*)(&m_dw238) - (uint8*)(&m_b2c + 1));
	GameBase::Load(hRead, dwLoadFlags);

	m_hstrModel = g_pLTServer->CreateString(m_szModel);
	m_hstrSkin = g_pLTServer->CreateString(m_szSkin);
	g_pLTServer->SetNextUpdate(m_hObject, 0.001f);
}
