// Die Hard's CMultiTrigger: a CTrigger that hides its parent's properties and, once triggered
// by the player (or "TRIGGER"/"ACTIVATE"), runs a timed script: a screen fade, damage or death
// to the player, opening or closing a portal, and loading a level. "ON"/"OFF" arm and disarm it.
// CTrigger's functions of the same names are not virtual, so these hide them.

#include "trigger_dh.h"
#include <string.h>

LTBOOL IsPlayer(HOBJECT hObject);

// Die Hard's property reader
void SetPropSource(uint32 dwUserData);
void DH_GetPropHString(const char* pName, HSTRING* phStr);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);

#include "dh/Destructible.h"

// The object CMultiTrigger damages, the player by its use
extern HOBJECT g_hDHPlayerObject;

static char* s_szTrigger	= "TRIGGER";
static char* s_szOn			= "ON";
static char* s_szOff		= "OFF";
static char* s_szActivate	= "ACTIVATE";

class CMultiTrigger : public CTrigger
{
public:
	CMultiTrigger();
	virtual ~CMultiTrigger();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	virtual void Remove();
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	virtual LTBOOL	InitialUpdate();
	virtual LTBOOL	Update();
	virtual LTBOOL	ReadProp(ObjectCreateStruct *pStruct);
	virtual void	ObjectTouch(HOBJECT hObj);

	void	DoFade();
	LTBOOL	DoDamage();
	void	Trigger();
	void	LoadTheLevel();

	HSTRING		m_hstrLevelToLoad;	// "LevelToLoad"
	HSTRING		m_hstrStartPoint;	// "StartPoint"
	uint8		m_bSaveMark2;	// The raw save block starts after it
	uint32		m_dwF8;
	LTBOOL		m_bFadeStarted;
	LTBOOL		m_bFadeOut;
	LTBOOL		m_bFadeIn;
	LTBOOL		m_bKillPlayerNoSplash;
	LTBOOL		m_bKilled;
	LTBOOL		m_bGoToMenu;
	LTBOOL		m_bFadeBefore;
	LTBOOL		m_bOn;
	LTBOOL		m_bStartOn;
	LTBOOL		m_bRunning;
	LTBOOL		m_bDeathPending;
	LTBOOL		m_bFadePending;
	LTBOOL		m_bMenuPending;
	LTBOOL		m_bKillPlayer;
	LTBOOL		m_bFadeNow;
	LTBOOL		m_bDeathNow;
	LTBOOL		m_bDamagePlayer;
	LTBOOL		m_bDamaged;
	LTBOOL		m_bRemoved;
	LTBOOL		m_bOpenPortal;
	LTBOOL		m_bClosePortal;
	HSTRING		m_hstrPortalName;
	LTBOOL		m_bTriggered;
	LTBOOL		m_bStartActive;
	LTFLOAT		m_fTriggerTime;
	LTFLOAT		m_fFadeTime;
	LTFLOAT		m_f164;
	LTFLOAT		m_fTimeTillMenu;
	LTFLOAT		m_fTimeTillDeath;
	LTFLOAT		m_fTimeTillFade;
	LTFLOAT		m_fTimeTillLoad;
	LTFLOAT		m_fDamage;
	LTFLOAT		m_fElapsed;
	LTFLOAT		m_fStartTime;
	LTFLOAT		m_fActivationDelay;
	LTFLOAT		m_f188;
	LTFLOAT		m_fFadeFrom;
	LTFLOAT		m_fFadeTo;
	LTFLOAT		m_fFadeTotalTime;
	LTBOOL		m_bLoadLevel;
	uint32		m_dw19c;	// The raw save block ends here
};

BEGIN_CLASS(CMultiTrigger)
	PROP_DEFINEGROUP(Targets, PF_HIDDEN)
	PROP_DEFINEGROUP(RotatingObject, PF_HIDDEN)
	ADD_BOOLPROP_FLAG(Locked, 0, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(ActivationSound, "", PF_HIDDEN)
	ADD_BOOLPROP_FLAG(AttachedToRotating, 0, PF_HIDDEN)
	ADD_REALPROP_FLAG(SendDelay, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(TriggerDelay, 3.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(SoundRadius, 200.0f, PF_HIDDEN)
	ADD_BOOLPROP_FLAG(TimedTrigger, LTFALSE, PF_HIDDEN)
	ADD_REALPROP_FLAG(MinTriggerTime, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(MaxTriggerTime, 10.0f, PF_HIDDEN)
	ADD_LONGINTPROP_FLAG(ActivationCount, 1, PF_HIDDEN)
	ADD_BOOLPROP(FadeOut, 0)
	ADD_BOOLPROP(FadeIn, 0)
	ADD_REALPROP(FadeTime, 1.5f)
	ADD_REALPROP(TimeTillFade, 5.0f)
	ADD_BOOLPROP(KillPlayerNoSplash, 0)
	ADD_BOOLPROP(FadeBefore, 0)
	ADD_REALPROP(FadeTotalTime, 5.0f)
	ADD_BOOLPROP(GoToMenu, 0)
	ADD_REALPROP(TimeTillMenu, 10.0f)
	ADD_REALPROP(Damage, 100.0f)
	ADD_BOOLPROP(DamagePlayer, 0)
	ADD_BOOLPROP(KillPlayer, 0)
	ADD_REALPROP(TimeTillDeath, 10.0f)
	ADD_BOOLPROP(StartOn, 1)
	ADD_BOOLPROP(StartActive, 0)
	ADD_REALPROP(ActivationDelay, 5.0f)
	ADD_BOOLPROP(OpenPortal, 0)
	ADD_BOOLPROP(ClosePortal, 0)
	ADD_STRINGPROP(PortalName, "")
	ADD_REALPROP(TimeTillLoad, 5.0f)
	ADD_BOOLPROP(LoadLevel, 0)
	ADD_STRINGPROP(LevelToLoad, "EndGame")
	ADD_STRINGPROP(StartPoint, "GameStartPoint0")
END_CLASS_DEFAULT(CMultiTrigger, CTrigger, NULL, NULL)

CMultiTrigger::CMultiTrigger() : CTrigger()
{
	m_bFadeStarted			= LTFALSE;
	m_bFadeOut				= LTFALSE;
	m_bFadeIn				= LTFALSE;
	m_bKilled				= LTFALSE;
	m_bGoToMenu				= LTFALSE;
	m_bFadeBefore			= LTFALSE;
	m_bOn					= LTFALSE;
	m_bStartOn				= LTFALSE;
	m_bRunning				= LTFALSE;
	m_bDeathPending			= LTFALSE;
	m_bFadePending			= LTFALSE;
	m_bMenuPending			= LTFALSE;
	m_bKillPlayer			= LTFALSE;
	m_bKillPlayerNoSplash	= LTFALSE;
	m_bFadeNow				= LTFALSE;
	m_bDeathNow				= LTFALSE;
	m_bTriggered			= LTFALSE;
	m_bDamagePlayer			= LTFALSE;
	m_bDamaged				= LTFALSE;
	m_bStartActive			= LTFALSE;
	m_bLoadLevel			= LTFALSE;
	m_hstrLevelToLoad		= LTNULL;
	m_hstrStartPoint		= LTNULL;
	m_dwFlags				= FLAG_TOUCH_NOTIFY;
	m_fTriggerTime			= 0.0f;
	m_fFadeTime				= 0.0f;
	m_f164					= 0.0f;
	m_fTimeTillMenu			= 0.0f;
	m_fTimeTillDeath		= 0.0f;
	m_fTimeTillFade			= 0.0f;
	m_fTimeTillLoad			= 0.0f;
	m_fDamage				= 0.0f;
	m_fElapsed				= 0.0f;
	m_fStartTime			= 0.0f;
	m_f188					= 0.0f;
	m_fFadeFrom				= 0.0f;
	m_fFadeTo				= 0.0f;
	m_fFadeTotalTime		= 0.0f;
}

CMultiTrigger::~CMultiTrigger()
{
	if (m_hstrLevelToLoad)
	{
		g_pLTServer->FreeString(m_hstrLevelToLoad);
	}

	if (m_hstrStartPoint)
	{
		g_pLTServer->FreeString(m_hstrStartPoint);
	}
}

uint32 CMultiTrigger::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_PRECREATE:
		{
			uint32 dwRet = CTrigger::EngineMessageFn(messageID, pData, fData);

			if (fData == PRECREATE_WORLDFILE)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}

			if (fData == PRECREATE_NORMAL)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}

			return dwRet;
		}

		case MID_INITIALUPDATE:
		{
			return InitialUpdate();
		}

		case MID_UPDATE:
		{
			return Update();
		}

		case MID_TOUCHNOTIFY:
		{
			ObjectTouch((HOBJECT)pData);
		}
		break;

		default : break;
	}

	return CTrigger::EngineMessageFn(messageID, pData, fData);
}

uint32 CMultiTrigger::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	return CTrigger::ObjectMessageFn(hSender, messageID, hRead);
}

LTBOOL CMultiTrigger::ReadProp(ObjectCreateStruct *pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropBool("FadeOut", &m_bFadeOut);
	DH_GetPropBool("FadeIn", &m_bFadeIn);
	DH_GetPropReal("FadeTime", &m_fFadeTime);
	DH_GetPropReal("TimeTillFade", &m_fTimeTillFade);
	DH_GetPropBool("FadeBefore", &m_bFadeBefore);
	DH_GetPropReal("FadeTotalTime", &m_fFadeTotalTime);
	DH_GetPropBool("GoToMenu", &m_bGoToMenu);
	DH_GetPropReal("TimeTillMenu", &m_fTimeTillMenu);
	DH_GetPropReal("Damage", &m_fDamage);
	DH_GetPropBool("DamagePlayer", &m_bDamagePlayer);
	DH_GetPropBool("KillPlayer", &m_bKillPlayer);
	DH_GetPropBool("KillPlayerNoSplash", &m_bKillPlayerNoSplash);
	DH_GetPropReal("TimeTillDeath", &m_fTimeTillDeath);
	DH_GetPropBool("StartOn", &m_bStartOn);
	DH_GetPropBool("StartActive", &m_bStartActive);
	DH_GetPropReal("ActivationDelay", &m_fActivationDelay);
	DH_GetPropReal("TimeTillLoad", &m_fTimeTillLoad);
	DH_GetPropBool("LoadLevel", &m_bLoadLevel);
	DH_GetPropHString("LevelToLoad", &m_hstrLevelToLoad);
	DH_GetPropHString("StartPoint", &m_hstrStartPoint);
	DH_GetPropBool("OpenPortal", &m_bOpenPortal);
	DH_GetPropBool("ClosePortal", &m_bClosePortal);
	DH_GetPropHString("PortalName", &m_hstrPortalName);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}

	if (m_bFadeIn)
	{
		m_bFadeOut = LTFALSE;
		m_fFadeFrom = 0.0f;
		m_fFadeTo = 1.0f;
	}

	if (m_bFadeOut)
	{
		m_bFadeIn = LTFALSE;
		m_fFadeFrom = 1.0f;
		m_fFadeTo = 0.0f;
	}

	if (m_bLoadLevel)
	{
		m_bGoToMenu = LTFALSE;
		m_fTimeTillMenu = 0.0f;
	}

	return LTTRUE;
}

void CMultiTrigger::DoFade()
{
	if (!m_bFadeIn && !m_bFadeOut) return;

	m_bFadeStarted = LTTRUE;

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	HMESSAGEWRITE hMsg = g_pLTServer->StartInstantSpecialEffectMessage(&vPos);
	g_pLTServer->WriteToMessageByte(hMsg, 0x2f);
	g_pLTServer->WriteToMessageFloat(hMsg, m_fFadeTime);
	g_pLTServer->WriteToMessageFloat(hMsg, m_fFadeFrom);
	g_pLTServer->WriteToMessageFloat(hMsg, m_fFadeTo);
	g_pLTServer->WriteToMessageFloat(hMsg, m_fFadeTotalTime);
	g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_bFadeIn);
	g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_bFadeOut);
	g_pLTServer->WriteToMessageByte(hMsg, 0);
	g_pLTServer->EndMessage2(hMsg, 2);
}

LTBOOL CMultiTrigger::DoDamage()
{
	if (m_bKillPlayer)
	{
		m_fDamage = 100000000.0f;
		m_bKilled = LTTRUE;
	}

	if (m_bKillPlayerNoSplash)
	{
		HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0x6f);
		g_pLTServer->WriteToMessageByte(hMsg, 0);
		g_pLTServer->EndMessage(hMsg);
		return LTTRUE;
	}

	if (m_bDamagePlayer)
	{
		m_bDamaged = LTTRUE;
	}

	LTFLOAT fDamage = m_fDamage;
	if (fDamage == -1.0f)
	{
		fDamage = 100000000.0f;
	}

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	DamageStruct damage;

	if (m_bKilled && m_bDamaged)
	{
		damage.eType = (DamageType)0x11;
	}
	else
	{
		damage.eType = (DamageType)0xf;
	}

	damage.hDamager = m_hObject;
	damage.vPos = vPos;
	damage.fDamage = fDamage;

	if (m_fTimeTillMenu <= 0.0f)
	{
		m_fTimeTillMenu = 1.5f;
	}

	damage.fScale = m_fTimeTillMenu;
	damage.DoDamage(this, g_hDHPlayerObject);

	return LTTRUE;
}

void CMultiTrigger::ObjectTouch(HOBJECT hObj)
{
	if (!IsPlayer(hObj)) return;

	HCLASS hClassPlayer = g_pLTServer->GetClass("CPlayerObj");
	HCLASS hClassObj = g_pLTServer->GetObjectClass(hObj);

	m_hTouchObject = hObj;

	if (m_nNumTimesActivated > m_nNumActivations && m_nNumActivations > 0) return;

	if (!m_bTriggered && m_bOn)
	{
		Trigger();
	}
}

void CMultiTrigger::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (_stricmp(szMsg, s_szActivate) == 0 || _stricmp(szMsg, s_szTrigger) == 0)
	{
		Trigger();
	}

	if (_stricmp(szMsg, s_szOn) == 0)
	{
		m_bOn = LTTRUE;
	}

	if (_stricmp(szMsg, s_szOff) == 0)
	{
		m_bOn = LTFALSE;
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

void CMultiTrigger::Trigger()
{
	m_nNumTimesActivated++;
	m_bTriggered = LTTRUE;
	m_fTriggerTime = g_pLTServer->GetTime();
	m_bRunning = LTTRUE;
	m_fStartTime = g_pLTServer->GetTime();

	if (m_bFadeIn || m_bFadeOut)
	{
		m_bFadePending = LTTRUE;
	}

	if (m_bKillPlayer || m_bKillPlayerNoSplash)
	{
		m_bDeathPending = LTTRUE;
	}

	if (m_bGoToMenu)
	{
		m_bMenuPending = LTTRUE;
	}

	if (m_bOpenPortal)
	{
		char* pName = g_pLTServer->GetStringData(m_hstrPortalName);
		if (pName)
		{
			uint32 dwFlags = 0;
			g_pLTServer->GetPortalFlags(pName, &dwFlags);
			dwFlags |= PORTAL_OPEN;
			g_pLTServer->SetPortalFlags(pName, dwFlags);
		}
	}

	if (m_bClosePortal)
	{
		char* pName = g_pLTServer->GetStringData(m_hstrPortalName);
		if (pName)
		{
			uint32 dwFlags = 0;
			g_pLTServer->GetPortalFlags(pName, &dwFlags);
			dwFlags &= ~PORTAL_OPEN;
			g_pLTServer->SetPortalFlags(pName, dwFlags);
		}
	}

	if (m_bDamagePlayer)
	{
		DoDamage();
	}
}

LTBOOL CMultiTrigger::Update()
{
	LTFLOAT fTime = g_pLTServer->GetTime();

	if (m_bOn && m_bRunning)
	{
		m_fElapsed = fTime - m_fStartTime;

		if (m_fElapsed >= m_fTimeTillFade)
		{
			if ((m_bFadeOut || m_bFadeIn) && !m_bFadeStarted)
			{
				m_bFadeNow = LTTRUE;
			}
		}

		if (m_fElapsed >= m_fTimeTillDeath)
		{
			if ((m_bKillPlayer || m_bKillPlayerNoSplash) && !m_bKilled)
			{
				m_bDeathNow = LTTRUE;
			}
		}

		if (m_bFadePending && m_bFadeNow)
		{
			DoFade();
			m_bFadePending = LTFALSE;
		}

		if (m_bDeathPending && m_bDeathNow)
		{
			DoDamage();
			m_bDeathPending = LTFALSE;
		}

		if (m_bLoadLevel && m_bFadeStarted && m_fElapsed >= m_fTimeTillLoad)
		{
			LoadTheLevel();
		}
	}

	if (m_fElapsed > m_fActivationDelay && !m_bDeathPending && !m_bFadePending)
	{
		if ((m_bDamagePlayer && m_bDamaged) || ((m_bKillPlayer || m_bKillPlayerNoSplash) && m_bKilled))
		{
			if (!m_bKilled)
			{
				m_bTriggered = LTFALSE;
			}
		}
	}

	SetNextUpdate(0.01f);

	return LTTRUE;
}

LTBOOL CMultiTrigger::InitialUpdate()
{
	g_pLTServer->SetObjectDims(m_hObject, &m_vDims);
	g_pLTServer->SetObjectFlags(m_hObject, m_dwFlags);
	g_pLTServer->SetObjectUserFlags(m_hObject, 0x400000);

	if (m_bStartOn)
	{
		m_bOn = LTTRUE;
	}

	if (m_bStartActive)
	{
		m_bRunning = LTTRUE;
		Trigger();
	}

	if (m_bDamagePlayer && m_fDamage >= 100.0f)
	{
		m_bKillPlayer = LTTRUE;
		m_bDamagePlayer = LTFALSE;
	}

	SetNextUpdate(0.01f);

	return LTTRUE;
}

void CMultiTrigger::Remove()
{
	if (!m_bRemoved)
	{
		g_pLTServer->RemoveObject(m_hObject);
		m_bRemoved = LTTRUE;
	}
}

void CMultiTrigger::LoadTheLevel()
{
	if (!m_hstrLevelToLoad)
	{
		m_hstrLevelToLoad = g_pLTServer->CreateString("EndGame");
	}

	if (!m_hstrStartPoint)
	{
		m_hstrStartPoint = g_pLTServer->CreateString("GameStartPoint0");
	}

	HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0x89);
	g_pLTServer->WriteToMessageHString(hMsg, m_hstrLevelToLoad);
	g_pLTServer->WriteToMessageHString(hMsg, m_hstrStartPoint);
	g_pLTServer->EndMessage2(hMsg, 2);
}

void CMultiTrigger::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	CTrigger::Save(hWrite, dwSaveFlags);
	// By its members, because the offsets differ on x64
	hWrite->WriteRaw(&m_bSaveMark2 + 1, (uint8*)(&m_dw19c) - (uint8*)(&m_bSaveMark2 + 1));
	hWrite->WriteHString(m_hstrLevelToLoad);
	hWrite->WriteHString(m_hstrStartPoint);
}

void CMultiTrigger::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	CTrigger::Load(hRead, dwLoadFlags);
	// By its members, because the offsets differ on x64
	hRead->ReadRawFL(&m_bSaveMark2 + 1, (uint8*)(&m_dw19c) - (uint8*)(&m_bSaveMark2 + 1));
	hRead->ReadHStringFL(m_hstrLevelToLoad);
	hRead->ReadHStringFL(m_hstrStartPoint);
}
