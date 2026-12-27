// Die Hard's player object. It derives from Die Hard's CCharacter and carries McClane's own state:
// health, stamina, a ladder or rope state, the fire extinguisher's steam, and the script model that follows him.

#include <stdio.h>
#include <string.h>
#include "character_dh.h"
#include "proplist_dh.h"
#include "dh/CVarTrack_dh.h"
#include "iltcommon.h"
#include "iltphysics.h"

#define INVALID_ANI				((HMODELANIM)-1)
#define MID_DH_FORCEPOS			0xd6
#define MID_DH_PLAYERSTATS		0x67
#define MID_DH_CLIENTUPDATE		0xd4
#define MID_DH_SHAKE			0xdb

// Plays a sound described by a PlaySoundInfo
LTRESULT DH_PlaySound(PlaySoundInfo* pInfo, int bAlert);
LTBOOL IsKindOf(HOBJECT hObj, const char* szClass);
LTBOOL IsCharacter(HOBJECT hObject);
LTBOOL IsAI(HOBJECT hObject);
// Whether the object is a GameBase
#define DH_IsGameBase IsGameBase
LTBOOL DH_IsGameBase(HOBJECT hObject);
// NOLF ServerUtilities' SendTriggerMsgToObject
void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, HSTRING hMsg);
// Hands a string to the script manager
void PostScriptEvent(const char* szEvent);
int GetRandom(int lo, int hi);
int DH_GetDifficulty();

#include "dh/ServerSoundMgr.h"

// Damage to the player is scaled by a float per difficulty
#include "CharacterButes_dh.h"

#include "dh/WeaponMgr_dh.h"
#include "dh/Attachments.h"
#define DH_NUM_WEAPONS()	g_pWeaponMgr->GetNumWeapons()
#define DH_NUM_AMMO()		g_pWeaponMgr->GetNumAmmoTypes()
#define DH_WEAPON_ID(p)		(p)->GetId()

#include "dh/Steam_dh.h"

#include "playerobj_dh.h"

// Retail's body is empty, so its list of objects kept alive across a level change is always empty
void CPlayerObj::BuildKeepAlives(ObjectList* pList)
{
}

// The player and its object
extern CPlayerObj* g_pDHPlayerObj;
extern HOBJECT g_hDHPlayerObject;
// Where the player is, kept by Update, and far away without one
extern LTVector g_vDHInvalidPos;
#define g_vDHPlayerPos g_vDHInvalidPos

LTFLOAT g_fDHPlayerDamageScale = 0.01f;
LTBOOL g_bDHUpdatePlayerPos = LTTRUE;

BEGIN_CLASS(CPlayerObj)
END_CLASS_DEFAULT_FLAGS(CPlayerObj, CCharacter, LTNULL, LTNULL, CF_HIDDEN)

int g_nDHDodges = 1;
int g_nDHBombs = 1;
int g_nDHHitFlinch = 1;
uint8 g_bDHFirstRest = 1;

// The player's sound, one at a time
static HLTSOUND s_hDHPlayerSound;

// The first function of the unit: hands a value to the player.
void DH_PlayerSetFloat(LTFLOAT fValue)
{
	g_pDHPlayerObj->DH_SetFloat(fValue);
}

// The shell's mission restore writes these as hundredths
void DHPort_PlayerSetRestored(CPlayerObj* pPlayer, LTFLOAT fHealth, LTFLOAT fStamina, LTFLOAT f1b0)
{
	pPlayer->m_fHealth = fHealth;
	pPlayer->m_fStamina = fStamina;
	pPlayer->m_f1b0 = f1b0;
}

void CPlayerObj::DH_SetSprint(uint32 dwValue)
{
	m_dw21c = dwValue;
}

// Puts the script model where the player's DH_GetAttachmentPos says.
void CPlayerObj::DH_MoveAttachment()
{
	LTVector vPos;
	g_pDHPlayerObj->DH_GetAttachmentPos(&vPos);
	g_pLTServer->SetObjectPos(m_hScriptModel, &vPos);
}

#include "simplemodel_dh.h"

// Hands the script model an object to follow: the player's, sized 5x30x5,
// or none, shrunk and parked far away.
void CPlayerObj::DH_SetAttachObject(HOBJECT hObj)
{
	if (m_hDH218 == hObj) return;

	m_hDH218 = hObj;

	if (hObj)
	{
		CSimpleModel* pModel = (CSimpleModel*)g_pLTServer->HandleToObject(m_hScriptModel);
		pModel->DH_Attach(LTNULL, LTNULL, g_hDHPlayerObject, LTTRUE);

		LTVector vDims(5.0f, 30.0f, 5.0f);
		g_pLTServer->SetObjectDims(m_hScriptModel, &vDims);
		DH_MoveAttachment();
	}
	else
	{
		CSimpleModel* pModel = (CSimpleModel*)g_pLTServer->HandleToObject(m_hScriptModel);
		pModel->DH_Attach(LTNULL, LTNULL, LTNULL, LTTRUE);

		LTVector vDims(1.0f, 1.0f, 1.0f);
		g_pLTServer->SetObjectDims(m_hScriptModel, &vDims);

		LTVector vPos(1000000.0f, 1000000.0f, 1000000.0f);
		g_pLTServer->SetObjectPos(m_hScriptModel, &vPos);
	}
}

// Stops the last sound once it is done and plays the named one, if no other
// is playing.
void DH_PlayPlayerSound(char* szSound, HOBJECT hUnused = LTNULL)
{
	if (s_hDHPlayerSound)
	{
		LTBOOL bDone;
		if (g_pLTServer->IsSoundDone(s_hDHPlayerSound, &bDone) != LT_OK || bDone)
		{
			g_pLTServer->KillSound(s_hDHPlayerSound);
			s_hDHPlayerSound = LTNULL;
		}
	}

	if (szSound && !s_hDHPlayerSound)
	{
		PlaySoundInfo playSoundInfo;
		memset(&playSoundInfo, 0, sizeof(PlaySoundInfo));
		playSoundInfo.m_dwFlags = PLAYSOUND_GETHANDLE | PLAYSOUND_TIME;
		strncpy(playSoundInfo.m_szSoundName, szSound, _MAX_PATH);
		playSoundInfo.m_nPriority = 6;
		DH_PlaySound(&playSoundInfo, 2);
		s_hDHPlayerSound = playSoundInfo.m_hSound;
	}
}

// Cleared by the constructor. Update resets the music once when it and the music reset flag are set.
static LTBOOL s_bDHPendingUpdate;

CPlayerObj::CPlayerObj() : CCharacter()
{
	m_bFirstUpdate		= LTTRUE;
	m_bDead				= LTFALSE;
	m_nWeaponState		= 0;
	m_hClient			= LTNULL;
	m_nClientMoveCode	= 1;
	m_pPlayerAttachments = LTNULL;
	m_pnAmmoCounts		= LTNULL;
	m_b168				= 0;

	uint8 nNumAmmo = (uint8)DH_NUM_AMMO();
	if (nNumAmmo > 0)
	{
		m_pnAmmoCounts = new int[nNumAmmo];
		// Clears one byte per ammo type, not one int
		memset(m_pnAmmoCounts, 0, nNumAmmo);
	}

	m_dwClientUpdate	= 4;
	m_f190				= 0.0f;
	m_nContainers		= 0;
	m_fA4				= 60.0f;
	m_fHealth			= 1.0f;
	m_fA8				= 100.0f;
	m_fAC				= 50.0f;
	m_fLastHealth		= 0.0f;
	m_fB0				= 400.0f;
	m_fB4				= 175.0f;
	m_fStamina			= 1.0f;
	m_dw1d8				= 0;
	m_dw1dc				= 0;
	m_fLastStamina		= 0.0f;
	m_dw1e0				= 0;
	m_dw160				= 0;
	m_f1b0				= 1.0f;
	m_pClientSaveData	= LTNULL;
	m_f174				= 5.0f;
	m_fLast1b0			= 0.0f;
	m_dw21c				= 0;
	m_f1bc				= 0.0f;
	m_f1c0				= 0.0f;
	m_f1c4				= 0.0f;
	m_f1c8				= 0.0f;
	m_f1cc				= 0.0f;
	m_f1d0				= 0.0f;
	m_f1d4				= 0.0f;
	m_f1b8				= 0.0f;
	m_f1ac				= 0.0f;

	s_bDHPendingUpdate	= LTFALSE;
}

CPlayerObj::~CPlayerObj()
{
	g_pDHPlayerObj = LTNULL;
	g_hDHPlayerObject = LTNULL;
	g_vDHPlayerPos.Init(100000000000.0f, 100000000000.0f, 100000000000.0f);

	if (m_pnAmmoCounts)
	{
		delete [] m_pnAmmoCounts;
	}

	if (m_pSteam)
	{
		g_pLTServer->RemoveObject(m_pSteam->m_hObject);
		m_pSteam = LTNULL;
	}
}

// "cpos" moves the player and tells the client; everything else is
// CCharacter's.
LTBOOL CPlayerObj::DH_SetProps(DHPropList* pPropList)
{
	int nCount = pPropList->GetCount();

	for (int i = 0; i < nCount; i++)
	{
		DHPropItem* pItem = pPropList->GetItem(i);
		if (!pItem) continue;
		const char* szName = pItem->m_szName;

		if (_stricmp(szName, "cpos") == 0)
		{
			g_pLTServer->SetObjectPos(m_hObject, &pItem->m_vVec);
			SendForcePos();
		}
	}

	return CCharacter::DH_SetProps(pPropList);
}

// The player's position, moved 25 units to the side while climbing.
void CPlayerObj::DH_GetAttachmentPos(LTVector* pvPos)
{
	g_pLTServer->GetObjectPos(m_hObject, pvPos);

	if (m_eClimbState)
	{
		LTRotation rRot;
		LTVector vU, vR, vF;
		g_pLTServer->GetObjectRotation(m_hObject, &rRot);
		g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

		int eState = m_eClimbState;
		if (eState == 1 || eState == 2)
		{
			*pvPos -= vR * 25.0f;
		}
		else
		{
			*pvPos += vR * 25.0f;
		}
	}
}

// The direction the movement keys ask for.
void CPlayerObj::DH_GetMoveDir(LTVector* pvDir)
{
	LTRotation rRot;
	LTVector vU, vR, vF;
	g_pLTServer->GetObjectRotation(m_hObject, &rRot);
	g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

	pvDir->Init();

	if (m_dwControlFlags & 1)
	{
		*pvDir = vF;
	}
	if (m_dwControlFlags & 2)
	{
		*pvDir -= vF;
	}
	if (m_dwControlFlags & 0x20)
	{
		*pvDir += vR;
	}
	if (m_dwControlFlags & 0x10)
	{
		*pvDir -= vR;
	}
}

// The client's commands, read through IsCommandOn, as control flags.
uint32 CPlayerObj::GetControlFlags()
{
	m_dwLastControlFlags = m_dwControlFlags;
	m_dwControlFlags = 0;

	if (g_pLTServer->IsCommandOn(m_hClient, 0)) m_dwControlFlags |= 1;
	if (g_pLTServer->IsCommandOn(m_hClient, 1)) m_dwControlFlags |= 2;
	if (g_pLTServer->IsCommandOn(m_hClient, 2)) m_dwControlFlags |= 8;
	if (g_pLTServer->IsCommandOn(m_hClient, 3)) m_dwControlFlags |= 4;
	if (g_pLTServer->IsCommandOn(m_hClient, 4)) m_dwControlFlags |= 0x10;
	if (g_pLTServer->IsCommandOn(m_hClient, 5)) m_dwControlFlags |= 0x20;
	if (g_pLTServer->IsCommandOn(m_hClient, 8)) m_dwControlFlags |= 0x100;
	if (g_pLTServer->IsCommandOn(m_hClient, 9)) m_dwControlFlags |= 0x200;
	if (g_pLTServer->IsCommandOn(m_hClient, 0xb)) m_dwControlFlags |= 0x400;
	if (g_pLTServer->IsCommandOn(m_hClient, 0xa)) m_dwControlFlags |= 0x800;
	if (g_pLTServer->IsCommandOn(m_hClient, 0xc)) m_dwControlFlags |= 0x1000;

	if (m_dw21c)
	{
		m_dwControlFlags |= 0x1000;
	}

	if ((m_dwLastControlFlags & 0x800) && !(m_dwControlFlags & 0x800) && !DH_CanStand())
	{
		if (m_dwLastControlFlags & 0x800)
		{
			m_dwControlFlags |= 0x800;
		}
	}

	return m_dwControlFlags;
}

// Cheats: 0 gives every weapon but 8 and 9 and 1000 rounds of every ammo
// type but 8 and 9; 1 and 2 set the AI and player damage console variables.
void CPlayerObj::DH_Cheat(int nCheat, uint8 nValue)
{
	char szBuf[100];

	switch (nCheat)
	{
		case 0:
		{
			if (!m_pPlayerAttachments) break;

			int i;
			for (i = 0; i < DH_NUM_WEAPONS(); i++)
			{
				if (i != 8 && i != 9)
				{
					m_pPlayerAttachments->ObtainWeapon(i);
				}
			}

			for (i = 0; i < DH_NUM_AMMO(); i++)
			{
				if (i != 8 && i != 9)
				{
					m_pPlayerAttachments->AddAmmo(i, 1000);
				}
			}
		}
		break;

		case 1:
		{
			g_pLTServer->SetGameConVar("AITakeDamage", _itoa(nValue, szBuf, 10));
		}
		break;

		case 2:
		{
			g_pLTServer->SetGameConVar("PlayerTakeDamage", _itoa(nValue, szBuf, 10));
		}
		break;
	}
}

// Reads up to five strings from the client and hands them to DH_HandleTweak.
void CPlayerObj::DH_HandleTweakMsg(HMESSAGEREAD hRead)
{
	char szArgs[5][100];
	char* pArgs[6];
	pArgs[0] = szArgs[0];
	pArgs[1] = szArgs[1];
	pArgs[2] = szArgs[2];
	pArgs[3] = szArgs[3];
	pArgs[4] = szArgs[4];
	pArgs[5] = (char*)pArgs;

	int nArgs = g_pLTServer->ReadFromMessageByte(hRead);

	for (int i = 0; i < nArgs; i++)
	{
		HSTRING hStr = g_pLTServer->ReadFromMessageHString(hRead);
		strcpy(szArgs[i], g_pLTServer->GetStringData(hStr));
		g_pLTServer->FreeString(hStr);
	}

	DH_HandleTweak(nArgs, pArgs);
}

// Globals the tweak message sets
extern LTFLOAT g_fDHAITime;
extern LTFLOAT g_fDHFlinchHitScale;
extern int g_nDHHitFlinch;
extern int g_nDHDodges;
extern int g_nDHBombs;
// The "freezeflinch2" tweak, which ai_flinch_dh.cpp reads
LTFLOAT g_fDHFlinchFreeze;

void CPlayerObj::DH_HandleTweak(int nArgs, char** pArgs)
{
	if (_stricmp(pArgs[0], "aitime") == 0)
	{
		g_fDHAITime = (LTFLOAT)atof(pArgs[1]);
	}
	else if (_stricmp(pArgs[0], "scaleflinch2") == 0)
	{
		g_fDHFlinchHitScale = (LTFLOAT)atof(pArgs[1]);
	}
	else if (_stricmp(pArgs[0], "flinch1") == 0)
	{
		g_nDHHitFlinch = atoi(pArgs[1]);
	}
	else if (_stricmp(pArgs[0], "dodges") == 0)
	{
		g_nDHDodges = atoi(pArgs[1]);
	}
	else if (_stricmp(pArgs[0], "bombs") == 0)
	{
		g_nDHBombs = atoi(pArgs[1]);
	}
	else if (_stricmp(pArgs[0], "freezeflinch2") == 0)
	{
		g_fDHFlinchFreeze = (LTFLOAT)atof(pArgs[1]);
	}
}

void CPlayerObj::CreateAttachments()
{
	if (!m_pPlayerAttachments)
	{
		m_pPlayerAttachments = new CPlayerAttachments;
		m_pAttachments = m_pPlayerAttachments;
	}
}


// The fire extinguisher's spray: a Steam object, created with its settings in
// a property list passed through the create struct's user data.
static inline LTVector DH_Vec3(LTFLOAT x, LTFLOAT y, LTFLOAT z) { return LTVector(x, y, z); }
Steam* CPlayerObj::CreateSteam()
{
	HCLASS hClass = g_pLTServer->GetClass("Steam");

	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);

	DHPropListBuilder propList;
	propList.Add(DHPropValue("Particle", "Textures\\FX\\Sprites\\steam01.spr", 0));
	propList.Add(DHPropValue("NumParticles", 1.0f));
	propList.Add(DHPropValue("StartActive", 0.0f));
	propList.Add(DHPropValue("StartAlpha", 1.0f));
	propList.Add(DHPropValue("EndAlpha", 0.0f));
	propList.Add(DHPropValue("Range", 500.0f));
	propList.Add(DHPropValue("ParticleRadius", 10000.0f));
	propList.Add(DHPropValue("StartScale", 0.1f));
	propList.Add(DHPropValue("EndScale", 5.0f));
	propList.Add(DHPropValue("VolumeRadius", 0.0f));
	propList.Add(DHPropValue("CreateDelta", 0.01f));
	propList.Add(DHPropValue("ParticleVelocity", 400.0f));
	propList.Add(DHPropValue("Color1", DH_Vec3(255.0f, 255.0f, 255.0f)));
	propList.Add(DHPropValue("bExtinguisherEffect", 1));

	theStruct.m_Flags = 0x20000;
	theStruct.m_UserData = (uint32)(uintptr_t)&propList;

	return (Steam*)g_pLTServer->CreateObject(hClass, &theStruct);
}

// Tells the client where the player is, with the next move code.
void CPlayerObj::SendForcePos()
{
	if (!m_hClient) return;

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	m_nClientMoveCode++;

	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(m_hClient, MID_DH_FORCEPOS);
	g_pLTServer->WriteToMessageByte(hMessage, m_nClientMoveCode);
	g_pLTServer->WriteToMessageVector(hMessage, &vPos);
	g_pLTServer->EndMessage(hMessage);
}

// How far into the climb's half-second transition the player is, 0..1.
LTFLOAT CPlayerObj::DH_GetClimbLerp()
{
	if (!m_eClimbState) return 0.0f;

	LTFLOAT fLerp = (g_pLTServer->GetTime() - m_fClimbTime) * 10.0f;
	if (fLerp > 1.0f) fLerp = 1.0f;
	if (fLerp < 0.0f) fLerp = 0.0f;
	return fLerp;
}

void CPlayerObj::DH_StopSteam()
{
	if (m_pSteam && m_fSteamTime != 0.0f)
	{
		m_fSteamTime = 0.0f;
		m_pSteam->TurnOff();
	}
}

// A sense on the stack, (to, type, value), which its constructor sends
#include "characterai_dh.h"

void CPlayerObj::DH_SetFloat(LTFLOAT fValue)
{
	m_f1b0 += fValue * 0.01f;
	if (m_f1b0 > 1.0f)
	{
		m_f1b0 = 1.0f;
	}

	DHAISense sense(-1, 5, m_f1b0);
}

void CPlayerObj::DH_ChangeWeapon(uint8 nWeapon)
{
	if (m_pPlayerAttachments)
	{
		m_pPlayerAttachments->ChangeWeapon(nWeapon);
	}
}

void CPlayerObj::DH_SendWeaponMsg(uint8 nA, uint8 nB)
{
	if (!m_hClient) return;

	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(m_hClient, 0x82);
	g_pLTServer->WriteToMessageByte(hMessage, nA);
	g_pLTServer->WriteToMessageByte(hMessage, nB);
	g_pLTServer->EndMessage(hMessage);
}

LTBOOL CPlayerObj::DH_IsArmed()
{
	return m_nWeaponState == 2;
}

void CPlayerObj::PreCreateSpecialFX(CHARCREATESTRUCT& cs)
{
	cs.nTrackers = 0;
	cs.nDimsTracker = 0;
	cs.byFXFlags &= ~8;
	cs.bIsPlayer = LTTRUE;
}

void CPlayerObj::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	GameBase::TriggerMsg(hSender, szMsg);
}

void CPlayerObj::DH_SendPlayerDied(uint8 nValue)
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0x8d);
	g_pLTServer->WriteToMessageByte(hMessage, nValue);
	g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
}

// ----------------------------------------------------------------------- //
// Weapons, activation, the client's messages


// The activation ray's filter: doors' knobs, clips, unbreakable glass and
// triggers are skipped; pickups, bombs and AIs are hit; anything else only
// when it is ray-hittable.
bool ActivateFilterFn(HOBJECT hObj, void *pUserData)
{
	LTBOOL bRet;

	if (!hObj) bRet = LTFALSE;
	else if (IsKindOf(hObj, "CDoorKnob")) bRet = LTFALSE;
	else if (IsKindOf(hObj, "Clip")) bRet = LTFALSE;
	else if (IsKindOf(hObj, "Glass") && (uint8)g_pLTServer->GetObjectUserFlags(hObj) == 1) bRet = LTFALSE;
	else if (IsKindOf(hObj, "CTrigger")) bRet = LTFALSE;
	else if (IsKindOf(hObj, "PickupItem")) bRet = LTTRUE;
	else if (IsKindOf(hObj, "CBomb")) bRet = LTTRUE;
	else if (IsAI(hObj)) bRet = LTTRUE;
	else bRet = (g_pLTServer->GetObjectFlags(hObj) >> 13) & 1;

	return bRet;
}

bool TriggerFilterFn(HOBJECT hObj, void *pUserData)
{
	return IsKindOf(hObj, "CTrigger") != 0;
}

void CPlayerObj::DH_ReloadWeapon()
{
	CWeapon* pWeapon = m_pPlayerAttachments->GetWeapon();
	if (pWeapon)
	{
		pWeapon->ReloadClip(LTFALSE, pWeapon->GetParent()->GetAmmoCount(pWeapon->GetAmmoId()));
	}
}


// A carried weapon list, enumerated as weapons (an id) and as ammo (an id and an amount)
struct DHWeaponEntry
{
	// CWeaponData's and CAmmoData's vtable, because their fields follow a pointer on x64
	void*	m_pVtbl;
	int		m_nId;			// +4
	int		m_nAmount;		// +8
};


class DHWeaponList
{
public:
	int EnumerateWeapons(DHWeaponEntry** apEntries, int nMax);
	int EnumerateAmmo(DHWeaponEntry** apEntries, int nMax);

	// CMissionData's vtable and m_nMission, so m_nDH8 is its m_nLevel on x64 too
	void*		m_pVtbl;
	int			m_nMission;
	int			m_nDH8;			// +8: nothing is restored while it is positive
};

// The two enumerations: the list is the shell's CMissionData, and they are its GetWeapons and GetAmmo
int DHWeaponList::EnumerateWeapons(DHWeaponEntry** apEntries, int nMax)
{
	return ((CMissionData*)this)->GetWeapons((CWeaponData**)apEntries, nMax);
}
int DHWeaponList::EnumerateAmmo(DHWeaponEntry** apEntries, int nMax)
{
	return ((CMissionData*)this)->GetAmmo((CAmmoData**)apEntries, nMax);
}

// Gives the player every weapon and ammo amount in the list and reloads
// each weapon.
void CPlayerObj::DH_RestoreWeapons(DHWeaponList* pList)
{
	if (!pList || pList->m_nDH8 > 0) return;

	if (m_pPlayerAttachments)
	{
		m_pPlayerAttachments->ResetAllWeapons();
	}

	DHWeaponEntry* apWeapons[100];
	int nWeapons = pList->EnumerateWeapons(apWeapons, 100);
	int i;

	for (i = 0; i < nWeapons; i++)
	{
		if (m_pPlayerAttachments)
		{
			m_pPlayerAttachments->ObtainWeapon(apWeapons[i]->m_nId);

			CWeapon* pWeapon = m_pPlayerAttachments->GetWeapon((uint8)apWeapons[i]->m_nId);
			if (pWeapon)
			{
				pWeapon->CacheFiles();
			}
		}
	}

	DHWeaponEntry* apAmmo[100];
	int nAmmo = pList->EnumerateAmmo(apAmmo, 100);

	for (i = 0; i < nAmmo; i++)
	{
		if (m_pPlayerAttachments)
		{
			m_pPlayerAttachments->AddAmmo(apAmmo[i]->m_nId, apAmmo[i]->m_nAmount);
		}
	}

	for (i = 0; i < nWeapons; i++)
	{
		CWeapon* pWeapon = m_pPlayerAttachments->GetWeapon((uint8)apWeapons[i]->m_nId);
		g_pWeaponMgr->GetWeapon(apWeapons[i]->m_nId);
		pWeapon->ReloadClip(LTFALSE, -1);
	}
}

// Sends MID_TOUCHNOTIFY to the first trigger on the segment.
LTBOOL CPlayerObj::DH_TouchTriggers(LTVector* pvFrom, LTVector* pvTo)
{
	IntersectQuery iQuery;
	IntersectInfo iInfo;

	iQuery.m_Flags = INTERSECT_OBJECTS;
	iQuery.m_FilterFn = TriggerFilterFn;
	iQuery.m_From = *pvFrom;
	iQuery.m_To = *pvTo;

	if (g_pLTServer->IntersectSegment(&iQuery, &iInfo))
	{
		LPBASECLASS pObj = g_pLTServer->HandleToObject(iInfo.m_hObject);
		pObj->EngineMessageFn(MID_TOUCHNOTIFY, m_hObject, 0.0f);
		return LTTRUE;
	}

	return LTFALSE;
}

SurfaceType GetSurfaceType(HPOLY hPoly);

// (sender, object, 1, "DEBUG")
void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, LTBOOL, const char* szMessage);
static inline void DH_SendDebugMsg(LPBASECLASS pSender, HOBJECT hObj, int nValue, const char* szMsg)
{
	SendTriggerMsgToObject(pSender, hObj, (LTBOOL)nValue, szMsg);
}

// Activates what is in front of the player: a world surface plays its
// activation sound; a GameBase is sent "ACTIVATE" and its "Activated" event.
LTBOOL CPlayerObj::DH_Activate(LTVector vPos, LTVector vDir, LTBOOL bDebug)
{
	LTVector vDims;
	g_pLTServer->GetObjectDims(m_hObject, &vDims);

	vDir = vPos + vDir * ((vDims.x + vDims.z) * 0.5f + 90.0f);

	IntersectQuery iQuery;
	IntersectInfo iInfo;

	iQuery.m_Flags = INTERSECT_OBJECTS | INTERSECT_HPOLY;
	iQuery.m_From = vPos;
	iQuery.m_To = vDir;
	iQuery.m_FilterFn = ActivateFilterFn;

	if (g_pLTServer->IntersectSegment(&iQuery, &iInfo))
	{
		if (g_pLTServer->Physics()->IsWorldObject(iInfo.m_hObject) == LT_YES)
		{
			if (iInfo.m_hPoly != INVALID_HPOLY)
			{
				SURFACE* pSurf = g_pSurfaceMgr->GetSurface(GetSurfaceType(iInfo.m_hPoly));
				if (pSurf && pSurf->szActivationSnd && pSurf->fActivationSndRadius > 0.0f)
				{
					g_pServerSoundMgr->PlaySoundFromPos(iInfo.m_Point, pSurf->szActivationSnd,
						pSurf->fActivationSndRadius, SOUNDPRIORITY_AI_MEDIUM);
				}
			}
		}
		else if (iInfo.m_hObject)
		{
			HSTRING hStr = g_pLTServer->CreateString("ACTIVATE");

			if (DH_IsGameBase(iInfo.m_hObject))
			{
				GameBase* pObj = (GameBase*)g_pLTServer->HandleToObject(iInfo.m_hObject);
				if (bDebug)
				{
					DH_SendDebugMsg(this, iInfo.m_hObject, 1, "DEBUG");
				}
				else
				{
					pObj->SendAutoEvent("Activated");
				}
			}

			SendTriggerMsgToObject(this, iInfo.m_hObject, hStr);
			g_pLTServer->FreeString(hStr);
			return LTTRUE;
		}
	}
	else
	{
		SendAutoEvent("Activated");
	}

	return LTFALSE;
}

// The client's activation message: a position, a direction and a flag.
void CPlayerObj::HandleActivateMsg(HMESSAGEREAD hRead)
{
	LTVector vPos, vDir;
	g_pLTServer->ReadFromMessageVector(hRead, &vPos);
	g_pLTServer->ReadFromMessageVector(hRead, &vDir);
	uint8 nDebug = g_pLTServer->ReadFromMessageByte(hRead);

	DH_Activate(vPos, vDir, nDebug);
}


// The client's game message: 1 sets a flag, 2 damages an object on the
// player's behalf, 3 sets the weapon state, 6 heals the player.
void CPlayerObj::HandleGameMsg(HMESSAGEREAD hRead)
{
	if (!hRead) return;

	switch (g_pLTServer->ReadFromMessageByte(hRead))
	{
		case 1:
		{
			m_b168 = g_pLTServer->ReadFromMessageByte(hRead);
		}
		break;

		case 2:
		{
			DamageStruct damage;
			damage.eType = (DamageType)g_pLTServer->ReadFromMessageByte(hRead);	// MSVC converts no integer to an enum
			damage.fDamage = g_pLTServer->ReadFromMessageFloat(hRead);
			g_pLTServer->ReadFromMessageVector(hRead, &damage.vDir);
			if (g_pLTServer->ReadFromMessageByte(hRead))
			{
				damage.fDuration = g_pLTServer->ReadFromMessageFloat(hRead);
			}

			HOBJECT hObj = g_pLTServer->ReadFromMessageObject(hRead);
			if (hObj)
			{
				damage.hDamager = m_hObject;
				damage.DoDamage(this, hObj);
			}
		}
		break;

		case 3:
		{
			m_nWeaponState = g_pLTServer->ReadFromMessageByte(hRead);
		}
		break;

		case 6:
		{
			DamageStruct damage;
			damage.eType = (DamageType)g_pLTServer->ReadFromMessageByte(hRead);	// MSVC converts no integer to an enum
			damage.fDamage = g_pLTServer->ReadFromMessageFloat(hRead);
			g_pLTServer->ReadFromMessageVector(hRead, &damage.vDir);
			if (g_pLTServer->ReadFromMessageByte(hRead))
			{
				damage.fDuration = g_pLTServer->ReadFromMessageFloat(hRead);
			}
			g_pLTServer->ReadFromMessageObject(hRead);

			m_fHealth += damage.fDamage;
			if (m_fHealth > 1.0f)
			{
				m_fHealth = 1.0f;
			}
		}
		break;
	}
}

// The game's statistics
#include "gameservershell_dh.h"
void* DH_GetGameStats();

// Sends the client what changed: each ammo count, health, stamina and a
// third value, as percentages.
void CPlayerObj::UpdateStats(LTBOOL bForce)
{
	if (!m_pPlayerAttachments || !m_hClient || !g_pWeaponMgr) return;

	uint8 nNumAmmo = (uint8)DH_NUM_AMMO();

	for (int i = 0; i < nNumAmmo; i++)
	{
		int nAmmo = m_pPlayerAttachments->GetAmmoCount(i);

		if (m_pnAmmoCounts)
		{
			if (m_pnAmmoCounts[i] != nAmmo || bForce)
			{
				HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(m_hClient, MID_DH_PLAYERSTATS);
				g_pLTServer->WriteToMessageByte(hMessage, 1);
				g_pLTServer->WriteToMessageByte(hMessage, 0);
				g_pLTServer->WriteToMessageByte(hMessage, i);
				g_pLTServer->WriteToMessageDWord(hMessage, nAmmo);
				g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED | MESSAGE_NAGGLE);
			}

			m_pnAmmoCounts[i] = nAmmo;
		}
	}

	if (m_fLastHealth != m_fHealth || bForce)
	{
		if (m_fLastHealth < m_fHealth)
		{
			((DHStats*)DH_GetGameStats())->AddHealed(m_fHealth - m_fLastHealth);
		}

		m_fLastHealth = m_fHealth;

		HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(m_hClient, MID_DH_PLAYERSTATS);
		g_pLTServer->WriteToMessageByte(hMessage, 2);
		g_pLTServer->WriteToMessageByte(hMessage, 0);
		g_pLTServer->WriteToMessageByte(hMessage, 0);
		g_pLTServer->WriteToMessageDWord(hMessage, (uint32)(m_fLastHealth * 100.0f + 0.5));
		g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED | MESSAGE_NAGGLE);
	}

	if (m_fLastStamina != m_fStamina || bForce)
	{
		m_fLastStamina = m_fStamina;

		HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(m_hClient, MID_DH_PLAYERSTATS);
		g_pLTServer->WriteToMessageByte(hMessage, 0x13);
		g_pLTServer->WriteToMessageByte(hMessage, 0);
		g_pLTServer->WriteToMessageByte(hMessage, 0);
		g_pLTServer->WriteToMessageDWord(hMessage, (uint32)(m_fLastStamina * 100.0f + 0.5));
		g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED | MESSAGE_NAGGLE);
	}

	if (m_fLast1b0 != m_f1b0 || bForce)
	{
		m_fLast1b0 = m_f1b0;

		HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(m_hClient, MID_DH_PLAYERSTATS);
		g_pLTServer->WriteToMessageByte(hMessage, 0x14);
		g_pLTServer->WriteToMessageByte(hMessage, 0);
		g_pLTServer->WriteToMessageByte(hMessage, 0);
		g_pLTServer->WriteToMessageDWord(hMessage, (uint32)(m_fLast1b0 * 100.0f + 0.5));
		g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED | MESSAGE_NAGGLE);
	}
}

// Objects whose state the player's save carries
#include "dialogmgr_dh.h"

#include "fire_dh.h"


extern uint32 g_dwDHMusicReset;
#define g_bDHMusicReset (*(uint8*)&g_dwDHMusicReset)
extern LTFLOAT g_fDHAIFogLevel;

// The player saves a raw block of its own state, not GameBase's.
void CPlayerObj::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	// By its members, because the offsets differ on x64
	hWrite->WriteRaw(&m_b154 + 1, (uint8*)(&m_dw220) - (uint8*)(&m_b154 + 1));
	hWrite->WriteMessage(*m_pClientSaveData);
	hWrite->WriteByte(g_pDHAINodeMgr->IsActive());

	if (g_pDHAINodeMgr->IsActive())
	{
		g_pDHAINodeMgr->Save(hWrite, dwSaveFlags);
	}

	g_pDHAIMgr->Save(hWrite, dwSaveFlags);
	g_DHDialogMgr.Save(hWrite, dwSaveFlags);

	hWrite->WriteDWord(m_dwLastControlFlags);
	hWrite->WriteDWord(m_dwControlFlags);
	hWrite->WriteByte(g_bDHMusicReset);
	hWrite->WriteByte(m_nTeam);
	hWrite->WriteByte((uint8)g_pGameServerShell->m_nDifficulty);

	HSTRING hStr = g_pLTServer->CreateString(g_pGameServerShell->m_szWorld);
	hWrite->WriteHString(hStr);
	g_pLTServer->FreeString(hStr);

	hWrite->WriteObject(m_hScriptModel);
	hWrite->WriteObject(m_pSteam ? m_pSteam->m_hObject : LTNULL);
	hWrite->WriteFloat(g_fDHAIFogLevel);

	g_FireMgr.Save(hWrite, dwSaveFlags);
}


// Save's mirror. The client's save data is sent straight back to the client
// (message 0x74); the byte globals are stored as dwords.
void CPlayerObj::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	// By its members, because the offsets differ on x64
	hRead->ReadRawFL(&m_b154 + 1, (uint8*)(&m_dw220) - (uint8*)(&m_b154 + 1));
	hRead->ReadMessageFL(m_pClientSaveData);

	if (m_pClientSaveData)
	{
		HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0x74);
		hMessage->WriteMessage(*m_pClientSaveData);
		g_pLTServer->EndMessage(hMessage);
	}

	if (hRead->ReadByte())
	{
		g_pDHAINodeMgr->Load(hRead, dwLoadFlags);
	}

	g_pDHAIMgr->Load(hRead, dwLoadFlags);
	g_DHDialogMgr.Load(hRead, dwLoadFlags);

	m_dwLastControlFlags = hRead->ReadDWord();
	m_dwControlFlags = hRead->ReadDWord();
	*(uint32*)&g_bDHMusicReset = hRead->ReadByte();
	m_nTeam = hRead->ReadByte();
	g_pGameServerShell->m_nDifficulty = hRead->ReadByte();

	HSTRING hStr = hRead->ReadHString();
	char* szName = g_pGameServerShell->m_szWorld;
	strcpy(szName, g_pLTServer->GetStringData(hStr));
	g_pLTServer->FreeString(hStr);

	hRead->ReadObjectFL(m_hScriptModel);

	m_hDH218 = (HOBJECT)(m_hDH218 == LTNULL);
	g_pLTServer->SetObjectFlags(m_hScriptModel, g_pLTServer->GetObjectFlags(m_hObject) & ~0x2001);
	DH_SetAttachObject((HOBJECT)(m_hDH218 == LTNULL));
	DH_MoveAttachment();

	HOBJECT hSteam;
	hRead->ReadObjectFL(hSteam);
	m_pSteam = hSteam ? (Steam*)g_pLTServer->HandleToObject(hSteam) : LTNULL;

	hRead->ReadFloatFL(g_fDHAIFogLevel);

	g_FireMgr.Load(hRead, dwLoadFlags);

	s_hDHPlayerSound = LTNULL;
	s_bDHPendingUpdate = LTTRUE;
}

// A filter the player runs on a record: true for a type 10 record whose
// radius, truncated, is 1.
struct DHFilterRecord
{
	int			m_nType;
	uint8		m_Pad[0x20];
	LTFLOAT		m_fValue;
};
class DHRecordFilter
{
public:
	LTBOOL DH_Accept(DHFilterRecord* pRecord);
};

LTBOOL DHRecordFilter::DH_Accept(DHFilterRecord* pRecord)
{
	if (pRecord->m_nType != 10) return LTFALSE;
	// The record is a DHAISense, whose radius follows two handles
	return (int)((DHAISense*)pRecord)->m_fRadius == 1;
}


// ----------------------------------------------------------------------- //
// Client updates, fire, containers



// The player's last view angles, from the client
extern LTFLOAT g_fDHPlayerYaw;
extern LTFLOAT g_fDHPlayerPitch;

// The client's update: a move code, a position, a velocity (shorts), a
// flags byte and three angles (shorts, in thousandths). The position is taken
// only when the move code is the current one.
void CPlayerObj::HandleClientUpdate(HMESSAGEREAD hRead)
{
	uint8 nMoveCode = g_pLTServer->ReadFromMessageByte(hRead);

	LTVector vPos;
	g_pLTServer->ReadFromMessageVector(hRead, &vPos);

	LTVector vVel;
	vVel.x = (LTFLOAT)(short)g_pLTServer->ReadFromMessageWord(hRead);
	vVel.y = (LTFLOAT)(short)g_pLTServer->ReadFromMessageWord(hRead);
	vVel.z = (LTFLOAT)(short)g_pLTServer->ReadFromMessageWord(hRead);

	int nFlags = g_pLTServer->ReadFromMessageByte(hRead);

	g_fDHPlayerPitch = (LTFLOAT)(short)g_pLTServer->ReadFromMessageWord(hRead) * 0.001f;
	LTFLOAT fYaw = (LTFLOAT)(short)g_pLTServer->ReadFromMessageWord(hRead) * 0.001f;
	g_fDHPlayerYaw = fYaw;
	LTFLOAT fRoll = (LTFLOAT)(short)g_pLTServer->ReadFromMessageWord(hRead) * 0.001f;

	LTRotation rRot;
	LTFLOAT fY = fYaw;
	g_pLTServer->SetupEuler(&rRot, 0.0f, fY, fRoll);
	g_pLTServer->SetObjectRotation(m_hObject, &rRot);

	if (nMoveCode == m_nClientMoveCode)
	{
		m_dw30 = nFlags;

		LTVector vCurPos;
		g_pLTServer->GetObjectPos(m_hObject, &vCurPos);

		g_pDHAIMgr->m_aSources[0].Set2(&vPos, &vVel);

		if (!vCurPos.NearlyEquals(vPos, 0.01f))
		{
			m_vLastGoodPos = vCurPos;
			g_pLTServer->SetObjectPos(m_hObject, &vPos);
			DH_TouchTriggers(&vCurPos, &vPos);
		}
	}
}



// The client fired: rebuild the shot on the server and fire the player's
// current weapon with it.
void CPlayerObj::HandleFireMsg(HMESSAGEREAD hRead)
{
	if (!g_pWeaponMgr || !m_hClient) return;

	LTVector vFlashPos, vFirePos, vPath;
	g_pLTServer->ReadFromMessageVector(hRead, &vFlashPos);
	g_pLTServer->ReadFromMessageVector(hRead, &vFirePos);
	g_pLTServer->ReadFromMessageVector(hRead, &vPath);

	m_vFirePos = vFirePos;
	m_vFirePath = vPath;

	uint8 nRandomSeed = g_pLTServer->ReadFromMessageByte(hRead);
	uint8 nWeaponId = g_pLTServer->ReadFromMessageByte(hRead);
	uint8 nAmmoId = g_pLTServer->ReadFromMessageByte(hRead);
	LTBOOL bAltFire = g_pLTServer->ReadFromMessageByte(hRead);
	LTFLOAT fPerturb = (LTFLOAT)g_pLTServer->ReadFromMessageByte(hRead);
	LTFLOAT fDH50 = g_pLTServer->ReadFromMessageFloat(hRead);
	LTBOOL bDH54 = g_pLTServer->ReadFromMessageByte(hRead);
	fPerturb *= (1.0f / 255.0f);

	int nId = nWeaponId;
	void* pWeaponData = g_pWeaponMgr->GetWeapon(nId);
	AMMO* pAmmo = (AMMO*)g_pWeaponMgr->GetAmmo(nAmmoId);

	if (!pWeaponData || !pAmmo) return;

	if (pAmmo->eType == 3)
	{
		g_pLTServer->ReadFromMessageObject(hRead);
	}

	if (!m_pPlayerAttachments) return;

	CWeapon* pWeapon = m_pPlayerAttachments->GetWeapon();
	if (!pWeapon) return;

	if (nId != DH_WEAPON_ID(pWeapon)) return;

	pWeapon->SetAmmoId(nAmmoId);

	WFireInfo fireInfo;
	fireInfo.hFiredFrom = m_hObject;
	fireInfo.vPath = vPath;
	fireInfo.vFirePos = vFirePos;
	fireInfo.vFlashPos = vFlashPos;
	fireInfo.nSeed = nRandomSeed;
	fireInfo.bAltFire = bAltFire;
	fireInfo.fPerturbU = fireInfo.fPerturbR = fPerturb;
	fireInfo.fDH50 = fDH50;
	fireInfo.bDH54 = bDH54;

	if (DH_WEAPON_ID(pWeapon) == 9)
	{
		g_FireMgr.Spray(&vFirePos, &vPath);
		m_fSteamTime = g_pLTServer->GetTime();

		if (!m_pSteam)
		{
			m_pSteam = CreateSteam();
		}

		m_pSteam->TurnOn();
	}

	pWeapon->Fire(fireInfo);

	if (pAmmo->eType == 1)
	{
		uint8 nClientID = (uint8)g_pLTServer->GetClientID(m_hClient);

		HMESSAGEWRITE hMessage = g_pLTServer->StartInstantSpecialEffectMessage(&vFirePos);
		g_pLTServer->WriteToMessageByte(hMessage, 0x19);
		g_pLTServer->WriteToMessageByte(hMessage, bAltFire ? 8 : 6);
		g_pLTServer->WriteToMessageByte(hMessage, nWeaponId);
		g_pLTServer->WriteToMessageByte(hMessage, nClientID);
		g_pLTServer->WriteToMessageCompPosition(hMessage, &vFirePos);
		g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
	}

	m_bFired = LTTRUE;
	m_fFireTime = g_pLTServer->GetTime();

	int nFired = DH_WEAPON_ID(pWeapon);
	if (nFired != 8 && !bAltFire && nFired != 7 && nFired != 0xc && nFired != 9)
	{
		PostScriptEvent("autoevent playerfire");
	}

	((DHStats*)DH_GetGameStats())->AddShot();
}

// Die Hard's volume classes, read by the container scan through a copy
#include "dh/VolumeBrushTypes.h"
// One of four copies in turn: GetContainers holds two at once.
static DHPortVolumeCopy* DHPort_VolumeOf(HOBJECT hObj)
{
	static DHPortVolumeCopy s_aCopies[4];
	static int s_nNext = 0;
	void* pObject = hObj ? g_pLTServer->HandleToObject(hObj) : LTNULL;
	if (!pObject) return LTNULL;
	DHPortVolumeCopy* pCopy = &s_aCopies[s_nNext++ & 3];
	// Only a VolumeBrush is read as one, because the engine can list another object as a container.
	// A copy of a CharacterAI would call SetAnimation through VolumeBrush's GetUsedFlags slot.
	static HCLASS s_hVolumeClass = LTNULL;
	if (!s_hVolumeClass) s_hVolumeClass = g_pLTServer->GetClass("VolumeBrush");
	if (!s_hVolumeClass || !g_pLTServer->IsKindOf(g_pLTServer->GetObjectClass(hObj), s_hVolumeClass))
	{
		memset(pCopy, 0, sizeof(*pCopy));
		return pCopy;
	}
	DHPort_ReadVolume(pObject, pCopy);
	return pCopy;
}
#define DH_VOLUME_OF(hObj)	DHPort_VolumeOf(hObj)

extern LTBOOL g_bDHContainersChanged;

// The player's containers, at most three, without the ladders that are off,
// each once; marks the client update when they changed.
void CPlayerObj::GetContainers(HOBJECT* pContainers, uint32* pnContainers)
{
	uint32 dwFlags[4];
	uint32 nFound = g_pLTServer->GetObjectContainers(m_hObject, pContainers, dwFlags, 4);
	*pnContainers = nFound;
	if (nFound >= 3) nFound = 3;
	*pnContainers = nFound;

	int i;
	for (i = 0; i < (int)*pnContainers; i++)
	{
		DHPortVolumeCopy* pVolume = DH_VOLUME_OF(pContainers[i]);
		if (!pVolume)
		{
			pContainers[i] = LTNULL;
		}
		else if (pVolume->m_eContainerCode == 0xf)
		{
			if (!(pVolume->GetUsedFlags() & 2))
			{
				pContainers[i] = LTNULL;
			}
			else if (pVolume->m_eContainerCode == 0xf)
			{
				DHPortVolumeCopy* pLadder = DH_VOLUME_OF(pContainers[i]);
				if (!pLadder || !pLadder->m_hDH108)
				{
					pContainers[i] = LTNULL;
				}
			}
		}
	}

	int nUnique = 0;
	for (i = 0; i < (int)*pnContainers; i++)
	{
		HOBJECT hObj = pContainers[i];
		if (hObj)
		{
			int j;
			for (j = 0; j < nUnique; j++)
			{
				if (hObj == pContainers[j]) break;
			}

			if (j >= nUnique)
			{
				pContainers[nUnique++] = hObj;
			}
		}
	}
	*pnContainers = nUnique;

	if ((uint32)nUnique != m_nContainers)
	{
		m_dwClientUpdate |= 4;
	}
	else
	{
		uint32 k;
		for (k = 0; k < (uint32)nUnique; k++)
		{
			if (!pContainers[k]) continue;

			uint32 m;
			for (m = 0; m < m_nContainers; m++)
			{
				if (m_Containers[m] == pContainers[k]) break;
			}

			if (m >= m_nContainers)
			{
				m_dwClientUpdate |= 4;
				break;
			}
		}

		if (!(m_dwClientUpdate & 4))
		{
			for (k = 0; k < m_nContainers; k++)
			{
				if (!pContainers[k]) continue;

				uint32 m;
				for (m = 0; m < *pnContainers; m++)
				{
					if (pContainers[m] == m_Containers[k]) break;
				}

				if (m >= *pnContainers)
				{
					m_dwClientUpdate |= 4;
					break;
				}
			}
		}
	}

	if (g_bDHContainersChanged)
	{
		g_bDHContainersChanged = LTFALSE;
		m_dwClientUpdate |= 4;
	}
}

// NOLF's UpdateClientPhysics: the containers the player is in and the
// movement values, when they changed.
// The friction percentage starts at 1.0 before the container count is written,
// and the message goes guaranteed.
void CPlayerObj::UpdateClientPhysics()
{
	if (!m_hClient || !m_hObject) return;

	HOBJECT objContainers[4];
	uint32 nNumContainers = 0;
	GetContainers(objContainers, &nNumContainers);

	if (!m_dwClientUpdate) return;

	HMESSAGEWRITE hWrite = g_pLTServer->StartMessage(m_hClient, MID_DH_CLIENTUPDATE);
	if (!hWrite) return;

	g_pLTServer->WriteToMessageWord(hWrite, (uint16)m_dwClientUpdate);

	if (m_dwClientUpdate & 4)
	{
		LTFLOAT fFrictionPercent = 1.0f;
		g_pLTServer->WriteToMessageByte(hWrite, (uint8)nNumContainers);

		for (uint32 i = 0; i < nNumContainers; i++)
		{
			g_pLTServer->WriteToMessageObject(hWrite, objContainers[i]);

			uint32 nCode;
			if (!g_pLTServer->GetContainerCode(objContainers[i], (uint16*)&nCode))
			{
				nCode = 0;
			}

			g_pLTServer->WriteToMessageByte(hWrite, nCode);

			LTBOOL bHidden = LTFALSE;
			fFrictionPercent = 1.0f;
			LTFLOAT fViscosity = 0.0f;
			LTFLOAT fGravity = 0.0f;
			LTVector vCurrent(0.0f, 0.0f, 0.0f);
			LTVector vFogColor;

			HCLASS hVolClass = g_pLTServer->GetClass("VolumeBrush");
			if (hVolClass && g_pLTServer->IsKindOf(g_pLTServer->GetObjectClass(objContainers[i]), hVolClass))
			{
				DHPortVolumeCopy* pVolBrush = DH_VOLUME_OF(objContainers[i]);
				if (pVolBrush)
				{
					vCurrent = pVolBrush->GetCurrent();
					fGravity = pVolBrush->m_fGravity;
					fViscosity = pVolBrush->m_fViscosity;
					bHidden = pVolBrush->m_bHidden;
					fFrictionPercent = pVolBrush->m_fFriction;
					vFogColor = pVolBrush->GetFogColor();
				}
			}

			g_pLTServer->WriteToMessageVector(hWrite, &vFogColor);
			g_pLTServer->WriteToMessageVector(hWrite, &vCurrent);
			g_pLTServer->WriteToMessageFloat(hWrite, fGravity);
			g_pLTServer->WriteToMessageFloat(hWrite, fViscosity);
			g_pLTServer->WriteToMessageByte(hWrite, bHidden);

			if ((uint16)nCode == 0xf)
			{
				DHPortVolumeCopy* pLadder = DH_VOLUME_OF(objContainers[i]);
				g_pLTServer->WriteToMessageObject(hWrite, pLadder->m_hDH108);
				g_pLTServer->WriteToMessageVector(hWrite, &pLadder->m_vDHfc);
			}
		}

		LTFLOAT fFriction = fFrictionPercent * 5.0f;
		g_pLTServer->Physics()->SetFrictionCoefficient(m_hObject, fFriction);
		g_pLTServer->WriteToMessageFloat(hWrite, fFriction);

		memcpy(m_Containers, objContainers, nNumContainers * sizeof(HOBJECT));
		m_nContainers = nNumContainers;
	}

	if (m_dwClientUpdate & 8)
	{
		g_pLTServer->WriteToMessageFloat(hWrite, m_fA4);
		g_pLTServer->WriteToMessageFloat(hWrite, m_fA8);
		g_pLTServer->WriteToMessageFloat(hWrite, m_fB4);
		g_pLTServer->WriteToMessageFloat(hWrite, m_fAC);
		g_pLTServer->WriteToMessageFloat(hWrite, 1.0f);
		g_pLTServer->WriteToMessageFloat(hWrite, 1.0f);
		g_pLTServer->WriteToMessageFloat(hWrite, m_fB0);

		LTFLOAT fFriction = 0.0f;
		g_pLTServer->Physics()->GetFrictionCoefficient(m_hObject, fFriction);
		g_pLTServer->WriteToMessageFloat(hWrite, fFriction);
	}

	g_pLTServer->EndMessage2(hWrite, MESSAGE_GUARANTEED);
	m_dwClientUpdate = 0;
}

// NOLF's ObjListFilterFn, with a list of objects to skip
bool ObjListFilterFn(HOBJECT hTest, void *pUserData);

// Whether there is room to stand: four rays straight up from the corners of
// a slightly smaller box, each 76 units long, hit nothing but the player.
LTBOOL CPlayerObj::DH_CanStand()
{
	LTVector vDims;
	g_pLTServer->Physics()->GetObjectDims(m_hObject, &vDims);

	LTFLOAT fHalf = vDims.x - vDims.x * 0.1f;

	LTVector vOffsets[4] =
	{
		LTVector(-fHalf, 0.0f, -fHalf),
		LTVector(fHalf, 0.0f, -fHalf),
		LTVector(fHalf, 0.0f, fHalf),
		LTVector(-fHalf, 0.0f, fHalf)
	};

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	IntersectQuery iQuery;
	IntersectInfo iInfo;

	for (int i = 0; i < 4; i++)
	{
		iQuery.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;
		iQuery.m_FilterFn = ObjListFilterFn;
		iQuery.m_From = vPos + vOffsets[i];
		iQuery.m_To = iQuery.m_From;
		iQuery.m_To.y += 76.0f;
		HOBJECT hFilterList[] = {g_hDHPlayerObject, m_hObject, LTNULL};
		iQuery.m_pUserData = hFilterList;

		if (g_pLTServer->IntersectSegment(&iQuery, &iInfo))
		{
			return LTFALSE;
		}
	}

	return LTTRUE;
}

uint32 CPlayerObj::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			uint32 dwRet = CCharacter::EngineMessageFn(messageID, pData, fData);
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
			pStruct->m_Flags = 0x202000;
			strcpy(pStruct->m_Name, "player");
			return dwRet;
		}

		case MID_INITIALUPDATE:
		{
			strcpy(m_szModelName, "player");
			g_pDHPlayerObj = this;
			g_hDHPlayerObject = m_hObject;
			g_pLTServer->GetObjectPos(m_hObject, &g_vDHPlayerPos);

			if (fData != INITIALUPDATE_SAVEGAME)
			{
				m_hDH218 = LTNULL;
				m_nTeam = 0;
				g_pLTServer->Physics()->SetObjectMass(m_hObject, 1000.0f);
				g_pLTServer->Physics()->SetForceIgnoreLimit(m_hObject, 10.0f);
				g_pLTServer->Physics()->SetFrictionCoefficient(m_hObject, 0.0f);
				uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject) | 0xa0002;
				g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags);
				m_fHealth = 1.0f;
				m_fDeathTime = 0.0f;

				ObjectCreateStruct theStruct;
				INIT_OBJECTCREATESTRUCT(theStruct);
				m_pSteam = LTNULL;
				m_fSteamTime = 0.0f;
				INIT_OBJECTCREATESTRUCT(theStruct);

				g_pLTServer->GetObjectPos(m_hObject, &theStruct.m_Pos);

				LTVector vPos;
				g_pLTServer->GetObjectPos(m_hObject, &vPos);

				if (g_pDHAINodeMgr->IsActive())
				{
					DHAISoundSource* pTarget = g_pDHAIMgr->GetSource(0);
					pTarget->Init(m_hObject, 0, &vPos, 1);
				}

				theStruct.m_Flags = 0;

				char szProps[100];
				strcpy(szProps, "MoveToFloor=0, ModelFile=\"script\\script.ltb\", SkinFile \"script\\script.dtx\"");
				DHPropListBuilder propList(szProps);
				theStruct.m_UserData = (uint32)(uintptr_t)&propList;

				m_hScriptModel = g_pLTServer->CreateObject(g_pLTServer->GetClass("CSimpleModel"), &theStruct)->m_hObject;
				g_pLTServer->SetObjectFlags(m_hScriptModel, g_pLTServer->GetObjectFlags(m_hObject) & ~0x2001);
				DH_MoveAttachment();
			}

			g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
			CreateSpecialFX(LTFALSE);
			break;
		}

		case MID_UPDATE:
		{
			Update();
			break;
		}

		case MID_TOUCHNOTIFY:
		{
			if (IsCharacter((HOBJECT)pData))
			{
				HMESSAGEWRITE hMessage = g_pLTServer->StartMessageToObject(g_pLTServer->HandleToObject(m_hObject), (HOBJECT)pData, 3);
				g_pLTServer->EndMessage(hMessage);
			}
			break;
		}
	}

	return CCharacter::EngineMessageFn(messageID, pData, fData);
}

// The scale for damage to the player, with the difficulty's factor
extern LTFLOAT g_fDHPlayerDamageScale;
// The pain sound's name, built when the player is hurt
extern char g_szDHPainSound[];

// Damage, and 1003 (health added): the damage is scaled by difficulty unless
// its type is 4, the client is shaken unless it is 3, 15, 17 or 7, and the
// type decides whether it counts and how the statistics see it. A
// "PlayerTakeDamage" of 0 keeps the player alive at full health.
uint32 CPlayerObj::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	switch (messageID)
	{
		case MID_DAMAGE:
		{
			LTVector vDir;
			g_pLTServer->ReadFromMessageVector(hRead, &vDir);
			g_pLTServer->ReadFromMessageFloat(hRead);
			LTFLOAT fDamage = g_pLTServer->ReadFromMessageFloat(hRead);
			int eType = g_pLTServer->ReadFromMessageByte(hRead);
			HOBJECT hDamager = g_pLTServer->ReadFromMessageObject(hRead);
			g_pLTServer->ReadFromMessageObject(hRead);
			LTVector vPos;
			g_pLTServer->ReadFromMessageVector(hRead, &vPos);
			LTFLOAT fRadius = g_pLTServer->ReadFromMessageFloat(hRead);
			LTVector vShake;
			g_pLTServer->ReadFromMessageVector(hRead, &vShake);
			m_f174 = g_pLTServer->ReadFromMessageFloat(hRead);

			if (eType != 4)
			{
				fDamage = g_fDHPlayerDamageScale * (&g_pCharacterSettings->m_vPlayerHitScale.x)[DH_GetDifficulty()] * fDamage;
			}

			if (eType != 3 && eType != 0xf && eType != 0x11 && eType != 7)
			{
				HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(m_hClient, MID_DH_SHAKE);
				LTVector vVel;
				g_pLTServer->GetVelocity(hDamager, &vVel);
				g_pLTServer->WriteToMessageVector(hMessage, &vShake);
				g_pLTServer->EndMessage(hMessage);
			}

			LTBOOL bInvulnerable;
			HCONVAR hVar = g_pLTServer->GetGameConVar("PlayerTakeDamage");
			if (hVar)
			{
				if (g_pLTServer->GetVarValueFloat(hVar) == 0.0f) bInvulnerable = LTTRUE;
				if (g_pLTServer->GetVarValueFloat(hVar) == 1.0f) bInvulnerable = LTFALSE;
			}

			if (eType == 7)
			{
				m_fHealth -= fDamage;
				((DHStats*)DH_GetGameStats())->AddDamage(fDamage);
			}
			if (eType == 0)
			{
				m_fHealth -= fDamage;
				((DHStats*)DH_GetGameStats())->AddDamage(fDamage);
			}

			LTBOOL bSound = LTTRUE;
			if (eType == 0xf)
			{
				m_fHealth -= fDamage;
				((DHStats*)DH_GetGameStats())->AddDamage(fDamage);
			}
			else if (eType == 0x11)
			{
				m_fHealth -= fDamage;
				((DHStats*)DH_GetGameStats())->AddDamage(fDamage);
				bSound = LTFALSE;
			}
			else if (eType == 2)
			{
				if (m_fDeathTime == 0.0f)
				{
					m_fHealth -= fDamage;
					((DHStats*)DH_GetGameStats())->AddFallDamage(fDamage);
				}
			}
			else if (eType == 5)
			{
				if (m_fDeathTime == 0.0f)
				{
					m_fHealth -= fDamage;
					((DHStats*)DH_GetGameStats())->AddDamage(fDamage);
				}
				sprintf(g_szDHPainSound, "Sound\\Characters\\McClane\\Pain\\McShot%i.wav", GetRandom(1, 4));
				DH_PlayPlayerSound(g_szDHPainSound, m_hObject);
				bSound = LTFALSE;
			}
			else if (eType == 3)
			{
				if (m_fDeathTime == 0.0f)
				{
					m_fHealth -= fDamage;
					((DHStats*)DH_GetGameStats())->AddDamage(fDamage);
				}
			}
			else if (eType == 4)
			{
				if (m_fDeathTime == 0.0f)
				{
					m_fHealth -= fDamage;
					((DHStats*)DH_GetGameStats())->AddOtherDamage(fDamage);
				}
			}

			if (bSound)
			{
				if (m_fHealth > 0.0f)
				{
					sprintf(g_szDHPainSound, "Sound\\Characters\\McClane\\Pain\\McShot%i.wav", GetRandom(1, 4));
				}

				if (eType != 0x11)
				{
					DH_PlayPlayerSound(g_szDHPainSound, m_hObject);
				}
			}

			if (m_fHealth <= 0.0f && m_fDeathTime == 0.0f)
			{
				if (bInvulnerable)
				{
					m_fHealth = 1.0f;
				}
				else
				{
					if (eType != 0x11)
					{
						SetAnimation("Death1", LTFALSE, 1.0f, LTTRUE, 0);
						DH_SendPlayerDied(1);
					}
					else
					{
						DH_SendPlayerDied(0);
					}

					m_fDeathTime = g_pLTServer->GetTime();
					m_bDead = LTTRUE;

					DHAISense sense(-1, 4, hSender);
				}
			}
			break;
		}

		case 1003:
		{
			m_fHealth += g_pLTServer->ReadFromMessageFloat(hRead);
			if (m_fHealth > 1.0f)
			{
				m_fHealth = 1.0f;
			}
			break;
		}
	}

	return CCharacter::ObjectMessageFn(hSender, messageID, hRead);
}

// What Update calls once when the pending update and music reset flags are both set
void DH_ResetMusic();
// The empty function Update's catch all calls
void DH_IgnoreException();
// When clear, Update hands the client the player's position
extern LTBOOL g_bDHNoClientViewPos;

// The player's update, inside a catch all: the first update's work, the
// lean state from commands 0x2b (lean left) and 0x2c (lean right), the stamina, the
// steam that follows the view, the statistics and the client's physics,
// and the death message 0x6f once the time after death has run out.
void CPlayerObj::Update()
{
	try
	{
		if (s_bDHPendingUpdate)
		{
			s_bDHPendingUpdate = LTFALSE;
			if (*(uint32*)&g_bDHMusicReset)
			{
				DH_ResetMusic();
			}
		}

		if (m_bFirstUpdate)
		{
			m_bFirstUpdate = LTFALSE;
			SendForcePos();
			m_SwimVelTrack.Init(g_pLTServer, "SwimVel", LTNULL, m_fB4);
			m_LadderVelTrack.Init(g_pLTServer, "LadderVel", LTNULL, m_fB0);
		}

		LTFLOAT fTime = g_pLTServer->GetTime();

		if (g_pLTServer->IsCommandOn(m_hClient, 0x2b))
		{
			if (m_eClimbState == 0 || m_eClimbState == 0xb || m_eClimbState == 0xc)
			{
				m_eClimbState = 1;
				m_fClimbTime = fTime;
				DH_SetAttachObject((HOBJECT)1);
			}
			else if (m_eClimbState == 1 && fTime - m_fClimbTime > 0.1f)
			{
				m_eClimbState = 2;
				DH_SetAttachObject((HOBJECT)1);
			}
		}
		else if (g_pLTServer->IsCommandOn(m_hClient, 0x2c))
		{
			if (m_eClimbState == 0 || m_eClimbState == 1 || m_eClimbState == 2)
			{
				m_eClimbState = 0xb;
				m_fClimbTime = fTime;
				DH_SetAttachObject((HOBJECT)1);
			}
			else if (m_eClimbState == 0xb && fTime - m_fClimbTime > 0.1f)
			{
				m_eClimbState = 0xc;
				DH_SetAttachObject((HOBJECT)1);
			}
		}
		else
		{
			m_eClimbState = 0;
			DH_SetAttachObject(LTNULL);
		}

		if (m_eClimbState)
		{
			DH_MoveAttachment();
		}

		DH_UpdateStamina(m_dwControlFlags);

		LTVector vPos;
		g_pLTServer->GetObjectPos(m_hObject, &vPos);
		if (!g_bDHNoClientViewPos)
		{
			g_pLTServer->SetClientViewPos(m_hClient, &vPos);
		}
		g_vDHPlayerPos = vPos;

		if (m_fSteamTime != 0.0f)
		{
			LTRotation rRot;
			g_pLTServer->SetupEuler(&rRot, g_fDHPlayerPitch, g_fDHPlayerYaw, 0.0f);
			g_pLTServer->SetObjectRotation(m_pSteam->m_hObject, &rRot);

			LTVector vSteamPos = vPos;
			vSteamPos.y += 35.0f;
			g_pLTServer->SetObjectPos(m_pSteam->m_hObject, &vSteamPos);

			if (m_fSteamTime + 0.1f < fTime && !g_pLTServer->IsCommandOn(m_hClient, 0xd))
			{
				DH_StopSteam();
			}
		}

		g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
		UpdateStats(LTFALSE);
		UpdateClientPhysics();

		if (m_bFired)
		{
			fTime = g_pLTServer->GetTime();
			if (fTime - m_fFireTime > 1.0f)
			{
				m_bFired = LTFALSE;
			}
		}

		if (m_fHealth <= 0.0f)
		{
			fTime = g_pLTServer->GetTime();
			if (fTime - m_fDeathTime > m_f174 && m_fDeathTime > 0.0f && m_f174 > 0.0f)
			{
				HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0x6f);
				g_pLTServer->WriteToMessageByte(hMessage, 1);
				g_pLTServer->EndMessage(hMessage);
				m_fDeathTime = -1.0f;
			}
		}
	}
	catch (...)
	{
		DH_IgnoreException();
	}
}

// Set once the tired sound has played, cleared at full stamina
extern LTBOOL g_bDHPlayerTired;
// The tired sound's name
extern char g_szDHTiredSound[];
// Set until the player first stands still
extern uint8 g_bDHFirstRest;

// The stamina: running (0x400) drains it. Moving with 0x1000, or without the
// move flag, drains it every few seconds. Moving otherwise, or standing
// still (none of 0x33), restores it. At zero the player sounds tired, once.
void CPlayerObj::DH_UpdateStamina(uint32 dwControlFlags)
{
	LTBOOL bNo30 = (m_dw30 == 0);
	LTBOOL bStarted = (bNo30 && !m_dw118);
	uint32 dwRun = dwControlFlags & 0x400;
	LTBOOL bDrain = (dwRun && bStarted);
	uint32 dw1000 = dwControlFlags & 0x1000;
	LTBOOL bMoving;
	LTBOOL bStill = LTTRUE;
	if (dwControlFlags & 0x33) bStill = LTFALSE;
	bMoving = (!dw1000 && !bNo30 && !bStill);

	m_dw118 = bNo30;

	if (bDrain)
	{
		m_fStamina -= 0.02f;
	}

	if ((dw1000 || bNo30) && !bStill)
	{
		if (m_dw1dc || m_dw1d8)
		{
			if (m_f1ac != 0.0f)
			{
				m_f1b8 = m_f1ac;
			}
			else
			{
				m_f1b8 = 3.0f;
			}
			m_f1a8 = g_pLTServer->GetTime();
		}

		m_dw1d8 = 0;
		m_dw1dc = 0;
		m_dw1e0 = 1;

		LTFLOAT fTime = g_pLTServer->GetTime();
		if (fTime - m_f1a8 > m_f1b8)
		{
			m_fStamina -= 0.1f;
			m_f1b8 = 3.0f;
			m_f1a8 = g_pLTServer->GetTime();
			m_f1ac = 0.0f;
		}
	}

	if (bMoving && !dwRun)
	{
		LTFLOAT fTime = g_pLTServer->GetTime();

		if (m_dw1e0 || m_dw1d8)
		{
			m_f1c4 = fTime;
			if (m_dw1e0)
			{
				m_f1ac = 3.0f - (fTime - m_f1a8);
			}
			m_f1b8 = fTime + 7.0f;
		}

		m_dw1d8 = 0;
		m_dw1dc = 1;
		m_dw1e0 = 0;

		if (fTime > m_f1b8)
		{
			m_fStamina += 0.1f;
			m_f1b8 = fTime + 5.0f;
			m_f1ac = 0.0f;
			if (m_fStamina >= 1.0f)
			{
				m_fStamina = 1.0f;
				g_bDHPlayerTired = LTFALSE;
			}
		}
	}

	if (bStill && !dwRun)
	{
		LTFLOAT fTime = g_pLTServer->GetTime();

		if ((m_dwLastControlFlags & 0x33) || g_bDHFirstRest)
		{
			m_f1c8 = fTime;
			m_f1b8 = fTime + 7.0f;
			if (m_dw1e0)
			{
				m_f1ac = 3.0f - (fTime - m_f1a8);
			}
			g_bDHFirstRest = 0;
		}

		m_dw1d8 = 1;
		m_dw1dc = 0;
		m_dw1e0 = 0;

		if (fTime > m_f1b8)
		{
			m_fStamina += 0.1f;
			m_f1b8 = fTime + 4.0f;
			m_f1ac = 0.0f;
			if (m_fStamina >= 1.0f)
			{
				m_fStamina = 1.0f;
				g_bDHPlayerTired = LTFALSE;
			}
		}
	}

	if (m_fStamina <= 0.0f)
	{
		m_fStamina = 0.0f;
		if (!g_bDHPlayerTired)
		{
			sprintf(g_szDHTiredSound, "Sound\\Characters\\McClane\\Pain\\Tired%i.wav", GetRandom(1, 2));
			DH_PlayPlayerSound(g_szDHTiredSound, m_hObject);
			g_bDHPlayerTired = LTTRUE;
		}
	}
}

// What CWeaponMgr::GetWeapon answers, as far as DH_DropWeapon reads it.
struct DHWeaponData
{
	uint8		m_Pad[0x10];
	char*		m_szName;
};

// Throws the weapon down as a WeaponItem: in front of the player, onto the
// floor when a world polygon is within 60 units, else 20 forward and 25 up,
// moving forward at 200. Type 6 with no ammo drops nothing.
void CPlayerObj::DH_DropWeapon(int nWeaponType, int nUnused, int nAmmo)
{
	if (nWeaponType == 6 && nAmmo < 1)
	{
		m_nWeaponState = 3;
		return;
	}

	g_pGameServerShell->DH_OnDropWeapon();

	HCLASS hClass = g_pLTServer->GetClass("WeaponItem");
	if (!hClass) return;

	DHPropListBuilder propList;
	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);

	LTRotation rRot;
	g_pLTServer->GetObjectRotation(m_hObject, &rRot);

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	LTVector vU, vR, vF;
	g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

	LTVector vEnd = vPos + vF * 60.0f;

	IntersectQuery iQuery;
	IntersectInfo iInfo;
	iQuery.m_From = vPos;
	iQuery.m_To = vEnd;
	iQuery.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID;

	if (g_pLTServer->IntersectSegment(&iQuery, &iInfo))
	{
		if (g_pLTServer->Physics()->IsWorldObject(iInfo.m_hObject) == LT_YES && iInfo.m_hPoly != INVALID_HPOLY)
		{
			propList.Add(DHPropValue("MoveToFloor", 1));
		}
	}
	else
	{
		vPos += vF * 20.0f;
		vPos += vU * 25.0f;
	}

	theStruct.m_Pos = vPos;
	theStruct.m_Rotation = rRot;
	theStruct.m_Flags |= 0x20000;

	vPos = vF * 200.0f;

	char szWeapon[100];
	strcpy(szWeapon, ((DHWeaponData*)g_pWeaponMgr->GetWeapon(nWeaponType))->m_szName);

	propList.Add(DHPropValue("WeaponType", szWeapon, 0));
	propList.Add(DHPropValue("AmmoAmount", nAmmo));
	propList.Add(DHPropValue("Gravity", 1));
	propList.Add(DHPropValue("Velocity", vPos));

	theStruct.m_UserData = (uint32)(uintptr_t)&propList;
	g_pLTServer->CreateObject(hClass, &theStruct);

	m_nWeaponState = 3;
}
