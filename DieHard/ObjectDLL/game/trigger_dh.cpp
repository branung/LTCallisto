// Die Hard's CTrigger, after NOLF's Trigger.cpp, whose structure (ReadProp's property loop,
// Update, the delayed activation and the activation counter) it keeps

#include "trigger_dh.h"
#include <stdio.h>
#include <string.h>

LTBOOL IsPlayer(HOBJECT hObject);
LTFLOAT GetRandom(LTFLOAT min, LTFLOAT max);
// NOLF ServerUtilities' HSTRING overload
LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, HSTRING hName, HSTRING hMsg);

#include "dh/ServerSoundMgr.h"

BEGIN_CLASS(CTrigger)
	ADD_VECTORPROP_VAL_FLAG(Dims, 16.0f, 16.0f, 16.0f, PF_DIMS)
	ADD_LONGINTPROP(NumberOfActivations, 1)
	ADD_REALPROP(SendDelay, 0.0f)
	ADD_REALPROP(TriggerDelay, 3.0f)

	PROP_DEFINEGROUP(Targets, PF_GROUP1)
		ADD_STRINGPROP_FLAG(TargetName1, "", PF_GROUP1|PF_OBJECTLINK)
		ADD_STRINGPROP_FLAG(MessageName1, "TRIGGER", PF_GROUP1)
		ADD_STRINGPROP_FLAG(TargetName2, "", PF_GROUP1|PF_OBJECTLINK)
		ADD_STRINGPROP_FLAG(MessageName2, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(TargetName3, "", PF_GROUP1|PF_OBJECTLINK)
		ADD_STRINGPROP_FLAG(MessageName3, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(TargetName4, "", PF_GROUP1|PF_OBJECTLINK)
		ADD_STRINGPROP_FLAG(MessageName4, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(TargetName5, "", PF_GROUP1|PF_OBJECTLINK)
		ADD_STRINGPROP_FLAG(MessageName5, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(TargetName6, "", PF_GROUP1|PF_OBJECTLINK)
		ADD_STRINGPROP_FLAG(MessageName6, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(TargetName7, "", PF_GROUP1|PF_OBJECTLINK)
		ADD_STRINGPROP_FLAG(MessageName7, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(TargetName8, "", PF_GROUP1|PF_OBJECTLINK)
		ADD_STRINGPROP_FLAG(MessageName8, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(TargetName9, "", PF_GROUP1|PF_OBJECTLINK)
		ADD_STRINGPROP_FLAG(MessageName9, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(TargetName10, "", PF_GROUP1|PF_OBJECTLINK)
		ADD_STRINGPROP_FLAG(MessageName10, "", PF_GROUP1)

	PROP_DEFINEGROUP(RotatingObject, PF_GROUP2)
		ADD_STRINGPROP_FLAG(RotatingObject1, "", PF_GROUP2|PF_OBJECTLINK)

	ADD_BOOLPROP(TimedTrigger, LTFALSE)
	ADD_REALPROP(MinTriggerTime, 0.0f)
	ADD_REALPROP(MaxTriggerTime, 10.0f)
	ADD_LONGINTPROP(ActivationCount, 1)
	ADD_BOOLPROP(Locked, 0)
	ADD_STRINGPROP_FLAG(ActivationSound, "", PF_FILENAME)
	ADD_REALPROP_FLAG(SoundRadius, 200.0f, PF_RADIUS)
	ADD_BOOLPROP(AttachedToRotating, 0)
	ADD_BOOLPROP(AITriggerable, 0)
	ADD_BOOLPROP(PlayerTriggerable, 1)
END_CLASS_DEFAULT(CTrigger, GameBase, NULL, NULL)

static char *g_szTrigger = "TRIGGER";

// NOLF's ServerUtilities.h
#define MAX_OBJECT_ARRAY_SIZE			32

#define UPDATE_DELTA					0.1f
#define TRIGGER_DEACTIVATION_TIME		0.001f

CTrigger::CTrigger() : GameBase()
{
	m_vDims.Init(5.0f, 5.0f, 5.0f);

	for (int i=0; i < MAX_NUM_MESSAGES; i++)
	{
		m_hstrTargetName[i] = LTNULL;
		m_hstrMessageName[i] = LTNULL;
	}

	m_hstrRotatingObject	= LTNULL;
	m_fNextTriggerTime		= 0.0f;
	m_nCurrentActivation	= 0;
	m_fMinTriggerTime		= 0.0f;
	m_nActivationCount		= 1;
	m_nNumActivations		= 1;
	m_fMaxTriggerTime		= 1.0f;
	m_nNumTimesActivated	= 0;
	m_bTimedTrigger			= LTFALSE;
	m_fLastTouchTime		= 0.0f;
	m_bA8					= LTFALSE;
	m_bDelayingActivate		= LTFALSE;
	m_fTriggerDelay			= 0.0f;
	m_bTouchNotifyActivation= LTFALSE;
	m_bLocked				= LTFALSE;
	m_fStartDelayTime		= 0.0f;
	m_bActive				= LTTRUE;
	m_hstrActivationSound	= LTNULL;
	m_fSendDelay			= 0.0f;
	m_hTouchObject			= LTNULL;
	m_bAttached				= LTFALSE;
	m_bAITriggerable		= LTFALSE;
	m_bPlayerTriggerable	= LTTRUE;
	m_dwFlags				= (FLAG_TOUCH_NOTIFY | FLAG_GOTHRUWORLD);
	m_fSoundRadius			= 200.0f;
}

CTrigger::~CTrigger()
{
}

uint32 CTrigger::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_UPDATE:
		{
			if (!Update())
			{
				g_pLTServer->RemoveObject(m_hObject);
			}
		}
		break;

		case MID_TOUCHNOTIFY:
		{
			ObjectTouch((HOBJECT)pData);
		}
		break;

		case MID_PRECREATE:
		{
			ObjectCreateStruct *pStruct = (ObjectCreateStruct *)pData;
			if (!pStruct) return 0;

			if (fData == PRECREATE_WORLDFILE)
			{
				ReadProp(pStruct);
			}

			// DIEHARD: NOLF sets m_UserData here
		}
		break;

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				InitialUpdate();
			}

			CacheFiles();
		}
		break;

		default : break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

uint32 CTrigger::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

LTBOOL CTrigger::InitialUpdate()
{
	g_pLTServer->SetObjectDims(m_hObject, &m_vDims);
	g_pLTServer->SetObjectFlags(m_hObject, m_dwFlags);
	g_pLTServer->SetObjectUserFlags(m_hObject, 0x400000);

	if (m_bTimedTrigger)
	{
		SetNextUpdate(UPDATE_DELTA);
	}
	else
	{
		SetNextUpdate(0.0f);
	}

	return LTTRUE;
}

LTBOOL CTrigger::Update()
{
	if (m_bTimedTrigger)
	{
		LTFLOAT fTime = g_pLTServer->GetTime();
		if (fTime > m_fNextTriggerTime)
		{
			m_fNextTriggerTime = fTime + GetRandom(m_fMinTriggerTime, m_fMaxTriggerTime);
			DoTrigger(LTNULL, LTFALSE);
		}
	}

	if (m_bDelayingActivate)
	{
		UpdateDelayingActivate();
	}
	else
	{
		m_bActive = LTTRUE;

		if (m_bTimedTrigger)
		{
			SetNextUpdate(UPDATE_DELTA);
		}
		else
		{
			SetNextUpdate(0.0f);
		}
	}

	return LTTRUE;
}

void CTrigger::ObjectTouch(HOBJECT hObj)
{
	HCLASS hClassPlayer = g_pLTServer->GetClass("CPlayerObj");
	HCLASS hClassObj = g_pLTServer->GetObjectClass(hObj);

	m_hTouchObject = hObj;

	if (!IsPlayer(hObj)) return;

	LTFLOAT fTime = g_pLTServer->GetTime();

	if (fTime >= m_fLastTouchTime + m_fTriggerDelay)
	{
		m_fLastTouchTime = fTime;

		if (m_bAttached)
		{
			char* pObjName = g_pLTServer->GetStringData(m_hstrRotatingObject);

			ObjArray <HOBJECT, MAX_OBJECT_ARRAY_SIZE> objArray;
			g_pLTServer->FindNamedObjects(pObjName, objArray);

			int nNum = objArray.NumObjects();
			if (!nNum) return;

			for (int i=0; i < nNum; i++)
			{
				HMESSAGEWRITE hMsg = g_pLTServer->StartMessageToObject(this, objArray.GetObject(i), 0x3f0);
				g_pLTServer->WriteToMessageObject(hMsg, hObj);
				g_pLTServer->EndMessage(hMsg);
			}
		}

		if (m_bPlayerTriggerable && IsPlayer(hObj))
		{
			DoTrigger(hObj, LTTRUE);
		}
	}
}

void CTrigger::CacheFiles()
{
	if (m_hstrActivationSound)
	{
		char* pFile = g_pLTServer->GetStringData(m_hstrActivationSound);
		if (pFile)
		{
			g_pLTServer->CacheFile(FT_SOUND, pFile);
		}
	}
}

void CTrigger::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (_stricmp(szMsg, g_szTrigger) == 0)
	{
		DoTrigger(hSender, LTFALSE);
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

void CTrigger::DoTrigger(HOBJECT hObj, LTBOOL bTouchNotify)
{
	m_bTouchNotifyActivation = bTouchNotify;

	if (m_hObject != m_hTouchObject)
	{
		g_pLTServer->CreateInterObjectLink(m_hObject, m_hTouchObject);
	}

	if (m_bActive)
	{
		if (!m_bLocked)
		{
			RequestActivate();
		}
	}
}

void CTrigger::UpdateDelayingActivate()
{
	if (!m_bDelayingActivate) return;

	LTFLOAT fTime = g_pLTServer->GetTime();

	if (fTime >= m_fStartDelayTime + m_fSendDelay)
	{
		Activate();
		m_bDelayingActivate = LTFALSE;
		m_bActive			= LTTRUE;
	}
	else
	{
		SetNextUpdate(TRIGGER_DEACTIVATION_TIME);
	}
}

LTBOOL CTrigger::Activate()
{
	if (m_bTimedTrigger)
	{
		SetNextUpdate(UPDATE_DELTA);
	}
	else
	{
		SetNextUpdate(m_fTriggerDelay);
	}

	if (++m_nCurrentActivation < m_nActivationCount)
	{
		return LTFALSE;
	}
	else
	{
		m_nCurrentActivation = 0;
	}

	if (m_nNumActivations > 0)
	{
		if (m_nNumTimesActivated >= m_nNumActivations)
		{
			return LTFALSE;
		}

		m_nNumTimesActivated++;
	}

	if (m_hstrActivationSound)
	{
		char* pSound = g_pLTServer->GetStringData(m_hstrActivationSound);
		if (pSound && pSound[0] != '\0')
		{
			g_pServerSoundMgr->PlaySoundFromObject(m_hObject, pSound, m_fSoundRadius, SOUNDPRIORITY_MISC_HIGH);
		}
	}

	for (int i=0; i < MAX_NUM_MESSAGES; i++)
	{
		if (m_hstrTargetName[i] && m_hstrMessageName[i])
		{
			SendTriggerMsgToObjects(this, m_hstrTargetName[i], m_hstrMessageName[i]);
		}
	}

	return LTTRUE;
}

LTBOOL CTrigger::ReadProp(ObjectCreateStruct *pData)
{
	if (!pData) return LTFALSE;

	const int nMaxFilesize = 500;
	char buf[nMaxFilesize + 1];
	buf[0] = '\0';

	char propName[50];
	for (int i=0; i < MAX_NUM_MESSAGES; i++)
	{
		sprintf(propName, "TargetName%d", i+1);
		buf[0] = '\0';
		if (g_pLTServer->GetPropString(propName, buf, nMaxFilesize) == LT_OK)
		{
			if (buf[0] && strlen(buf))
			{
				m_hstrTargetName[i] = g_pLTServer->CreateString(buf);
			}
		}

		sprintf(propName, "MessageName%d", i+1);
		buf[0] = '\0';
		if (g_pLTServer->GetPropString(propName, buf, nMaxFilesize) == LT_OK)
		{
			if (buf[0] && strlen(buf))
			{
				m_hstrMessageName[i] = g_pLTServer->CreateString(buf);
			}
		}
	}

	buf[0] = '\0';
	g_pLTServer->GetPropString("ActivationSound", buf, nMaxFilesize);
	if (buf[0] && strlen(buf)) m_hstrActivationSound = g_pLTServer->CreateString(buf);

	g_pLTServer->GetPropVector("Dims", &m_vDims);
	g_pLTServer->GetPropReal("TriggerDelay", &m_fTriggerDelay);
	g_pLTServer->GetPropReal("SendDelay", &m_fSendDelay);
	g_pLTServer->GetPropReal("SoundRadius", &m_fSoundRadius);
	g_pLTServer->GetPropBool("Locked", &m_bLocked);

	long nLongVal;
	g_pLTServer->GetPropLongInt("ActivationCount", &nLongVal);
	m_nActivationCount = nLongVal;

	g_pLTServer->GetPropLongInt("NumberOfActivations", &nLongVal);
	m_nNumActivations = nLongVal;

	g_pLTServer->GetPropBool("TimedTrigger", &m_bTimedTrigger);
	g_pLTServer->GetPropReal("MinTriggerTime", &m_fMinTriggerTime);
	g_pLTServer->GetPropReal("MaxTriggerTime", &m_fMaxTriggerTime);

	g_pLTServer->GetPropBool("AttachedToRotating", &m_bAttached);
	g_pLTServer->GetPropBool("AITriggerable", &m_bAITriggerable);
	g_pLTServer->GetPropBool("PlayerTriggerable", &m_bPlayerTriggerable);

	sprintf(propName, "RotatingObject%d", 1);
	buf[0] = '\0';
	if (g_pLTServer->GetPropString(propName, buf, nMaxFilesize) == LT_OK)
	{
		m_hstrRotatingObject = g_pLTServer->CreateString(buf);
	}

	m_fNextTriggerTime = g_pLTServer->GetTime() + m_fMinTriggerTime;

	return LTTRUE;
}

void CTrigger::RequestActivate()
{
	if (m_bActive)
	{
		SetNextUpdate(TRIGGER_DEACTIVATION_TIME);
		m_fStartDelayTime = g_pLTServer->GetTime();

		m_bActive			= LTFALSE;
		m_bDelayingActivate = LTTRUE;
	}
}

void CTrigger::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	// By its members, because the offsets differ on x64
	hWrite->WriteRaw(&m_bSaveMark + 1, (uint8*)(&m_dwE8) - (uint8*)(&m_bSaveMark + 1));
	hWrite->WriteHString(m_hstrActivationSound);
	hWrite->WriteHString(m_hstrRotatingObject);
	hWrite->WriteObject(m_hTouchObject);

	int nCount = 0;
	int i;
	for (i=0; i < MAX_NUM_MESSAGES; i++)
	{
		if (m_hstrTargetName[i] && m_hstrMessageName[i])
		{
			nCount++;
		}
	}

	hWrite->WriteWord(nCount);

	for (i=0; i < MAX_NUM_MESSAGES; i++)
	{
		if (m_hstrTargetName[i] && m_hstrMessageName[i])
		{
			hWrite->WriteHString(m_hstrTargetName[i]);
			hWrite->WriteHString(m_hstrMessageName[i]);
		}
	}
}

void CTrigger::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	// By its members, because the offsets differ on x64
	hRead->ReadRawFL(&m_bSaveMark + 1, (uint8*)(&m_dwE8) - (uint8*)(&m_bSaveMark + 1));
	hRead->ReadHStringFL(m_hstrActivationSound);
	hRead->ReadHStringFL(m_hstrRotatingObject);
	hRead->ReadObjectFL(m_hTouchObject);

	uint16 nCount;
	hRead->ReadWordFL(nCount);

	for (int i=0; i < MAX_NUM_MESSAGES; i++)
	{
		if (i < nCount)
		{
			hRead->ReadHStringFL(m_hstrTargetName[i]);
			hRead->ReadHStringFL(m_hstrMessageName[i]);
		}
		else
		{
			m_hstrTargetName[i] = LTNULL;
			m_hstrMessageName[i] = LTNULL;
		}
	}
}
