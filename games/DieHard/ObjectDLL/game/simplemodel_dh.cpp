// Die Hard's CSimpleModel, a model the scripts drive.
//  * A TriggerMsg "ANIM <name>" or "ANIMLOOP <name>" plays an animation, once or looped.
//    CPlayerObj keeps one as its script model and points it at the player with DH_Attach:
//    an attached model passes every object message on to the object it follows, and sends
//    it each trigger message as MID_TRIGGER.
//  * Its model and skin default to props\models\box.ltb and none, and PRECREATE
//    makes it visible and solid whatever the level says.
//  * GameBase's slots 10 and 11 save and load its state raw and the followed object.

#include "gamebase_dh.h"
#include "iltcommon.h"
#include <string.h>

// Die Hard's property reader
void SetPropSource(uint32 dwSource);
LTBOOL GetPropString(const char* pName, char* pBuf);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);

#include "simplemodel_dh.h"

BEGIN_CLASS(CSimpleModel)
	ADD_STRINGPROP_FLAG(ModelFile, "", PF_DIMS | PF_LOCALDIMS | PF_FILENAME)
	ADD_STRINGPROP_FLAG(SkinFile, "", PF_FILENAME)
	ADD_BOOLPROP(MoveToFloor, LTTRUE)
	ADD_BOOLPROP(Solid, LTFALSE)
END_CLASS_DEFAULT(CSimpleModel, GameBase, LTNULL, LTNULL)

// The arguments a trigger message parses into (ILTServer::Parse)
static char*	s_pDHCommandPos;
static char		s_DHArgBuffer[PARSE_MAXTOKENS*PARSE_MAXTOKENSIZE];
static char*	s_DHArgPointers[64];

CSimpleModel::CSimpleModel() : GameBase(OT_MODEL)
{
	m_bMoveToFloor = LTFALSE;
	strcpy(m_szModel, "props\\models\\box.ltb");
	m_szSkin[0] = 0;
	m_hFollow = LTNULL;
	m_bOn = LTFALSE;
}

CSimpleModel::~CSimpleModel()
{
}

uint32 CSimpleModel::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;

			m_bMoveToFloor = LTFALSE;
			strcpy(m_szModel, pStruct->m_Filename);
			strcpy(m_szSkin, pStruct->m_SkinName);
			pStruct->m_Flags |= 0x280101;

			ReadProp(pStruct);

			strcpy(pStruct->m_Filename, m_szModel);
			strcpy(pStruct->m_SkinName, m_szSkin);
		}
		break;

		case MID_INITIALUPDATE:
		{
			g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
		}
		break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

uint32 CSimpleModel::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	if (m_hFollow)
	{
		return ((BaseClass*)g_pLTServer->HandleToObject(m_hFollow))->ObjectMessageFn(hSender, messageID, hRead);
	}

	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

void CSimpleModel::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData) SetPropSource(pStruct->m_UserData);

	DH_GetPropBool("MoveToFloor", &m_bMoveToFloor);
	GetPropString("ModelFile", m_szModel);
	GetPropString("SkinFile", m_szSkin);
	m_bOn = LTFALSE;

	if (pStruct->m_UserData) SetPropSource(0);
}

// Sets the model and skin (either may be null to keep the old one) and the
// object to follow.
void CSimpleModel::DH_Attach(char* szModel, char* szSkin, HOBJECT hFollow, LTBOOL bOn)
{
	m_bOn = bOn;

	if (szModel) strcpy(m_szModel, szModel);
	if (szSkin) strcpy(m_szSkin, szSkin);

	ObjectCreateStruct theStruct;
	strcpy(theStruct.m_Filename, m_szModel);
	strcpy(theStruct.m_SkinName, m_szSkin);
	g_pLTServer->Common()->SetObjectFilenames(m_hObject, &theStruct);

	m_hFollow = hFollow;
}

void CSimpleModel::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (m_hFollow)
	{
		HSTRING hMsg = g_pLTServer->CreateString((char*)szMsg);
		HMESSAGEWRITE hMessage = g_pLTServer->StartMessageToObject(this, m_hFollow, MID_TRIGGER);
		g_pLTServer->WriteToMessageHString(hMessage, hMsg);
		g_pLTServer->EndMessage(hMessage);
		g_pLTServer->FreeString(hMsg);
	}

	char* pCommand = (char*)szMsg;
	int nArgs;
	LTBOOL bMore;
	do
	{
		bMore = g_pLTServer->Parse(pCommand, &s_pDHCommandPos, s_DHArgBuffer, s_DHArgPointers, &nArgs);

		if (stricmp(s_DHArgPointers[0], "ANIM") == 0)
		{
			g_pLTServer->SetModelLooping(m_hObject, LTFALSE);
			g_pLTServer->SetModelAnimation(m_hObject, g_pLTServer->GetAnimIndex(m_hObject, s_DHArgPointers[1]));
		}
		else if (stricmp(s_DHArgPointers[0], "ANIMLOOP") == 0)
		{
			g_pLTServer->SetModelLooping(m_hObject, LTTRUE);
			g_pLTServer->SetModelAnimation(m_hObject, g_pLTServer->GetAnimIndex(m_hObject, s_DHArgPointers[1]));
		}

		pCommand = s_pDHCommandPos;
	}
	while (bMore);

	GameBase::TriggerMsg(hSender, szMsg);
}

void CSimpleModel::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the offsets differ on x64
	hWrite->WriteRaw(m_b29, (uint8*)(&m_dw23c) - (uint8*)(m_b29));
	hWrite->WriteObject(m_hFollow);
}

void CSimpleModel::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the offsets differ on x64
	hRead->ReadRawFL(m_b29, (uint8*)(&m_dw23c) - (uint8*)(m_b29));
	hRead->ReadObjectFL(m_hFollow);
}
