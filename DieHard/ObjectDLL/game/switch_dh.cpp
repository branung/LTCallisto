// Die Hard's Switch, after NOLF's Switch.cpp, whose functions it keeps where Die Hard's are
// NOLF's. Its differences from NOLF:
//  * The base is Die Hard's CDoor, and SetOpening takes CDoor's argument.
//  * Save and Load are the virtual slots 10 and 11, writing the four strings through the
//    message and then calling CDoor's. EngineMessageFn handles no save or load message.
//  * The activate user flag is Die Hard's 0x100000.
// Its property array is generated in props_dh.cpp and repeated here for the class macros.

#include "dh/Door.h"

#define MID_TRIGGER_DH	1000

LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, HSTRING hName, HSTRING hMsg);

class Switch : public CDoor
{
	public :

		Switch();
		virtual ~Switch();

	protected :

		virtual uint32	EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
		virtual void	Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
		virtual void	Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
		virtual void	SetClosing();
		virtual void	SetOpening(LTBOOL bChangeDir=LTFALSE);

	private :

		LTBOOL	ReadProp(ObjectCreateStruct *pStruct);
		void	InitialUpdate();

		HSTRING		m_hstrOnTriggerTarget;
		HSTRING		m_hstrOnTriggerMessage;
		HSTRING		m_hstrOffTriggerTarget;
		HSTRING		m_hstrOffTriggerMessage;
};

BEGIN_CLASS(Switch)
	ADD_VECTORPROP_VAL_FLAG(SoundPos, 0.0f, 0.0f, 0.0f, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(PortalName, "", PF_HIDDEN)
	ADD_BOOLPROP_FLAG(LoopSounds, LTFALSE, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(OpenSound, "", PF_HIDDEN)
	ADD_STRINGPROP_FLAG(CloseSound, "", PF_HIDDEN)
	ADD_REALPROP_FLAG(OpenWaitTime, 4.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(CloseWaitTime, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(ClosingSpeed, 0.0f, PF_HIDDEN)
	ADD_BOOLPROP(AITriggerable, 1)
	ADD_REALPROP_FLAG(Speed, 200.0f, PF_HIDDEN)
	PROP_DEFINEGROUP(StateFlags, PF_GROUP4)
		ADD_BOOLPROP_FLAG(ActivateTrigger, LTTRUE, PF_GROUP4)
		ADD_BOOLPROP_FLAG(StartOpen, LTFALSE, PF_GROUP4)
		ADD_BOOLPROP_FLAG(TriggerClose, LTTRUE, PF_GROUP4)
		ADD_BOOLPROP_FLAG(RemainsOpen, LTTRUE, PF_GROUP4)
		ADD_BOOLPROP_FLAG(ForceMove, LTTRUE, PF_GROUP4)
	ADD_REALPROP(MoveDelay, 0.0f)
	ADD_REALPROP(MoveDist, 4.0f)
	ADD_VECTORPROP_VAL(MoveDir, 0.0f, 0.0f, 0.0f)
	ADD_STRINGPROP(OnSound, "Snd\\Switch\\01On.wav")
	ADD_STRINGPROP(OnTriggerTarget, "")
	ADD_STRINGPROP(OnTriggerMessage, "TRIGGER")
	ADD_STRINGPROP(OffSound, "Snd\\Switch\\01Off.wav")
	ADD_STRINGPROP(OffTriggerTarget, "")
	ADD_STRINGPROP(OffTriggerMessage, "TRIGGER")
	ADD_REALPROP(OnWaitTime, 0.0f)
	ADD_REALPROP(OnMoveSpeed, 300.0f)
	ADD_REALPROP(OffMoveSpeed, 0.0f)
	ADD_REALPROP(OffWaitTime, 0.0f)
END_CLASS_DEFAULT(Switch, CDoor, NULL, NULL)

Switch::Switch() : CDoor()
{
	m_hstrOnTriggerTarget   = LTNULL;
	m_hstrOnTriggerMessage  = LTNULL;
	m_hstrOffTriggerTarget  = LTNULL;
	m_hstrOffTriggerMessage = LTNULL;
}

Switch::~Switch()
{
	ILTServer* pServerDE = GetServerDE();

	if (m_hstrOnTriggerTarget)
	{
		pServerDE->FreeString(m_hstrOnTriggerTarget);
		m_hstrOnTriggerTarget = NULL;
	}

	if (m_hstrOnTriggerMessage)
	{
		pServerDE->FreeString(m_hstrOnTriggerMessage);
		m_hstrOnTriggerMessage = NULL;
	}

	if (m_hstrOffTriggerTarget)
	{
		pServerDE->FreeString(m_hstrOffTriggerTarget);
		m_hstrOffTriggerTarget = NULL;
	}

	if (m_hstrOffTriggerMessage)
	{
		pServerDE->FreeString(m_hstrOffTriggerMessage);
		m_hstrOffTriggerMessage = NULL;
	}
}

uint32 Switch::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			uint32 dwRet = CDoor::EngineMessageFn(messageID, pData, fData);

			if (fData == PRECREATE_WORLDFILE)
			{
				ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
				ReadProp(pStruct);
				pStruct->m_Flags |= FLAG_RAYHIT;
			}

			return dwRet;
		}
		break;

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				uint32 dwRet = CDoor::EngineMessageFn(messageID, pData, fData);
				InitialUpdate();
				return dwRet;
			}
		}
		break;

		default : break;
	}

	return CDoor::EngineMessageFn(messageID, pData, fData);
}

LTBOOL Switch::ReadProp(ObjectCreateStruct *)
{
	ILTServer* pServerDE = GetServerDE();
	if (!pServerDE) return LTFALSE;

	GenericProp genProp;

	if (g_pLTServer->GetPropGeneric("OnTriggerTarget", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrOnTriggerTarget = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("OnTriggerMessage", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrOnTriggerMessage = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("OffTriggerTarget", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrOffTriggerTarget = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("OffTriggerMessage", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrOffTriggerMessage = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	// Just new names for door data members...

	if (g_pLTServer->GetPropGeneric("OnSound", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrOpenSound = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("OffSound", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrCloseSound = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	pServerDE->GetPropReal("OnWaitTime", &m_fOpenWaitTime);
	pServerDE->GetPropReal("OnMoveSpeed", &m_fSpeed);
	pServerDE->GetPropReal("OffWaitTime", &m_fCloseWaitTime);
	pServerDE->GetPropReal("OffMoveSpeed", &m_fClosingSpeed);

	m_fClosingSpeed = m_fClosingSpeed ? m_fClosingSpeed : m_fSpeed;

	return LTTRUE;
}

void Switch::SetOpening(LTBOOL bChangeDir)
{
	if (m_hstrOnTriggerTarget && m_hstrOnTriggerMessage)
	{
		SendTriggerMsgToObjects(this, m_hstrOnTriggerTarget, m_hstrOnTriggerMessage);
	}

	CDoor::SetOpening(bChangeDir);
}

void Switch::SetClosing()
{
	if (m_hstrOffTriggerTarget && m_hstrOffTriggerMessage)
	{
		SendTriggerMsgToObjects(this, m_hstrOffTriggerTarget, m_hstrOffTriggerMessage);
	}

	CDoor::SetClosing();
}

void Switch::InitialUpdate()
{
	ILTServer* pServerDE = GetServerDE();
	if (!pServerDE) return;

	uint32 dwUsrFlgs = g_pLTServer->GetObjectUserFlags(m_hObject);
	g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlgs | 0x100000);
}

void Switch::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteHString(m_hstrOnTriggerTarget);
	hWrite->WriteHString(m_hstrOnTriggerMessage);
	hWrite->WriteHString(m_hstrOffTriggerTarget);
	hWrite->WriteHString(m_hstrOffTriggerMessage);

	CDoor::Save(hWrite, dwSaveFlags);
}

void Switch::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	hRead->ReadHStringFL(m_hstrOnTriggerTarget);
	hRead->ReadHStringFL(m_hstrOnTriggerMessage);
	hRead->ReadHStringFL(m_hstrOffTriggerTarget);
	hRead->ReadHStringFL(m_hstrOffTriggerMessage);

	CDoor::Load(hRead, dwLoadFlags);
}
