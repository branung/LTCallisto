// Die Hard's Key, after NOLF's Key.cpp, whose properties and member functions it keeps.
// Its differences from NOLF:
//  * Key derives from Die Hard's GameBase, not BaseClass.
//  * Properties are read on any MID_PRECREATE but a savegame (NOLF: only
//    PRECREATE_WORLDFILE), and InitialUpdate is inlined into EngineMessageFn.
//  * GameBase's slots 10 and 11 save and load the key raw.

#include "dh/Key.h"

BEGIN_CLASS(Key)
	ADD_REALPROP(TimeStamp, 0.0f)
	ADD_STRINGPROP(SoundName, "")
	ADD_REALPROP_FLAG(SoundRadius, 0.0f,PF_RADIUS)
	ADD_STRINGPROP(MessageTarget, "")
	ADD_STRINGPROP(MessageName, "")
	ADD_STRINGPROP(BPrintMessage, "")
	ADD_VECTORPROP_FLAG(BezierPrev, PF_BEZIERPREVTANGENT)
	ADD_VECTORPROP_FLAG(BezierNext, PF_BEZIERNEXTTANGENT)
	ADD_LONGINTPROP(LightFrames, 1)
END_CLASS_DEFAULT(Key, GameBase, NULL, NULL)

Key::Key() : GameBase(OT_NORMAL)
{
	m_fTimeStamp		= 0.0f;
	m_fSoundRadius		= 0.0f;
	m_hstrSoundName		= NULL;
	m_hstrMessageTarget = NULL;
	m_hstrMessageName	= NULL;
	m_hstrBPrintMessage = NULL;
	m_vPitchYawRoll.Init();

	m_BezierPrevTangent.Init();
	m_BezierNextTangent.Init();

	m_LightFrames = 1;
}

Key::~Key()
{
	ILTServer* pServerDE = g_pLTServer;
	if (pServerDE)
	{
		if (m_hstrSoundName) pServerDE->FreeString (m_hstrSoundName);
		if (m_hstrMessageTarget) pServerDE->FreeString (m_hstrMessageTarget);
		if (m_hstrMessageName) pServerDE->FreeString (m_hstrMessageName);
		if (m_hstrBPrintMessage) pServerDE->FreeString (m_hstrBPrintMessage);
	}
}

uint32 Key::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_PRECREATE:
		{
			if (fData != PRECREATE_SAVEGAME)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}

			break;
		}

		case MID_INITIALUPDATE:
		{
			InitialUpdate((LTVector *)pData);
			break;
		}

		default : break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

LTBOOL Key::ReadProp(ObjectCreateStruct *)
{
	ILTServer* pServerDE = g_pLTServer;
	if (!pServerDE) return LTFALSE;

	GenericProp genProp;

	pServerDE->GetPropReal("TimeStamp", &m_fTimeStamp);
	pServerDE->GetPropReal("SoundRadius", &m_fSoundRadius);

	if (pServerDE->GetPropGeneric("SoundName", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrSoundName = pServerDE->CreateString(genProp.m_String);
		}
	}

	if (pServerDE->GetPropGeneric("MessageTarget", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrMessageTarget = pServerDE->CreateString(genProp.m_String);
		}
	}

	if (pServerDE->GetPropGeneric("MessageName", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrMessageName = pServerDE->CreateString(genProp.m_String);
		}
	}

	if (pServerDE->GetPropGeneric("BPrintMessage", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrBPrintMessage = pServerDE->CreateString(genProp.m_String);
		}
	}

	pServerDE->GetPropRotationEuler("Rotation", &m_vPitchYawRoll);

	if (pServerDE->GetPropGeneric("BezierPrev", &genProp) == LT_OK)
	{
		m_BezierPrevTangent = genProp.m_Vec;
	}

	if (pServerDE->GetPropGeneric("BezierNext", &genProp) == LT_OK)
	{
		m_BezierNextTangent = genProp.m_Vec;
	}

	if (pServerDE->GetPropGeneric("LightFrames", &genProp) == LT_OK)
	{
		m_LightFrames = genProp.m_Long;
	}

	return LTTRUE;
}

void Key::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the offsets differ on x64
	hWrite->WriteRaw((uint8*)&m_dw24 + 1, (uint8*)(&m_dw68) - (uint8*)((uint8*)&m_dw24 + 1));
}

void Key::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the offsets differ on x64
	hRead->ReadRawFL((uint8*)&m_dw24 + 1, (uint8*)(&m_dw68) - (uint8*)((uint8*)&m_dw24 + 1));
}
