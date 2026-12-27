// Die Hard's LoadLevel. It reads two strings, "LevelToLoad" and "GameStartPoint", and on
// "LOADNEXTLEVEL" sends both to every client in message 0x89. It never frees the strings.

#include "gamebase_dh.h"
#include <string.h>

static char* s_szLoadNextLevel = "LOADNEXTLEVEL";

class LoadLevel : public GameBase
{
public:
	LoadLevel() : GameBase(OT_NORMAL)
	{
		m_hstrLevel = LTNULL;
		m_hstrStartPoint = LTNULL;
	}
	virtual ~LoadLevel() {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return GameBase::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	void ReadProp();
	void LoadNextLevel();

	HSTRING		m_hstrLevel;	// "LevelToLoad"
	HSTRING		m_hstrStartPoint;	// "GameStartPoint"
};

BEGIN_CLASS(LoadLevel)
	ADD_STRINGPROP(LevelToLoad, "")
	ADD_STRINGPROP(GameStartPoint, "")
END_CLASS_DEFAULT(LoadLevel, GameBase, LTNULL, LTNULL)

uint32 LoadLevel::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			ReadProp();
			return GameBase::EngineMessageFn(messageID, pData, fData);
		}

		case MID_INITIALUPDATE:
		{
			SetNextUpdate(0.0f);
			break;
		}
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

void LoadLevel::ReadProp()
{
	char szLevel[128];
	szLevel[0] = '\0';
	g_pLTServer->GetPropString("LevelToLoad", szLevel, 127);
	if (szLevel[0])
	{
		m_hstrLevel = g_pLTServer->CreateString(szLevel);
	}

	char szStart[128];
	szStart[0] = '\0';
	g_pLTServer->GetPropString("GameStartPoint", szStart, 127);
	if (szStart[0])
	{
		m_hstrStartPoint = g_pLTServer->CreateString(szStart);
	}
}

void LoadLevel::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (_stricmp(szMsg, s_szLoadNextLevel) == 0)
	{
		LoadNextLevel();
	}

	SetNextUpdate(0.0f);
	GameBase::TriggerMsg(hSender, szMsg);
}

void LoadLevel::LoadNextLevel()
{
	HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0x89);
	g_pLTServer->WriteToMessageHString(hMsg, m_hstrLevel);
	g_pLTServer->WriteToMessageHString(hMsg, m_hstrStartPoint);
	g_pLTServer->EndMessage2(hMsg, 2);
}

void LoadLevel::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	hWrite->WriteHString(m_hstrLevel);
	hWrite->WriteHString(m_hstrStartPoint);
}

void LoadLevel::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	hRead->ReadHStringFL(m_hstrLevel);
	hRead->ReadHStringFL(m_hstrStartPoint);
}
