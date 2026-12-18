// Die Hard's terrorist AI, a CharacterAI. Its states from 13 and tasks from 35 live in tables
// of its own, as HostageAI's do, and it carries a WFireInfo.

#include "terroristai_dh.h"
#include "iltphysics.h"
#include "iltmodel.h"
#include "iltcommon.h"
#include <string.h>
#include <math.h>

#include "dh/Attachments.h"

// The attachments an AI is built with, and what the AI asks of them
void* DH_CreateAIAttachments(void* pChar, char* szWeapon);
void DH_DeleteAIAttachments(void* pAttachments);
int DH_GetAIAmmo(void* pAttachments);
void DH_AttachWeapon(CAttachments* pAttach, const char* szWeapon, int nPos);
void DH_AISelectLeft(void* pAttachments, char* szWeapon);
void DH_AIDeselectLeft(void* pAttachments);
int DH_GetAIWeaponId(void* pAttachments);	// -1 for none
LTBOOL DH_AIHasWeapon(void* pAttachments);
LTBOOL DH_AIHasLeftWeapon(void* pAttachments);
int DH_AIFire(void* pAttachments, WFireInfo* pInfo, int n);
LTBOOL DH_AIFireDone(int nResult);	// nResult == 0
void DH_AIReload(void* pAttachments);
void DH_AIFired(void* pAttachments);
void DH_AIFiredLeft(void* pAttachments);
int DH_GetAILeftWeaponId(void* pAttachments);	// The second weapon's

// Where to aim at an object: its body, or in front of it
void DH_GetAimPos(HOBJECT hObj, LTVector* pvPos);
void DH_GetAimPosFront(HOBJECT hObj, LTVector* pvPos);
// The player's movement direction
void DH_GetPlayerMoveDir(LTVector* pvDir);

// The AI music, whose Release decrements its combat count
#include "ai_music_dh.h"
#define DH_AIMUSIC g_DHAIMusic

// Elsewhere in the module.
int GetRandom(int min, int max);
LTFLOAT GetRandom(LTFLOAT min, LTFLOAT max);
LTBOOL IsPlayer(HOBJECT hObject);
void DH_GetPlayerViewPos(LTVector* pvPos);
LTBOOL DH_CanHear(HOBJECT hListener, HOBJECT hSource);
LTFLOAT DH_AngleDiff(LTFLOAT fA, LTFLOAT fB);
LTBOOL DH_IsTeam1(HOBJECT hObj);	// DH_GetTeam(hObj) == 1

// The player, as CPlayerObj's unit keeps it
extern HOBJECT g_hDHPlayerObject;
// Set while CharacterAI restores a save
extern LTBOOL g_bDHAIRestoring;
// (0, 1, 0), initialized in CopterAI's unit
extern LTVector g_vDHCopterUp;

// What a sense's data points at (characterai_dh.cpp's).
struct DHAIGoal
{
	uint8		m_Pad[0x1c];
	int			m_nId;
};

// The current weapon of the right hand's weapons, as the attachments' unit reads it
inline CWeapon* DH_AICurWeapon(void* pAttachments)
{
	if (!pAttachments) return LTNULL;
	CAttachmentWeapon* pRight = ((CPlayerAttachments*)pAttachments)->GetDefaultAttachmentWeapon();
	return pRight ? pRight->GetWeapons()->GetCurWeapon() : LTNULL;
}

const char* g_aszDHTerroristTaskNames[100];
const char* g_aszDHTerroristStateNames[100];
DHAISchedule* g_apDHTerroristSchedules[100];

// Cleared at startup
static void* s_pDHTerroristInit = (memset(g_apDHTerroristSchedules, 0, sizeof(g_apDHTerroristSchedules)),
	memset(g_aszDHTerroristStateNames, 0, sizeof(g_aszDHTerroristStateNames)));

DHAISchedule* TerroristAI::GetSchedule(int eState)
{
	int i = eState - 13;
	if (i >= 0)
	{
		if (!g_apDHTerroristSchedules[i])
		{
			SetState(7, 0);
		}

		return g_apDHTerroristSchedules[i];
	}

	return CharacterAI::GetSchedule(eState);
}

const char* TerroristAI::GetTaskName(int eTask)
{
	int i = eTask - 0x23;
	if (i >= 0)
	{
		return g_aszDHTerroristTaskNames[i];
	}

	return CharacterAI::GetTaskName(eTask);
}

const char* TerroristAI::GetStateName(int eState)
{
	int i = eState - 13;
	if (i >= 0)
	{
		if (!g_aszDHTerroristStateNames[i])
		{
			int eOld = m_eState;
			m_eState = eState;
			SetState(7, 0);
			m_eState = eOld;
		}

		return g_aszDHTerroristStateNames[i];
	}

	return CharacterAI::GetStateName(eState);
}

#define DH_TTASK(name, id)	const char* name = (g_aszDHTerroristTaskNames[id] = #name)

DH_TTASK(tTFIRE_RAND, 0);
DH_TTASK(tTRELOAD, 1);
DH_TTASK(tTRELOAD2, 2);

TerroristAI::TerroristAI()
{
	strcpy(m_szWeapon, "mp5");
	m_bDead = LTFALSE;
	m_Cover.m_Point.m_nVolume = -1;
	m_dw41fc = 0;
	m_dw4214 = 0;
	m_nNumStates = 0x3b;
}

TerroristAI::~TerroristAI()
{
	if (m_p130)
	{
		DH_DeleteAIAttachments(m_p130);
		m_p130 = LTNULL;
	}

	if (m_dw4214)
	{
		DH_AIMUSIC.Release();
		m_dw4214 = 0;
	}
}

void TerroristAI::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	int nAmmo = DH_GetAIAmmo(m_p130);

	CharacterAI::Save(hWrite, dwSaveFlags);

	// By its members, because the offsets differ on x64
	hWrite->WriteRaw(&m_b419c + 1, (uint8*)(m_Pad42f0 + (0x4354 - 0x42f0)) - (uint8*)(&m_b419c + 1));
	hWrite->WriteObject(m_FireInfo.hFiredFrom);
	hWrite->WriteObject(m_FireInfo.hTestObj);
	hWrite->WriteWord(nAmmo);
}

void TerroristAI::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	CharacterAI::Load(hRead, dwLoadFlags);

	// By its members, because the offsets differ on x64
	hRead->ReadRawFL(&m_b419c + 1, (uint8*)(m_Pad42f0 + (0x4354 - 0x42f0)) - (uint8*)(&m_b419c + 1));
	hRead->ReadObjectFL(m_FireInfo.hFiredFrom);
	hRead->ReadObjectFL(m_FireInfo.hTestObj);

	uint16 nAmmo;
	hRead->ReadWordFL(nAmmo);
	if (m_n3c60 != 6)
	{
		m_dw3c04 |= 0x200;
		m_dw42ec = nAmmo;
	}
}

uint32 TerroristAI::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			uint32 dwRet = CharacterAI::EngineMessageFn(messageID, pData, fData);
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
			pStruct->m_Flags = (pStruct->m_Flags & ~0x32000) | 0x80000;
			return dwRet;
		}
	}

	return CharacterAI::EngineMessageFn(messageID, pData, fData);
}

void TerroristAI::CreateAttachments()
{
	if (!m_p130)
	{
		// The attachments member by name, because x64 puts it elsewhere
		m_p130 = DH_CreateAIAttachments(&m_pAttachments, m_szWeapon);
	}
}

// Takes the shooting numbers from the attribute row.
void TerroristAI::ReadShootingAttribs()
{
	AIPROFILEVALUES* pAttrib = m_pAttrib;
	m_f3bf0 = pAttrib->afValues[AIP_PROXMIN];
	m_f3bf4 = pAttrib->afValues[AIP_PROXMAX];
	if (m_f3bf4 < 250.0f)
	{
		m_f3bf4 = 250.0f;
	}

	m_f42c0 = pAttrib->afValues[AIP_LIKECROUCH];
	m_f42c4 = pAttrib->afValues[AIP_LIKESUPRESSIVE];
	m_b42d4 = pAttrib->afValues[AIP_SOUNDISTHREAT] > 0.5f;
}

void TerroristAI::OnBuildPath()
{
	if (m_Flinch.m_bHit)
	{
		LTFLOAT fTime = m_fTime;
		m_Flinch.m_fLastHit = fTime;
		ProcessStateChanges();
	}
}

// Sets the terrorist up on its first update: its shooting habits (unless a
// save is being restored), the fire record, the squad timer, then
// CharacterAI's; a fresh one also takes a random skeleton and its sense rates.
void TerroristAI::FirstUpdate()
{
	if (m_dw134) return;

	if (!g_bDHAIRestoring)
	{
		m_dw42e8 = 0;
		m_f42e4 = 0.0f;
		m_dw42a4 = 0;
		m_dw42b4 = 0;
		m_v42a8.Init();
		m_b42b8 = GetRandom(0, 100) < 60;
		m_f42bc = GetRandom(100.0f, 200.0f);
		m_f42c8 = GetRandom(-5.0f, 5.0f) + 10.0f;
		m_b42d4 = LTFALSE;
		m_f42dc = 10.0f;
		m_dw429c = 0;
		m_n4280 = 0;
		m_f42cc = 0.0f;
		m_nTeam = 3;
		m_f42e0 = 1.0f;
		m_f42a0 = -99999997952.0f;
		m_f4298 = 0.0f;
		m_f4284 = -99999997952.0f;
		m_f4294 = 0.0f;
		DH_AttachWeapon((CAttachments*)m_p130, m_szWeapon, 0x33);
	}

	m_dw124 = 0xd;
	m_dw128 = 2;
	memset(&m_FireInfo, 0, sizeof(m_FireInfo));
	m_f4200 = 0.0f;
	m_f4208 = -99999997952.0f;
	m_Squad.Clear();
	CharacterAI::FirstUpdate();

	if (!g_bDHAIRestoring)
	{
		m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[
			GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
		m_afSenseRate[6] = 0.3f;
		m_afSenseRate[5] = 0.1f;
		m_afSenseRate[7] = 0.01f;
	}

	uint32 dwFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
	g_pLTServer->SetObjectUserFlags(m_hObject, (dwFlags & ~0xfc00) | 0x300);
}

void TerroristAI::HandleModelString(ArgList* pArgs)
{
	if (strcmp(pArgs->argv[0], "FIRE_KEY") == 0)
	{
		SetMoveTarget(2, 1);
	}
	else if (strcmp(pArgs->argv[0], "FIRE2_KEY") == 0)
	{
		SetMoveTarget(3, 1);
	}
	else if (strcmp(pArgs->argv[0], "SELECT2_KEY") == 0)
	{
		DH_AISelectLeft(m_p130, (char*)pArgs->argv[1]);	// Jupiter's argv is const char*
		m_dwState3c00 |= 0x20;
	}
	else if (strcmp(pArgs->argv[0], "DESELECT2_KEY") == 0)
	{
		DH_AIDeselectLeft(m_p130);
		m_dwState3c00 &= ~0x20;
	}

	GameBase::HandleModelString(pArgs);
}

// Slot 32: something to react to (a target, or one of the sense flags).
LTBOOL TerroristAI::HasThreat()
{
	if (m_pMemory->GetTarget()) return LTTRUE;
	if (TestAndClearFlag(0x40)) return LTTRUE;
	if (TestAndClearFlag(4)) return LTTRUE;
	if (m_b42d4 && TestAndClearFlag(2)) return LTTRUE;
	if (TestAndClearFlag(8)) return LTTRUE;
	if (TestAndClearFlag(0x10)) return LTTRUE;

	if (TestAndClearFlag(0x20) && DH_CanHear(m_hObject, g_hDHPlayerObject))
	{
		if (m_pMemory->GetTarget() != g_hDHPlayerObject)
		{
			m_pMemory->SetTarget(g_hDHPlayerObject, LTTRUE);
		}
		return LTTRUE;
	}

	return LTFALSE;
}

bool TerroristAI::DH_InFireState()
{
	int eState = m_eState;
	if (eState == 0x17 || eState == 0x18 || eState == 0x1b || eState == 0x1f ||
		eState == 0x1e || eState == 0x21 || eState == 0x22 || eState == 0x20)
	{
		return true;
	}

	return false;
}

bool TerroristAI::DH_InGunAttackState()
{
	int eState = m_eState;
	if (eState == 0x17 || eState == 0x18 || eState == 0x1b || eState == 0x1f ||
		eState == 0x1e || eState == 0x20)
	{
		return true;
	}

	return false;
}

LTBOOL TerroristAI::HandleSense(DHAISense* pSense)
{
	switch (pSense->m_eType)
	{
		case 12:
		{
			if ((int)pSense->m_fRadius == 1) goto yes;
			if (m_dw3e38 != 2 && m_dw3e38 != 1 && m_dw3e38 != 12) return LTFALSE;
		check:
			if (DH_InFireState()) goto yes;
		}
		// fall through

		case 11:
		{
		// The data is a DHAIRegion, whose m_nId follows two pointers
			m_n3e9c = ((DHAIRegion*)pSense->m_pData)->m_nId;
			m_n3ea0 = pSense->m_n2c;
			if (m_eState != 0x26)
			{
				m_n3c50 = m_eState;
				SetNextState(0x26, 6);
			}
		}
		goto yes;

		case 10:
		{
			if ((int)pSense->m_fRadius != 1) goto check;
		}
		yes:
		return LTTRUE;

		case 9:
			SetFlag(0x20);
			break;

		case 8:
			OnFlashbangSeen(&pSense->m_vPos);
			break;

		case 7:
			OnFlashbangLanded(pSense->m_hSource, pSense->m_dw18);
			break;

		case 4:
			DH_Attacked(pSense->m_hSource);
			break;
	}

	return CharacterAI::HandleSense(pSense);
}

void TerroristAI::DH_Attacked(HOBJECT hAttacker)
{
	if (m_bScripted) return;

	if (hAttacker == m_hObject)
	{
		SetNextState(0x31, 6);
	}
	else
	{
		SetNextState(0x32, 6);
	}
}

// DropWeapons's helpers. The weapon record's kind goes through DH_WEAPON_KIND below,
// and WeaponItem finds each property list by its low half.
#include "proplist_dh.h"
#include <stdio.h>

CWeapon* DH_GetAIWeapon(void* pAttachments);
char* DH_GetWeaponName(CWeapon* pWeapon);
CWeapon* DH_GetAILeftWeapon(void* pAttachments);
int DH_GetShotsPerClip(char* szWeapon);
void DH_AIDetach(CAttachments* pAttach, const char* szPosition);
void DH_ClampFirePos(LTVector* pvFrom, LTVector* pvPos, LTVector* pvDir);

// The weapon record's first dword is the weapon's kind (6 is never dropped from the left hand)
int DHPort_WeaponDataId(CWeapon* pWeapon);
#define DH_WEAPON_KIND(pWeapon)	DHPort_WeaponDataId(pWeapon)

// Slot 38, on death: release the combat music, then throw the weapon from
// the right hand and the one from the left (unless it is of kind 6) as
// WeaponItems, each from its socket with a random push (70 to either side, 40
// to 70 up, 50 to 100 forward). Tony (S_Tony) also drops the Zippo and the CB
// radio. Then detach both weapons, make the body non-solid, and tell the
// clients (message 0xe7) the AI has died.
static inline LTVector DH_Scaled38(const LTVector& v, LTFLOAT f) { return v * f; }
static inline LTVector DH_ScaledV(LTVector v, LTFLOAT f) { return v * f; }
void TerroristAI::DropWeapons()
{
	if (m_dw4214)
	{
		DH_AIMUSIC.Release();
		m_dw4214 = 0;
	}

	HCLASS hClass = g_pLTServer->GetClass("WeaponItem");
	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	LTRotation rRot;
	g_pLTServer->GetObjectRotation(m_hObject, &rRot);
	LTVector vU, vR, vF;
	g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

	HMODELSOCKET hSocket;
	LTransform tf;
	LTVector vVel, vSide, vUp, vFwd, vFire;

	if (DH_GetAIWeapon(m_p130) && !(m_dwState3c00 & 0x800))
	{
		DH_GetAIAmmo(m_p130);
		if (g_pLTServer->GetModelLT()->GetSocket(m_hObject, m_szWeapon, hSocket) != LT_OK)
		{
			g_pLTServer->GetModelLT()->GetSocket(m_hObject, "RightHand", hSocket);
		}

		g_pLTServer->GetModelLT()->GetSocketTransform(m_hObject, hSocket, tf, LTTRUE);

		vSide = DH_Scaled38(vR, GetRandom(-70.0f, 70.0f));
		vUp = DH_Scaled38(vU, GetRandom(40.0f, 70.0f));
		vFwd = DH_Scaled38(vF, GetRandom(50.0f, 100.0f));
		vVel = vSide + (vUp + vFwd);
		vFire = tf.m_Pos;
		DH_ClampFirePos(&vPos, &vFire, &vVel);
		theStruct.m_Pos = vFire;
		theStruct.m_Rotation = tf.m_Rot;
		sprintf(theStruct.m_Name, "%sweapon", m_szName);

		DHPropListBuilder propList;
		int nAmmo = DH_GetShotsPerClip(m_szWeapon);
		propList.Add(DHPropValue("WeaponType", m_szWeapon, 0));
		propList.Add(DHPropValue("AmmoAmount", nAmmo));
		propList.Add(DHPropValue("Gravity", 1));
		propList.Add(DHPropValue("FixRotation", 1));
		propList.Add(DHPropValue("Velocity", vVel));
		theStruct.m_Flags = 0x20000;
		theStruct.m_UserData = (uint32)(uintptr_t)&propList;
		g_pLTServer->CreateObject(hClass, &theStruct);
	}

	CWeapon* pWeapon2 = DH_GetAILeftWeapon(m_p130);
	if (pWeapon2 && (m_dwState3c00 & 0x20) && !(m_dwState3c00 & 0x800) && DH_WEAPON_KIND(pWeapon2) != 6)
	{
		g_pLTServer->GetModelLT()->GetSocket(m_hObject, "GunLHand", hSocket);
		g_pLTServer->GetModelLT()->GetSocketTransform(m_hObject, hSocket, tf, LTTRUE);

		vSide = DH_Scaled38(vR, GetRandom(-70.0f, 70.0f));
		vUp = DH_Scaled38(vU, GetRandom(40.0f, 70.0f));
		vFwd = DH_Scaled38(vF, GetRandom(50.0f, 100.0f));
		vVel = vSide + (vUp + vFwd);
		vFire = tf.m_Pos;
		DH_ClampFirePos(&vPos, &vFire, &vVel);
		theStruct.m_Pos = vFire;
		theStruct.m_Rotation = tf.m_Rot;
		sprintf(theStruct.m_Name, "%sweapon2", m_szName);

		DHPropListBuilder propList;
		int nAmmo = DH_GetShotsPerClip(m_szWeapon);
		if (nAmmo)
		{
			propList.Add(DHPropValue("WeaponType", DH_GetWeaponName(pWeapon2), 0));
			propList.Add(DHPropValue("AmmoAmount", nAmmo));
			propList.Add(DHPropValue("Gravity", 1));
			propList.Add(DHPropValue("FixRotation", 1));
			propList.Add(DHPropValue("Velocity", vVel));
			theStruct.m_Flags = 0x20000;
			theStruct.m_UserData = (uint32)(uintptr_t)&propList;
			g_pLTServer->CreateObject(hClass, &theStruct);
		}
	}

	char* szName = m_szName;
	if (!_stricmp(szName, "S_Tony"))
	{
		vSide = DH_Scaled38(vR, GetRandom(-50.0f, 70.0f));
		vUp = DH_Scaled38(vU, GetRandom(40.0f, 70.0f));
		vFwd = DH_Scaled38(vF, GetRandom(50.0f, 100.0f));
		vVel = vSide + (vUp + vFwd);
		{
			// vF's draw first, as retail evaluates it, because Clang evaluates operator+'s object first
			const LTFLOAT fFwdR = GetRandom(10.0f, 20.0f);
			const LTFLOAT fSideR = GetRandom(10.0f, 20.0f);
			theStruct.m_Pos = tf.m_Pos + vR * fSideR + vF * fFwdR;
		}
		DH_ClampFirePos(&vPos, &theStruct.m_Pos, &vVel);
		theStruct.m_Rotation = tf.m_Rot;
		sprintf(theStruct.m_Name, "lighter", szName);

		DHPropListBuilder propList;
		propList.Add(DHPropValue("WeaponType", "Zippo", 0));
		propList.Add(DHPropValue("Gravity", 1));
		propList.Add(DHPropValue("Velocity", vVel));
		propList.Add(DHPropValue("FixRotation", 1));
		theStruct.m_Flags = 0x20000;
		theStruct.m_UserData = (uint32)(uintptr_t)&propList;
		g_pLTServer->CreateObject(hClass, &theStruct);

		vSide = DH_Scaled38(vR, GetRandom(-50.0f, 70.0f));
		vUp = DH_Scaled38(vU, GetRandom(40.0f, 70.0f));
		vFwd = DH_ScaledV(vF, GetRandom(50.0f, 100.0f));
		vVel = vSide + (vUp + vFwd);
		{
			// vF's draw first, as retail evaluates it, because Clang evaluates operator+'s object first
			const LTFLOAT fFwdR = GetRandom(10.0f, 20.0f);
			const LTFLOAT fSideR = GetRandom(10.0f, 20.0f);
			theStruct.m_Pos = vR * fSideR + tf.m_Pos + vF * fFwdR;
		}
		DH_ClampFirePos(&vPos, &theStruct.m_Pos, &vVel);
		theStruct.m_Rotation = tf.m_Rot;
		sprintf(theStruct.m_Name, "cbradio", szName);

		propList.Add(DHPropValue("WeaponType", "Radio", 0));
		propList.Add(DHPropValue("Gravity", 1));
		propList.Add(DHPropValue("Velocity", vVel));
		propList.Add(DHPropValue("FixRotation", 1));
		theStruct.m_Flags = 0x20000;
		theStruct.m_UserData = (uint32)(uintptr_t)&propList;
		g_pLTServer->CreateObject(hClass, &theStruct);
	}

	if (!(m_dwState3c00 & 0x800000))
	{
		DH_AIDetach((CAttachments*)m_p130, m_szWeapon);
		DH_AIDetach((CAttachments*)m_p130, "GunLHand");
	}

	uint32 dwFlags = g_pLTServer->GetObjectUserFlags(m_hObject) | 0xb00;
	if (!(m_dwState3c00 & 0x200000))
	{
		dwFlags &= ~0x100000;
	}

	g_pLTServer->SetObjectUserFlags(m_hObject, dwFlags);

	HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xe7);
	g_pLTServer->WriteToMessageByte(hMsg, 0x18);
	g_pLTServer->WriteToMessageObject(hMsg, m_hObject);
	g_pLTServer->WriteToMessageByte(hMsg, 0x16);
	g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_dw3e88);
	g_pLTServer->WriteToMessageObject(hMsg, m_hObject);
	HSTRING hStr = g_pLTServer->CreateString(szName);
	g_pLTServer->WriteToMessageHString(hMsg, hStr);
	g_pLTServer->EndMessage2(hMsg, MESSAGE_NAGGLEFAST);
	g_pLTServer->FreeString(hStr);
}

// Slot 24, HostageAI's body, which passes to CharacterAI::UpdateMoveAnim
void TerroristAI::UpdateMoveAnim()
{
	CharacterAI::UpdateMoveAnim();
}

int TerroristAI::DH_DropWeapon()
{
	return DH_GetAIAmmo(m_p130);
}

// Three senses of its own: 0x80 the target in sight, 0x40 the target in view
// but not in sight, 0x100 armed.
void TerroristAI::UpdateSenses(uint32* pdwSenses)
{
	if (*pdwSenses & 0x80)
	{
		m_dwSensed |= 0x80;
		*pdwSenses &= ~0x80;
		if (m_afSenseRate[6] + m_afSenseTime[6] <= m_fTime)
		{
			m_afSenseTime[6] = m_fTime;
			m_dwSenses &= ~0x80;
			if (m_pMemory->GetTarget())
			{
				LTVector vEye;
				g_pLTServer->GetObjectPos(m_hObject, &vEye);
				if (m_n3dec == 4)
				{
					vEye.y += g_pPlayerButes->m_fCrouchGunOffsetY;
				}
				else
				{
					vEye.y += g_pPlayerButes->m_fGunOffsetY;
				}

				LTVector vTarget;
				if (!IsPlayer(m_pMemory->GetTarget()))
				{
					g_pLTServer->GetObjectPos(m_pMemory->GetTarget(), &vTarget);
				}
				else
				{
					DH_GetPlayerViewPos(&vTarget);
				}

				vTarget.y += g_pPlayerButes->m_fPlayerHeadOffsetY;
				m_dwSenses |= IsBlockedBy(&vEye, &vTarget, m_pMemory->GetTarget()) ? 0x80 : 0;
			}
		}
	}

	if (*pdwSenses & 0x40)
	{
		m_dwSensed |= 0x40;
		*pdwSenses &= ~0x40;
		if (m_afSenseRate[5] + m_afSenseTime[5] <= m_fTime)
		{
			m_dwSenses &= ~0x40;
			m_afSenseTime[5] = m_fTime;
			if (m_pMemory->GetTarget() && !CharacterAI::HasSense((void*)0x80) && !m_dw3df8)
			{
				m_dwSenses |= InFOV(m_pMemory->GetTarget(), LTNULL, LTNULL) ? 0x40 : 0;
			}
		}
	}

	if (*pdwSenses & 0x100)
	{
		m_dwSensed |= 0x100;
		*pdwSenses &= ~0x100;
		if (m_afSenseRate[7] + m_afSenseTime[7] <= m_fTime)
		{
			m_dwSenses &= ~0x100;
			m_afSenseTime[7] = m_fTime;
			if (DH_GetAIWeaponId(m_p130) != -1)
			{
				LTFLOAT fDiff = (LTFLOAT)fabs(DH_AngleDiff(m_fYaw, m_fDestYaw));
				m_dwSenses |= 0x100;
			}
		}
	}

	CharacterAI::UpdateSenses(pdwSenses);
}

void TerroristAI::PreUpdateAI()
{
	if (m_dw3c04 & 0x200)
	{
		((CAttachments*)m_p130)->Init(this);
		DH_AttachWeapon((CAttachments*)m_p130, m_szWeapon, m_dw42ec);
		m_dw3c04 &= ~0x200;
	}

	LTVector vTarget;
	if (m_pMemory->GetTarget())
	{
		m_pMemory->GetTargetPos(&vTarget);
	}

	if (m_n3c60 != 6)
	{
		m_pAnimator->m_fRate = 1.0f;
		DH_UpdateCrouch();
	}

	if (TestAndClearFlag(0x800) && m_eState != 0x25)
	{
		SetNextState(0x25, 6);
	}

	CharacterAI::PreUpdateAI();
}

// The shooting: m_dw3dc8 is what was asked (SetMoveTarget), m_dw3dcc the
// shots fired of m_dw3dd0.
// aiglue_dh.cpp's DH_GetShotAccuracy reads the accuracy through this.
LTFLOAT DHPort_ShotAccuracy(void* pTerrorist) { return ((TerroristAI*)pTerrorist)->m_f420c; }
void TerroristAI::UpdateShooting()
{
	if ((m_n3c60 == 6 && !(m_dwState3c00 & 0x100)) ||
		(!DH_AIHasWeapon(m_p130) && !DH_AIHasLeftWeapon(m_p130)))
	{
		m_dw3dc8 = 0;
	}
	else
	{
		switch (m_dw3dc8)
		{
			case 4:
			{
				if (!DH_AIHasWeapon(m_p130))
				{
					m_dw3dc8 = 0;
					return;
				}

				if (!DH_AIFireDone(DH_AIFire(m_p130, &m_FireInfo, 0))) return;
				if (m_f3dd4 > m_fTime) return;
				if (m_dw3dcc >= m_dw3dd0)
				{
					m_dw3dc8 = 0;
					return;
				}

				m_dw3dcc++;
				DH_Reload();
				m_f3dd4 = m_fTime + 3.33f;
				m_pAnimator->m_fRate = 1.0f;
			}
			return;

			case 3:
			{
				if (m_dw3dcc < m_dw3dd0)
				{
					DH_FireBurstLeft();
					m_dw3dcc++;
				}
			}
			break;

			case 2:
			{
				if (m_dw3dcc < m_dw3dd0)
				{
					DH_FireBurst();
					m_dw3dcc++;
				}
			}
			break;

			case 1:
			{
				if (!DH_AIFireDone(DH_AIFire(m_p130, &m_FireInfo, 0))) return;
				if (m_f3dd4 > m_fTime) return;

				if (DH_GetAIWeaponId(m_p130) == 6)
				{
					if (++m_dw3dcc == 2)
					{
						m_dw3dc8 = 0;
						return;
					}

					DH_FireBurst();
					return;
				}

				if (m_dw3dcc >= m_dw3dd0)
				{
					m_pAnimator->m_fRate = 1.0f;
					m_dw3dc8 = 0;
					return;
				}

				m_dw3dcc++;
				DH_FireBurst();
				m_f3dd4 = m_fTime + 0.15f;
				m_pAnimator->m_fRate = 1.0f;
			}
			return;

			default:
				return;
		}

		if (DH_AIFireDone(DH_AIFire(m_p130, &m_FireInfo, 0)))
		{
			m_pAnimator->m_fRate = 1.0f;
			m_dw3dc8 = 0;
		}
	}
}

void TerroristAI::DH_Reload()
{
	DH_AIReload(m_p130);
	ClearFlag(0x1000);
	ClearFlag(0x2000);
	ClearFlag(0x4000);
}

// One shot of the main weapon from the right hand: at the target (or along
// the hand), spread by range, cover and the player's movement; then the
// low-ammo flags and a gunshot sense.
void TerroristAI::DH_FireBurst()
{
	if (!DH_AIHasWeapon(m_p130)) return;

	LTFLOAT fPerturb;

	HMODELSOCKET hSocket;
	g_pLTServer->GetModelLT()->GetSocket(m_hObject, "RightHand", hSocket);

	LTransform tf;
	g_pLTServer->GetModelLT()->GetSocketTransform(m_hObject, hSocket, tf, LTTRUE);

	LTVector vU, vR, vF;
	g_pLTServer->GetRotationVectors(&tf.m_Rot, &vU, &vR, &vF);

	LTVector vFirePos;
	vFirePos = tf.m_Pos;
	LTVector vTarget;
	if (m_dw42b4 == 0)
	{
		DH_GetAimPos(m_pMemory->GetTarget(), &vTarget);
	}
	else if (m_dw42b4 == 1)
	{
		DH_GetAimPosFront(m_pMemory->GetTarget(), &vTarget);
	}
	else if (m_dw42b4 == 2)
	{
		vTarget = m_v42a8;
	}

	LTVector vPath;
	LTFLOAT fDist = 450.0f;
	if (m_dw42a4 == 0)
	{
		vPath = vTarget - vFirePos;
		fDist = vPath.Mag();
		if (fDist == 0.0f) fDist = 1.0f;
		vPath = vPath * (1.0f / fDist);
	}
	else if (m_dw42a4 == 1)
	{
		vPath = vF;
	}

	LTFLOAT fSpread = m_pAttrib->afValues[AIP_ACCURACY];
	LTFLOAT fScale;
	if (fDist < 100.0f)
	{
		fScale = 5.0f;
	}
	else if (fDist < 300.0f)
	{
		fScale = 2.0f;
	}
	else if (fDist < 600.0f)
	{
		fScale = 1.0f;
	}
	else
	{
		fScale = 0.5f;
	}

	fSpread = (fScale * fSpread) * m_f4288;
	DH_ModSpread(fSpread);

	LTVector vMove;
	DH_GetPlayerMoveDir(&vMove);
	if (vMove.x * vMove.x + vMove.z * vMove.z + vMove.y * vMove.y != 0.0f)
	{
		fSpread *= m_pAttrib->afValues[AIP_ACCURACYPLAYERMOTION];
	}

	if (DH_GetAIWeaponId(m_p130) == 6)
	{
		fPerturb = 0.0f;
		m_f420c = fSpread;
	}
	else if (GetRandom(0.0f, 1.0f) < fSpread)
	{
		fPerturb = 5.0f;
		m_f420c = 1.0f;
	}
	else
	{
		fPerturb = 50.0f;
		m_f420c = 0.0f;
	}

	m_FireInfo.hFiredFrom = m_hObject;
	m_FireInfo.vPath = vPath;
	m_FireInfo.vFirePos = vFirePos;
	m_FireInfo.vFlashPos = vFirePos;
	m_FireInfo.nSeed = (uint8)GetRandom(0, 255);
	m_FireInfo.bAltFire = LTFALSE;
	m_FireInfo.vFirePos -= vPath * 10.0f;
	m_FireInfo.fPerturbU = m_FireInfo.fPerturbR = fPerturb;
	m_f4208 = m_fTime;
	DH_AIFired(m_p130);

	int nAmmo = DH_GetAIAmmo(m_p130);
	if ((LTFLOAT)nAmmo < m_pAttrib->afValues[AIP_LOWAMMO])
	{
		SetFlag(0x2000);
	}

	if (nAmmo < 1)
	{
		SetFlag(0x4000);
	}

	DHAISense sense;
	sense.m_eType = 2;
	sense.m_vPos = m_vPos;
	sense.m_fRadius = 2000.0f;
	sense.m_n2c = m_n3c08;
	sense.Send(-1);

	if (m_dw3c04 & 0x80)
	{
		SendAutoEvent("Fired");
	}
}

// One shot of the second weapon from the left hand. Weapon 6 (thrown) aims
// past the target by a quarter and lobs: the farther, the higher and faster.
void TerroristAI::DH_FireBurstLeft()
{
	if (!DH_AIHasLeftWeapon(m_p130)) return;

	HMODELSOCKET hSocket;
	g_pLTServer->GetModelLT()->GetSocket(m_hObject, "GunLHand", hSocket);

	LTransform tf;
	g_pLTServer->GetModelLT()->GetSocketTransform(m_hObject, hSocket, tf, LTTRUE);

	LTVector vU, vR, vF;
	g_pLTServer->GetRotationVectors(&tf.m_Rot, &vU, &vR, &vF);

	LTVector vFirePos;
	vFirePos = tf.m_Pos;
	LTVector vTarget;
	LTVector vPath;
	if (m_dw42b4 == 0)
	{
		DH_GetAimPos(m_pMemory->GetTarget(), &vTarget);
	}
	else if (m_dw42b4 == 1)
	{
		DH_GetAimPosFront(m_pMemory->GetTarget(), &vTarget);
	}
	else if (m_dw42b4 == 2)
	{
		vTarget = m_v42a8;
		if (DH_GetAILeftWeaponId(m_p130) == 6)
		{
			vPath = vTarget - vFirePos;
			LTFLOAT fDist = vPath.Mag();
			vPath.Normalize();
			vTarget = vPath * (fDist * 1.25f) + vFirePos;
		}
	}

	if (m_dw42a4 == 0)
	{
		vPath = vTarget - vFirePos;
		vPath.Normalize();
	}
	else if (m_dw42a4 == 1)
	{
		vPath = vF;
	}

	LTFLOAT fSpread = m_pAttrib->afValues[AIP_ACCURACY];
	if (m_dw3e38 != 4 && m_dw3e38 != 0)
	{
		fSpread *= m_pAttrib->afValues[AIP_ACCURACYINMOTION];
	}

	DH_ModSpread(fSpread);

	LTVector vMove;
	DH_GetPlayerMoveDir(&vMove);
	if (vMove.x * vMove.x + vMove.z * vMove.z + vMove.y * vMove.y != 0.0f)
	{
		fSpread *= m_pAttrib->afValues[AIP_ACCURACYPLAYERMOTION];
	}

	fSpread *= 2.0f;
	LTFLOAT fScale = g_pPlayerButes->m_fMaxPerturb;
	LTFLOAT fPerturb = (1.0f - fSpread) * fScale + 1.0f;

	DH_GetAILeftWeaponId(m_p130);
	LTFLOAT fRange;
	if (DH_GetAILeftWeaponId(m_p130) == 6)
	{
		fPerturb = 1e-9f;
		fRange = 1000.0f;
	}
	else
	{
		fRange = fSpread;
	}
	m_f420c = fRange;

	m_FireInfo.hFiredFrom = m_hObject;
	m_FireInfo.vPath = vPath;
	m_FireInfo.vFirePos = vFirePos;
	m_FireInfo.vFlashPos = vFirePos;
	m_FireInfo.nSeed = (uint8)GetRandom(0, 255);
	m_FireInfo.bAltFire = LTFALSE;
	if (DH_GetAILeftWeaponId(m_p130) != 6)
	{
		m_FireInfo.vFirePos -= vPath * 10.0f;
	}

	m_FireInfo.fPerturbU = m_FireInfo.fPerturbR = fPerturb;

	if (DH_GetAILeftWeaponId(m_p130) == 6)
	{
		LTFLOAT fDist = vTarget.Dist(m_vPos);
		LTFLOAT fUp;
		LTFLOAT fSpeed;
		if (fDist < 300.0f)
		{
			fUp = (fDist - 300.0f) * 3.0f;
			fSpeed = 0.0f;
		}
		else if (fDist < 500.0f)
		{
			LTFLOAT fOver = fDist - 300.0f;
			fUp = GetRandom(-50.0f, 50.0f) + fOver * 3.0f;
			fSpeed = GetRandom(-50.0f, 50.0f) + fOver * 6.0f;
		}
		else if (fDist < 1000.0f)
		{
			LTFLOAT fOver = (fDist - 500.0f) * 2.0f;
			fUp = GetRandom(-100.0f, 100.0f) + (fOver + 500.0f);
			fSpeed = GetRandom(-100.0f, 100.0f) + (fOver + 1000.0f);
		}
		else
		{
			LTFLOAT fOver = (fDist - 1000.0f) * 2.0f + 1000.0f;
			fUp = GetRandom(-100.0f, 100.0f) + fOver;
			fSpeed = GetRandom(-100.0f, 100.0f) + fOver;
		}

		if (fUp > 1500.0f) fUp = 1500.0f;

		m_FireInfo.fDH50 = fSpeed * 0.001f;
		m_FireInfo.bDH54 = LTTRUE;
		if (m_FireInfo.fDH50 < 0.0f) m_FireInfo.fDH50 = 0.0f;

		m_FireInfo.vPath.y += fUp * 0.001f;
		m_FireInfo.vPath.Normalize();

		DHAISense sense;
		sense.m_eType = 7;
		sense.m_hSource = m_hObject;
		*(LTVector*)sense.m_dw18 = vTarget;
		sense.Send(-1);
	}

	m_f4208 = m_fTime;
	DH_AIFiredLeft(m_p130);

	if (DH_GetAILeftWeaponId(m_p130) != 6)
	{
		DHAISense sense;
		sense.m_eType = 2;
		sense.m_vPos = m_vPos;
		sense.m_fRadius = 2000.0f;
		sense.m_n2c = m_n3c08;
		sense.Send(-1);
	}
}

LTBOOL TerroristAI::DH_TargetNear()
{
	if (!DH_IsTeam1(m_hObject))
	{
		LTVector vPos;
		m_pMemory->GetTargetSourcePos(&vPos);
		if (vPos.Dist(m_vPos) < m_f42bc &&
			g_pLTServer->GetTime() - m_pMemory->GetTargetTime() < 5.0f)
		{
			return LTTRUE;
		}
	}

	return LTFALSE;
}

void TerroristAI::DH_SetCrouch(int bCrouch)
{
	m_n4280 = bCrouch;
	m_f4284 = m_fTime;
}

// Slot 33: crouch? A roll against "like_crouch", held for 0.4 s, and changed
// only when nothing argues against it.
LTBOOL TerroristAI::ShouldCrouch()
{
	int nRoll = GetRandom(1, 99);
	bool bFree = true;
	LTBOOL bCrouch = nRoll <= (int)(m_f42c0 * 100.0f);

	if (m_fTime - m_f3bf8 <= 2.0f) bFree = false;

	LTVector vPos;
	m_pMemory->GetTargetSourcePos(&vPos);
	if (vPos.DistSqr(m_vPos) < 40000.0f) bFree = false;

	if (!m_Dodge.DH_IsReady()) bFree = false;

	if (m_fTime - m_f4284 < 0.4f)
	{
		bCrouch = m_n4280;
	}
	else if (m_fTime - m_f4298 < 1.5f)
	{
		bFree = false;
	}

	LTBOOL bCrouched = (m_n3dec == 4);
	if (bCrouch != bCrouched && !bFree)
	{
		bCrouch = bCrouched;
	}

	return bCrouch;
}

LTBOOL TerroristAI::DH_WantsSuppress()
{
	int nRoll = GetRandom(1, 99);
	return nRoll <= (int)(m_f42c4 * 100.0f);
}

int TerroristAI::HandleTask(int eMsg, int nParam)
{
	switch (m_n3c38)
	{
		case 0x25:
		{
			switch (eMsg)
			{
				case 3:
				{
					if (IsAnimDone(0))
					{
						if (m_n3dec == 4)
						{
							m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchAlert, 1, 0);
						}
						else
						{
							m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandAlert, 1, 0);
						}
						return 4;
					}
				}
				return 5;

				case 1:
				{
					if (!DH_AIHasWeapon(m_p130))
					{
						m_dw3dc8 = 0;
						return 4;
					}

					DH_Reload();
					if (m_n3dec == 4)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchReload, 0, 0);
					}
					else
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandReload, 0, 0);
					}
				}
				return 5;
			}
		}
		break;

		case 0x24:
		{
			switch (eMsg)
			{
				case 1:
					SetMoveTarget(4, 1);
					return 4;
			}
		}
		break;

		case 0x23:
		{
			switch (eMsg)
			{
				case 1:
					SetMoveTarget(1, GetRandom((uint16)nParam, (uint32)nParam >> 16));
					return 4;
			}
		}
		break;
	}

	return CharacterAI::HandleTask(eMsg, nParam);
}

// How far above (3), level with (2, 1) or below (0) one object is from another.
int DH_GetHeightClass(HOBJECT hFrom, HOBJECT hTo)
{
	LTVector vFrom, vTo;
	g_pLTServer->GetObjectPos(hFrom, &vFrom);
	g_pLTServer->GetObjectPos(hTo, &vTo);

	LTVector vDir;
	vDir = vTo - vFrom;
	vDir.Normalize();

	LTFLOAT fDot = g_vDHCopterUp.Dot(vDir);
	if (fDot > 0.8f) return 3;
	if (fDot > 0.5f) return 2;
	if (fDot < -0.5f) return 0;
	return 1;
}

int DH_GetCrouchHeightClass(HOBJECT hFrom, HOBJECT hTo)
{
	LTVector vFrom, vTo;
	g_pLTServer->GetObjectPos(hFrom, &vFrom);
	g_pLTServer->GetObjectPos(hTo, &vTo);

	LTVector vDir;
	vDir = vTo - vFrom;
	vDir.Normalize();

	LTFLOAT fDot = g_vDHCopterUp.Dot(vDir);
	if (fDot > 0.5f) return 3;
	if (fDot > 0.3f) return 2;
	if (fDot < -0.5f) return 0;
	return 1;
}

// Does a hit stop a shot: the world, a world model, or anything but a
// see-through character.
static LTBOOL DH_BlocksShot(IntersectInfo* pInfo)
{
	LTBOOL bBlocks = (pInfo->m_hPoly != INVALID_HPOLY);
	if (!bBlocks)
	{
		bBlocks = (g_pLTServer->Physics()->IsWorldObject(pInfo->m_hObject) == LT_YES);
		if (!bBlocks)
		{
			bBlocks = (g_pLTServer->GetObjectFlags(pInfo->m_hObject) == 2);
		}
	}

	uint32 dwFlags = g_pLTServer->GetObjectUserFlags(pInfo->m_hObject);
	if (!bBlocks)
	{
		uint32 nType = dwFlags & 0xff;
		if ((nType != 1 && nType != 2 && nType != 3 && nType != 6) ||
			(!(dwFlags & 0x80000) && (dwFlags & 0xff00) != 0x400))
		{
			bBlocks = LTTRUE;
		}
	}

	return bBlocks;
}

// Moves pvPos back to pvFrom when a step of 20 along pvDir, or the line
// from pvFrom to pvPos, is blocked.
void DH_ClampFirePos(LTVector* pvFrom, LTVector* pvPos, LTVector* pvDir)
{
	LTVector vDir = *pvDir;
	vDir.Normalize();
	LTVector vStep = vDir * 20.0f;
	LTVector vTo = *pvPos + vStep;

	IntersectQuery IQuery;
	IntersectInfo IInfo;

	IQuery.m_Flags	= INTERSECT_HPOLY;
	IQuery.m_From	= *pvFrom;
	IQuery.m_To		= *pvPos;

	if (!g_pLTServer->IntersectSegment(&IQuery, &IInfo) || !DH_BlocksShot(&IInfo))
	{
		IQuery.m_From	= *pvPos;
		IQuery.m_To		= vTo;

		if (!g_pLTServer->IntersectSegment(&IQuery, &IInfo)) return;
		if (!DH_BlocksShot(&IInfo)) return;
	}

	*pvPos = *pvFrom;
	pvPos->y += 40.0f;
	pvDir->Init();
}

int DH_SenseFlagFromName(char* szName)
{
	return !_stricmp("SEE_ENEMY", szName) ? 0x40 :
		!_stricmp("TFACE_ALLOW_FIRE", szName) ? 0x100 :
		!_stricmp("THREAT", szName) ? 8 :
		_stricmp("ENEMY_OCCLUDED", szName) ? 0 : 0x80;
}

int DH_SenseIdFromName(char* szName)
{
	return !_stricmp("SEE_ENEMY", szName) ? 6 :
		!_stricmp("TFACE_ALLOW_FIRE", szName) ? 8 :
		!_stricmp("THREAT", szName) ? 3 :
		_stricmp("ENEMY_OCCLUDED", szName) ? 0 : 7;
}

int DH_ParseSenseFlags(char* szSenses)
{
	ConParse parse;
	parse.Init(szSenses);
	if (g_pLTServer->Common()->Parse(&parse) != LT_OK) return 0;

	int nFlags = 0;
	for (int i = 0; i < parse.m_nArgs; i++)
	{
		nFlags |= DH_SenseFlagFromName((char*)parse.m_Args[i]);
	}

	return nFlags;
}

HOBJECT TerroristAI::DH_GetWeaponTarget()
{
	if (!DH_AICurWeapon(m_p130)) return LTNULL;

	return DH_AICurWeapon(m_p130)->GetModelObject();
}

// A property list item's value as a truth value (dlight_dh.cpp's).
inline LTBOOL DH_PropItemBool(DHPropItem* pItem)
{
	switch (pItem->m_eType)
	{
		case 5: return pItem->m_nInt != 0;
		case 6: return pItem->m_fReal != 0.0f;
		case 7: return pItem->m_dwUint;
	}
	return LTFALSE;
}

// The terrorist's own properties, and the rest are CharacterAI's
LTBOOL TerroristAI::DH_SetProps(DHPropList* pPropList)
{
	if (m_n3c60 == 6 && !(m_dwState3c00 & 0x100)) return LTTRUE;

	int nCount = pPropList->GetCount();
	int nGuard = 0;
	for (int i = 0; i < nCount; i++)
	{
		if (nGuard++ > 1000) break;

		DHPropItem* pItem = pPropList->GetItem(i);
		if (!pItem) continue;
		const char* szName = pItem->m_szName;

		if (!_stricmp(szName, "FireVector"))
		{
			if (!_stricmp(pItem->GetString(), "target"))
			{
				m_dw42a4 = 0;
			}
			else if (!_stricmp(pItem->GetString(), "weapon"))
			{
				m_dw42a4 = 1;
			}
			continue;
		}
		if (!_stricmp(szName, "FireDest"))
		{
			m_v42a8 = pItem->m_vVec;
			continue;
		}
		if (!_stricmp(szName, "FireDestType"))
		{
			if (!_stricmp(pItem->GetString(), "enemy"))
			{
				m_dw42b4 = 0;
			}
			else if (!_stricmp(pItem->GetString(), "enemyfront"))
			{
				m_dw42b4 = 1;
			}
			else if (!_stricmp(pItem->GetString(), "pos"))
			{
				m_dw42b4 = 2;
			}
			continue;
		}
		if (!_stricmp(szName, "second_weapon"))
		{
			continue;
		}
		if (!_stricmp(szName, "like_pistol"))
		{
			m_b42b8 = DH_PropItemBool(pItem);
			continue;
		}
		if (!_stricmp(szName, "pistol_dist"))
		{
			m_f42bc = pItem->GetReal();
			continue;
		}
		if (!_stricmp(szName, "like_crouch"))
		{
			m_f42c0 = pItem->GetReal();
			continue;
		}
		if (!_stricmp(szName, "like_supresive"))
		{
			m_f42c4 = pItem->GetReal();
			continue;
		}
		if (!_stricmp(szName, "sound_is_threat"))
		{
			m_b42d4 = DH_PropItemBool(pItem);
			continue;
		}
		if (!_stricmp(szName, "weaponstay"))
		{
			m_dwState3c00 &= ~0x800000;
			m_dwState3c00 |= DH_PropItemBool(pItem) ? 0x800000 : 0;
			continue;
		}
		if (!_stricmp(szName, "dropweapon"))
		{
			m_dwState3c00 &= ~0x800;
			m_dwState3c00 |= DH_PropItemBool(pItem) ? 0 : 0x800;
			continue;
		}
		if (!_stricmp(szName, "useflashbang"))
		{
			m_dwState3c00 &= ~0x1000000;
			m_dwState3c00 |= DH_PropItemBool(pItem) ? 0x1000000 : 0;
			continue;
		}
		if (!_stricmp(szName, "flashbang_period"))
		{
			m_f42dc = pItem->GetReal();
		}
	}

	return CharacterAI::DH_SetProps(pPropList);
}

LTBOOL TerroristAI::IsAlertState(int eState)
{
	if (eState == 0x15) return LTTRUE;
	if (eState == 0x26) return LTTRUE;
	return CharacterAI::IsAlertState(eState);
}

char* TerroristAI::GetDialogSound(int nSound)
{
	return CharacterAI::GetDialogSound(nSound);
}

void TerroristAI::MaybeFlinchAway()
{
	CharacterAI::MaybeFlinchAway();
}

BEGIN_CLASS(TerroristAI)
END_CLASS_DEFAULT_FLAGS(TerroristAI, CharacterAI, LTNULL, LTNULL, CF_HIDDEN)
