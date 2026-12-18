// Die Hard's script system: the script object CScript, its threads and the task classes a thread runs.
// The manager that keeps every CScript is declared in the .cpp. Units that call into scripts declare what they use.

#ifndef __DH_SCRIPT_H__
#define __DH_SCRIPT_H__

#include "gamebase_dh.h"
#include "proplist_dh.h"
#include "dh/TemplateList.h"
#include <string.h>

class CScript;
class ScriptThread;
class ScriptTask;
class DHAIPath;

#define DH_SCRIPT_INLINE inline

// ----------------------------------------------------------------------- //
// A fixed array of up to 300 pointers, with a flag that says whether it owns, and deletes, what it holds


template <class T>
class DHScriptArray
{
public:
	DH_SCRIPT_INLINE DHScriptArray()
	{
		m_nCount = 0;
		m_n4b4 = 0;
		memset(m_Items, 0, sizeof(m_Items));
		m_bOwner = 0;
	}
	~DHScriptArray() { DeleteAll(); }

	void	Init(uint8 bOwner) { m_bOwner = bOwner; m_nCount = 0; }
	T		GetAt(int i) { return (i >= 0 && i < m_nCount) ? m_Items[i] : 0; }
	T*		GetPtr(int i) { return (i >= 0 && i < m_nCount) ? &m_Items[i] : 0; }
	void	Add(T p) { if (m_nCount < 300) m_Items[m_nCount++] = p; }
	int		GetCount() { return m_nCount; }

	void	Reset();
	void	DeleteAll();
	void	CopyFrom(T* pItems, int nCount);
	void	Remove(T p);

	T		m_Items[300];
	int		m_nCount;
	int		m_n4b4;				// lowered by Remove when at or past the removed index
	uint8	m_bOwner;
};


// ----------------------------------------------------------------------- //
// A task: one statement of a thread. A thread deletes its tasks with operator delete.
// The constructor is defined in script_dh.cpp.

class ScriptTask
{
public:
	ScriptTask();

	virtual LTBOOL	Init(CScript* pScript) { return LTTRUE; }
	virtual LTBOOL	Update(LTFLOAT fFrameTime) = 0;				// done?
	virtual LTBOOL	Start() { return LTTRUE; }
	virtual LTBOOL	End() { return LTTRUE; }
	virtual LTBOOL	IsLabel() { return LTFALSE; }
	virtual LTBOOL	Reset() { return LTTRUE; }
	virtual LTBOOL	Tick() { return LTTRUE; }					// a watcher's test each update
	virtual void	Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags) {}
	virtual void	Load(HMESSAGEREAD hRead, uint32 dwLoadFlags) {}
	virtual LTBOOL	IsSkippable() { return LTTRUE; }			// not run while skipping

	char		m_szName[0x64];		// the class's name
	char		m_szLine[0x100];	// the source line
	int			m_nLine;			// the line number, which is the save key
	CScript*	m_pScript;
};

// ----------------------------------------------------------------------- //
// A thread, "Thread <name> { ... }"

class ScriptThread
{
public:
	ScriptThread(char* szName);
	virtual ~ScriptThread();

	virtual LTBOOL	Init(CScript* pScript);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);		// finished?
	virtual LTBOOL	Start();
	virtual LTBOOL	Stop();
	virtual LTBOOL	Reset();

	void		Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void		Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	ScriptTask*	GetTaskByLine(int nLine);
	DHAIPath*	GetPath();
	int			FindLabel(const char* szLabel);
	LTBOOL		RemoveWatch(ScriptTask* pTask);
	LTBOOL		ClearWatches();
	LTBOOL		AddWatch(ScriptTask* pTask);
	LTBOOL		Jump(int nIndex);
	LTBOOL		TickWatches();
	// Run's test
	DH_SCRIPT_INLINE LTBOOL StartIfStopped() { if (m_bRunning) return LTFALSE; return Start(); }
	void		SetPath(DHAIPath* pPath, int nLine) { m_pPath = pPath; m_nPathLine = nLine; }

	int							m_nId;			// its line, the save key
	char						m_szName[0x100];
	DHScriptArray<ScriptTask*>	m_Tasks;		// owned
	DHScriptArray<ScriptTask*>	m_Watches;		// OnEvent, OnRadius and OnCondition tasks to tick
	HOBJECT						m_hObject;		// what "Object" found
	ScriptTask*					m_pCur;
	DHAIPath*					m_pPath;		// the last VList's
	int							m_nPathLine;	// that VList task's line
	LTBOOL						m_bRunning;
	LTBOOL						m_bJump;
	LTBOOL						m_bSkip;
	int							m_nIndex;
	CScript*					m_pScript;
};

// ----------------------------------------------------------------------- //
// The script object

class CScript : public GameBase
{
public:
	CScript();
	virtual ~CScript();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return GameBase::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	void		SaveThreads(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void		LoadThreads(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	void		ReadProp(ObjectCreateStruct* pStruct);
	void		SetEventCmd(ConParse* pParse);
	LTBOOL		SetSkipping(int nThreadId, LTBOOL bSkip);
	LTBOOL		RunThread(const char* szName);
	void		RunThreadCmd(ConParse* pParse);
	void		StopThreadCmd(ConParse* pParse);
	void		AutoSaveCmd(ConParse* pParse);
	void		RunKeyThread(int nKey, uint32 dwUnused);
	char*		GetStatus();
	HOBJECT		GetModelObject();
	void		Update(LTFLOAT fFrameTime);
	static void	MakeDirs(char* szPath);
	void		Edit();
	void		CreateModel();
	void		RemoveModel();
	void		WriteMenu(HMESSAGEWRITE hMsg);
	void		LoadScript();
	void		SetDifficultyEvent();
	void		Run();
	void		Stop(LTBOOL bClearEvents);
	void		ObjectDropped(HOBJECT hObj);
	void		Unload();
	void		Reset();
	int*		FindEvent(const char* szName, LTBOOL bCreate);
	ScriptThread* FindThread(const char* szName);
	ScriptThread* FindThreadById(int nId);
	LTBOOL		InitThreads();
	LTBOOL		UpdateThreads(LTFLOAT fFrameTime);
	LTBOOL		StopThread(ScriptThread* pThread);
	LTBOOL		StopAll();
	LTBOOL		DeleteThreads();
	// The names scriptcon_dh.cpp uses for these
	LTBOOL		DH_SetObject(HOBJECT hObj);				// a shared "return 1"
	void		DH_AddMarker(HOBJECT hObj);				// a shared "ret 4"

	LTBOOL		Parse(char* pText, int nLen);
	LTBOOL		ParseThread(char* pArgs);
	LTBOOL		EndThread();
	LTBOOL		ParseStartThread(char* pArgs);
	LTBOOL		ParseStopThread(char* pArgs);
	LTBOOL		ParseObject(char* pArgs);
	LTBOOL		ParseWait(char* pArgs);
	LTBOOL		ParseEvent(char* pArgs);
	LTBOOL		ParseWaitEvent(char* pArgs);
	LTBOOL		ParseObjectDelete(char* pArgs);
	LTBOOL		ParseObjectLeave(char* pArgs);
	LTBOOL		ParseParam(char* pArgs);
	LTBOOL		ParseSpawn(char* pArgs);
	LTBOOL		ParseMsg(char* pArgs);
	LTBOOL		ParseAI(char* pArgs);
	LTBOOL		ParseVList(char* pArgs);
	LTBOOL		ParseAnim(char* pArgs);
	LTBOOL		ParseAnimEx(char* pArgs);
	LTBOOL		ParseLabel(char* pArgs);
	LTBOOL		ParseGoto(char* pArgs);
	LTBOOL		ParseOnEvent(char* pArgs);
	LTBOOL		ParseOnCondition(char* pArgs);
	LTBOOL		ParseOnRadius(char* pArgs);
	LTBOOL		ParseCommand(char* szCmd, char* pArgs);

	// What every Parse* does with the task it made
	DH_SCRIPT_INLINE void AddTask(ScriptTask* pTask, int nLine)
	{
		strncpy(pTask->m_szLine, m_pLine, 0xff);
		pTask->m_nLine = nLine;
		pTask->m_pScript = this;
		m_ppTasks[m_nTasks++] = pTask;
	}

	ScriptTask**	m_ppTasks;			// the parse's task list
	int				m_nTasks;
	LTFLOAT			m_fRunTime;
	LTBOOL			m_bJustLoaded;
	char			m_szScriptFile[0x104];
	LTBOOL			m_bRunning;
	LTBOOL			m_bLoaded;
	DHScriptArray<ScriptThread*>	m_Threads;	// owned
	int				m_nRunning;			// threads running
	int				m_nEvents;
	int				m_aEventSet[256];
	char			m_aszEvents[256][0x100];
	LTBOOL			m_bAutoRun;
	ScriptThread*	m_pMain;			// the thread named "main"
	int				m_nParseState;		// 0 outside a thread, 1 inside
	int				m_nLine;			// the line being parsed
	char*			m_pLine;
	ScriptThread*	m_pThread;			// the thread being parsed
	class CSimpleModel*	m_pModel;		// the editor's marker
	uint8			m_Pad10a20[0x400];	// not read
	uint32			m_dw10e20;			// cleared, not read
	char			m_szStatus[0x100];	// the "Script" line's name
};

// The script manager, in script_dh.cpp
class DHScriptMgr;
extern DHScriptMgr* g_pDHScriptMgr;

class DHScriptMgr
{
public:
	DHScriptMgr()
	{
		m_Scripts.Init();
		g_pDHScriptMgr = this;
		m_pAutorun = LTNULL;
	}
	~DHScriptMgr()
	{
		m_Scripts.Clear();
		g_pDHScriptMgr = LTNULL;
	}

	CScript*	GetScript(int i);
	void		PostEvent(const char* szEvent);
	int			GetCount();
	void		ClientExit();					// empty

	CTList<CScript*>	m_Scripts;
	CScript*			m_pAutorun;		// the one named "autorun"
};

// The AI task, in characterai3_dh.cpp
class ScriptTaskAI : public ScriptTask
{
public:
	ScriptTaskAI(HOBJECT* phObject, ScriptThread* pThread, char* szArgs);
	virtual LTBOOL Update(LTFLOAT fFrameTime);
	virtual LTBOOL Start();

	HOBJECT*		m_phObject;		// the AI the script names
	int				m_nType;		// the keyword, 1 to 0x1f
	union
	{
		int			m_nParam;
		LTFLOAT		m_fParam;
	};
	LTFLOAT			m_fSpeed;		// SETMOVESPEED's and SETCONDITIONUPDATE's value
	ScriptThread*	m_pThread;
};

// The command task
class ScriptTaskCon : public ScriptTask
{
public:
	ScriptTaskCon(ScriptThread* pThread, char* szCmd, char* szArgs);
	virtual LTBOOL	Update(LTFLOAT fFrameTime);
	virtual LTBOOL	Start();
	virtual LTBOOL	Tick() { return LTTRUE; }
	virtual LTBOOL	IsSkippable();

	DHPropList* Props() { return (DHPropList*)&m_Props; }

	ScriptThread*		m_pThread;
	DHPropListBuilder	m_Props;		// the line's "name=value, ..."
	uint32				m_nCmd;			// the command, 0 for an unknown word
	int					m_nParam;		// LPARAM
	LTFLOAT				m_fParam;		// FPARAM, and "waitrand"'s end time
	char*				m_szParam;		// SPARAM, and "con"'s text
};

#endif
