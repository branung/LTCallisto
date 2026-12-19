// Die Hard's script system: the script manager, the script object CScript, its threads and
// the task classes a thread runs. The class layouts are in script_dh.h.
//  * A script is a text file under script\ (with script\autorun\common.txt
//    appended): a `Script "<name>"` line, then `Thread <name> { ... }`
//    blocks. Each line in a thread is one task, and an unknown keyword is a
//    console style command task. Threads run their tasks in order, up to 10 a
//    frame (100 while skipping), and a thread named "main" starts when the script runs.
//  * Events are named flags (256 at most) that tasks set and wait on.
//  * Every CScript is on the manager's list. The one named "autorun", which the
//    game server shell creates, also gets each posted event as "RunThread <rest>".

#include "script_dh.h"
#include "characterai_dh.h"
#include "port_fpu_dh.h"
#include <windows.h>
#include "dh/TemplateList.h"
#include "iltmodel.h"
#include "iltphysics.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

// ----------------------------------------------------------------------- //
// What the unit calls and does not define

// The text helpers
LTBOOL DH_ReadLine(char** ppText, char* pOut, int* pnLeft, int* pnLine);
LTBOOL DH_ReadWord(char* pText, char* pOut, char** ppNext);
char DH_FirstChar(char* pText);
LTBOOL DH_ReadBracketed(char* pText, char* pOut, char cOpen, char cClose, int nMax, char** ppNext);
LTBOOL DH_ReadFloat(char* pText, LTFLOAT* pfValue);
LTBOOL DH_ReadQuoted(char* pText, char* pOut, int nMax);
LTBOOL DH_ReadVector(char* pText, LTVector* pvValue);

// The property reader
void SetPropSource(uint32 dwSource);
LTBOOL GetPropString(const char* pName, char* pBuf);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);

// The server utilities
LTBOOL IsAI(HOBJECT hObject);
LTBOOL IsCharacter(HOBJECT hObject);
LTBOOL IsGameBase(HOBJECT hObject);
LTRESULT FindNamedObject(const char* szName, HOBJECT& hObject, LTBOOL bMultipleOkay);
void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, HSTRING hMsg);
int DH_GetDifficulty();
int GetRandom(int lo, int hi);
extern HOBJECT g_hDHPlayerObject;
extern LTVector g_vDHInvalidPos;

// The AI and its glue
void DH_AIStopAll();
void DH_ResetMusic();
char* DH_GetKeyName(int nKey);
void DH_SendOutlineObject(HOBJECT hObj);
void DH_AIKillRemove(HOBJECT hObj);
int DH_GetPlayerVolume();
HCLASS DH_GetClass(char* szClass);
LTBOOL DH_SetAnimation(CharacterAI* pChar, char* szAnim, LTBOOL bLoop, LTFLOAT fRate, LTBOOL bSetDims, int nStartPercent);
void DH_InitRelations();
int DH_ParseSenseFlags(char* szSenses);

// An empty function the catch all calls
void DH_IgnoreException();
void DH_Trace(const char* szMsg);

// Set once the AI music has been reset
extern uint32 g_dwDHMusicReset;

// The AI marker tool, whose show flag is set while the level editor's markers are wanted
#include "aimarkers_dh.h"

// Retail's assert, a breakpoint
#define DH_BREAK()

#include "simplemodel_dh.h"





// A property item's value as an int and as a flag
inline int DH_ItemInt(DHPropItem* p)
{
	switch (p->m_eType)
	{
		case 5: return p->m_nInt;
		case 6: return (int)p->m_fReal;
		case 7: return p->m_dwUint;
	}
	return 0;
}

inline LTBOOL DH_ItemBool(DHPropItem* p)
{
	switch (p->m_eType)
	{
		case 5: return p->m_nInt != 0;
		case 6: return p->m_fReal != 0.0f;
		case 7: return p->m_dwUint;
	}
	return 0;
}

#define DH_PROPS(b)		((DHPropList*)&(b))

// ----------------------------------------------------------------------- //
// ----------------------------------------------------------------------- //
// The task classes

// "Wait <seconds>"
class ScriptTaskWait : public ScriptTask
{
public:
	ScriptTaskWait(LTFLOAT fDelay);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	Start();
	virtual void	Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void	Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	LTFLOAT		m_fDelay;
	LTFLOAT		m_fEnd;
};

// "StartThread a, b, ..."
class ScriptTaskStartThread : public ScriptTask
{
public:
	ScriptTaskStartThread(char* szThreads);
	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	char			m_szThreads[0x100];
	ScriptThread*	m_apThreads[20];
	int				m_nThreads;
	CScript*		m_pOwner;
};

// "StopThread a, b, ..."
class ScriptTaskStopThread : public ScriptTask
{
public:
	ScriptTaskStopThread(char* szThreads);
	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	char			m_szThreads[0x100];
	ScriptThread*	m_apThreads[20];
	int				m_nThreads;
	CScript*		m_pOwner;
};

// "Object "<name>"": the thread's object
class ScriptTaskFindObject : public ScriptTask
{
public:
	ScriptTaskFindObject(HOBJECT* phObject, char* szObject);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	char		m_szObject[0x34];
	HOBJECT*	m_phObject;
};

// "Event "<name>""
class ScriptTaskEvent : public ScriptTask
{
public:
	ScriptTaskEvent(char* szEvent);
	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	char		m_szEvent[0x100];
	int*		m_pEvent;
};

// "WaitEvent "<name>"". Its Init is Event's.
class ScriptTaskWaitEvent : public ScriptTask
{
public:
	ScriptTaskWaitEvent(char* szEvent);
	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);

	char		m_szEvent[0x100];
	int*		m_pEvent;
};

// "ObjectLeave": the thread lets its object go
class ScriptTaskObjectLeave : public ScriptTask
{
public:
	ScriptTaskObjectLeave(HOBJECT* phObject);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	HOBJECT*	m_phObject;
};

// "ObjectDelete": removes the thread's object
class ScriptTaskObjectDelete : public ScriptTask
{
public:
	ScriptTaskObjectDelete(HOBJECT* phObject);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	HOBJECT*	m_phObject;
};

// "Param (Name=value, ...)": GameBase slot 4 on the thread's object
class ScriptTaskParam : public ScriptTask
{
public:
	ScriptTaskParam(HOBJECT* phObject, char* szProps);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	HOBJECT*			m_phObject;
	DHPropListBuilder	m_Props;
};

// "Spawn (cclass=..., cname=..., cpos=..., ceuler=..., cscale=..., ...)"
class ScriptTaskSpawnObject : public ScriptTask
{
public:
	ScriptTaskSpawnObject(ScriptThread* pThread, HOBJECT* phObject, char* szProps);
	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	HOBJECT*			m_phObject;
	DHPropListBuilder	m_Props;
	HCLASS				m_hClass;
	int					m_nPosMode;	// 1 a random VList point, 2 the farthest from the player
	ScriptThread*		m_pThread;
	ObjectCreateStruct	m_Struct;
};

// "Msg (target msg, msg, ...)": up to ten trigger messages to the thread's object
class ScriptTaskTrigger : public ScriptTask
{
public:
	ScriptTaskTrigger(HOBJECT* phObject, char* szMsgs);
	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	char		m_szMsgs[0x100];
	HOBJECT*	m_phObject;
	int			m_nMsgs;
	HSTRING		m_ahMsgs[10];
};

// "Anim "<name>"" and "AnimEx (anim=, loop=, rate=, count=, dims=, start=)"
class ScriptTaskAnim : public ScriptTask
{
public:
	ScriptTaskAnim(HOBJECT* phObject, char* szAnim, LTBOOL bLoop);
	ScriptTaskAnim(HOBJECT* phObject, DHPropList* pProps);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	Start();
	virtual void	Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void	Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	char*		m_szAnim;
	LTBOOL		m_bLoop;
	HOBJECT		m_hObject;
	HOBJECT*	m_phObject;
	CharacterAI*	m_pAI;
	int			m_nCount;
	LTFLOAT		m_fRate;
	LTBOOL		m_bSetDims;
	int			m_nStart;	// Percent
	LTFLOAT		m_fEnd;
	int			m_nLeft;
};

// "VList <v> <v> ...": the thread's point list
class ScriptTaskVList : public ScriptTask
{
public:
	ScriptTaskVList(ScriptThread* pThread, DHAIPath* pPath);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	ScriptThread*	m_pThread;
	DHAIPath*		m_pPath;
};

// "Label <name>"
class ScriptLabel : public ScriptTask
{
public:
	ScriptLabel(char* szLabel);
	virtual LTBOOL	Update(LTFLOAT fFrameTime) { return LTTRUE; }
	virtual LTBOOL	IsLabel() { return LTTRUE; }

	char		m_szLabel[0x20];
};

// "Goto (label=, count=, event=, region=|notregion=, demobuild, fullbuild, germanbuild)"
class ScriptTaskGoto : public ScriptTask
{
public:
	ScriptTaskGoto(ScriptThread* pThread, char* szArgs);
	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	Reset();
	virtual void	Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void	Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	char			m_szLabel[0x1e];
	char			m_szEvent[0x1e];
	int*			m_pEvent;	// 1 until Init finds it
	int				m_nCount;
	int				m_nTarget;
	int				m_nBuild;	// 1 demo, 2 full, 4 German
	LTBOOL			m_bInRegion;
	int				m_nRegion;	// -1 none, -2 the VList's
	ScriptThread*	m_pThread;
	int				m_nLeft;
};

// "OnEvent (goto=, event=)"
class ScriptOnEvent : public ScriptTask
{
public:
	ScriptOnEvent(ScriptThread* pThread, char* szArgs);
	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	Tick();
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	DHPropListBuilder	m_Props;
	int				m_nTarget;
	int*			m_pEvent;
	ScriptThread*	m_pThread;
};

// "OnRadius (cpos=, radius=, inside=, outside=, resetevents=, attached=, target=)"
class ScriptOnRadius : public ScriptTask
{
public:
	ScriptOnRadius(ScriptThread* pThread, char* szArgs);
	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	Tick();
	virtual void	Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void	Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	ScriptThread*		m_pThread;
	DHPropListBuilder	m_Props;
	LTVector		m_vPos;
	LTFLOAT			m_fRadiusSqr;
	LTBOOL			m_bResetEvents;
	int*			m_pInside;
	int*			m_pOutside;
	HOBJECT			m_hAttached;
	HOBJECT			m_hTarget;
};

// "OnCondition (goto=, cond=<senses>)": the thread's object's GameBase slot 6
class ScriptOnCondition : public ScriptTask
{
public:
	ScriptOnCondition(ScriptThread* pThread, HOBJECT* phObject, char* szArgs);
	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	Tick();
	virtual LTBOOL	IsSkippable() { return LTFALSE; }

	ScriptThread*	m_pThread;
	int				m_nTarget;
	HOBJECT*		m_phObject;
	DHPropListBuilder	m_Props;
	int				m_nSenses;
};

// The script manager.

class DHScriptMgr;
extern DHScriptMgr* g_pDHScriptMgr;



DHScriptMgr* g_pDHScriptMgr;
DHScriptMgr g_DHScriptMgr;

CScript* DHScriptMgr::GetScript(int i)
{
	CScript** ppScript = m_Scripts.GetItem(TLIT_FIRST);
	int n = 0;
	while (ppScript)
	{
		if (n == i) return *ppScript;
		ppScript = m_Scripts.GetItem(TLIT_NEXT);
		n++;
	}
	return LTNULL;
}

// Hands an event to every running script, and "event ..." or "autoevent
// ..." to the autorun script as "RunThread <rest>".
void DHScriptMgr::PostEvent(const char* szEvent)
{
	char szBuf[100];

	CScript** ppScript = m_Scripts.GetItem(TLIT_FIRST);
	while (ppScript)
	{
		CScript* pScript = *ppScript;
		if (pScript->m_bRunning)
		{
			pScript->TriggerMsg(LTNULL, szEvent);
		}
		ppScript = m_Scripts.GetItem(TLIT_NEXT);
	}

	if (m_pAutorun && (strstr(szEvent, "event") || strstr(szEvent, "autoevent")))
	{
		const char* pRest = strchr(szEvent, ' ') + 1;
		strcpy(szBuf, "RunThread ");
		strcat(szBuf, pRest);
		m_pAutorun->TriggerMsg(LTNULL, szBuf);
	}
}

// ----------------------------------------------------------------------- //
// CScript

BEGIN_CLASS(CScript)
	ADD_STRINGPROP_FLAG(ScriptFile, "invalid.txt", PF_DIMS | PF_LOCALDIMS | PF_FILENAME)
	ADD_BOOLPROP(AutoRun, LTFALSE)
END_CLASS_DEFAULT(CScript, GameBase, LTNULL, LTNULL)

// Cleared while a script saves or loads
LTBOOL g_bDHScriptIdle = LTTRUE;

// The game's objectives text
extern char g_szDHObjectives[256];

CScript::CScript() : GameBase(OT_NORMAL)
{
	m_pModel = LTNULL;
	m_szScriptFile[0] = 0;
	m_bAutoRun = LTFALSE;
	g_pDHScriptMgr->m_Scripts.AddTail(this);
}

CScript::~CScript()
{
	if (m_bRunning) Stop(LTFALSE);
	if (m_bLoaded) Unload();
	RemoveModel();

	DHScriptMgr* pMgr = g_pDHScriptMgr;
	pMgr->m_Scripts.Remove(this);
	if (pMgr->m_pAutorun == this) pMgr->m_pAutorun = LTNULL;
}

uint32 CScript::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			ReadProp((ObjectCreateStruct*)pData);
			return GameBase::EngineMessageFn(MID_PRECREATE, pData, fData);
		}

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME) Reset();
		}
		break;

		case MID_UPDATE:
		{
			try
			{
				LTFLOAT fFrameTime = g_pLTServer->GetFrameTime();
				Update(fFrameTime);
			}
			catch (...)
			{
				DH_IgnoreException();
			}
		}
		break;

		case MID_LINKBROKEN:
		{
			if (m_pModel && (HOBJECT)pData == m_pModel->m_hObject)
			{
				m_pModel = LTNULL;
			}
			else
			{
				ObjectDropped((HOBJECT)pData);
			}
		}
		break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

void CScript::SaveThreads(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteWord(m_Threads.GetCount());

	int nGuard = 0;
	for (int i = 0; i < m_Threads.m_nCount && nGuard++ <= 1000; i++)
	{
		ScriptThread* pThread = m_Threads.GetAt(i);
		hWrite->WriteWord(pThread->m_nId);
		pThread->Save(hWrite, dwSaveFlags);
	}
}

void CScript::LoadThreads(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	uint16 nWord;
	hRead->ReadWordFL(nWord);

	int nCount = nWord;
	int nGuard = 0;
	for (int i = 0; i < nCount && nGuard++ <= 1000; i++)
	{
		hRead->ReadWordFL(nWord);
		ScriptThread* pThread = FindThreadById(nWord);
		pThread->Load(hRead, dwLoadFlags);
	}
}

void CScript::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	g_bDHScriptIdle = LTFALSE;

	hWrite->WriteString(m_szScriptFile);
	hWrite->WriteByte(((m_bLoaded != 0) << 1) | (m_bRunning != 0));
	hWrite->WriteWord(m_nEvents);

	int nGuard = 0;
	int i;
	for (i = 0; i < m_nEvents && nGuard++ <= 1000; i++)
	{
		hWrite->WriteByte(m_aEventSet[i]);
	}

	nGuard = 0;
	for (i = 0; i < m_nEvents && nGuard++ <= 1000; i++)
	{
		hWrite->WriteString(m_aszEvents[i]);
	}

	hWrite->WriteDWord(m_nRunning);
	SaveThreads(hWrite, dwSaveFlags);

	HSTRING hStr = g_pLTServer->CreateString(g_szDHObjectives);
	hWrite->WriteHString(hStr);
	g_pLTServer->FreeString(hStr);

	g_bDHScriptIdle = LTTRUE;
}

void CScript::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	g_bDHScriptIdle = LTFALSE;
	m_bAutoRun = LTFALSE;

	hRead->ReadStringFL(m_szScriptFile, sizeof(m_szScriptFile));

	uint32 nFlags = hRead->ReadByte();
	if (nFlags & 2) Reset();
	m_bRunning = nFlags & 1;
	m_bLoaded = (nFlags >> 1) & 1;

	m_nEvents = hRead->ReadWord();

	int nGuard = 0;
	int i;
	for (i = 0; i < m_nEvents && nGuard++ <= 1000; i++)
	{
		m_aEventSet[i] = hRead->ReadByte();
	}

	nGuard = 0;
	for (i = 0; i < m_nEvents && nGuard++ <= 1000; i++)
	{
		hRead->ReadStringFL(m_aszEvents[i], 0x100);
	}

	m_nRunning = hRead->ReadDWord();
	LoadThreads(hRead, dwLoadFlags);

	HSTRING hStr = hRead->ReadHString();
	memset(g_szDHObjectives, 0, 0x100);
	strcpy(g_szDHObjectives, g_pLTServer->GetStringData(hStr));
	g_pLTServer->FreeString(hStr);

	g_bDHScriptIdle = LTTRUE;
}

void CScript::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData) SetPropSource(pStruct->m_UserData);

	GetPropString("ScriptFile", m_szScriptFile);
	DH_GetPropBool("AutoRun", &m_bAutoRun);

	if (strcmp(pStruct->m_Name, "autorun") == 0)
	{
		g_pDHScriptMgr->m_pAutorun = this;
	}

	if (pStruct->m_UserData) SetPropSource(0);
}

// "event <name> ON|OFF|1|0".
void CScript::SetEventCmd(ConParse* pParse)
{
	if (pParse->m_nArgs < 3) return;

	int* pEvent = FindEvent(pParse->m_Args[1], LTTRUE);
	if (stricmp(pParse->m_Args[2], "0") == 0 || stricmp(pParse->m_Args[2], "OFF") == 0)
	{
		*pEvent = 0;
	}
	else if (stricmp(pParse->m_Args[2], "1") == 0 || stricmp(pParse->m_Args[2], "ON") == 0)
	{
		*pEvent = 1;
	}
}

// The game server shell's cutscene skip: a running thread, by its id, runs
// its skippable tasks or skips them.
LTBOOL CScript::SetSkipping(int nThreadId, LTBOOL bSkip)
{
	ScriptThread* pThread = FindThreadById(nThreadId);
	if (!pThread || !pThread->m_bRunning) return LTFALSE;

	if (pThread->m_bSkip && !bSkip)
	{
		DH_AIStopAll();
	}
	pThread->m_bSkip = bSkip;
	return LTTRUE;
}

// Sets the event of the thread's name and starts the thread; whether the
// script has one.
LTBOOL CScript::DH_SetObject(HOBJECT hObj) { return LTTRUE; }
void CScript::DH_AddMarker(HOBJECT hObj) {}

LTBOOL CScript::RunThread(const char* szName)
{
	if (!m_bLoaded) return LTFALSE;

	int* pEvent = FindEvent(szName, LTFALSE);
	if (pEvent) *pEvent = 1;

	ScriptThread* pThread = FindThread(szName);
	if (!pThread) return LTFALSE;

	if (pThread->m_bRunning) return LTTRUE;

	LTBOOL bStarted;
	if (!pThread->Start())
	{
		bStarted = LTFALSE;
	}
	else
	{
		m_nRunning++;
		bStarted = LTTRUE;
	}

	if (!m_bRunning && bStarted)
	{
		m_bRunning = LTTRUE;
		g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
	}

	return LTTRUE;
}

// "runthread <name>".
void CScript::RunThreadCmd(ConParse* pParse)
{
	if (pParse->m_nArgs < 2 || !m_bLoaded) return;

	ScriptThread* pThread = FindThread(pParse->m_Args[1]);
	if (!pThread || pThread->m_bRunning) return;

	LTBOOL bStarted;
	if (!pThread->Start())
	{
		bStarted = LTFALSE;
	}
	else
	{
		m_nRunning++;
		bStarted = LTTRUE;
	}

	if (!m_bRunning && bStarted)
	{
		m_bRunning = LTTRUE;
		g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
	}
}

// "stopthread <name>".
void CScript::StopThreadCmd(ConParse* pParse)
{
	if (pParse->m_nArgs < 2 || !m_bLoaded) return;

	ScriptThread* pThread = FindThread(pParse->m_Args[1]);
	if (!pThread || !pThread->m_bRunning || !m_bRunning) return;

	m_nRunning--;
	pThread->Stop();
}

// "autosave [<name>]": message 0xb5 to every client, with the name.
void CScript::AutoSaveCmd(ConParse* pParse)
{
	HSTRING hStr = LTNULL;
	if (pParse->m_nArgs == 2)
	{
		hStr = g_pLTServer->CreateString(pParse->m_Args[1]);
	}

	HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xb5);
	g_pLTServer->WriteToMessageHString(hMsg, hStr);
	g_pLTServer->EndMessage2(hMsg, MESSAGE_NAGGLEFAST);

	if (hStr) g_pLTServer->FreeString(hStr);
}

void CScript::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (strlen(szMsg) < 1) return;

	ConParse parse;
	parse.Init((char*)szMsg);
	if (g_pLTServer->Common()->Parse(&parse) != LT_OK) return;

	char* szCmd = (char*)parse.m_Args[0];	// Jupiter's m_Args is const char*
	if (stricmp(szCmd, "load") == 0)
	{
		LoadScript();
	}
	else if (stricmp(szCmd, "run") == 0)
	{
		Run();
	}
	else if (stricmp(szCmd, "stop") == 0)
	{
		Stop(LTTRUE);
	}
	else if (stricmp(szCmd, "edit") == 0)
	{
		Edit();
	}
	else if (stricmp(szCmd, "runthread") == 0)
	{
		RunThreadCmd(&parse);
	}
	else if (stricmp(szCmd, "stopthread") == 0)
	{
		StopThreadCmd(&parse);
	}
	else if (stricmp(szCmd, "event") == 0)
	{
		SetEventCmd(&parse);
	}
	else if (stricmp(szCmd, "autoevent") == 0)
	{
		int* pEvent = FindEvent(parse.m_Args[1], LTFALSE);
		if (pEvent) *pEvent = 1;
	}
	else if (stricmp(szCmd, "autosave") == 0)
	{
		AutoSaveCmd(&parse);
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

// The game server shell's key binding: runs the thread named after a key.
void CScript::RunKeyThread(int nKey, uint32 dwUnused)
{
	char* szName = DH_GetKeyName(nKey);
	if (!m_bLoaded) return;

	ScriptThread* pThread = FindThread(szName);
	if (!pThread || pThread->m_bRunning) return;

	LTBOOL bStarted;
	if (!pThread->Start())
	{
		bStarted = LTFALSE;
	}
	else
	{
		m_nRunning++;
		bStarted = LTTRUE;
	}

	if (!m_bRunning && bStarted)
	{
		m_bRunning = LTTRUE;
		g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
	}
}

char* CScript::GetStatus()
{
	return m_szStatus;
}

HOBJECT CScript::GetModelObject()
{
	if (!m_pModel) return LTNULL;
	return m_pModel->m_hObject;
}

void CScript::Update(LTFLOAT fFrameTime)
{
	if (!m_bRunning) return;

	if (m_bJustLoaded)
	{
		m_bJustLoaded = LTFALSE;
		m_fRunTime = g_pLTServer->GetTime();
	}

	if (g_pLTServer->GetTime() - m_fRunTime > 10.0f && !g_dwDHMusicReset)
	{
		DH_ResetMusic();
	}


	if (!UpdateThreads(fFrameTime))
	{
		g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
	}
	else
	{
		Stop(LTFALSE);
	}
}

// Creates the folders of a path, and the file.
void CScript::MakeDirs(char* szPath)
{
	// A developer tool for the Windows tree, which has no use here
	(void)szPath;
}

// "edit": opens the script in Notepad from the developers' tree, making it
// first, and loads it again.
void CScript::Edit()
{
	// The editor is skipped, because the path is the developers' Windows tree
	LoadScript();
}

// The marker model the editor shows (script\script.ltb), attached here.
void CScript::CreateModel()
{
	if (m_pModel) return;

	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);

	g_pLTServer->GetObjectPos(m_hObject, &theStruct.m_Pos);

	char szProps[100];
	theStruct.m_Flags = 0x2001;
	strcpy(szProps, "MoveToFloor=1, ModelFile=\"script\\script.ltb\", SkinFile \"script\\script.dtx\"");

	DHPropListBuilder props(szProps);
	theStruct.m_UserData = (uint32)(uintptr_t)&props;

	m_pModel = (CSimpleModel*)g_pLTServer->CreateObject(g_pLTServer->GetClass("CSimpleModel"), &theStruct);
	m_pModel->DH_Attach(LTNULL, LTNULL, m_hObject, LTFALSE);
	g_pLTServer->CreateInterObjectLink(m_hObject, m_pModel->m_hObject);
}

void CScript::RemoveModel()
{
	if (m_pModel)
	{
		g_pLTServer->RemoveObject(m_pModel->m_hObject);
		m_pModel = LTNULL;
	}
}

// The editor's menu: four commands.
void CScript::WriteMenu(HMESSAGEWRITE hMsg)
{
	g_pLTServer->WriteToMessageByte(hMsg, 4);

	g_pLTServer->WriteToMessageByte(hMsg, 8);
	HSTRING hStr = g_pLTServer->CreateString("Run");
	g_pLTServer->WriteToMessageHString(hMsg, hStr);
	g_pLTServer->FreeString(hStr);

	g_pLTServer->WriteToMessageByte(hMsg, 8);
	hStr = g_pLTServer->CreateString("Stop");
	g_pLTServer->WriteToMessageHString(hMsg, hStr);
	g_pLTServer->FreeString(hStr);

	g_pLTServer->WriteToMessageByte(hMsg, 8);
	hStr = g_pLTServer->CreateString("Edit");
	g_pLTServer->WriteToMessageHString(hMsg, hStr);
	g_pLTServer->FreeString(hStr);

	g_pLTServer->WriteToMessageByte(hMsg, 8);
	hStr = g_pLTServer->CreateString("Load");
	g_pLTServer->WriteToMessageHString(hMsg, hStr);
	g_pLTServer->FreeString(hStr);
}

// "load": reads script\<ScriptFile> with script\autorun\common.txt after it,
// parses it and initializes its threads.
void CScript::LoadScript()
{
	DH_Trace("CScript::Load()");

	m_bJustLoaded = LTTRUE;
	if (m_bRunning) Stop(LTTRUE);
	if (m_bLoaded) Unload();
	m_bLoaded = LTFALSE;

	char szFile[_MAX_PATH];
	sprintf(szFile, "%s%s", "script\\", m_szScriptFile);

	ILTStream* pStream;
	g_pLTServer->OpenFile(szFile, &pStream);
	if (!pStream)
	{
		DH_ResetMusic();
		return;
	}

	uint32 nScriptLen = pStream->GetLen();
	uint32 nLen = nScriptLen;

	uint32 nCommonLen = 0;
	ILTStream* pCommon;
	g_pLTServer->OpenFile("script\\autorun\\common.txt", &pCommon);
	if (pCommon)
	{
		nCommonLen = pCommon->GetLen();
		nLen = nCommonLen + nScriptLen;
	}

	char* pBuf = (char*)malloc(nLen + 10);
	if (!pBuf)
	{
		pStream->Release();
		DH_ResetMusic();
		return;
	}

	if (pStream->Read(pBuf, nScriptLen) == LT_ERROR)
	{
		DH_ResetMusic();
		pStream->Release();
		return;
	}

	if (nCommonLen)
	{
		if (pCommon->Read(pBuf + nScriptLen, nCommonLen) == LT_ERROR)
		{
			DH_ResetMusic();
			pStream->Release();
			pCommon->Release();
			return;
		}
	}

	if (!Parse(pBuf, nLen))
	{
		DH_ResetMusic();
		free(pBuf);
		pStream->Release();
		return;
	}

	free(pBuf);
	pStream->Release();
	if (pCommon) pCommon->Release();

	m_bLoaded = LTTRUE;
	if (!InitThreads())
	{
		Unload();
		DH_ResetMusic();
		return;
	}

	m_nRunning = 0;
	m_bLoaded = LTTRUE;
	DH_Trace("CScript::Load() EOF");
}

// Sets the event of the difficulty's name.
void CScript::SetDifficultyEvent()
{
	char* aszModes[3];
	aszModes[0] = "easymode";
	aszModes[1] = "mediummode";
	aszModes[2] = "hardmode";

	char* szMode = aszModes[DH_GetDifficulty()];
	*FindEvent(szMode, LTTRUE) = 1;
}

// "run": starts the thread named "main".
void CScript::Run()
{
	if (!m_bLoaded || m_bRunning || !m_pMain) return;

	DH_InitRelations();
	SetDifficultyEvent();

	LTBOOL bStarted;
	ScriptThread* pMain = m_pMain;
	if (!pMain->StartIfStopped())
	{
		bStarted = LTFALSE;
	}
	else
	{
		m_nRunning++;
		bStarted = LTTRUE;
	}

	m_bRunning = bStarted;
	if (bStarted)
	{
		g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
	}
}

void CScript::Stop(LTBOOL bClearEvents)
{
	if (!m_bRunning) return;

	StopAll();
	if (bClearEvents) m_dw10e20 = 0;

	int nGuard = 0;
	for (int i = 0; i < m_nEvents && nGuard++ <= 1000; i++)
	{
		m_aEventSet[i] = 0;
	}

	m_bRunning = LTFALSE;
}

// An object is gone: every thread forgets it.
void CScript::ObjectDropped(HOBJECT hObj)
{
	int nGuard = 0;
	for (int i = 0; i < m_Threads.m_nCount && nGuard++ <= 1000; i++)
	{
		if (m_Threads.GetAt(i)->m_hObject == hObj)
		{
			m_Threads.GetAt(i)->m_hObject = LTNULL;
		}
	}

	if (g_pDHAINodeMgr->m_NodePath.m_hObj == hObj)
	{
		DH_SendOutlineObject(LTNULL);
	}
}

void CScript::Unload()
{
	DeleteThreads();
	m_bLoaded = LTFALSE;
	m_pMain = LTNULL;
	m_nEvents = 0;
	m_dw10e20 = 0;
}

void CScript::Reset()
{
	strcpy(m_szStatus, "no script loaded");
	m_bRunning = LTFALSE;
	m_bLoaded = LTFALSE;
	m_Threads.m_bOwner = 0;
	m_Threads.m_nCount = 0;
	m_pThread = LTNULL;
	m_pMain = LTNULL;
	m_nEvents = 0;
	m_dw10e20 = 0;

	if (g_pDHAIMarkers->m_bShow) CreateModel();
	LoadScript();
	if (m_bAutoRun) Run();
}

// The flag of a named event, made when bCreate and not found.
int* CScript::FindEvent(const char* szName, LTBOOL bCreate)
{
	int nGuard = 0;
	for (int i = 0; i < m_nEvents && nGuard++ <= 1000; i++)
	{
		if (stricmp(szName, m_aszEvents[i]) == 0) return &m_aEventSet[i];
	}

	if (bCreate && m_nEvents < 0x100)
	{
		strcpy(m_aszEvents[m_nEvents], szName);
		m_aEventSet[m_nEvents] = 0;
		return &m_aEventSet[m_nEvents++];
	}

	return LTNULL;
}

ScriptThread* CScript::FindThread(const char* szName)
{
	int nGuard = 0;
	for (int i = 0; i < m_Threads.m_nCount && nGuard++ <= 1000; i++)
	{
		if (stricmp(m_Threads.GetAt(i)->m_szName, szName) == 0) return m_Threads.GetAt(i);
	}
	return LTNULL;
}

ScriptThread* CScript::FindThreadById(int nId)
{
	int nGuard = 0;
	int nCount = m_Threads.m_nCount;
	for (int i = 0; i < nCount && nGuard++ <= 1000; i++)
	{
		if (m_Threads.GetAt(i)->m_nId == nId) return m_Threads.GetAt(i);
	}
	return LTNULL;
}

LTBOOL CScript::InitThreads()
{
	int nGuard = 0;
	for (int i = 0; i < m_Threads.m_nCount && nGuard++ <= 1000; i++)
	{
		if (!(*m_Threads.GetPtr(i))->Init(this)) return LTFALSE;
	}
	return LTTRUE;
}

// Whether every thread has finished.
LTBOOL CScript::UpdateThreads(LTFLOAT fFrameTime)
{
	int nGuard = 0;
	for (int i = 0; i < m_Threads.m_nCount && nGuard++ <= 1000; i++)
	{
		if (m_Threads.GetAt(i)->m_bRunning && m_Threads.GetAt(i)->Update(fFrameTime))
		{
			ScriptThread* pThread = m_Threads.GetAt(i);
			if (pThread->m_bRunning)
			{
				m_nRunning--;
				pThread->Stop();
			}
		}
	}
	return m_nRunning == 0;
}

LTBOOL CScript::StopThread(ScriptThread* pThread)
{
	if (!pThread->m_bRunning) return LTFALSE;

	m_nRunning--;
	return pThread->Stop();
}

LTBOOL CScript::StopAll()
{
	int nGuard = 0;
	for (int i = 0; i < m_Threads.m_nCount && nGuard++ <= 1000; i++)
	{
		if (m_Threads.GetAt(i)->m_bRunning)
		{
			ScriptThread* pThread = m_Threads.GetAt(i);
			if (pThread->m_bRunning)
			{
				m_nRunning--;
				pThread->Stop();
			}
		}
	}

	m_nRunning = 0;
	return LTTRUE;
}

LTBOOL CScript::DeleteThreads()
{
	int nGuard = 0;
	for (int i = 0; i < m_Threads.m_nCount && nGuard++ <= 1000; i++)
	{
		delete m_Threads.GetAt(i);
	}

	m_Threads.DeleteAll();
	return LTTRUE;
}

// ----------------------------------------------------------------------- //
// ScriptThread

ScriptThread::ScriptThread(char* szName)
{
	strcpy(m_szName, szName);
	m_Tasks.Init(1);
	m_Watches.Init(0);
	m_nPathLine = -1;
	m_pCur = LTNULL;
	m_hObject = LTNULL;
	m_pPath = LTNULL;
	m_bRunning = LTFALSE;
	m_bSkip = LTFALSE;
}

ScriptThread::~ScriptThread()
{
	m_Tasks.DeleteAll();
	m_Watches.DeleteAll();
}

void ScriptThread::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteObject(m_hObject);
	hWrite->WriteByte(((m_bJump != 0) << 1) | (m_bRunning != 0));
	hWrite->WriteWord(m_nIndex);
	hWrite->WriteWord(m_nPathLine);

	int nGuard = 0;
	int i;
	for (i = 0; i < m_Tasks.m_nCount && nGuard++ <= 1000; i++)
	{
		m_Tasks.GetAt(i)->Save(hWrite, dwSaveFlags);
	}

	hWrite->WriteWord(m_Watches.GetCount());
	nGuard = 0;
	for (i = 0; i < m_Watches.m_nCount && nGuard++ <= 1000; i++)
	{
		hWrite->WriteWord(m_Watches.GetAt(i)->m_nLine);
	}
}

ScriptTask* ScriptThread::GetTaskByLine(int nLine)
{
	int nGuard = 0;
	int nCount = m_Tasks.m_nCount;
	for (int i = 0; i < nCount && nGuard++ <= 1000; i++)
	{
		if (m_Tasks.GetAt(i)->m_nLine == nLine) return m_Tasks.GetAt(i);
	}
	return LTNULL;
}

void ScriptThread::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	hRead->ReadObjectFL(m_hObject);

	uint32 nFlags = hRead->ReadByte();
	m_bRunning = nFlags & 1;
	m_bJump = nFlags & 2;

	m_nIndex = (int16)hRead->ReadWord();
	m_nPathLine = (int16)hRead->ReadWord();

	int nGuard = 0;
	int i;
	for (i = 0; i < m_Tasks.m_nCount && nGuard++ <= 1000; i++)
	{
		m_Tasks.GetAt(i)->Load(hRead, dwLoadFlags);
	}

	int nWatches = hRead->ReadWord();
	nGuard = 0;
	for (i = 0; i < nWatches && nGuard++ <= 1000; i++)
	{
		m_Watches.Add(GetTaskByLine(hRead->ReadWord()));
	}

	if (m_bRunning)
	{
		m_pCur = m_Tasks.GetAt(m_nIndex);
	}
	else
	{
		m_pCur = LTNULL;
	}

	ScriptTask* pTask = GetTaskByLine(m_nPathLine);
	m_pPath = pTask ? ((ScriptTaskVList*)pTask)->m_pPath : LTNULL;
}

DHAIPath* ScriptThread::GetPath()
{
	return m_pPath;
}

LTBOOL ScriptThread::Init(CScript* pScript)
{
	int nGuard = 0;
	for (int i = 0; i < m_Tasks.m_nCount && nGuard++ <= 1000; i++)
	{
		if (!m_Tasks.GetAt(i)->Init(pScript)) return LTFALSE;
	}
	return LTTRUE;
}

int ScriptThread::FindLabel(const char* szLabel)
{
	int nGuard = 0;
	int nCount = m_Tasks.m_nCount;
	for (int i = 0; i < nCount && nGuard++ <= 1000; i++)
	{
		ScriptTask** ppTask = m_Tasks.GetPtr(i);
		if (ppTask)
		{
			ScriptTask* pTask = *ppTask;
			if (pTask->IsLabel() && stricmp(((ScriptLabel*)pTask)->m_szLabel, szLabel) == 0) return i;
		}
	}
	return -1;
}

LTBOOL ScriptThread::RemoveWatch(ScriptTask* pTask)
{
	int nGuard = 0;
	int nCount = m_Watches.m_nCount;
	for (int i = 0; i < nCount && nGuard++ <= 1000; i++)
	{
		if (pTask == m_Watches.GetAt(i))
		{
			m_Watches.Remove(pTask);
			break;
		}
	}
	return LTTRUE;
}

LTBOOL ScriptThread::ClearWatches()
{
	m_Watches.DeleteAll();
	return LTTRUE;
}

LTBOOL ScriptThread::AddWatch(ScriptTask* pTask)
{
	int nGuard = 0;
	int nCount = m_Watches.m_nCount;
	for (int i = 0; i < nCount && nGuard++ <= 1000; i++)
	{
		if (m_Watches.GetAt(i) == pTask) return LTTRUE;
	}

	m_Watches.Add(pTask);
	return LTTRUE;
}

LTBOOL ScriptThread::Jump(int nIndex)
{
	m_nIndex = nIndex;
	m_bJump = LTTRUE;
	return LTTRUE;
}

LTBOOL ScriptThread::TickWatches()
{
	int nGuard = 0;
	for (int i = 0; i < m_Watches.m_nCount && nGuard++ <= 1000; i++)
	{
		m_Watches.GetAt(i)->Tick();
	}
	return LTTRUE;
}

// Runs tasks until one is not done: up to 10 a frame, or 100 while
// skipping, where a skippable task is passed over unrun. Whether the
// thread has finished.

LTBOOL ScriptThread::Update(LTFLOAT fFrameTime)
{
	if (!m_pCur)
	{
		DH_BREAK();
		return LTTRUE;
	}

	TickWatches();

	LTBOOL bSkipped = LTFALSE;
	for (int n = 0; n < (m_bSkip ? 100 : 10); n++)
	{
		if (m_bSkip) bSkipped = m_pCur->IsSkippable();

		if (!bSkipped)
		{
			LTBOOL bDone = m_pCur->Update(fFrameTime) | m_bJump;
			if (!bDone) return bDone;
		}

		m_pCur->End();
		if (m_bJump) m_bJump = LTFALSE;
		m_nIndex++;

		if (m_nIndex >= m_Tasks.m_nCount)
		{
			m_pCur = LTNULL;
			m_bSkip = LTFALSE;
			return LTTRUE;
		}

		m_pCur = m_Tasks.GetAt(m_nIndex);
		if (m_bSkip) bSkipped = m_pCur->IsSkippable();
		LTBOOL bStarted = LTTRUE;
		if (!bSkipped) bStarted = m_pCur->Start();
		if (!bStarted) return LTTRUE;
	}

	return LTFALSE;
}

LTBOOL ScriptThread::Reset()
{
	m_Watches.DeleteAll();

	int nGuard = 0;
	for (int i = 0; i < m_Tasks.m_nCount && nGuard++ <= 1000; i++)
	{
		if (!m_Tasks.GetAt(i)->Reset()) return LTFALSE;
	}

	m_bJump = LTFALSE;
	return LTTRUE;
}

LTBOOL ScriptThread::Start()
{
	Reset();
	m_nIndex = 0;
	m_pCur = m_Tasks.GetAt(0);
	if (!m_pCur) return LTFALSE;
	if (!m_pCur->Start()) return LTFALSE;
	return m_bRunning = LTTRUE;
}

LTBOOL ScriptThread::Stop()
{
	if (m_pCur) m_pCur->End();
	m_bRunning = LTFALSE;
	return LTTRUE;
}

// ----------------------------------------------------------------------- //
// The parser. Each Parse* makes one task and adds it to the thread being
// parsed; Parse itself reads the text a line at a time.

LTBOOL CScript::Parse(char* pText, int nLen)
{
	char szLine[10000];
	ScriptTask* apTasks[1000];
	char szWord[0x100];

	char* pPos = pText;
	int nLine = 1;
	LTBOOL bOK = LTTRUE;

	m_nParseState = 0;
	m_ppTasks = apTasks;

	for (;;)
	{
		if (!DH_ReadLine(&pPos, szLine, &nLen, &nLine) && nLen > 0)
		{
			char* pEnd = strchr(pPos, '\n');
			if (pEnd)
			{
				*pEnd = 0;
			}
			else
			{
				pPos[100] = 0;
			}
			return LTFALSE;
		}

		if (strlen(szLine) && DH_ReadWord(szLine, szWord, &pText) && nLen > 0)
		{
			m_nLine = nLine;
			m_pLine = szLine;

			if (m_nParseState == 0)
			{
				if (stricmp(szWord, "Script") == 0)
				{
					if (!DH_ReadQuoted(pText, m_szStatus, 0xff)) return LTFALSE;
					bOK = LTTRUE;
					goto next;
				}
				else if (stricmp(szWord, "Thread") == 0)
				{
					bOK = ParseThread(pText);
				}
				else if (stricmp(szWord, "{") != 0 || !m_pThread)
				{
					return LTFALSE;
				}
				else
				{
					m_nTasks = 0;
					m_nParseState = 1;
					bOK = LTTRUE;
				}
			}
			else if (m_nParseState == 1)
			{
				if (stricmp(szWord, "}") == 0) bOK = EndThread();
				else if (stricmp(szWord, "StartThread") == 0) bOK = ParseStartThread(pText);
				else if (stricmp(szWord, "StopThread") == 0) bOK = ParseStopThread(pText);
				else if (stricmp(szWord, "Object") == 0) bOK = ParseObject(pText);
				else if (stricmp(szWord, "Wait") == 0) bOK = ParseWait(pText);
				else if (stricmp(szWord, "Event") == 0) bOK = ParseEvent(pText);
				else if (stricmp(szWord, "WaitEvent") == 0) bOK = ParseWaitEvent(pText);
				else if (stricmp(szWord, "ObjectDelete") == 0) bOK = ParseObjectDelete(pText);
				else if (stricmp(szWord, "ObjectLeave") == 0) bOK = ParseObjectLeave(pText);
				else if (stricmp(szWord, "Spawn") == 0) bOK = ParseSpawn(pText);
				else if (stricmp(szWord, "Msg") == 0) bOK = ParseMsg(pText);
				else if (stricmp(szWord, "Param") == 0) bOK = ParseParam(pText);
				else if (stricmp(szWord, "VList") == 0) bOK = ParseVList(pText);
				else if (stricmp(szWord, "Anim") == 0) bOK = ParseAnim(pText);
				else if (stricmp(szWord, "AnimEx") == 0) bOK = ParseAnimEx(pText);
				else if (stricmp(szWord, "AI") == 0) bOK = ParseAI(pText);
				else if (stricmp(szWord, "Label") == 0) bOK = ParseLabel(pText);
				else if (stricmp(szWord, "Goto") == 0) bOK = ParseGoto(pText);
				else if (stricmp(szWord, "OnEvent") == 0) bOK = ParseOnEvent(pText);
				else if (stricmp(szWord, "OnCondition") == 0) bOK = ParseOnCondition(pText);
				else if (stricmp(szWord, "OnRadius") == 0) bOK = ParseOnRadius(pText);
				else
				{
					bOK = ParseCommand(szWord, pText);
					if (!bOK) return LTFALSE;
				}
			}

			if (!bOK) return LTFALSE;
		}

next:
		nLine++;
		if (nLen <= 0) break;
	}

	if (m_nParseState == 1) EndThread();
	return LTTRUE;
}

// "Thread <name>".
LTBOOL CScript::ParseThread(char* pArgs)
{
	char szName[0x100];
	if (!DH_ReadWord(pArgs, szName, &pArgs)) return LTFALSE;

	m_pThread = new ScriptThread(szName);
	m_pThread->m_pScript = this;
	m_pThread->m_nId = m_nLine;
	if (!m_pThread) return LTFALSE;

	if (stricmp(szName, "main") == 0) m_pMain = m_pThread;
	m_nTasks = 0;
	m_Threads.Add(m_pThread);
	return LTTRUE;
}

// "}": the thread's tasks are the ones parsed after its "{".
LTBOOL CScript::EndThread()
{
	m_pThread->m_Tasks.CopyFrom(m_ppTasks, m_nTasks);
	m_nTasks = 0;
	m_nParseState = 0;
	return LTTRUE;
}

LTBOOL CScript::ParseStartThread(char* pArgs)
{
	char szThreads[0x100];
	if (DH_FirstChar(pArgs) == '(')
	{
		if (!DH_ReadBracketed(pArgs, szThreads, '(', ')', 0xff, LTNULL)) return LTFALSE;
	}
	else
	{
		strcpy(szThreads, pArgs);
	}

	ScriptTask* pTask = new ScriptTaskStartThread(szThreads);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseStopThread(char* pArgs)
{
	char szThreads[0x100];
	if (DH_FirstChar(pArgs) == '(')
	{
		if (!DH_ReadBracketed(pArgs, szThreads, '(', ')', 0xff, LTNULL)) return LTFALSE;
	}
	else
	{
		strcpy(szThreads, pArgs);
	}

	ScriptTask* pTask = new ScriptTaskStopThread(szThreads);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseObject(char* pArgs)
{
	char szObject[0x100];
	if (!DH_ReadQuoted(pArgs, szObject, 0xff)) return LTFALSE;

	ScriptTask* pTask = new ScriptTaskFindObject(&m_pThread->m_hObject, szObject);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseWait(char* pArgs)
{
	if (!DH_ReadFloat(pArgs, (LTFLOAT*)&pArgs)) return LTFALSE;

	ScriptTask* pTask = new ScriptTaskWait(*(LTFLOAT*)&pArgs);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseEvent(char* pArgs)
{
	char szEvent[0x100];
	if (!DH_ReadQuoted(pArgs, szEvent, 0xff)) return LTFALSE;

	ScriptTask* pTask = new ScriptTaskEvent(szEvent);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseWaitEvent(char* pArgs)
{
	char szEvent[0x100];
	if (!DH_ReadQuoted(pArgs, szEvent, 0xff)) return LTFALSE;

	ScriptTask* pTask = new ScriptTaskWaitEvent(szEvent);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseObjectDelete(char* pArgs)
{
	ScriptTask* pTask = new ScriptTaskObjectDelete(&m_pThread->m_hObject);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseObjectLeave(char* pArgs)
{
	ScriptTask* pTask = new ScriptTaskObjectLeave(&m_pThread->m_hObject);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseParam(char* pArgs)
{
	char szProps[10000];
	if (!DH_ReadBracketed(pArgs, szProps, '(', ')', 9999, LTNULL)) return LTFALSE;

	ScriptTask* pTask = new ScriptTaskParam(&m_pThread->m_hObject, szProps);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseSpawn(char* pArgs)
{
	char szProps[10000];
	if (!DH_ReadBracketed(pArgs, szProps, '(', ')', 9999, LTNULL)) return LTFALSE;

	ScriptTask* pTask = new ScriptTaskSpawnObject(m_pThread, &m_pThread->m_hObject, szProps);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseMsg(char* pArgs)
{
	char szMsgs[0x100];
	if (!DH_ReadBracketed(pArgs, szMsgs, '(', ')', 0xff, LTNULL)) return LTFALSE;

	ScriptTask* pTask = new ScriptTaskTrigger(&m_pThread->m_hObject, szMsgs);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

// "AI (...)": the AI unit's task; its line is numbered past 10000.
LTBOOL CScript::ParseAI(char* pArgs)
{
	char szArgs[0x100];
	if (!DH_ReadBracketed(pArgs, szArgs, '(', ')', 0xff, LTNULL)) return LTFALSE;

	ScriptTask* pTask = new ScriptTaskAI(&m_pThread->m_hObject, m_pThread, szArgs);
	if (!pTask) return LTFALSE;

	int nLine = m_nLine;
	strncpy(pTask->m_szLine, m_pLine, 0xff);
	pTask->m_pScript = this;
	pTask->m_nLine = nLine + 10000;
	m_ppTasks[m_nTasks++] = pTask;
	return LTTRUE;
}

LTBOOL CScript::ParseVList(char* pArgs)
{
	DHAIPath* pPath = new DHAIPath;
	pPath->Clear();

	char szVector[0x100];
	while (DH_ReadBracketed(pArgs, szVector, '<', '>', 0xff, &pArgs))
	{
		LTVector vPoint;
		DH_ReadVector(szVector, &vPoint);
		pPath->AddPoint(&vPoint);
	}

	ScriptTask* pTask = new ScriptTaskVList(m_pThread, pPath);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseAnim(char* pArgs)
{
	char szAnim[0x100];
	if (!DH_ReadQuoted(pArgs, szAnim, 0xff)) return LTFALSE;

	ScriptTask* pTask = new ScriptTaskAnim(&m_pThread->m_hObject, szAnim, LTFALSE);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseAnimEx(char* pArgs)
{
	char szArgs[0x100];
	if (!DH_ReadBracketed(pArgs, szArgs, '(', ')', 0xff, LTNULL)) return LTFALSE;

	DHPropListBuilder props;
	props.Parse(szArgs);

	ScriptTask* pTask = new ScriptTaskAnim(&m_pThread->m_hObject, DH_PROPS(props));
	if (!pTask) return LTFALSE;

	char* szLine = m_pLine;
	int nLine = m_nLine;
	strncpy(pTask->m_szLine, szLine, 0xff);
	pTask->m_nLine = nLine;
	pTask->m_pScript = this;
	m_ppTasks[m_nTasks++] = pTask;
	return LTTRUE;
}

LTBOOL CScript::ParseLabel(char* pArgs)
{
	char szLabel[0x100];
	if (!DH_ReadWord(pArgs, szLabel, &pArgs)) return LTFALSE;

	ScriptTask* pTask = new ScriptLabel(szLabel);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseGoto(char* pArgs)
{
	char szArgs[0x100];
	if (!DH_ReadBracketed(pArgs, szArgs, '(', ')', 0xff, LTNULL)) return LTFALSE;

	ScriptTask* pTask = new ScriptTaskGoto(m_pThread, szArgs);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseOnEvent(char* pArgs)
{
	char szArgs[0x100];
	if (!DH_ReadBracketed(pArgs, szArgs, '(', ')', 0xff, LTNULL)) return LTFALSE;

	ScriptTask* pTask = new ScriptOnEvent(m_pThread, szArgs);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseOnCondition(char* pArgs)
{
	char szArgs[0x100];
	if (!DH_ReadBracketed(pArgs, szArgs, '(', ')', 0xff, LTNULL)) return LTFALSE;

	ScriptTask* pTask = new ScriptOnCondition(m_pThread, &m_pThread->m_hObject, szArgs);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

LTBOOL CScript::ParseOnRadius(char* pArgs)
{
	char szArgs[0x100];
	if (!DH_ReadBracketed(pArgs, szArgs, '(', ')', 0xff, LTNULL)) return LTFALSE;

	ScriptTask* pTask = new ScriptOnRadius(m_pThread, szArgs);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return LTTRUE;
}

// Any other keyword: a command task (unit C's), which says whether it knew
// the command.
LTBOOL CScript::ParseCommand(char* szCmd, char* pArgs)
{
	char szArgs[0x400];
	if (DH_FirstChar(pArgs) == '(')
	{
		if (!DH_ReadBracketed(pArgs, szArgs, '(', ')', 0x3ff, LTNULL)) return LTFALSE;
	}
	else if (pArgs)
	{
		strncpy(szArgs, pArgs, 0x3ff);
	}
	else
	{
		szArgs[0] = 0;
	}

	ScriptTaskCon* pTask = new ScriptTaskCon(m_pThread, szCmd, szArgs);
	if (!pTask) return LTFALSE;

	AddTask(pTask, m_nLine);
	return pTask->m_nCmd != 0;
}

// ----------------------------------------------------------------------- //
// The task base

ScriptTask::ScriptTask()
{
	strcpy(m_szName, "UnnammedTask");
}

// ----------------------------------------------------------------------- //
// The tasks

ScriptTaskWait::ScriptTaskWait(LTFLOAT fDelay)
{
	strcpy(m_szName, "Wait");
	m_fDelay = fDelay;
}

LTBOOL ScriptTaskWait::Update(LTFLOAT fFrameTime)
{
	if (g_pLTServer->GetTime() < m_fEnd) return LTFALSE;
	return LTTRUE;
}

LTBOOL ScriptTaskWait::Start()
{
	m_fEnd = g_pLTServer->GetTime() + m_fDelay;
	return LTTRUE;
}

void ScriptTaskWait::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteFloat(m_fEnd - g_pLTServer->GetTime());
}

void ScriptTaskWait::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	hRead->ReadFloatFL(m_fEnd);
	m_fEnd += g_pLTServer->GetTime();
}

ScriptTaskStartThread::ScriptTaskStartThread(char* szThreads)
{
	strcpy(m_szName, "StartThread");
	strcpy(m_szThreads, szThreads);
}

LTBOOL ScriptTaskStartThread::Update(LTFLOAT fFrameTime)
{
	int nGuard = 0;
	for (int i = 0; i < m_nThreads && nGuard++ <= 1000; i++)
	{
		ScriptThread* pThread = m_apThreads[i];
		CScript* pScript = m_pOwner;
		if (!pThread->m_bRunning && pThread->Start())
		{
			pScript->m_nRunning++;
		}
	}
	return LTTRUE;
}

// Splits the list at commas and finds each thread.
LTBOOL ScriptTaskStartThread::Init(CScript* pScript)
{
	m_nThreads = 0;
	m_pOwner = pScript;

	char* p = m_szThreads;
	for (;;)
	{
		char* pComma = strchr(p, ',');
		if (pComma) *pComma = 0;

		while (isspace(*p)) p++;

		char* pEnd = pComma ? pComma - 1 : p + strlen(p) - 1;
		while (isspace(*pEnd)) pEnd--;
		pEnd[1] = 0;

		m_apThreads[m_nThreads] = pScript->FindThread(p);
		if (!m_apThreads[m_nThreads]) return LTFALSE;
		m_nThreads++;

		if (!pComma) return LTTRUE;
		p = pComma + 1;
	}
}

ScriptTaskStopThread::ScriptTaskStopThread(char* szThreads)
{
	strcpy(m_szName, "StopThread");
	strcpy(m_szThreads, szThreads);
}

LTBOOL ScriptTaskStopThread::Update(LTFLOAT fFrameTime)
{
	int nGuard = 0;
	for (int i = 0; i < m_nThreads && nGuard++ <= 1000; i++)
	{
		ScriptThread* pThread = m_apThreads[i];
		CScript* pScript = m_pOwner;
		if (pThread->m_bRunning)
		{
			pScript->m_nRunning--;
			pThread->Stop();
		}
	}
	return LTTRUE;
}

LTBOOL ScriptTaskStopThread::Init(CScript* pScript)
{
	m_nThreads = 0;
	m_pOwner = pScript;

	char* p = m_szThreads;
	for (;;)
	{
		char* pComma = strchr(p, ',');
		if (pComma) *pComma = 0;

		while (isspace(*p)) p++;

		char* pEnd = pComma ? pComma - 1 : p + strlen(p) - 1;
		while (isspace(*pEnd)) pEnd--;
		pEnd[1] = 0;

		m_apThreads[m_nThreads] = pScript->FindThread(p);
		if (!m_apThreads[m_nThreads]) return LTFALSE;
		m_nThreads++;

		if (!pComma) return LTTRUE;
		p = pComma + 1;
	}
}

ScriptTaskFindObject::ScriptTaskFindObject(HOBJECT* phObject, char* szObject)
{
	strcpy(m_szName, "FindObject");
	m_phObject = phObject;
	strcpy(m_szObject, szObject);
}

LTBOOL ScriptTaskFindObject::Update(LTFLOAT fFrameTime)
{
	HOBJECT hObj;
	if (FindNamedObject(m_szObject, hObj, LTTRUE) != LT_OK)
	{
		*m_phObject = LTNULL;
	}
	else
	{
		*m_phObject = hObj;
	}
	return LTTRUE;
}

ScriptTaskEvent::ScriptTaskEvent(char* szEvent)
{
	strcpy(m_szName, "Event");
	strcpy(m_szEvent, szEvent);
	m_pEvent = LTNULL;
}

LTBOOL ScriptTaskEvent::Init(CScript* pScript)
{
	if (!m_pEvent) m_pEvent = pScript->FindEvent(m_szEvent, LTTRUE);
	return m_pEvent != LTNULL;
}

LTBOOL ScriptTaskEvent::Update(LTFLOAT fFrameTime)
{
	*m_pEvent = 1;
	return LTTRUE;
}

ScriptTaskWaitEvent::ScriptTaskWaitEvent(char* szEvent)
{
	strcpy(m_szName, "WaitEvent");
	strcpy(m_szEvent, szEvent);
	m_pEvent = LTNULL;
}

// The same as ScriptTaskEvent::Init
LTBOOL ScriptTaskWaitEvent::Init(CScript* pScript)
{
	if (!m_pEvent) m_pEvent = pScript->FindEvent(m_szEvent, LTTRUE);
	return m_pEvent != LTNULL;
}

LTBOOL ScriptTaskWaitEvent::Update(LTFLOAT fFrameTime)
{
	return *m_pEvent;
}

ScriptTaskObjectLeave::ScriptTaskObjectLeave(HOBJECT* phObject)
{
	strcpy(m_szName, "ObjectLeave");
	m_phObject = phObject;
}

LTBOOL ScriptTaskObjectLeave::Update(LTFLOAT fFrameTime)
{
	if (!*m_phObject) return LTTRUE;
	m_pScript->ObjectDropped(*m_phObject);
	*m_phObject = LTNULL;
	return LTTRUE;
}

ScriptTaskObjectDelete::ScriptTaskObjectDelete(HOBJECT* phObject)
{
	strcpy(m_szName, "ObjectDelete");
	m_phObject = phObject;
}

LTBOOL ScriptTaskObjectDelete::Update(LTFLOAT fFrameTime)
{
	if (*m_phObject)
	{
		if (IsAI(*m_phObject))
		{
			DH_AIKillRemove(*m_phObject);
		}
		else
		{
			g_pLTServer->RemoveObject(*m_phObject);
		}

		m_pScript->ObjectDropped(*m_phObject);
		*m_phObject = LTNULL;
	}
	return LTTRUE;
}

ScriptTaskParam::ScriptTaskParam(HOBJECT* phObject, char* szProps)
{
	strcpy(m_szName, "ScriptTaskParam");
	m_Props.Parse(szProps);
	m_phObject = phObject;
}

LTBOOL ScriptTaskParam::Update(LTFLOAT fFrameTime)
{
	if (m_phObject && *m_phObject && IsGameBase(*m_phObject))
	{
		((GameBase*)g_pLTServer->HandleToObject(*m_phObject))->DH_SetProps(DH_PROPS(m_Props));
	}
	return LTTRUE;
}

ScriptTaskSpawnObject::ScriptTaskSpawnObject(ScriptThread* pThread, HOBJECT* phObject, char* szProps)
{
	strcpy(m_szName, "SpawnObject");
	m_Props.Parse(szProps);
	m_phObject = phObject;
	m_pThread = pThread;
}

LTBOOL ScriptTaskSpawnObject::Init(CScript* pScript)
{
	m_nPosMode = 0;

	DHPropItem* pItem = DH_PROPS(m_Props)->Find("cclass");
	if (!pItem) return LTFALSE;
	m_hClass = DH_GetClass((char*)pItem->GetString());
	if (!m_hClass) return LTFALSE;

	m_Struct.Clear();
	m_Struct.m_UserData = (uint32)(uintptr_t)&m_Props;

	pItem = DH_PROPS(m_Props)->Find("cname");
	if (pItem) strcpy(m_Struct.m_Name, pItem->GetString());

	pItem = DH_PROPS(m_Props)->Find("cpos");
	if (pItem)
	{
		if (pItem->m_eType == 1)
		{
			m_Struct.m_Pos = pItem->m_vVec;
			m_nPosMode = 0;
		}
		else if (stricmp(pItem->GetString(), "vlistrand") == 0)
		{
			m_nPosMode = 1;
		}
		else if (stricmp(pItem->GetString(), "vlistfarthest") == 0)
		{
			m_nPosMode = 2;
		}
	}

	pItem = DH_PROPS(m_Props)->Find("ceuler");
	if (pItem)
	{
		// At the precision of retail's x87
		g_pLTServer->SetupEuler(&m_Struct.m_Rotation,
			DH_PortDegToRad(pItem->m_vVec.x),
			DH_PortDegToRad(pItem->m_vVec.y),
			DH_PortDegToRad(pItem->m_vVec.z));
	}

	pItem = DH_PROPS(m_Props)->Find("cscale");
	if (pItem) m_Struct.m_Scale = pItem->m_vVec;

	return LTTRUE;
}

LTBOOL ScriptTaskSpawnObject::Update(LTFLOAT fFrameTime)
{
	if (m_nPosMode == 1)
	{
		DHAIPathPoint* pPoints = m_pThread->m_pPath->m_aPoints;
		int i = GetRandom(0, m_pThread->m_pPath->m_nCount - 1);
		m_Struct.m_Pos = pPoints[i].m_vPos;
	}
	else if (m_nPosMode == 2)
	{
		DHAIPath* pPath = m_pThread->m_pPath;
		DHAIPathPoint* pPoints = pPath->m_aPoints;

		LTVector vPlayer;
		g_pLTServer->GetObjectPos(g_hDHPlayerObject, &vPlayer);

		int nBest = -1;
		LTFLOAT fBest = -1.0f;
		int nGuard = 0;
		for (int i = 0; i < pPath->m_nCount && nGuard++ <= 1000; i++)
		{
			LTFLOAT fDist = pPoints[i].m_vPos.DistSqr(vPlayer);
			if (fDist > fBest)
			{
				fBest = fDist;
				nBest = i;
			}
		}

		if (nBest == -1)
		{
			m_Struct.m_Pos.Init(0.0f, 0.0f, 0.0f);
		}
		else
		{
			m_Struct.m_Pos = pPoints[nBest].m_vPos;
		}
	}

	BaseClass* pObj = (BaseClass*)g_pLTServer->CreateObject(m_hClass, &m_Struct);	// Jupiter answers ILTBaseClass*
	if (pObj)
	{
		*m_phObject = g_pLTServer->ObjectToHandle(pObj);
	}
	return LTTRUE;
}

ScriptTaskTrigger::ScriptTaskTrigger(HOBJECT* phObject, char* szMsgs)
{
	strcpy(m_szName, "Trigger");
	strcpy(m_szMsgs, szMsgs);
	m_phObject = phObject;
}

LTBOOL ScriptTaskTrigger::Init(CScript* pScript)
{
	int nMsgs = 0;
	HSTRING* phMsg = m_ahMsgs;
	char* p = m_szMsgs;

	for (;;)
	{
		char* pComma = strchr(p, ',');
		if (pComma) *pComma = 0;

		while (isspace(*p)) p++;

		char* pEnd = pComma ? pComma - 1 : p + strlen(p) - 1;
		while (isspace(*pEnd)) pEnd--;
		pEnd[1] = 0;

		if (nMsgs >= 10) return LTFALSE;
		*phMsg = g_pLTServer->CreateString(p);
		if (!*phMsg) return LTFALSE;
		nMsgs++;
		phMsg++;

		if (!pComma) break;
		p = pComma + 1;
	}

	m_nMsgs = nMsgs;
	return LTTRUE;
}

LTBOOL ScriptTaskTrigger::Update(LTFLOAT fFrameTime)
{
	if (!*m_phObject) return LTTRUE;

	int nGuard = 0;
	for (int i = 0; i < m_nMsgs && nGuard++ <= 1000; i++)
	{
		SendTriggerMsgToObject((LPBASECLASS)m_pScript, *m_phObject, m_ahMsgs[i]);
	}
	return LTTRUE;
}

ScriptTaskAnim::ScriptTaskAnim(HOBJECT* phObject, char* szAnim, LTBOOL bLoop)
{
	strcpy(m_szName, "Anim");
	m_szAnim = new char[strlen(szAnim) + 1];
	strcpy(m_szAnim, szAnim);
	m_pAI = LTNULL;
	m_nLeft = -1;
	m_nCount = -1;
	m_hObject = LTNULL;
	m_bLoop = bLoop;
	m_phObject = phObject;
	m_fRate = 1.0f;
	m_bSetDims = LTTRUE;
}

ScriptTaskAnim::ScriptTaskAnim(HOBJECT* phObject, DHPropList* pProps)
{
	m_hObject = LTNULL;
	strcpy(m_szName, "AnimEx");

	DHPropItem* pItem = pProps->Find("anim");
	if (pItem)
	{
		m_szAnim = new char[strlen(pItem->GetString()) + 1];
		strcpy(m_szAnim, pItem->GetString());
	}
	else
	{
		m_szAnim = new char[strlen("base") + 1];
		strcpy(m_szAnim, "base");
	}

	pItem = pProps->Find("loop");
	if (pItem)
	{
		m_bLoop = DH_ItemBool(pItem);
	}
	else
	{
		m_bLoop = LTFALSE;
	}

	pItem = pProps->Find("rate");
	m_fRate = pItem ? pItem->GetReal() : 1.0f;

	pItem = pProps->Find("count");
	if (pItem)
	{
		m_nCount = m_nLeft = DH_ItemInt(pItem);
	}
	else
	{
		m_nCount = m_nLeft = -1;
	}

	pItem = pProps->Find("dims");
	if (pItem)
	{
		m_bSetDims = DH_ItemBool(pItem);
	}
	else
	{
		m_bSetDims = LTTRUE;
	}

	pItem = pProps->Find("start");
	if (pItem)
	{
		m_nStart = DH_ItemInt(pItem);
	}
	else
	{
		m_nStart = 0;
	}

	m_pAI = LTNULL;
	m_phObject = phObject;
}

void ScriptTaskAnim::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteWord(m_nLeft);
	hWrite->WriteObject(m_hObject);
	hWrite->WriteFloat(m_fEnd);
}

void ScriptTaskAnim::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	int16 nLeft;
	hRead->ReadWordFL((uint16&)nLeft);
	m_nLeft = nLeft;
	hRead->ReadObjectFL(m_hObject);
	hRead->ReadFloatFL(m_fEnd);
}

// The animation a script's "anim <n>" task plays (CharacterAI's task 18):
// "base" whatever n is.
char* DH_GetScriptAnim(int nId)
{
	return "base";
}

LTBOOL ScriptTaskAnim::Update(LTFLOAT fFrameTime)
{
	if (!m_hObject) return LTTRUE;

	if (!(g_pLTServer->GetTime() > m_fEnd) && !m_bLoop) return LTFALSE;

	if (m_nLeft == -1) return LTTRUE;
	if (--m_nLeft == 0)
	{
		m_nLeft = m_nCount;
		return LTTRUE;
	}

	Start();
	return LTFALSE;
}

// Plays the animation on the thread's object: through the AI for a
// character, else on the model's main tracker. With no object it returns FALSE.
LTBOOL ScriptTaskAnim::Start()
{
	if (m_phObject) m_hObject = *m_phObject;
	if (!m_hObject) return LTFALSE;

	if (IsCharacter(m_hObject))
	{
		m_pAI = (CharacterAI*)g_pLTServer->HandleToObject(m_hObject);
	}

	HMODELANIM hAnim = g_pLTServer->GetAnimIndex(m_hObject, m_szAnim);
	if (hAnim == INVALID_MODEL_ANIM)
	{
		m_nLeft = -1;
		m_bLoop = LTTRUE;
		return LTTRUE;
	}

	ILTModel* pModelLT = g_pLTServer->GetModelLT();
	LTAnimTracker* pTracker;
	pModelLT->GetMainTracker(m_hObject, pTracker);

	if (m_pAI)
	{
		if (!DH_SetAnimation(m_pAI, m_szAnim, m_bLoop, m_fRate, m_bSetDims, m_nStart))
		{
			m_nLeft = -1;
			m_bLoop = LTTRUE;
			return LTTRUE;
		}
	}
	else
	{
		HMODELANIM hCur;
		pModelLT->GetCurAnim(pTracker, hCur);
		pModelLT->SetCurAnim(pTracker, hAnim);
		pModelLT->SetLooping(pTracker, m_bLoop);
		pModelLT->ResetAnim(pTracker);
		pModelLT->SetAnimRate(pTracker, m_fRate);

		if (m_nStart)
		{
			uint32 dwLength;
			pModelLT->GetCurAnimLength(pTracker, dwLength);
			pModelLT->SetCurAnimTime(pTracker, (uint32)((LTFLOAT)(m_nStart * dwLength) * 0.01f));
		}

		if (m_bSetDims)
		{
			LTVector vDims;
			HMODELANIM hDimsAnim = g_pLTServer->GetModelAnimation(m_hObject);
			g_pLTServer->Common()->GetModelAnimUserDims(m_hObject, &vDims, hDimsAnim);
			g_pLTServer->Physics()->SetObjectDims(m_hObject, &vDims, 1);
			g_pLTServer->Physics()->SetObjectDims(m_hObject, &vDims, 1);
		}
	}

	uint32 dwLength;
	pModelLT->GetCurAnimLength(pTracker, dwLength);
	LTFLOAT fLength = (LTFLOAT)dwLength * 0.001f;
	m_fEnd = g_pLTServer->GetTime() + fLength;

	if (m_nStart)
	{
		uint32 dwStartLength;
		pModelLT->GetCurAnimLength(pTracker, dwStartLength);
		m_fEnd -= ((LTFLOAT)(m_nStart * dwStartLength) * 0.01f) * 0.001f;
	}

	return LTTRUE;
}

ScriptTaskVList::ScriptTaskVList(ScriptThread* pThread, DHAIPath* pPath)
{
	strcpy(m_szName, "ScriptTaskVList");
	m_pThread = pThread;
	m_pPath = pPath;
}

LTBOOL ScriptTaskVList::Update(LTFLOAT fFrameTime)
{
	m_pThread->SetPath(m_pPath, m_nLine);
	return LTTRUE;
}

ScriptLabel::ScriptLabel(char* szLabel)
{
	strcpy(m_szName, "ScriptLabel");
	strncpy(m_szLabel, szLabel, 0x1d);
	strlen(szLabel);
}

ScriptTaskGoto::ScriptTaskGoto(ScriptThread* pThread, char* szArgs)
{
	strcpy(m_szName, "ScriptTaskGoto");

	DHPropListBuilder props;
	props.Parse(szArgs);
	DHPropList* pProps = DH_PROPS(props);

	DHPropItem* pItem = pProps->Find("label");
	if (pItem) strcpy(m_szLabel, pItem->GetString());
	else strcpy(m_szLabel, "does not exist");

	pItem = pProps->Find("count");
	if (pItem)
	{
		m_nCount = m_nLeft = DH_ItemInt(pItem);
	}
	else
	{
		m_nCount = m_nLeft = -1;
	}

	m_nBuild = 0;
	if (pProps->Find("demobuild")) m_nBuild = 1;
	if (pProps->Find("fullbuild")) m_nBuild = 2;
	if (pProps->Find("germanbuild")) m_nBuild = 4;

	m_nRegion = -1;
	m_bInRegion = LTTRUE;

	pItem = pProps->Find("region");
	if (pItem)
	{
		if (pItem->m_eType == 3) m_nRegion = -2;
		else m_nRegion = DH_ItemInt(pItem);
	}

	pItem = pProps->Find("notregion");
	if (pItem)
	{
		m_bInRegion = LTFALSE;
		if (pItem->m_eType == 3) m_nRegion = -2;
		else m_nRegion = DH_ItemInt(pItem);
	}

	m_pEvent = LTNULL;
	pItem = pProps->Find("event");
	if (pItem)
	{
		strcpy(m_szEvent, pItem->GetString());
		m_pEvent = (int*)1;
	}

	m_nTarget = -1;
	m_pThread = pThread;
}

// Jumps unless the build, the region or the event says otherwise, at most
// count times.
LTBOOL ScriptTaskGoto::Update(LTFLOAT fFrameTime)
{
	if (m_nBuild && m_nBuild != 2) return LTTRUE;
	if (m_nTarget == -1) return LTTRUE;

	if (m_nRegion != -1)
	{
		if (m_nRegion != -2)
		{
			if (m_bInRegion)
			{
				if (DH_GetPlayerVolume() != m_nRegion) return LTTRUE;
			}
			else
			{
				if (DH_GetPlayerVolume() == m_nRegion) return LTTRUE;
			}
		}
		else
		{
			int nVolume = DH_GetPlayerVolume();
			uint8 bFound = 0;
			int nGuard = 0;
			DHAIPathPoint* pPoints = m_pThread->m_pPath->m_aPoints;
			int i = 0;
			while (i != -1)
			{
				if (nGuard++ > 1000) break;
				if (g_pDHAINodeMgr->FindNearestNode(&pPoints[i].m_vPos) == nVolume)
				{
					bFound = 1;
					break;
				}
				i = pPoints[i].m_nNext;
			}

			if ((m_bInRegion && !bFound) || (!m_bInRegion && bFound)) return LTTRUE;
		}
	}

	if (m_pEvent && !*m_pEvent) return LTTRUE;

	if (m_nLeft > 0 || m_nLeft == -1)
	{
		ScriptThread* pThread = m_pThread;
		pThread->m_nIndex = m_nTarget;
		pThread->m_bJump = LTTRUE;
		if (m_nLeft != -1) m_nLeft--;
	}
	else
	{
		m_nLeft = m_nCount;
	}

	return LTTRUE;
}

LTBOOL ScriptTaskGoto::Init(CScript* pScript)
{
	m_nTarget = m_pThread->FindLabel(m_szLabel);
	if (m_pEvent) m_pEvent = pScript->FindEvent(m_szEvent, LTTRUE);
	return m_nTarget != -1;
}

LTBOOL ScriptTaskGoto::Reset()
{
	m_nLeft = m_nCount;
	return LTTRUE;
}

void ScriptTaskGoto::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteWord(m_nLeft);
}

void ScriptTaskGoto::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	int16 nLeft;
	hRead->ReadWordFL((uint16&)nLeft);
	m_nLeft = nLeft;
}

ScriptOnEvent::ScriptOnEvent(ScriptThread* pThread, char* szArgs)
{
	strcpy(m_szName, "ScriptOnEvent");
	m_Props.Parse(szArgs);
	m_pThread = pThread;
}

LTBOOL ScriptOnEvent::Tick()
{
	if (m_pEvent && m_nTarget != -1 && *m_pEvent)
	{
		ScriptThread* pThread = m_pThread;
		pThread->m_nIndex = m_nTarget;
		pThread->m_bJump = LTTRUE;
		m_pThread->RemoveWatch(this);
	}
	return LTTRUE;
}

LTBOOL ScriptOnEvent::Update(LTFLOAT fFrameTime)
{
	m_pThread->AddWatch(this);
	return LTTRUE;
}

LTBOOL ScriptOnEvent::Init(CScript* pScript)
{
	DHPropItem* pItem = DH_PROPS(m_Props)->Find("goto");
	if (!pItem)
	{
		m_nTarget = -1;
	}
	else
	{
		m_nTarget = m_pThread->FindLabel(pItem->GetString());
	}

	pItem = DH_PROPS(m_Props)->Find("event");
	if (!pItem)
	{
		m_pEvent = LTNULL;
	}
	else
	{
		m_pEvent = pScript->FindEvent(pItem->GetString(), LTTRUE);
	}

	return (m_nTarget != -1 && m_pEvent) ? LTTRUE : LTFALSE;
}

ScriptOnRadius::ScriptOnRadius(ScriptThread* pThread, char* szArgs)
{
	m_pThread = pThread;
	m_Props.Parse(szArgs);
	m_hAttached = LTNULL;
	m_hTarget = LTNULL;
}

LTBOOL ScriptOnRadius::Init(CScript* pScript)
{
	if (!DH_PROPS(m_Props)->Find("cpos")) return LTFALSE;

	DHPropItem* pItem = DH_PROPS(m_Props)->Find("radius");
	if (!pItem) return LTFALSE;
	m_fRadiusSqr = pItem->GetReal() * pItem->GetReal();

	pItem = DH_PROPS(m_Props)->Find("inside");
	if (pItem)
	{
		m_pInside = pScript->FindEvent(pItem->GetString(), LTTRUE);
	}
	else
	{
		m_pInside = LTNULL;
	}

	pItem = DH_PROPS(m_Props)->Find("outside");
	if (pItem)
	{
		m_pOutside = pScript->FindEvent(pItem->GetString(), LTTRUE);
	}
	else
	{
		m_pOutside = LTNULL;
	}

	m_bResetEvents = LTFALSE;
	pItem = DH_PROPS(m_Props)->Find("resetevents");
	if (pItem) m_bResetEvents = DH_ItemBool(pItem);

	if (!m_pOutside && !m_pInside) return LTFALSE;

	m_hAttached = LTNULL;
	return LTTRUE;
}

void ScriptOnRadius::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteRaw(&m_vPos, 0xc);
	hWrite->WriteObject(m_hAttached);
	hWrite->WriteObject(m_hTarget);
}

void ScriptOnRadius::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	hRead->ReadRawFL(&m_vPos, 0xc);
	hRead->ReadObjectFL(m_hAttached);
	hRead->ReadObjectFL(m_hTarget);
}

LTBOOL ScriptOnRadius::Tick()
{
	if (m_hAttached)
	{
		g_pLTServer->GetObjectPos(m_hAttached, &m_vPos);
	}

	LTVector vTarget;
	if (m_hTarget == g_hDHPlayerObject)
	{
		vTarget = g_vDHInvalidPos;
	}
	else
	{
		g_pLTServer->GetObjectPos(m_hTarget, &vTarget);
	}

	if (vTarget.DistSqr(m_vPos) < m_fRadiusSqr)
	{
		if (m_pInside) *m_pInside = 1;
		if (m_bResetEvents && m_pOutside) *m_pOutside = 0;
	}
	else
	{
		if (m_bResetEvents && m_pInside) *m_pInside = 0;
		if (m_pOutside) *m_pOutside = 1;
	}

	return LTTRUE;
}

LTBOOL ScriptOnRadius::Update(LTFLOAT fFrameTime)
{
	HOBJECT hObj;

	DHPropItem* pItem = DH_PROPS(m_Props)->Find("cpos");
	if (pItem->m_eType == 3)
	{
		if (FindNamedObject(pItem->GetString(), hObj, LTFALSE) != LT_OK) return LTFALSE;

		g_pLTServer->GetObjectPos(hObj, &m_vPos);
		m_hAttached = LTNULL;

		pItem = DH_PROPS(m_Props)->Find("attached");
		if (pItem && DH_ItemBool(pItem)) m_hAttached = hObj;
	}
	else
	{
		m_vPos = pItem->m_vVec;
		m_hAttached = LTNULL;
	}

	pItem = DH_PROPS(m_Props)->Find("target");
	HOBJECT hTarget;
	if (!pItem)
	{
		hTarget = g_hDHPlayerObject;
	}
	else
	{
		hTarget = (FindNamedObject(pItem->GetString(), hObj, LTFALSE) != LT_OK) ? g_hDHPlayerObject : hObj;
	}
	m_hTarget = hTarget;

	m_pThread->AddWatch(this);
	return LTTRUE;
}

ScriptOnCondition::ScriptOnCondition(ScriptThread* pThread, HOBJECT* phObject, char* szArgs)
{
	strcpy(m_szName, "ScriptOnCondition");
	m_pThread = pThread;
	m_phObject = phObject;
	m_Props.Parse(szArgs);
}

LTBOOL ScriptOnCondition::Init(CScript* pScript)
{
	DHPropItem* pItem = DH_PROPS(m_Props)->Find("goto");
	if (!pItem)
	{
		m_nTarget = -1;
	}
	else
	{
		m_nTarget = m_pThread->FindLabel(pItem->GetString());
	}

	pItem = DH_PROPS(m_Props)->Find("cond");
	if (!pItem)
	{
		m_nSenses = 0;
	}
	else
	{
		m_nSenses = DH_ParseSenseFlags((char*)pItem->GetString());
	}

	return (m_nTarget != -1 && m_nSenses) ? LTTRUE : LTFALSE;
}

LTBOOL ScriptOnCondition::Tick()
{
	if (*m_phObject && m_nTarget != -1 && m_nSenses && IsGameBase(*m_phObject))
	{
		GameBase* pObj = (GameBase*)g_pLTServer->HandleToObject(*m_phObject);
		if (!pObj->HasSense((void*)m_nSenses)) return LTTRUE;

		ScriptThread* pThread = m_pThread;
		pThread->m_nIndex = m_nTarget;
		pThread->m_bJump = LTTRUE;
		m_pThread->RemoveWatch(this);
	}
	else
	{
		m_pThread->RemoveWatch(this);
	}
	return LTTRUE;
}

LTBOOL ScriptOnCondition::Update(LTFLOAT fFrameTime)
{
	IsGameBase(*m_phObject);
	m_pThread->AddWatch(this);
	return LTTRUE;
}

// ----------------------------------------------------------------------- //
// DHScriptArray's members


template <class T>
void DHScriptArray<T>::Reset()
{
	m_nCount = 0;
	m_n4b4 = 0;
	memset(m_Items, 0, sizeof(m_Items));
	m_bOwner = 0;
}

template <class T>
void DHScriptArray<T>::CopyFrom(T* pItems, int nCount)
{
	DeleteAll();

	int nGuard = 0;
	for (int i = 0; i < nCount && nGuard++ <= 1000; i++)
	{
		m_Items[i] = pItems[i];
	}
	m_nCount = nCount;
}

template <class T>
void DHScriptArray<T>::Remove(T p)
{
	if (m_nCount <= 0) return;

	int nGuard = 0;
	for (int i = 0; i < m_nCount && nGuard++ <= 1000; i++)
	{
		if (m_Items[i] == p)
		{
			if (m_n4b4 >= i) m_n4b4--;
			if (m_bOwner) delete m_Items[i];
			m_nCount--;

			int nGuard2 = 0;
			int j;
			for (j = i; j < m_nCount && nGuard2++ <= 1000; j++)
			{
				m_Items[j] = m_Items[j + 1];
			}
			m_Items[j] = 0;
			return;
		}
	}
}

template <class T>
void DHScriptArray<T>::DeleteAll()
{
	if (m_bOwner)
	{
		int nGuard = 0;
		for (int i = 0; i < m_nCount && nGuard++ <= 1000; i++)
		{
			delete m_Items[i];
		}
	}
	Reset();
}

// Retail's body is empty
void DHScriptMgr::ClientExit()
{
}

int DHScriptMgr::GetCount()
{
	return m_Scripts.GetLength();
}
