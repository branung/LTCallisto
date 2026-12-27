// CCharacter, after NOLF's Character.cpp, whose bodies it keeps where Die Hard's code is NOLF's.
// The property array is generated in props_dh.cpp and repeated below for the class macros.

#include "character_dh.h"
#include "iltcommon.h"
#include "iltmodel.h"
#include "iltphysics.h"
#include "ltanimtracker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

LTBOOL IsPlayer(HOBJECT hObject);
// NOLF's CommonUtilities
int GetRandom(int lo, int hi);

// Die Hard's property reader
void SetPropSource(uint32 dwUserData);
LTBOOL DH_PropExists(const char* pName);
LTBOOL GetPropString(const char* szName, char* szBuf);
void DH_GetPropLong(const char* pName, int* pVal);

#include "dh/ServerSoundMgr.h"	// g_pServerSoundMgr

// The command manager (dh/CommandMgr.cpp, compiled against NOLF's header).
// Its Process is ProcessCmd(pCmd, -1), inline.
#include "CommandMgr.h"

#define INVALID_ANI				((HMODELANIM)-1)
#define DIMS_EPSILON			0.5f

#define MID_SFX_MESSAGE			0xe7
#define SFX_CHARACTER_ID		0x18
#define CFX_NODECONTROL_LIP_SYNC	2
#define CFX_DIALOGUE_MSG		0x15


#define KEY_PLAYSOUND			"PLAYSOUND"
#define KEY_SET_DIMS			"SETDIMS"
#define KEY_MOVE				"MOVE"
#define KEY_COMMAND				"CMD"

BEGIN_CLASS(CCharacter)
	PROP_DEFINEGROUP(DamageProperties, PF_GROUP1)
		ADD_REALPROP_FLAG(Mass, 30.0f, PF_GROUP1)
		ADD_REALPROP_FLAG(HitPoints, 100.0f, PF_GROUP1)
		ADD_REALPROP_FLAG(MaxHitPoints, 100.0f, PF_GROUP1)
		ADD_REALPROP_FLAG(Armor, 100.0f, PF_GROUP1)
		ADD_REALPROP_FLAG(MaxArmor, 100.0f, PF_GROUP1)
		ADD_LONGINTPROP_FLAG(DamageTriggerCounter, 0, PF_GROUP1)
		ADD_STRINGPROP_FLAG(DamageTriggerTarget, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(DamageTriggerMessage, "", PF_GROUP1)
		ADD_LONGINTPROP_FLAG(DamageTriggerNumSends, 1, PF_GROUP1)
		ADD_STRINGPROP_FLAG(DamagerMessage, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(DeathTriggerTarget, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(DeathTriggerMessage, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(PlayerDeathTriggerTarget, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(PlayerDeathTriggerMessage, "", PF_GROUP1)
		ADD_STRINGPROP_FLAG(KillerMessage, "", PF_GROUP1)
		ADD_BOOLPROP_FLAG(CanHeal, LTTRUE, PF_GROUP1)
		ADD_BOOLPROP_FLAG(CanRepair, LTTRUE, PF_GROUP1)
		ADD_BOOLPROP_FLAG(CanDamage, LTTRUE, PF_GROUP1)
		ADD_BOOLPROP_FLAG(NeverDestroy, LTFALSE, PF_GROUP1)
	ADD_LONGINTPROP_FLAG(Attachments, 0, 0x820)
	ADD_STRINGPROP_FLAG(ModelName, "", 0x20000)
	ADD_REALPROP(HitPoints, -1.0f)
	ADD_BOOLPROP(MoveToFloor, LTTRUE)
	ADD_REALPROP(ShowDeadBody, -1.0f)
	ADD_STRINGPROP(SpawnItem, "")
	ADD_STRINGPROP(HeadExtension, "_head")
END_CLASS_DEFAULT(CCharacter, GameBase, LTNULL, LTNULL)

static char* s_szActivate = "ACTIVATE";

// A bounded copy that always terminates
inline void DH_SafeStrCpy(char* szDest, const char* szSrc, int nSize)
{
	strncpy(szDest, szSrc, nSize-1);
	szDest[nSize-1] = '\0';
}

// A property list item's value as an integer (inline in DH_SetProps).
inline int DH_PropItemInt(DHPropItem* pItem)
{
	switch (pItem->m_eType)
	{
		case 5: return pItem->m_nInt;
		case 6: return (int)pItem->m_fReal;
		case 7: return pItem->m_dwUint;
	}
	return 0;
}

// "cteam" sets the team; everything else is GameBase's.
LTBOOL CCharacter::DH_SetProps(DHPropList* pPropList)
{
	int nCount = pPropList->GetCount();

	for (int i = 0; i < nCount; i++)
	{
		DHPropItem* pItem = pPropList->GetItem(i);
		if (!pItem) continue;
		const char* szName = pItem->m_szName;

		if (_stricmp(szName, "cteam") == 0)
		{
			m_nTeam = DH_PropItemInt(pItem);
		}
	}

	return GameBase::DH_SetProps(pPropList);
}

CCharacter::CCharacter() : GameBase(OT_MODEL)
{
	m_pCS					= new CHARCREATESTRUCT;
	m_hCurDlgSnd			= LTNULL;
	m_szModelName[0]		= '\0';
	m_hCurAnim				= INVALID_ANI;
	m_dw30					= 1;
	m_fDimsY				= 0.0f;
	m_fSoundRadius			= 1000.0f;
	m_fA4					= 60.0f;
	m_fA8					= 100.0f;
	m_fAC					= 50.0f;
	m_fB0					= 400.0f;
	m_fB4					= 175.0f;
}

CCharacter::~CCharacter()
{
	if (m_pCS)
	{
		delete m_pCS;
		m_pCS = LTNULL;
	}
}

uint32 CCharacter::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			CreateAttachments();
			if (m_pAttachments)
			{
				AddAggregate(m_pAttachments);
			}

			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
			ReadProp(pStruct);

			if (fData != PRECREATE_SAVEGAME)
			{
				DH_SafeStrCpy(pStruct->m_Filename, "Characters\\Models\\player_base.ltb", MAX_CS_FILENAME_LEN+1);
				DH_SafeStrCpy(pStruct->m_Name, "player", MAX_CS_FILENAME_LEN+1);
			}

			pStruct->m_Flags = 0xfffffffe;
			m_bSettingAnim = LTFALSE;
		}
		break;

		case MID_INITIALUPDATE:
		{
			uint32 dwRet = GameBase::EngineMessageFn(messageID, pData, fData);

			if (fData != INITIALUPDATE_SAVEGAME)
			{
				ILTModel* pModelLT = g_pLTServer->GetModelLT();
				HMODELANIM hAnim = g_pLTServer->GetAnimIndex(m_hObject, "Base1");

				if (hAnim != INVALID_ANI)
				{
					LTVector vDims;
					if (g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, hAnim) == LT_OK)
					{
						g_pLTServer->Physics()->SetObjectDims(m_hObject, &vDims, 0);
					}

					LTAnimTracker* pTracker;
					pModelLT->GetMainTracker(m_hObject, pTracker);
					pModelLT->SetCurAnim(pTracker, hAnim);
					pModelLT->SetLooping(pTracker, LTTRUE);
					pModelLT->ResetAnim(pTracker);
					pModelLT->SetPlaying(pTracker, LTTRUE);

					m_fDimsY = vDims.y;
				}
			}

			return dwRet;
		}

		case MID_UPDATE:
		{
			Update();
		}
		break;

		case MID_MODELSTRINGKEY:
		{
			HandleModelKey((ArgList*)pData);
		}
		break;

		case MID_PARENTATTACHMENTREMOVED:
		{
			Remove();
		}
		break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

// Not inline, because CharacterAI's and CPlayerObj's ObjectMessageFn call it
uint32 CCharacter::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

// "ACTIVATE" sends the character's alive or deceased event; anything but
// "REMOVE" goes on to GameBase.
void CCharacter::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	ConParse parse;
	parse.Init((char*)szMsg);
	ILTCommon* pCommon = g_pLTServer->Common();

	if (!pCommon) return;

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0] && _stricmp(parse.m_Args[0], s_szActivate) == 0)
		{
			if (m_bDead)
			{
				SendAutoEvent("DeceasedActivated");
			}
			else
			{
				SendAutoEvent("AliveActivated");
			}
		}
	}

	if (_stricmp(szMsg, "REMOVE") != 0)
	{
		GameBase::TriggerMsg(hSender, szMsg);
	}
}

LTBOOL CCharacter::ReadProp(ObjectCreateStruct *pStruct)
{
	if (!pStruct) return LTFALSE;

	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	m_nForceNumTrackers = 0;
	GetPropString("ModelName", m_szModelName);
	DH_GetPropLong("ForceNumTrackers", &m_nForceNumTrackers);

	int nR0 = -1;
	int nR1 = -1;

	if (DH_PropExists("r0"))
	{
		DH_GetPropLong("r0", &nR0);
	}

	if (DH_PropExists("r1"))
	{
		DH_GetPropLong("r1", &nR1);
	}

	if (nR0 != -1 && nR1 != -1)
	{
		char szNum[20];
		_itoa(GetRandom(nR0, nR1), szNum, 10);
		strcat(m_szModelName, szNum);
	}

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}

	return LTTRUE;
}

LTBOOL CCharacter::IsDead()
{
	return m_bDead;
}

void CCharacter::CreateSpecialFX(LTBOOL bUpdateClients)
{
	m_pCS->Clear();

	m_pCS->eModelId					= 0;
	m_pCS->byFXFlags				= 0;
	m_pCS->eModelStyle				= 0;
	m_pCS->nTrackers				= 0;
	m_pCS->nDimsTracker				= 0;
	m_pCS->fStealthPercent			= 1.0f;
	m_pCS->eCrosshairCharacterClass	= 0;

	PreCreateSpecialFX(*m_pCS);

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	HMESSAGEWRITE hMessage = g_pLTServer->StartSpecialEffectMessage(this);
	g_pLTServer->WriteToMessageByte(hMessage, SFX_CHARACTER_ID);
    m_pCS->Write(g_pLTServer, hMessage);
	g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
}

void CCharacter::Update()
{
	if (!m_bDead)
	{
		UpdateAnimation(GetControlFlags());
	}
}

void CCharacter::UpdateAnimation(uint32 dwFlags)
{
	if (dwFlags & 0x800)
	{
		SetAnimation("Crouch1_Idle", LTTRUE, 1.0f, LTTRUE, 0);
	}
	else
	{
		SetAnimation("base1", LTTRUE, 1.0f, LTTRUE, 0);
	}
}

LTBOOL CCharacter::SetAnimation(char* szAnim, LTBOOL bLoop, LTFLOAT fRate, LTBOOL bSetDims, int nStartPercent)
{
	LTBOOL bRet = LTFALSE;
	m_bSettingAnim = LTTRUE;

	HMODELANIM hAnim = g_pLTServer->GetAnimIndex(m_hObject, szAnim);

	if (hAnim != INVALID_ANI && hAnim != m_hCurAnim)
	{
		ILTModel* pModelLT = g_pLTServer->GetModelLT();

		LTAnimTracker* pTracker;
		pModelLT->GetMainTracker(m_hObject, pTracker);
		pModelLT->SetCurAnim(pTracker, hAnim);
		pModelLT->SetLooping(pTracker, bLoop);
		pModelLT->ResetAnim(pTracker);
		pModelLT->SetAnimRate(pTracker, fRate);

		if (nStartPercent)
		{
			uint32 dwLength;
			pModelLT->GetCurAnimLength(pTracker, dwLength);
			pModelLT->SetCurAnimTime(pTracker, (uint32)((LTFLOAT)(dwLength * nStartPercent) * 0.01f));
		}

		// DIEHARD: Jupiter's LTAnimTracker has no user field, so the engine keeps the send word
		void DHPort_SetTrackerWord(void* pTracker, uint32 dwWord);
		DHPort_SetTrackerWord(pTracker, 4);
		m_hCurAnim = hAnim;

		if (bSetDims)
		{
			LTVector vDims;
			HMODELANIM hCurAnim = g_pLTServer->GetModelAnimation(m_hObject);
			g_pLTServer->Common()->GetModelAnimUserDims(m_hObject, &vDims, hCurAnim);
			g_pLTServer->Physics()->SetObjectDims(m_hObject, &vDims, 1);
			g_pLTServer->Physics()->SetObjectDims(m_hObject, &vDims, 1);
			m_fDimsY = vDims.y;
		}

		bRet = LTTRUE;
	}

	m_bSettingAnim = LTFALSE;
	return bRet;
}

// NOLF's HandleModelString, without the footstep keys.
void CCharacter::HandleModelKey(ArgList* pArgList)
{
	if (!pArgList || !pArgList->argv || pArgList->argc == 0) return;

	char* pKey = (char*)pArgList->argv[0];
	if (!pKey) return;

	if (stricmp(pKey, KEY_PLAYSOUND) == 0 && pArgList->argc > 1)
	{
		// Get sound name from message...

		char* pSoundName = (char*)pArgList->argv[1];

		if (pSoundName)
		{
			// See if sound radius was in message..

			LTFLOAT fRadius = 1000;

			if (pArgList->argc > 3 && pArgList->argv[2])
			{
				fRadius = (LTFLOAT) atoi(pArgList->argv[2]);
			}

			fRadius = fRadius > 0.0f ? fRadius : m_fSoundRadius;

            PlaySound(pSoundName, fRadius, LTTRUE);
		}
	}
	else if (stricmp(pKey, KEY_SET_DIMS) == 0)
	{
		if (pArgList->argc < 2) return;

		// Set up so we can set one or more dims...

        LTVector vDims;
		g_pLTServer->GetObjectDims(m_hObject, &vDims);

		if (pArgList->argv[1])
		{
			vDims.x = (LTFLOAT) atof(pArgList->argv[1]);
		}
		if (pArgList->argc > 2 && pArgList->argv[2])
		{
			vDims.y = (LTFLOAT) atof(pArgList->argv[2]);
		}
		if (pArgList->argc > 3 && pArgList->argv[3])
		{
			vDims.z = (LTFLOAT) atof(pArgList->argv[3]);
		}

		// Set the new dims

		SetDims(&vDims, LTTRUE);
	}
	else if (stricmp(pKey, KEY_MOVE) == 0)
	{
		if (pArgList->argc < 2) return;

		// Set up so we move in one or more directions

        LTVector vPos;
		g_pLTServer->GetObjectPos(m_hObject, &vPos);

        LTRotation rRot;
        LTVector vU, vR, vF;
		g_pLTServer->GetObjectRotation(m_hObject, &rRot);
		g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

		LTFLOAT fOffset;

		if (pArgList->argv[1])
		{
			// Forward...

			fOffset = (LTFLOAT) atof(pArgList->argv[1]);

			VEC_MULSCALAR(vF, vF, fOffset);
			VEC_ADD(vPos, vPos, vF);
		}
		if (pArgList->argc > 2 && pArgList->argv[2])
		{
			// Up...

			fOffset = (LTFLOAT) atof(pArgList->argv[2]);

			VEC_MULSCALAR(vU, vU, fOffset);
			VEC_ADD(vPos, vPos, vU);
		}
		if (pArgList->argc > 3 && pArgList->argv[3])
		{
			// Right...

			fOffset = (LTFLOAT) atof(pArgList->argv[3]);

			VEC_MULSCALAR(vR, vR, fOffset);
			VEC_ADD(vPos, vPos, vR);
		}

		// Set the new position

		g_pLTServer->MoveObject(m_hObject, &vPos);
	}
	else if (stricmp(pKey, KEY_COMMAND) == 0)
	{
		LTBOOL bAddParen = LTFALSE;

		char buf[255] = "";
		sprintf(buf, "%s", pArgList->argv[1]);
		for (int i=2; i < pArgList->argc; i++)
		{
			bAddParen = LTFALSE;
			strcat(buf, " ");
			if (strstr(pArgList->argv[i], " "))
			{
				strcat(buf, "(");
				bAddParen = LTTRUE;
			}

			strcat(buf, pArgList->argv[i]);

			if (bAddParen)
			{
				strcat(buf, ")");
			}
		}

		g_pLTServer->CPrint("KEY COMMAND: %s", buf);
		if (buf[0] && g_pCmdMgr->IsValidCmd(buf))
		{
			g_pCmdMgr->Process(buf);
		}
    }
}

void CCharacter::PlaySound(char *pSoundName, LTFLOAT fRadius, LTBOOL bAttached)
{
    LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	g_pServerSoundMgr->PlaySoundFromPos(vPos, pSoundName, fRadius, SOUNDPRIORITY_AI_MEDIUM);
}

LTBOOL CCharacter::SetDims(LTVector* pvDims, LTBOOL bSetLargest)
{
    if (!pvDims) return LTFALSE;

    LTBOOL bRet = LTTRUE;

    LTVector vNewDims;
	vNewDims = *pvDims;

    LTVector vOldDims;
	g_pLTServer->GetObjectDims(m_hObject, &vOldDims);


	// Only update dims if they have changed...

	if ((vNewDims.x > vOldDims.x - DIMS_EPSILON && vNewDims.x < vOldDims.x + DIMS_EPSILON) &&
		(vNewDims.y > vOldDims.y - DIMS_EPSILON && vNewDims.y < vOldDims.y + DIMS_EPSILON) &&
		(vNewDims.z > vOldDims.z - DIMS_EPSILON && vNewDims.z < vOldDims.z + DIMS_EPSILON))
	{
        return LTTRUE;  // Setting of dims didn't actually fail
	}


	// Try to set our new dims...

    if (g_pLTServer->SetObjectDims2(m_hObject, &vNewDims) == LT_ERROR)
	{
		if (bSetLargest)
		{
			g_pLTServer->SetObjectDims2(m_hObject, &vNewDims);
		}

        bRet = LTFALSE; // Didn't set to new dims...
	}


	// See if we need to move the object down...

	if (vNewDims.y < vOldDims.y)
	{
        LTVector vPos;
		g_pLTServer->GetObjectPos(m_hObject, &vPos);

		vPos.y -= (vOldDims.y - vNewDims.y);
		vPos.y += .01f; // Fudge factor

		g_pLTServer->MoveObject(m_hObject, &vPos);
	}

	return bRet;
}

LTVector CCharacter::GetHeadOffset()
{
    LTVector vOffset;
	VEC_INIT(vOffset);

    LTVector vDims;
	g_pLTServer->GetObjectDims(m_hObject, &vDims);

	// Just make the default offset a bit above the waist...

	vOffset.y = vDims.y * 0.75f;

	return vOffset;
}

void CCharacter::StopDialogue(LTBOOL bCinematicDone)
{
	KillDlgSnd();
    m_bPlayingTextDialogue = LTFALSE;
}

void CCharacter::KillDlgSnd()
{
	if (m_hCurDlgSnd)
	{
		g_pLTServer->KillSound(m_hCurDlgSnd);
        m_hCurDlgSnd = LTNULL;
	}

	// Make sure the client knows to stop lip syncing...

	if (CanLipSync())
	{
        HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, MID_SFX_MESSAGE);
		g_pLTServer->WriteToMessageByte(hMessage, SFX_CHARACTER_ID);
		g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
		g_pLTServer->WriteToMessageByte(hMessage, CFX_NODECONTROL_LIP_SYNC);
        g_pLTServer->WriteToMessageHString(hMessage, LTNULL);
		g_pLTServer->WriteToMessageFloat(hMessage, 0.0f);
		g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
	}
	else if (DoDialogueSubtitles())
	{
        HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, MID_SFX_MESSAGE);
		g_pLTServer->WriteToMessageByte(hMessage, SFX_CHARACTER_ID);
		g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
		g_pLTServer->WriteToMessageByte(hMessage, CFX_DIALOGUE_MSG);
        g_pLTServer->WriteToMessageHString(hMessage, LTNULL);
		g_pLTServer->WriteToMessageFloat(hMessage, 0.0f);
		g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
	}
}

// NOLF's PlayDialogSound: lip sync for anyone but the player, no sound
// types counted, type 4 refused.
HLTSOUND CCharacter::PlayDialogSound(char* pSound, int eType)
{
	if (!pSound || !pSound[0] || eType == 4) return LTNULL;

	// Kill current sound...

	KillDlgSnd();

    LTBOOL bLipSync = !IsPlayer(m_hObject);

	if (bLipSync)
	{
		HSTRING hStr = g_pLTServer->CreateString(pSound);

        HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, MID_SFX_MESSAGE);
		g_pLTServer->WriteToMessageByte(hMessage, SFX_CHARACTER_ID);
		g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
		g_pLTServer->WriteToMessageByte(hMessage, CFX_NODECONTROL_LIP_SYNC);
		g_pLTServer->WriteToMessageHString(hMessage, hStr);
		g_pLTServer->WriteToMessageFloat(hMessage, m_fSoundRadius);
		g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);

		g_pLTServer->FreeString(hStr);
	}
	else if (DoDialogueSubtitles())
	{
		HSTRING hStr = g_pLTServer->CreateString(pSound);

        HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, MID_SFX_MESSAGE);
		g_pLTServer->WriteToMessageByte(hMessage, SFX_CHARACTER_ID);
		g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
		g_pLTServer->WriteToMessageByte(hMessage, CFX_DIALOGUE_MSG);
		g_pLTServer->WriteToMessageHString(hMessage, hStr);
		g_pLTServer->WriteToMessageFloat(hMessage, m_fSoundRadius);
		g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);

		g_pLTServer->FreeString(hStr);
	}

    uint32 dwFlags = PLAYSOUND_GETHANDLE | PLAYSOUND_TIME;

	if (IsPlayer(m_hObject) && !bLipSync)
	{
		dwFlags |= PLAYSOUND_CLIENTLOCAL;
	}

	LTFLOAT fRadius = bLipSync ? 0.0f : m_fSoundRadius;
	uint8 nVolume = bLipSync ? 0 : 100;

	m_hCurDlgSnd = g_pServerSoundMgr->PlaySoundFromObject(m_hObject, pSound,
		fRadius, SOUNDPRIORITY_AI_MEDIUM, dwFlags, nVolume);

	return m_hCurDlgSnd;
}
