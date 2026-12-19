// Glue between the AI, the player, the weapons and the script code: small functions, one engine or member call each,
// that the rest of the module reaches through a plain function name.

#include "characterai_dh.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

// ----------------------------------------------------------------------- //
// What the unit calls and does not define.

LTBOOL IsAI(HOBJECT hObject);
LTBOOL IsTerroristAI(HOBJECT hObject);
LTBOOL IsSimpleModel(HOBJECT hObject);
int DH_GetDifficulty();
int DH_GetTeam(HOBJECT hObj);
LTFLOAT DH_VectorYaw(LTVector* pvDir);
LTFLOAT DH_AngleDiff(LTFLOAT fA, LTFLOAT fB);
LTRESULT FindNamedObject(const char* szName, HOBJECT& hObject, LTBOOL bMultipleOkay);
char* DH_GetCustomCfgValue(const char* szKey);

extern LTVector g_vDHInvalidPos;
// The player's last view yaw, from the client (playerobj_dh.cpp)
extern LTFLOAT g_fDHPlayerYaw;
// The player
extern HOBJECT g_hDHPlayerObject;
// When clear, the player's update hands the client its position (playerobj_dh.cpp).
// While it is set no AI is awake to talk.
extern LTBOOL g_bDHNoClientViewPos;

// The player, as far as this unit calls it
class CPlayerAttachments;
#include "playerobj_dh.h"
extern CPlayerObj* g_pDHPlayerObj;

// A filter the player runs on a sense it is sent (playerobj_dh.cpp's names:
// the method is called with the player as this).
struct DHFilterRecord;
class DHRecordFilter
{
public:
	LTBOOL DH_Accept(DHFilterRecord* pRecord);
};

// The weapon and attachment classes, whose header brings missiondata_dh.h
#define AMMO_DEFAULT_ID		254
#include "dh/WeaponMgr_dh.h"
#include "dh/Attachments.h"
#define DH_W_CLIP(p)			(p)->GetAmmoInClip()
#define DH_W_ID(p)				(p)->GetId()
#define DH_WPN_DEFAULTAMMO(p)	(p)->aAmmoTypes[0]	/* not nDefaultAmmoType */
#define DH_NUM_WEAPONS()		g_pWeaponMgr->GetNumWeapons()




// The mission's weapons and ammo (missiondata_dh.cpp).
#include "missiondata_dh.h"

// The prop types and their hit boxes: what the AI's "HitboxProp" names.
#include "dh/PropTypeMgr.h"


// An elevator's standing position
#include "dh/VolumeBrushTypes.h"



#include "script_dh.h"	// CScript, DHScriptMgr

// The dialogue manager forgets a removed AI (dialogmgr_dh.cpp)
#include "dialogmgr_dh.h"

// The AI music
#include "ai_music_dh.h"

// The fire manager (fire_dh.cpp)
#include "fire_dh.h"

#include "copterai_dh.h"	// g_pCopterAI, SetTargetPos

#include "firehosebox_dh.h"	// SetPoints

#include "terroristai_dh.h"

// The game's statistics record, in the server shell
#include "gameservershell_dh.h"

// ----------------------------------------------------------------------- //

// Whether the object lies within 30 degrees either side of the player's view,
// on the level of the player's position.
LTBOOL DH_InPlayerView(HOBJECT hObj)
{
	LTVector vPos;
	g_pLTServer->GetObjectPos(hObj, &vPos);
	vPos.y = g_vDHInvalidPos.y;

	LTVector vDir = vPos - g_vDHInvalidPos;
	vDir.Normalize();

	LTFLOAT fDiff = (LTFLOAT)fabs(DH_AngleDiff(DH_VectorYaw(&vDir), g_fDHPlayerYaw));
	if (fDiff < MATH_PI / 6.0f) return LTTRUE;
	return LTFALSE;
}

// The same from the object's side: the yaw towards the player against the player's own, signed.
// Its one caller passes the AI's yaw as well, which this does not read.
LTBOOL DH_InPlayerView2(HOBJECT hObj, LTFLOAT fYaw)
{
	LTVector vPos;
	g_pLTServer->GetObjectPos(hObj, &vPos);
	vPos.y = g_vDHInvalidPos.y;

	LTVector vDir = g_vDHInvalidPos - vPos;
	vDir.Normalize();

	if (DH_AngleDiff(g_fDHPlayerYaw, DH_VectorYaw(&vDir)) < MATH_PI / 6.0f) return LTTRUE;
	return LTFALSE;
}

LTBOOL DH_AIIsAwake(CharacterAI* pAI)
{
	if (g_bDHNoClientViewPos) return LTFALSE;
	// By name, because x64 puts it elsewhere
	return pAI->m_pDHModelC4->m_nDoChatter;
}

LTBOOL DH_AIUpdateGoal(CharacterAI* pAI, struct DHAIGoal* pGoal, LTVector* pvDest)
{
	return pAI->UpdateGoal(pGoal, pvDest);
}

HLTSOUND DH_AIPlayDialog(CCharacter* pChar, char* szSound)
{
	return pChar->PlayDialogSound(szSound, 3);
}

HOBJECT DH_AIGetObject(CharacterAI* pAI)
{
	if (pAI) return pAI->m_hObject;
	return LTNULL;
}

CAIAnimButes* DH_AIGetModel(CharacterAI* pAI)
{
	// By name, because x64 puts it elsewhere
	return pAI->m_pDHModelC4;
}

LTFLOAT* DH_AIGetDimsY(CharacterAI* pAI)
{
	return &pAI->m_fDimsY;
}

void DH_AIGetPos(CharacterAI* pAI, LTVector* pvPos)
{
	*pvPos = pAI->m_vPos;
}

// An AI that has died takes no new animation unless its state allows it.
LTBOOL DH_SetAnimation(CharacterAI* pChar, char* szAnim, LTBOOL bLoop, LTFLOAT fRate, LTBOOL bSetDims, int nStartPercent)
{
	if (IsAI(pChar->m_hObject) && pChar->IsDead() && !(pChar->m_dwState3c00 & 0x100))
	{
		return LTFALSE;
	}

	return pChar->SetAnimation(szAnim, bLoop, fRate, bSetDims, nStartPercent);
}

LTBOOL DH_AIIsSilent(CharacterAI* pAI)
{
	return pAI->m_n3ddc == 0;
}

LTFLOAT DH_GetShotAccuracy(HOBJECT hObj)
{
	// Through TerroristAI, because x64 lays the class out elsewhere
	LTFLOAT DHPort_ShotAccuracy(void* pTerrorist);
	return DHPort_ShotAccuracy(g_pLTServer->HandleToObject(hObj));
}

LTBOOL DH_AIIsDead(CharacterAI* pAI)
{
	return pAI->m_n3c60 == 6;
}

void DH_SetCharTrackers(CHARCREATESTRUCT* pCS, int nTrackers, int nDimsTracker, int bFlag)
{
	pCS->nTrackers = nTrackers;
	pCS->nDimsTracker = nDimsTracker;
	if (bFlag)
	{
		pCS->byFXFlags |= 8;
	}
	else
	{
		pCS->byFXFlags &= ~8;
	}
}

void DH_GetPlayerMoveDir(LTVector* pvDir)
{
	g_pDHPlayerObj->DH_GetMoveDir(pvDir);
}

LTBOOL DH_HitboxHasGoal(void* pHitbox)
{
	PROPTYPE* pType = (PROPTYPE*)pHitbox;
	if (pType && pType->pHitBoxes) return LTTRUE;
	return LTFALSE;
}

// The handle whole, not an int
LTBOOL DH_HitboxFindGoal(void* pHitbox, HOBJECT hObj, LTVector* pvPos, struct DHAIGoal* pA, struct DHAIGoal* pB)
{
	PROPHITBOXES* pBoxes = ((PROPTYPE*)pHitbox)->pHitBoxes;
	if (!pBoxes) return LTFALSE;

	// The goal is passed as both the far end of the segment (its first member
	// is a position) and the hit record (hitbox_dh.cpp's Test).
	return pBoxes->Test(hObj, pvPos, (IntersectInfo*)pB, (IntersectInfo*)pB);
}

int DH_HitboxGoalId(void* pHitbox)
{
	PROPHITBOXES* pBoxes = ((PROPTYPE*)pHitbox)->pHitBoxes;
	if (!pBoxes) return -1;
	return pBoxes->m_nHitBox;
}

void* DH_GetHitboxProp(char* szName)
{
	return g_pPropTypeMgr->GetPropType(szName);
}

void* DH_GetHitboxPropById(int nId)
{
	return g_pPropTypeMgr->GetPropType(nId);
}

int DH_GetHitboxId(void* pHitbox)
{
	return ((PROPTYPE*)pHitbox)->nId;
}

int DH_GetHitBoxGroup(void* pHitbox, int nBox)
{
	return ((PROPTYPE*)pHitbox)->pHitBoxes->m_pBoxes[nBox].m_nData1;
}

LTFLOAT DH_GetGroupHitScale(void* pHitbox, int nGroup)
{
	return ((PROPTYPE*)pHitbox)->pGroups->pGroups[nGroup].fHitScale;
}

const char* DH_GetGroupName(void* pHitbox, int nGroup)
{
	return ((PROPTYPE*)pHitbox)->pGroups->pGroups[nGroup].szName;
}

// Arms a set of attachments with a mission's weapons and ammo, in both hands.
void DH_GiveMissionWeapons(CPlayerAttachments* pAttach, CMissionData* pData)
{
	if (!pData || pData->m_nLevel > 0 || !pAttach) return;

	pAttach->ResetAllWeapons();

	CWeaponData* aWeapons[100];
	int nWeapons = pData->GetWeapons(aWeapons, 100);
	int i;
	for (i = 0; i < nWeapons; i++)
	{
		pAttach->ObtainWeapon(aWeapons[i]->m_nID);
		pAttach->ObtainLeftWeapon(aWeapons[i]->m_nID);

		CWeapon* pWeapon = pAttach->GetWeapon((uint8)aWeapons[i]->m_nID);
		if (pWeapon)
		{
			pWeapon->CacheFiles();
		}
	}

	CAmmoData* aAmmo[100];
	int nAmmo = pData->GetAmmo(aAmmo, 100);
	for (i = 0; i < nAmmo; i++)
	{
		pAttach->AddAmmo(aAmmo[i]->m_nID, aAmmo[i]->m_nCount);
		pAttach->AddLeftAmmo(aAmmo[i]->m_nID, aAmmo[i]->m_nCount);
	}
}

// ----------------------------------------------------------------------- //
// The AI's attachments.

LTBOOL DH_GetElevatorStandPos(HOBJECT hObj, HOBJECT hElevator, IntersectInfo* pInfo)
{
	ElevatorVB* pElevator = (ElevatorVB*)g_pLTServer->HandleToObject(hElevator);
	if (pElevator && pElevator->GetStandPos(hObj, pInfo)) return LTTRUE;
	return LTFALSE;
}

void DH_DeleteAIAttachments(void* pAttachments)
{
	delete (CAttachments*)pAttachments;
}

int DH_GetAIAmmo(void* pAttachments)
{
	CPlayerAttachments* pAttach = (CPlayerAttachments*)pAttachments;
	if (pAttach->GetWeapon()) return DH_W_CLIP(pAttach->GetWeapon());
	return 0;
}

// Arms the attachments with one weapon (and every other weapon the manager
// knows, without ammo), the given rounds of its first ammo type, and selects it.
void DH_AttachWeapon(CAttachments* pAttach, const char* szWeapon, int nAmmo)
{
	WEAPON* pWeapon = g_pWeaponMgr->GetWeapon((char*)szWeapon);
	AMMO* pAmmo = LTNULL;
	if (pWeapon)
	{
		pAmmo = g_pWeaponMgr->GetAmmo(DH_WPN_DEFAULTAMMO(pWeapon));
	}

	CMissionData data;
	data.Clear();

	if (pAmmo)
	{
		data.AddAmmo(pAmmo->nId, nAmmo);
	}

	if (pWeapon)
	{
		data.AddWeapon(pWeapon->nId);
	}

	for (int i = 0; i < DH_NUM_WEAPONS(); i++)
	{
		data.AddWeapon(i);
	}

	DH_GiveMissionWeapons((CPlayerAttachments*)pAttach, &data);

	if (pWeapon)
	{
		((CPlayerAttachments*)pAttach)->ChangeWeapon(pWeapon->nId);
	}
}

void DH_AISelectLeft(void* pAttachments, char* szWeapon)
{
	WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(szWeapon);
	if (pWeapon)
	{
		((CPlayerAttachments*)pAttachments)->ChangeLeftWeapon(pWeapon->nId);
	}
}

void DH_AIDeselectLeft(void* pAttachments)
{
	CAttachmentWeapon* pLeft = ((CPlayerAttachments*)pAttachments)->GetLeftAttachmentWeapon();
	if (pLeft)
	{
		pLeft->GetWeapons()->ChangeWeapon(0xff);
	}
}

CWeapon* DH_GetAIWeapon(void* pAttachments)
{
	return ((CPlayerAttachments*)pAttachments)->GetWeapon();
}

char* DH_GetWeaponName(CWeapon* pWeapon)
{
	return g_pWeaponMgr->GetWeapon(DH_W_ID(pWeapon))->szName;
}

CWeapon* DH_GetAILeftWeapon(void* pAttachments)
{
	return ((CPlayerAttachments*)pAttachments)->GetLeftWeapon();
}

// The clip size of a weapon at the game's difficulty.
int DH_GetShotsPerClip(char* szWeapon)
{
	WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(szWeapon);
	if (pWeapon)
	{
		int nDifficulty = DH_GetDifficulty();
		if (nDifficulty == 0) return pWeapon->nEasyShotsPerClip;
		if (nDifficulty == 1) return pWeapon->nMediumShotsPerClip;
		if (nDifficulty == 2) return pWeapon->nHardShotsPerClip;
	}

	return 0;
}


// terroristai_dh.cpp's DH_WEAPON_KIND: the id of the weapon record a weapon points at
int DHPort_WeaponDataId(CWeapon* pWeapon)
{
	return pWeapon->GetWeaponData()->nId;
}

// characterai_dh.h's DH_TRACKER_FLAGS: the send word of the engine tracker the game's tracker names
void DHPort_SetTrackerWord(void* pTracker, uint32 dwWord)
{
	HOBJECT hObj;
	ANIMTRACKERID nID;
	if (CLTModel::BoundTracker((LTAnimTracker*)pTracker, hObj, nID))
		LT2Compat_SetTrackerSendWord(hObj, nID, dwWord);
}

uint32 DHPort_GetTrackerWord(void* pTracker)
{
	HOBJECT hObj;
	ANIMTRACKERID nID;
	if (CLTModel::BoundTracker((LTAnimTracker*)pTracker, hObj, nID))
		return LT2Compat_GetTrackerSendWord(hObj, nID);
	return 0;
}

void DH_AIDetach(CAttachments* pAttach, const char* szPosition)
{
	pAttach->Detach(szPosition);
}

void* DH_CreateAIAttachments(void* pChar, char* szWeapon)
{
	return *(IAggregate**)pChar = new CPlayerAttachments(szWeapon);
}

CAttachments* DH_CreateVehicleAttachments(IAggregate** ppAggregate)
{
	CPlayerAttachments* pAttach = new CPlayerAttachments;
	*ppAggregate = pAttach;
	return pAttach;
}

int DH_GetAIWeaponId(void* pAttachments)
{
	CWeapon* pWeapon = ((CPlayerAttachments*)pAttachments)->GetWeapon();
	if (!pWeapon) return -1;
	return DH_W_ID(pWeapon);
}

int DH_GetAILeftWeaponId(void* pAttachments)
{
	CWeapon* pWeapon = ((CPlayerAttachments*)pAttachments)->GetLeftWeapon();
	if (!pWeapon) return -1;
	return DH_W_ID(pWeapon);
}

LTBOOL DH_AIHasWeapon(void* pAttachments)
{
	return ((CPlayerAttachments*)pAttachments)->GetWeapon() != LTNULL;
}

LTBOOL DH_AIHasLeftWeapon(void* pAttachments)
{
	return ((CPlayerAttachments*)pAttachments)->GetLeftWeapon() != LTNULL;
}

// Fires the right hand's weapon; when it does not fire, the left's, with bit 0
// of the fire info's flags set.
int DH_AIFire(void* pAttachments, WFireInfo* pInfo, int bFire)
{
	CPlayerAttachments* pAttach = (CPlayerAttachments*)pAttachments;
	uint32 dwFlags = pInfo->dwDH58;
	pInfo->dwDH58 = dwFlags & ~1;

	int nResult = 0;
	if (pAttach->GetWeapon())
	{
		nResult = pAttach->GetWeapon()->UpdateWeapon(*pInfo, bFire);
	}

	if (!nResult && pAttach->GetLeftWeapon())
	{
		pInfo->dwDH58 |= 1;
		int nLeft = pAttach->GetLeftWeapon()->UpdateWeapon(*pInfo, bFire);
		if (nLeft) nResult = nLeft;
	}

	pInfo->dwDH58 = dwFlags;
	return nResult;
}

LTBOOL DH_AIFireDone(int nResult)
{
	return nResult == 0;
}

void DH_AIReload(void* pAttachments)
{
	((CPlayerAttachments*)pAttachments)->GetWeapon()->FillClip(LTTRUE, -1);
}

void DH_AIFired(void* pAttachments)
{
	((CPlayerAttachments*)pAttachments)->GetWeapon()->QueueFire();
}

void DH_AIFiredLeft(void* pAttachments)
{
	((CPlayerAttachments*)pAttachments)->GetLeftWeapon()->QueueFire();
}

// ----------------------------------------------------------------------- //
// The engine, the player and the managers.

HCLASS DH_GetClass(char* szClass)
{
	return g_pLTServer->GetClass(szClass);
}

LTBOOL DH_PlayerArmed()
{
	return g_pDHPlayerObj->DH_IsArmed();
}

LTFLOAT DH_DistSqrToPlayer(LTVector* pvPos)
{
	return g_vDHInvalidPos.DistSqr(*pvPos);
}

// The client's view of the AI manager's table, which retail's client reads in place
#include "dh_aibridge.h"
static int DHPort_AINumEntries()
{
	return g_pDHAIMgr ? g_pDHAIMgr->m_nSources : 0;
}
static LTBOOL DHPort_AIGetEntry(int i, LTVector* pPos, uint32* pId)
{
	if (!g_pDHAIMgr || i < 0 || i >= 200) return LTFALSE;
	DHAISoundSource* pEntry = &g_pDHAIMgr->m_aSources[i];
	if (!pEntry->m_hObj || (pEntry->m_dw44 & 1)) return LTFALSE;
	g_pLTServer->GetObjectPos(pEntry->m_hObj, pPos);
	*pId = (uint32)pEntry->m_nType;
	return LTTRUE;
}
static LTBOOL DHPort_AIGetNodeOutline(uint32** ppdwObj, HMODELNODE* phNode, DHAIList** ppLocal, DHAIList** ppOutline)
{
	if (!g_pDHAINodeMgr)
	{
		*ppdwObj = LTNULL;
		*phNode = 0;
		*ppLocal = *ppOutline = LTNULL;
		return LTFALSE;
	}

	DHAINodePath* pPath = &g_pDHAINodeMgr->m_NodePath;
	*ppdwObj = &pPath->m_dw0;
	*phNode = pPath->m_hNode;
	*ppLocal = &pPath->m_List;
	*ppOutline = &pPath->m_Clamp;
	return g_pDHAINodeMgr->m_bActive;
}
static const DHPortAIBridge* DHPort_AIBridge()
{
	static const DHPortAIBridge s_Bridge = { DHPort_AINumEntries, DHPort_AIGetEntry, DHPort_AIGetNodeOutline };
	return &s_Bridge;
}

// Tells the client where the AI's world data and the AI manager are.
void DH_ScriptReset()
{
	HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xf6);
	g_pLTServer->WriteToMessageByte(hMsg, 0);
	// The AI manager's table through a bridge, its address in the two words (dh_aibridge.h)
	unsigned long long qwBridge = (unsigned long long)(size_t)DHPort_AIBridge();
	g_pLTServer->WriteToMessageDWord(hMsg, (uint32)qwBridge);
	g_pLTServer->WriteToMessageDWord(hMsg, (uint32)(qwBridge >> 32));
	g_pLTServer->EndMessage2(hMsg, 2);
}

void DH_AIDropped(HOBJECT hObj)
{
	CScript* pScript = g_pDHScriptMgr ? g_pDHScriptMgr->m_pAutorun : LTNULL;
	if (pScript)
	{
		pScript->ObjectDropped(hObj);
	}
}

void DH_AIGetPosition(HOBJECT hObj, LTVector* pvPos)
{
	CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(hObj);
	pAI->GetPosition(pvPos);
}

// Hands the client a console command
void DH_RunServerCommand(char* szCommand)
{
	HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
	if (hMsg)
	{
		g_pLTServer->WriteToMessageByte(hMsg, 0xe);
		HSTRING hStr = g_pLTServer->CreateString(szCommand);
		g_pLTServer->WriteToMessageHString(hMsg, hStr);
		g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
		g_pLTServer->FreeString(hStr);
	}
}

void DH_AIStopSay()
{
	HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
	if (hMsg)
	{
		g_pLTServer->WriteToMessageByte(hMsg, 0x13);
		g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
	}
}

void DH_PlayerStopSay()
{
	g_pDHPlayerObj->KillDlgSnd();
}

void DH_AIStopSaying(HOBJECT hObj)
{
	((CharacterAI*)g_pLTServer->HandleToObject(hObj))->StopSaying();
}

void DH_AIStopAll()
{
	g_pDHAIMgr->StopAll();
}

void DH_AIGetPosOf(HOBJECT hObj, LTVector* pvPos)
{
	CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(hObj);
	pAI->DH_GetTargetPos(pvPos);
}

LTBOOL DH_AIIsHidden(HOBJECT hObj)
{
	return ((CharacterAI*)g_pLTServer->HandleToObject(hObj))->m_dw3e38 != 0;
}

// The dialogue manager takes the sound this returns, which is whatever SaySound left
#pragma warning(push)
#pragma warning(disable: 4716)
HLTSOUND DH_AISayString(CharacterAI* pAI, HSTRING hString)
{
	pAI->SayString(hString);
	return pAI->m_hSaySound;	// Returned, because GCC makes falling off the end unreachable
}
#pragma warning(pop)

LTBOOL DH_SendSense(HOBJECT hObj, DHAISense* pSense)
{
	if (hObj == g_hDHPlayerObject)
	{
		return ((DHRecordFilter*)g_pDHPlayerObj)->DH_Accept((DHFilterRecord*)pSense);
	}

	return ((CharacterAI*)g_pLTServer->HandleToObject(hObj))->HandleSense(pSense);
}

// Tells the client about an object
void DH_SendOutlineObject(HOBJECT hObj)
{
	HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
	if (hMsg)
	{
		g_pLTServer->WriteToMessageByte(hMsg, 0x16);
		g_pLTServer->WriteToMessageObject(hMsg, hObj);
		g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
	}
}

// Moves a named object's model node along the path the script's value list
// gives.
LTBOOL DH_SetNodePath(char* szObject, char* szNode, DHAIPath* pPath)
{
	HOBJECT hObj;
	if (FindNamedObject(szObject, hObj, LTTRUE) != LT_OK) return LTFALSE;

	HMODELNODE hFound = (HMODELNODE)-1;
	HMODELNODE hNode = (HMODELNODE)-1;
	// Jupiter's ILTModel has LT2's two node calls
	while (g_pLTServer->GetModelLT()->GetNextNode(hObj, hNode, hNode) == LT_OK)
	{
		char szName[64];
		g_pLTServer->GetModelLT()->GetNodeName(hObj, hNode, szName, 64);
		if (_stricmp(szName, szNode) == 0)
		{
			hFound = hNode;
			break;
		}
	}

	if (hFound == (HMODELNODE)-1) return LTFALSE;

	DHAIList spline;
	spline.m_pPoints = (LTVector*)malloc(0xf0);
	spline.Clear();

	int i = 0;
	do
	{
		spline.AddPoint(&pPath->m_aPoints[i].m_vPos);
		i = pPath->m_aPoints[i].m_nNext;
	}
	while (i != -1);

	spline.Update();
	g_pDHAINodeMgr->DH_SetNodePath(hObj, hFound, &spline);
	free(spline.m_pPoints);
	DH_SendOutlineObject(hObj);
	return LTTRUE;
}

LTBOOL DH_IsPlayerJumpOn()
{
	return (g_pDHPlayerObj->GetControlFlags() >> 10) & 1;
}

LTFLOAT DH_GetPlayerClimbLerp()
{
	return g_pDHPlayerObj->DH_GetClimbLerp();
}

// Where to aim at an object: the player's eye, lowered while it crouches, or
// an AI's position at its eye height, lowered while it is crouched.
void DH_GetAimPos(HOBJECT hObj, LTVector* pvPos)
{
	if (hObj == g_hDHPlayerObject)
	{
		g_pDHPlayerObj->DH_GetAttachmentPos(pvPos);
		pvPos->y += g_pPlayerButes->m_fShootToPlayerOffsetY;
		if (g_pDHPlayerObj->GetControlFlags() & 0x800)
		{
			pvPos->y -= 20.0f;
		}
		return;
	}

	if (IsAI(hObj))
	{
		CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(hObj);
		*pvPos = pAI->m_vPos;
		pvPos->y += g_pPlayerButes->m_fShootToPlayerOffsetY - 10.0f;
		if (pAI->m_n3dec == 4)
		{
			pvPos->y -= 40.0f;
		}
	}
}

// The same, 200 units along the object's forward vector.
void DH_GetAimPosFront(HOBJECT hObj, LTVector* pvPos)
{
	DH_GetAimPos(hObj, pvPos);

	LTRotation rRot;
	g_pLTServer->GetObjectRotation(hObj, &rRot);

	LTVector vU, vR, vF;
	g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

	*pvPos += vF * 200.0f;
}

HOBJECT DH_GetObjectOf(BaseClass* pObj)
{
	return pObj->m_hObject;
}

// What the player's update calls once after a load: resets the AI music and tells the client.
// playerobj_dh.cpp reads it as g_bDHMusicReset.
uint32 g_dwDHMusicReset;
void DH_ResetMusic()
{
	g_DHAIMusic.Reset();
	g_dwDHMusicReset = 1;

	HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
	if (hMsg)
	{
		g_pLTServer->WriteToMessageByte(hMsg, 0x11);
		g_pLTServer->WriteToMessageByte(hMsg, 1);
		g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
	}
}

void DH_AIRemoved(CharacterAI* pAI)
{
	g_DHDialogMgr.Forget(pAI->m_hObject, pAI);
}

void DH_AIPushAway(HOBJECT hObj, LTVector* pvPos)
{
	CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(hObj);
	pAI->DH_PushAway(pvPos);
}

// ----------------------------------------------------------------------- //
// The names of the virtual keys, for the script code: "<undefined>" for every key that has none.
// VK_GREATER and VK_LESS overwrite VK_DELETE's and VK_SNAPSHOT's names, as retail does.

char g_aszDHKeyNames[256][30];
static LTBOOL s_bDHKeyNamesInit;

void DH_InitKeyNames()
{
	for (int i = 0; i < 255; i++)
	{
		strcpy(g_aszDHKeyNames[i], "<undefined>");
	}

	strcpy(g_aszDHKeyNames[0x01], "VK_LBUTTON");
	strcpy(g_aszDHKeyNames[0x02], "VK_RBUTTON");
	strcpy(g_aszDHKeyNames[0x03], "VK_CANCEL");
	strcpy(g_aszDHKeyNames[0x04], "VK_MBUTTON");
	strcpy(g_aszDHKeyNames[0x08], "VK_BACK");
	strcpy(g_aszDHKeyNames[0x09], "VK_TAB");
	strcpy(g_aszDHKeyNames[0x0c], "VK_CLEAR");
	strcpy(g_aszDHKeyNames[0x0d], "VK_RETURN");
	strcpy(g_aszDHKeyNames[0x10], "VK_SHIFT");
	strcpy(g_aszDHKeyNames[0x11], "VK_CONTROL");
	strcpy(g_aszDHKeyNames[0x12], "VK_MENU");
	strcpy(g_aszDHKeyNames[0x13], "VK_PAUSE");
	strcpy(g_aszDHKeyNames[0x14], "VK_CAPITAL");
	strcpy(g_aszDHKeyNames[0x15], "VK_KANA");
	strcpy(g_aszDHKeyNames[0x15], "VK_HANGEUL");
	strcpy(g_aszDHKeyNames[0x15], "VK_HANGUL");
	strcpy(g_aszDHKeyNames[0x17], "VK_JUNJA");
	strcpy(g_aszDHKeyNames[0x18], "VK_FINAL");
	strcpy(g_aszDHKeyNames[0x19], "VK_HANJA");
	strcpy(g_aszDHKeyNames[0x19], "VK_KANJI");
	strcpy(g_aszDHKeyNames[0x1b], "VK_ESCAPE");
	strcpy(g_aszDHKeyNames[0x1c], "VK_CONVERT");
	strcpy(g_aszDHKeyNames[0x1d], "VK_NONCONVERT");
	strcpy(g_aszDHKeyNames[0x1e], "VK_ACCEPT");
	strcpy(g_aszDHKeyNames[0x1f], "VK_MODECHANGE");
	strcpy(g_aszDHKeyNames[0x20], "VK_SPACE");
	strcpy(g_aszDHKeyNames[0x21], "VK_PRIOR");
	strcpy(g_aszDHKeyNames[0x22], "VK_NEXT");
	strcpy(g_aszDHKeyNames[0x23], "VK_END");
	strcpy(g_aszDHKeyNames[0x24], "VK_HOME");
	strcpy(g_aszDHKeyNames[0x25], "VK_LEFT");
	strcpy(g_aszDHKeyNames[0x26], "VK_UP");
	strcpy(g_aszDHKeyNames[0x27], "VK_RIGHT");
	strcpy(g_aszDHKeyNames[0x28], "VK_DOWN");
	strcpy(g_aszDHKeyNames[0x29], "VK_SELECT");
	strcpy(g_aszDHKeyNames[0x2a], "VK_PRINT");
	strcpy(g_aszDHKeyNames[0x2b], "VK_EXECUTE");
	strcpy(g_aszDHKeyNames[0x2c], "VK_SNAPSHOT");
	strcpy(g_aszDHKeyNames[0x2d], "VK_INSERT");
	strcpy(g_aszDHKeyNames[0x2e], "VK_DELETE");
	strcpy(g_aszDHKeyNames[0x2f], "VK_HELP");
	strcpy(g_aszDHKeyNames[0x30], "VK_0");
	strcpy(g_aszDHKeyNames[0x31], "VK_1");
	strcpy(g_aszDHKeyNames[0x32], "VK_2");
	strcpy(g_aszDHKeyNames[0x33], "VK_3");
	strcpy(g_aszDHKeyNames[0x34], "VK_4");
	strcpy(g_aszDHKeyNames[0x35], "VK_5");
	strcpy(g_aszDHKeyNames[0x36], "VK_6");
	strcpy(g_aszDHKeyNames[0x37], "VK_7");
	strcpy(g_aszDHKeyNames[0x38], "VK_8");
	strcpy(g_aszDHKeyNames[0x39], "VK_9");
	strcpy(g_aszDHKeyNames[0x41], "VK_A");
	strcpy(g_aszDHKeyNames[0x42], "VK_B");
	strcpy(g_aszDHKeyNames[0x43], "VK_C");
	strcpy(g_aszDHKeyNames[0x44], "VK_D");
	strcpy(g_aszDHKeyNames[0x45], "VK_E");
	strcpy(g_aszDHKeyNames[0x46], "VK_F");
	strcpy(g_aszDHKeyNames[0x47], "VK_G");
	strcpy(g_aszDHKeyNames[0x48], "VK_H");
	strcpy(g_aszDHKeyNames[0x49], "VK_I");
	strcpy(g_aszDHKeyNames[0x4a], "VK_J");
	strcpy(g_aszDHKeyNames[0x4b], "VK_K");
	strcpy(g_aszDHKeyNames[0x4c], "VK_L");
	strcpy(g_aszDHKeyNames[0x4d], "VK_M");
	strcpy(g_aszDHKeyNames[0x4e], "VK_N");
	strcpy(g_aszDHKeyNames[0x4f], "VK_O");
	strcpy(g_aszDHKeyNames[0x50], "VK_P");
	strcpy(g_aszDHKeyNames[0x51], "VK_Q");
	strcpy(g_aszDHKeyNames[0x52], "VK_R");
	strcpy(g_aszDHKeyNames[0x53], "VK_S");
	strcpy(g_aszDHKeyNames[0x54], "VK_T");
	strcpy(g_aszDHKeyNames[0x55], "VK_U");
	strcpy(g_aszDHKeyNames[0x56], "VK_V");
	strcpy(g_aszDHKeyNames[0x57], "VK_W");
	strcpy(g_aszDHKeyNames[0x58], "VK_X");
	strcpy(g_aszDHKeyNames[0x59], "VK_Y");
	strcpy(g_aszDHKeyNames[0x5a], "VK_Z");
	strcpy(g_aszDHKeyNames[0x5b], "VK_LWIN");
	strcpy(g_aszDHKeyNames[0x5c], "VK_RWIN");
	strcpy(g_aszDHKeyNames[0x5d], "VK_APPS");
	strcpy(g_aszDHKeyNames[0x60], "VK_NUMPAD0");
	strcpy(g_aszDHKeyNames[0x61], "VK_NUMPAD1");
	strcpy(g_aszDHKeyNames[0x62], "VK_NUMPAD2");
	strcpy(g_aszDHKeyNames[0x63], "VK_NUMPAD3");
	strcpy(g_aszDHKeyNames[0x64], "VK_NUMPAD4");
	strcpy(g_aszDHKeyNames[0x65], "VK_NUMPAD5");
	strcpy(g_aszDHKeyNames[0x66], "VK_NUMPAD6");
	strcpy(g_aszDHKeyNames[0x67], "VK_NUMPAD7");
	strcpy(g_aszDHKeyNames[0x68], "VK_NUMPAD8");
	strcpy(g_aszDHKeyNames[0x69], "VK_NUMPAD9");
	strcpy(g_aszDHKeyNames[0x6a], "VK_MULTIPLY");
	strcpy(g_aszDHKeyNames[0x6b], "VK_ADD");
	strcpy(g_aszDHKeyNames[0x6c], "VK_SEPARATOR");
	strcpy(g_aszDHKeyNames[0x6d], "VK_SUBTRACT");
	strcpy(g_aszDHKeyNames[0x6e], "VK_DECIMAL");
	strcpy(g_aszDHKeyNames[0x6f], "VK_DIVIDE");
	strcpy(g_aszDHKeyNames[0x70], "VK_F1");
	strcpy(g_aszDHKeyNames[0x71], "VK_F2");
	strcpy(g_aszDHKeyNames[0x72], "VK_F3");
	strcpy(g_aszDHKeyNames[0x73], "VK_F4");
	strcpy(g_aszDHKeyNames[0x74], "VK_F5");
	strcpy(g_aszDHKeyNames[0x75], "VK_F6");
	strcpy(g_aszDHKeyNames[0x76], "VK_F7");
	strcpy(g_aszDHKeyNames[0x77], "VK_F8");
	strcpy(g_aszDHKeyNames[0x78], "VK_F9");
	strcpy(g_aszDHKeyNames[0x79], "VK_F10");
	strcpy(g_aszDHKeyNames[0x7a], "VK_F11");
	strcpy(g_aszDHKeyNames[0x7b], "VK_F12");
	strcpy(g_aszDHKeyNames[0x7c], "VK_F13");
	strcpy(g_aszDHKeyNames[0x7d], "VK_F14");
	strcpy(g_aszDHKeyNames[0x7e], "VK_F15");
	strcpy(g_aszDHKeyNames[0x7f], "VK_F16");
	strcpy(g_aszDHKeyNames[0x80], "VK_F17");
	strcpy(g_aszDHKeyNames[0x81], "VK_F18");
	strcpy(g_aszDHKeyNames[0x82], "VK_F19");
	strcpy(g_aszDHKeyNames[0x83], "VK_F20");
	strcpy(g_aszDHKeyNames[0x84], "VK_F21");
	strcpy(g_aszDHKeyNames[0x85], "VK_F22");
	strcpy(g_aszDHKeyNames[0x86], "VK_F23");
	strcpy(g_aszDHKeyNames[0x87], "VK_F24");
	strcpy(g_aszDHKeyNames[0x2e], "VK_GREATER");
	strcpy(g_aszDHKeyNames[0x2c], "VK_LESS");
}

char* DH_GetKeyName(int nKey)
{
	if (!s_bDHKeyNamesInit)
	{
		DH_InitKeyNames();
		s_bDHKeyNamesInit = LTTRUE;
	}

	return g_aszDHKeyNames[nKey];
}

// ----------------------------------------------------------------------- //
// More of the same.

// What CSimpleModel's unit keeps.
#include "simplemodel_dh.h"


HOBJECT DH_GetWeaponTarget(HOBJECT hObj)
{
	if (IsTerroristAI(hObj))
	{
		return ((TerroristAI*)g_pLTServer->HandleToObject(hObj))->DH_GetWeaponTarget();
	}

	return LTNULL;
}

void DH_AISetGoal(HOBJECT hObj, int nGoal)
{
	if (IsAI(hObj))
	{
		CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(hObj);
		pAI->SetGoal(nGoal);
	}
}

// The player's volume: the AI manager's first source is the player.
int DH_GetPlayerVolume()
{
	return g_pDHAIMgr->GetSource(0)->m_nVolume;
}

LTBOOL DH_IsInFire(HOBJECT hObj)
{
	// Every caller passes a position, which fire_dh.cpp's IsInFire takes
	return g_FireMgr.IsInFire((LTVector*)hObj);
}

// A noise at a point, for every AI (a sense of type 8).
void DH_SendNoise(HOBJECT hObj, LTVector* pvPos)
{
	DHAISense sense(-1, 8, *pvPos);
}

// Hands the client a special effect string for an object
void DH_SendSFXString(HOBJECT hObj, int nPos, const char* szMsg, HOBJECT hTarget)
{
	HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xe7);
	g_pLTServer->WriteToMessageByte(hMsg, nPos);
	g_pLTServer->WriteToMessageObject(hMsg, hObj);
	HSTRING hStr = g_pLTServer->CreateString((char*)szMsg);
	g_pLTServer->WriteToMessageHString(hMsg, hStr);
	g_pLTServer->WriteToMessageObject(hMsg, hTarget);
	g_pLTServer->EndMessage2(hMsg, 2);
	g_pLTServer->FreeString(hStr);
}

void DH_AISetPos(CharacterAI* pAI, LTVector* pvPos)
{
	pAI->DH_SetPos(pvPos);
}

// Set when a volume was shown or hidden (dh/VolumeBrush.cpp's caller);
// playerobj_dh.cpp's name.
LTBOOL g_bDHContainersChanged;

void DH_MarkVolumeChanged()
{
	g_bDHContainersChanged = LTTRUE;
}

LTFLOAT DH_GetWeapon9Range()
{
	return g_pWeaponMgr->GetWeapon(9)->nRange;
}

LTBOOL DH_SimpleModelIsOn(HOBJECT hObj)
{
	if (!IsSimpleModel(hObj)) return LTFALSE;

	CSimpleModel* pModel = (CSimpleModel*)g_pLTServer->HandleToObject(hObj);
	if (!pModel) return LTFALSE;

	return pModel->m_bOn & 1;
}

// The fire hose's points, from the script code's value list.
LTBOOL DH_SetHosePoints(HOBJECT hObj, DHAIPath* pPath)
{
	LTVector avPoints[10];
	int nPoints = 0;
	int i = 0;
	do
	{
		avPoints[nPoints] = pPath->m_aPoints[i].m_vPos;
		nPoints++;
		i = pPath->m_aPoints[i].m_nNext;
	}
	while (i != -1);

	FireHoseBox* pBox = (FireHoseBox*)g_pLTServer->HandleToObject(hObj);
	pBox->SetPoints(avPoints, nPoints);
	return LTTRUE;
}

// playerobj_dh.cpp's name; it saves the value, and CharacterAI compares it
// with an attribute (characterai_dh.cpp).
LTFLOAT g_fDHAIFogLevel;

void DH_SetAIFogLevel(LTFLOAT fValue)
{
	g_fDHAIFogLevel = fValue;
}

void DH_ScriptNotify(LTVector* pvPos)
{
	g_pCopterAI->SetTargetPos(pvPos);
}

// Kills an AI silently and removes it.
void DH_AIKillRemove(HOBJECT hObj)
{
	CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(hObj);
	pAI->Kill("none", true);
	pAI->Remove();
}

// Damages an object by 1000, type 5, along a direction.
void DH_DamageObject(HOBJECT hObj, LTVector vDir)
{
	DamageStruct damage;
	damage.eType = (DamageType)5;	// MSVC converts no integer to an enum
	damage.fDamage = 1000.0f;
	damage.vDir = vDir;
	damage.vDir.Normalize();
	damage.DoDamage(LTNULL, hObj);
}

LTBOOL DH_IsTeam1(HOBJECT hObj)
{
	return DH_GetTeam(hObj) == 1;
}

// The game's text directory: the configured language, "text" for English.
static char s_szDHLanguage[100];
static LTBOOL s_bDHLanguage;

void DH_GetLanguageDir(char* szDir)
{
	if (s_bDHLanguage)
	{
		strcpy(szDir, s_szDHLanguage);
		return;
	}

	char* szLanguage = DH_GetCustomCfgValue("language");
	strcpy(s_szDHLanguage, "english");
	if (szLanguage)
	{
		strcpy(s_szDHLanguage, szLanguage);
	}

	if (_stricmp(s_szDHLanguage, "english") == 0)
	{
		strcpy(s_szDHLanguage, "text");
	}

	s_bDHLanguage = LTTRUE;
	strcpy(szDir, s_szDHLanguage);
}

void* DH_GetGameStats()
{
	return &g_pGameServerShell->m_Stats;
}

// Whether the player's current weapon is weapon 13.
LTBOOL DH_PlayerHoldsRadio()
{
	CWeapon* pWeapon = g_pDHPlayerObj->m_pPlayerAttachments->GetDefaultAttachmentWeapon()->GetWeapons()->GetCurWeapon();
	if (!pWeapon) return LTFALSE;
	return DH_W_ID(pWeapon) == 13;
}

// Empty in retail
void DH_Trace(const char* szMsg)
{
}

void DH_IgnoreException()
{
}

// Empty in retail too, so "log enable=" does nothing
void DH_LogEnable(LTBOOL bEnable)
{
}
