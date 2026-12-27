// FireHoseBox, the hose reel the player takes the hose from, which NOLF does not have. "ACTIVATE" plays
// "firehose_spindle", marks the object and sends the client its points; "OFF" (or a jump, with CanJumpOff) sends "OFF".

#include "gamebase_dh.h"
#include "iltcommon.h"
#include "iltphysics.h"
#include <string.h>

// Points Die Hard's property reader at the create struct's data
void SetPropSource(uint32 dwUserData);

// Reads a named string property into an HSTRING
void DH_GetPropHString(const char* pName, HSTRING* phStr);
// Answers a named bool property
LTBOOL DH_PropIsSet(const char* pName);
// Bit 10 of the player's control flags (aiglue_dh.cpp)
LTBOOL DH_IsPlayerJumpOn();

#include "firehosebox_dh.h"

BEGIN_CLASS(FireHoseBox)
	ADD_STRINGPROP_FLAG(ModelFile, "Props\\Models\\firehose_spindle\\firehose_spindle.ltb", 0x4014)
	ADD_STRINGPROP_FLAG(SkinFile, "Props\\Textures\\misc\\firehose_spindle\\firehose_spindle.dtx", 0x4000)
	ADD_BOOLPROP(CanJumpOff, LTTRUE)
	ADD_BOOLPROP(Visible, LTTRUE)
	ADD_BOOLPROP(Solid, LTTRUE)
END_CLASS_DEFAULT(FireHoseBox, GameBase, LTNULL, LTNULL)

// A variable, because retail reads the message word from .data
char* g_szDH_Activate = "ACTIVATE";

uint32 FireHoseBox::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_UPDATE:
		{
			LTFLOAT fNextUpdate;
			if (m_bActive && DH_IsPlayerJumpOn() && m_bCanJumpOff)
			{
				Deactivate();
				m_bActive = LTFALSE;
				fNextUpdate = 0.0f;
			}
			else
			{
				fNextUpdate = 0.01f;
			}
			g_pLTServer->SetNextUpdate(m_hObject, fNextUpdate);
		}
		// fall through

		case MID_INITIALUPDATE:
		{
			LTVector vDims;
			g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, g_pLTServer->GetModelAnimation(m_hObject));

			LTVector vMin(1.0f, 1.0f, 1.0f);
			g_pLTServer->Physics()->SetObjectDims(m_hObject, &vMin, 0);
			g_pLTServer->Physics()->SetObjectDims(m_hObject, &vDims, 1);
			g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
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

void FireHoseBox::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropHString("ModelFile", &m_hstrModel);
	DH_GetPropHString("SkinFile", &m_hstrSkin);
	m_bCanJumpOff = DH_PropIsSet("CanJumpOff");

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}
}

void FireHoseBox::PostPropRead(ObjectCreateStruct* pStruct)
{
	const char* szModel = g_pLTServer->GetStringData(m_hstrModel);
	const char* szSkin = g_pLTServer->GetStringData(m_hstrSkin);

	char* pDst = pStruct->m_Filename;
	strncpy(pDst, szModel, MAX_CS_FILENAME_LEN);
	pDst[MAX_CS_FILENAME_LEN] = '\0';
	pDst = pStruct->m_SkinName;
	strncpy(pDst, szSkin, MAX_CS_FILENAME_LEN);
	pDst[MAX_CS_FILENAME_LEN] = '\0';

	// TOUCH_NOTIFY, GOTHRUWORLD, SOLID, RAYHIT, FULLPOSITIONRES and FORCECLIENTUPDATE
	pStruct->m_Flags |= 0x1213100;
	// Die Hard's 0x400 is Jupiter's FLAG2_USEMODELOBBS, so the blend has a bit of its own
	pStruct->m_Flags2 |= FLAG2_LT2_5BLEND;
	pStruct->m_ObjectType = OT_MODEL;
}

void FireHoseBox::Activate(HOBJECT hSender)
{
	uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
	g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags | 0x10000);

	g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) | FLAG_VISIBLE);

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	ILTServer* pServer = g_pLTServer;
	HMESSAGEWRITE hMessage = pServer->StartInstantSpecialEffectMessage(&vPos);
	pServer->WriteToMessageByte(hMessage, 0x31);
	pServer->WriteToMessageVector(hMessage, &vPos);
	pServer->WriteToMessageObject(hMessage, m_hObject);
	pServer->WriteToMessageWord(hMessage, (uint16)m_nPoints);

	for (int i = 0; i < m_nPoints; i++)
	{
		pServer->WriteToMessageVector(hMessage, &m_avPoints[i]);
	}

	pServer->EndMessage2(hMessage, 2);
}

void FireHoseBox::Deactivate()
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0xe7);
	g_pLTServer->WriteToMessageByte(hMessage, 0x31);
	g_pLTServer->WriteToMessageObject(hMessage, m_hObject);

	HSTRING hStr = g_pLTServer->CreateString("OFF");
	g_pLTServer->WriteToMessageHString(hMessage, hStr);
	g_pLTServer->EndMessage2(hMessage, 2);
	g_pLTServer->FreeString(hStr);
}

void FireHoseBox::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	ConParse parse;
	parse.Init((char*)szMsg);
	ILTCommon* pCommon = g_pLTServer->Common();

	if (!pCommon) return;

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0])
		{
			if (!m_bActive && _stricmp(parse.m_Args[0], g_szDH_Activate) == 0)
			{
				g_pLTServer->SetModelLooping(m_hObject, LTFALSE);
				g_pLTServer->SetModelAnimation(m_hObject, g_pLTServer->GetAnimIndex(m_hObject, "firehose_spindle"));
				g_pLTServer->ResetModelAnimation(m_hObject);
				g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
				m_bActive = LTTRUE;
				Activate(hSender);
			}
			else if (m_bActive && _stricmp(parse.m_Args[0], "OFF") == 0)
			{
				Deactivate();
				m_bActive = LTFALSE;
			}
		}
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

// Writes and reads the object raw after m_dw2c's first byte
void FireHoseBox::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the 32-bit offsets move on x64
	hWrite->WriteRaw((uint8*)&m_dw2c + 1, (uint8*)(&m_dwb4) - (uint8*)((uint8*)&m_dw2c + 1));
}

void FireHoseBox::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the 32-bit offsets move on x64
	hRead->ReadRawFL((uint8*)&m_dw2c + 1, (uint8*)(&m_dwb4) - (uint8*)((uint8*)&m_dw2c + 1));

	if (m_bActive)
	{
		Activate(LTNULL);
	}
}

void FireHoseBox::SetPoints(LTVector* pPoints, int nPoints)
{
	for (int i = 0; i < nPoints; i++)
	{
		m_avPoints[i] = pPoints[i];
	}

	m_nPoints = nPoints;
}

