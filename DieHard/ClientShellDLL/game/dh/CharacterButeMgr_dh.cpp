// Die Hard's character bute manager, over Attributes\character.txt. NOLF has no such unit.
// It holds:
//  * one player record, [Player], kept in the manager and in a global;
//  * one AI record per [Character<n>] in a list that owns them. A record may name another with
//    Inherit = "name": it then starts as a copy of that one, and its own keys override;
//  * an AI record keeps up to three skill profiles of 32 values, each read as
//    <low mid high>, most scaled by 0.01 and FireAngle by pi/180 (ReadProfileValue);
//  * [Global] speeds, heights, the health item and hit scales and the player's flinch.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "mfcs_string.h"
#include "DHButeMgr.h"
#include "DHTList.h"

#define DH_DEG2RAD	0.017453292f

#include "CharacterButeMgr_dh.h"

CCharacterButeMgr*	g_pCharacterButeMgr = LTNULL;
CPlayerButes*		g_pPlayerButes = LTNULL;

// ----------------------------------------------------------------------- //
//	The AI records
// ----------------------------------------------------------------------- //

CAIAnimButes::CAIAnimButes()
{
	m_nSearchingCount = 0;
	m_nSpottedCount = 0;
	m_nFightingCount = 0;
	m_nRetreatCount = 0;
	m_nHoldingCount = 0;
	m_nManyHoldingCount = 0;
	m_nManySearchingCount = 0;
	m_nManySpottedCount = 0;
	m_nManyFightingCount = 0;
	m_nManyRetreatCount = 0;
	m_nPainCount = 0;
	m_nDeathCount = 0;
	m_nFallDeathCount = 0;
}

// <szKey>, <szKey>2 .. <szKey><nMax>, as many as there are in a row
void CAIButes::ReadStringList(CButeMgr* pBute, char** aszList, int nMax, int* pnCount, char* szKey, char* szTag)
{
	char szName[50];

	if (!pBute->Exist(szTag, szKey)) return;

	aszList[0] = (char*)pBute->GetString(szTag, szKey);
	*pnCount = 1;

	for (int i = 2; i <= nMax; i++)
	{
		sprintf(szName, "%s%d", szKey, i);
		if (!pBute->Exist(szTag, szName)) return;

		aszList[*pnCount] = (char*)pBute->GetString(szTag, szName);
		(*pnCount)++;
	}
}

// <szKey><nProfile> = <low mid high>, into the profile's three columns
void CAIButes::ReadProfileValue(CButeMgr* pBute, float* pfValue, char* szKey, char* szTag, int nProfile, float fScale)
{
	char szName[256];

	sprintf(szName, "%s%d", szKey, nProfile);
	if (pBute->Exist(szTag, szName))
	{
		LTVector v;
		v = pBute->GetVector(szTag, szName);
		float* pf = pfValue + nProfile * 3 * AIP_NUMVALUES;
		*pf = v.x * fScale;
		pf += AIP_NUMVALUES;
		*pf = v.y * fScale;
		pf += AIP_NUMVALUES;
		*pf = v.z * fScale;
	}
}

LTBOOL CPlayerButes::Read(CButeMgr* pBute, char* szTag, int nId)
{
	if (pBute->Exist(szTag, "POVCameraOffset")) m_vPOVCameraOffset = pBute->GetVector(szTag, "POVCameraOffset");
	if (pBute->Exist(szTag, "PlayerHeadOffsetY")) m_fPlayerHeadOffsetY = pBute->GetFloat(szTag, "PlayerHeadOffsetY");
	if (pBute->Exist(szTag, "ShootToPlayerOffsetY")) m_fShootToPlayerOffsetY = pBute->GetFloat(szTag, "ShootToPlayerOffsetY");
	if (pBute->Exist(szTag, "ModelFileName")) m_szModelFileName = (char*)pBute->GetString(szTag, "ModelFileName");
	if (pBute->Exist(szTag, "GunOffsetY")) m_fGunOffsetY = pBute->GetFloat(szTag, "GunOffsetY");
	if (pBute->Exist(szTag, "CrouchGunOffsetY")) m_fCrouchGunOffsetY = pBute->GetFloat(szTag, "CrouchGunOffsetY");
	if (pBute->Exist(szTag, "AIHeadOffsetY")) m_fAIHeadOffsetY = pBute->GetFloat(szTag, "AIHeadOffsetY");
	if (pBute->Exist(szTag, "MaxPerturb")) m_fMaxPerturb = pBute->GetFloat(szTag, "MaxPerturb");
	if (pBute->Exist(szTag, "AvoidPlayerWidth")) m_fAvoidPlayerWidth = pBute->GetFloat(szTag, "AvoidPlayerWidth");
	if (pBute->Exist(szTag, "Base")) m_szBase = (char*)pBute->GetString(szTag, "Base");
	if (pBute->Exist(szTag, "Idle")) m_szIdle = (char*)pBute->GetString(szTag, "Idle");
	if (pBute->Exist(szTag, "Walk")) m_szWalk = (char*)pBute->GetString(szTag, "Walk");
	if (pBute->Exist(szTag, "Run")) m_szRun = (char*)pBute->GetString(szTag, "Run");
	if (pBute->Exist(szTag, "Crouch")) m_szCrouch = (char*)pBute->GetString(szTag, "Crouch");
	if (pBute->Exist(szTag, "PlayerDie")) m_szPlayerDie = (char*)pBute->GetString(szTag, "PlayerDie");

	char szSkin[100];
	int i = 0;
	while (1)
	{
		sprintf(szSkin, "Skin%d", i);
		if (!pBute->Exist(szTag, szSkin)) break;
		if (pBute->Exist(szTag, szSkin)) m_aszSkins[i] = (char*)pBute->GetString(szTag, szSkin);
		i++;
	}
	if (i) m_nNumSkins = i;

	return LTTRUE;
}

LTBOOL CAIAnimButes::Read(CButeMgr* pBute, char* szTag, int nId)
{
	if (!CAIButes::Read(pBute, szTag, nId)) return LTFALSE;

	if (pBute->Exist(szTag, "StandReload")) m_szStandReload = (char*)pBute->GetString(szTag, "StandReload");
	if (pBute->Exist(szTag, "StandF")) m_szStandF = (char*)pBute->GetString(szTag, "StandF");
	if (pBute->Exist(szTag, "StandFLeanL")) m_szStandFLeanL = (char*)pBute->GetString(szTag, "StandFLeanL");
	if (pBute->Exist(szTag, "StandFLeanR")) m_szStandFLeanR = (char*)pBute->GetString(szTag, "StandFLeanR");
	if (pBute->Exist(szTag, "WalkFF")) m_szWalkFF = (char*)pBute->GetString(szTag, "WalkFF");
	if (pBute->Exist(szTag, "WalkFB")) m_szWalkFB = (char*)pBute->GetString(szTag, "WalkFB");
	if (pBute->Exist(szTag, "WalkFL")) m_szWalkFL = (char*)pBute->GetString(szTag, "WalkFL");
	if (pBute->Exist(szTag, "WalkFR")) m_szWalkFR = (char*)pBute->GetString(szTag, "WalkFR");
	if (pBute->Exist(szTag, "RunFF")) m_szRunFF = (char*)pBute->GetString(szTag, "RunFF");
	if (pBute->Exist(szTag, "RunFB")) m_szRunFB = (char*)pBute->GetString(szTag, "RunFB");
	if (pBute->Exist(szTag, "RunFR")) m_szRunFR = (char*)pBute->GetString(szTag, "RunFR");
	if (pBute->Exist(szTag, "RunFL")) m_szRunFL = (char*)pBute->GetString(szTag, "RunFL");
	if (pBute->Exist(szTag, "CrouchReload")) m_szCrouchReload = (char*)pBute->GetString(szTag, "CrouchReload");
	if (pBute->Exist(szTag, "CrouchF")) m_szCrouchF = (char*)pBute->GetString(szTag, "CrouchF");
	if (pBute->Exist(szTag, "CrouchFLeanL")) m_szCrouchFLeanL = (char*)pBute->GetString(szTag, "CrouchFLeanL");
	if (pBute->Exist(szTag, "CrouchFLeanR")) m_szCrouchFLeanR = (char*)pBute->GetString(szTag, "CrouchFLeanR");
	if (pBute->Exist(szTag, "CrouchFOver")) m_szCrouchFOver = (char*)pBute->GetString(szTag, "CrouchFOver");
	if (pBute->Exist(szTag, "CrouchFStand")) m_szCrouchFStand = (char*)pBute->GetString(szTag, "CrouchFStand");
	if (pBute->Exist(szTag, "CrouchGranade")) m_szCrouchGranade = (char*)pBute->GetString(szTag, "CrouchGranade");
	if (pBute->Exist(szTag, "CrouchAlert")) m_szCrouchAlert = (char*)pBute->GetString(szTag, "CrouchAlert");
	ReadStringList(pBute, m_aszSearching, 5, &m_nSearchingCount, "Searching", szTag);
	ReadStringList(pBute, m_aszSpotted, 5, &m_nSpottedCount, "Spotted", szTag);
	ReadStringList(pBute, m_aszFighting, 5, &m_nFightingCount, "Fighting", szTag);
	ReadStringList(pBute, m_aszRetreat, 5, &m_nRetreatCount, "Retreat", szTag);
	ReadStringList(pBute, m_aszHolding, 5, &m_nHoldingCount, "Holding", szTag);
	ReadStringList(pBute, m_aszManySearching, 5, &m_nManySearchingCount, "ManySearching", szTag);
	ReadStringList(pBute, m_aszManySpotted, 5, &m_nManySpottedCount, "ManySpotted", szTag);
	ReadStringList(pBute, m_aszManyFighting, 5, &m_nManyFightingCount, "ManyFighting", szTag);
	ReadStringList(pBute, m_aszManyRetreat, 5, &m_nManyRetreatCount, "ManyRetreat", szTag);
	ReadStringList(pBute, m_aszManyHolding, 5, &m_nManyHoldingCount, "ManyHolding", szTag);
	ReadStringList(pBute, m_aszPain, 5, &m_nPainCount, "Pain", szTag);
	ReadStringList(pBute, m_aszDeath, 5, &m_nDeathCount, "Death", szTag);
	ReadStringList(pBute, m_aszFallDeath, 5, &m_nFallDeathCount, "FallDeath", szTag);

	return LTTRUE;
}

LTBOOL CAIButes::Read(CButeMgr* pBute, char* szTag, int nId)
{
	m_nId = nId;

	if (pBute->Exist(szTag, "Name")) m_szName = (char*)pBute->GetString(szTag, "Name");
	if (pBute->Exist(szTag, "ModelFileName")) m_szModelFileName = (char*)pBute->GetString(szTag, "ModelFileName");
	if (pBute->Exist(szTag, "Base")) m_szBase = (char*)pBute->GetString(szTag, "Base");
	ReadStringList(pBute, m_aszStandI, 10, &m_nStandICount, "StandI", szTag);
	if (pBute->Exist(szTag, "StandAtDoor")) m_szStandAtDoor = (char*)pBute->GetString(szTag, "StandAtDoor");
	if (pBute->Exist(szTag, "StandTurnL")) m_szStandTurnL = (char*)pBute->GetString(szTag, "StandTurnL");
	if (pBute->Exist(szTag, "StandTurnR")) m_szStandTurnR = (char*)pBute->GetString(szTag, "StandTurnR");
	if (pBute->Exist(szTag, "StandTurnL2")) m_szStandTurnL2 = (char*)pBute->GetString(szTag, "StandTurnL2");
	if (pBute->Exist(szTag, "StandTurnR2")) m_szStandTurnR2 = (char*)pBute->GetString(szTag, "StandTurnR2");
	if (pBute->Exist(szTag, "StandTurnB")) m_szStandTurnB = (char*)pBute->GetString(szTag, "StandTurnB");
	if (pBute->Exist(szTag, "StandTurnRunB")) m_szStandTurnRunB = (char*)pBute->GetString(szTag, "StandTurnRunB");
	if (pBute->Exist(szTag, "StandCrouch")) m_szStandCrouch = (char*)pBute->GetString(szTag, "StandCrouch");
	if (pBute->Exist(szTag, "StandAlert")) m_szStandAlert = (char*)pBute->GetString(szTag, "StandAlert");
	if (pBute->Exist(szTag, "StandCough")) m_szStandCough = (char*)pBute->GetString(szTag, "StandCough");
	ReadStringList(pBute, m_aszWalkF, 5, &m_nWalkFCount, "WalkF", szTag);
	if (pBute->Exist(szTag, "WalkB")) m_szWalkB = (char*)pBute->GetString(szTag, "WalkB");
	if (pBute->Exist(szTag, "WalkL")) m_szWalkL = (char*)pBute->GetString(szTag, "WalkL");
	if (pBute->Exist(szTag, "WalkR")) m_szWalkR = (char*)pBute->GetString(szTag, "WalkR");
	ReadStringList(pBute, m_aszRunF, 5, &m_nRunFCount, "RunF", szTag);
	if (pBute->Exist(szTag, "RunB")) m_szRunB = (char*)pBute->GetString(szTag, "RunB");
	if (pBute->Exist(szTag, "RunL")) m_szRunL = (char*)pBute->GetString(szTag, "RunL");
	if (pBute->Exist(szTag, "RunR")) m_szRunR = (char*)pBute->GetString(szTag, "RunR");
	ReadStringList(pBute, m_aszCrouchI, 5, &m_nCrouchICount, "CrouchI", szTag);
	if (pBute->Exist(szTag, "CrouchTurnL")) m_szCrouchTurnL = (char*)pBute->GetString(szTag, "CrouchTurnL");
	if (pBute->Exist(szTag, "CrouchTurnR")) m_szCrouchTurnR = (char*)pBute->GetString(szTag, "CrouchTurnR");
	if (pBute->Exist(szTag, "CrouchStand")) m_szCrouchStand = (char*)pBute->GetString(szTag, "CrouchStand");
	if (pBute->Exist(szTag, "CrouchCough")) m_szCrouchCough = (char*)pBute->GetString(szTag, "CrouchCough");
	if (pBute->Exist(szTag, "ClimbI")) m_szClimbI = (char*)pBute->GetString(szTag, "ClimbI");
	if (pBute->Exist(szTag, "ClimbU")) m_szClimbU = (char*)pBute->GetString(szTag, "ClimbU");
	if (pBute->Exist(szTag, "ClimbD")) m_szClimbD = (char*)pBute->GetString(szTag, "ClimbD");
	if (pBute->Exist(szTag, "CowerCrouchI")) m_szCowerCrouchI = (char*)pBute->GetString(szTag, "CowerCrouchI");
	if (pBute->Exist(szTag, "CowerStandI")) m_szCowerStandI = (char*)pBute->GetString(szTag, "CowerStandI");
	if (pBute->Exist(szTag, "CowerWalkF")) m_szCowerWalkF = (char*)pBute->GetString(szTag, "CowerWalkF");
	if (pBute->Exist(szTag, "CowerRunF")) m_szCowerRunF = (char*)pBute->GetString(szTag, "CowerRunF");
	if (pBute->Exist(szTag, "CowerStand2Crouch")) m_szCowerStand2Crouch = (char*)pBute->GetString(szTag, "CowerStand2Crouch");
	if (pBute->Exist(szTag, "CowerCrouch2Stand")) m_szCowerCrouch2Stand = (char*)pBute->GetString(szTag, "CowerCrouch2Stand");
	if (pBute->Exist(szTag, "StandThrowClose")) m_szStandThrowClose = (char*)pBute->GetString(szTag, "StandThrowClose");
	if (pBute->Exist(szTag, "StandThrowFar")) m_szStandThrowFar = (char*)pBute->GetString(szTag, "StandThrowFar");
	if (pBute->Exist(szTag, "CrouchThrowFar")) m_szCrouchThrowFar = (char*)pBute->GetString(szTag, "CrouchThrowFar");
	if (pBute->Exist(szTag, "CrouchFlashHit")) m_szCrouchFlashHit = (char*)pBute->GetString(szTag, "CrouchFlashHit");
	if (pBute->Exist(szTag, "StandFlashHit")) m_szStandFlashHit = (char*)pBute->GetString(szTag, "StandFlashHit");
	if (pBute->Exist(szTag, "CrouchFlashCover")) m_szCrouchFlashCover = (char*)pBute->GetString(szTag, "CrouchFlashCover");
	if (pBute->Exist(szTag, "StandFlashCover")) m_szStandFlashCover = (char*)pBute->GetString(szTag, "StandFlashCover");
	ReadStringList(pBute, m_aszStandReady, 5, &m_nStandReadyCount, "StandReady", szTag);
	if (pBute->Exist(szTag, "StandFDown")) m_szStandFDown = (char*)pBute->GetString(szTag, "StandFDown");
	if (pBute->Exist(szTag, "StandF")) m_szStandF = (char*)pBute->GetString(szTag, "StandF");
	if (pBute->Exist(szTag, "StandFUp")) m_szStandFUp = (char*)pBute->GetString(szTag, "StandFUp");
	if (pBute->Exist(szTag, "StandFWayUp")) m_szStandFWayUp = (char*)pBute->GetString(szTag, "StandFWayUp");
	if (pBute->Exist(szTag, "StandReadyDown")) m_szStandReadyDown = (char*)pBute->GetString(szTag, "StandReadyDown");
	if (pBute->Exist(szTag, "StandReadyUp")) m_szStandReadyUp = (char*)pBute->GetString(szTag, "StandReadyUp");
	if (pBute->Exist(szTag, "StandReadyWayUp")) m_szStandReadyWayUp = (char*)pBute->GetString(szTag, "StandReadyWayUp");
	if (pBute->Exist(szTag, "CrouchSecDraw")) m_szCrouchSecDraw = (char*)pBute->GetString(szTag, "CrouchSecDraw");
	if (pBute->Exist(szTag, "StandSecDraw")) m_szStandSecDraw = (char*)pBute->GetString(szTag, "StandSecDraw");
	if (pBute->Exist(szTag, "StandSecF")) m_szStandSecF = (char*)pBute->GetString(szTag, "StandSecF");
	if (pBute->Exist(szTag, "StandSecReady")) m_szStandSecReady = (char*)pBute->GetString(szTag, "StandSecReady");
	if (pBute->Exist(szTag, "StandSecHolster")) m_szStandSecHolster = (char*)pBute->GetString(szTag, "StandSecHolster");
	if (pBute->Exist(szTag, "CrouchFStand")) m_szCrouchFStand = (char*)pBute->GetString(szTag, "CrouchFStand");
	if (pBute->Exist(szTag, "CrouchFOverHead")) m_szCrouchFOverHead = (char*)pBute->GetString(szTag, "CrouchFOverHead");
	if (pBute->Exist(szTag, "CrouchFUp")) m_szCrouchFUp = (char*)pBute->GetString(szTag, "CrouchFUp");
	if (pBute->Exist(szTag, "CrouchFWayUp")) m_szCrouchFWayUp = (char*)pBute->GetString(szTag, "CrouchFWayUp");
	ReadStringList(pBute, m_aszCrouchReady, 5, &m_nCrouchReadyCount, "CrouchReady", szTag);
	if (pBute->Exist(szTag, "CrouchReadyWayUp")) m_szCrouchReadyWayUp = (char*)pBute->GetString(szTag, "CrouchReadyWayUp");
	if (pBute->Exist(szTag, "CrouchReadyUp")) m_szCrouchReadyUp = (char*)pBute->GetString(szTag, "CrouchReadyUp");
	if (pBute->Exist(szTag, "FlinchStandChest")) m_szFlinchStandChest = (char*)pBute->GetString(szTag, "FlinchStandChest");
	if (pBute->Exist(szTag, "FlinchStandBack")) m_szFlinchStandBack = (char*)pBute->GetString(szTag, "FlinchStandBack");
	if (pBute->Exist(szTag, "FlinchStandRight")) m_szFlinchStandRight = (char*)pBute->GetString(szTag, "FlinchStandRight");
	if (pBute->Exist(szTag, "FlinchStandLeft")) m_szFlinchStandLeft = (char*)pBute->GetString(szTag, "FlinchStandLeft");
	if (pBute->Exist(szTag, "FlinchCrouchChest")) m_szFlinchCrouchChest = (char*)pBute->GetString(szTag, "FlinchCrouchChest");
	if (pBute->Exist(szTag, "FlinchCrouchBack")) m_szFlinchCrouchBack = (char*)pBute->GetString(szTag, "FlinchCrouchBack");
	if (pBute->Exist(szTag, "FlinchCrouchRight")) m_szFlinchCrouchRight = (char*)pBute->GetString(szTag, "FlinchCrouchRight");
	if (pBute->Exist(szTag, "FlinchCrouchLeft")) m_szFlinchCrouchLeft = (char*)pBute->GetString(szTag, "FlinchCrouchLeft");
	if (pBute->Exist(szTag, "FlinchWallChest")) m_szFlinchWallChest = (char*)pBute->GetString(szTag, "FlinchWallChest");
	if (pBute->Exist(szTag, "FlinchWallBack")) m_szFlinchWallBack = (char*)pBute->GetString(szTag, "FlinchWallBack");
	if (pBute->Exist(szTag, "FlinchWallRight")) m_szFlinchWallRight = (char*)pBute->GetString(szTag, "FlinchWallRight");
	if (pBute->Exist(szTag, "FlinchWallLeft")) m_szFlinchWallLeft = (char*)pBute->GetString(szTag, "FlinchWallLeft");
	if (pBute->Exist(szTag, "FlinchStandChest2")) m_szFlinchStandChest2 = (char*)pBute->GetString(szTag, "FlinchStandChest2");
	if (pBute->Exist(szTag, "FlinchStandChest3")) m_szFlinchStandChest3 = (char*)pBute->GetString(szTag, "FlinchStandChest3");
	if (pBute->Exist(szTag, "FlinchRunFront")) m_szFlinchRunFront = (char*)pBute->GetString(szTag, "FlinchRunFront");
	if (pBute->Exist(szTag, "FlinchRunBack")) m_szFlinchRunBack = (char*)pBute->GetString(szTag, "FlinchRunBack");
	if (pBute->Exist(szTag, "FlinchRunRight")) m_szFlinchRunRight = (char*)pBute->GetString(szTag, "FlinchRunRight");
	if (pBute->Exist(szTag, "FlinchRunLeft")) m_szFlinchRunLeft = (char*)pBute->GetString(szTag, "FlinchRunLeft");
	if (pBute->Exist(szTag, "FlinchRun")) m_szFlinchRun = (char*)pBute->GetString(szTag, "FlinchRun");
	if (pBute->Exist(szTag, "FlinchStandLArmPR")) m_szFlinchStandLArmPR = (char*)pBute->GetString(szTag, "FlinchStandLArmPR");
	if (pBute->Exist(szTag, "FlinchStandRArmPR")) m_szFlinchStandRArmPR = (char*)pBute->GetString(szTag, "FlinchStandRArmPR");
	if (pBute->Exist(szTag, "FlinchStandRBackPR")) m_szFlinchStandRBackPR = (char*)pBute->GetString(szTag, "FlinchStandRBackPR");
	if (pBute->Exist(szTag, "FlinchStandRSidePR")) m_szFlinchStandRSidePR = (char*)pBute->GetString(szTag, "FlinchStandRSidePR");
	if (pBute->Exist(szTag, "FlinchStandLBackPR")) m_szFlinchStandLBackPR = (char*)pBute->GetString(szTag, "FlinchStandLBackPR");
	if (pBute->Exist(szTag, "FlinchStandLSizePR")) m_szFlinchStandLSizePR = (char*)pBute->GetString(szTag, "FlinchStandLSizePR");
	if (pBute->Exist(szTag, "FlinchStandLowBackPR")) m_szFlinchStandLowBackPR = (char*)pBute->GetString(szTag, "FlinchStandLowBackPR");
	if (pBute->Exist(szTag, "FlinchStandUpBackPR")) m_szFlinchStandUpBackPR = (char*)pBute->GetString(szTag, "FlinchStandUpBackPR");
	if (pBute->Exist(szTag, "FlinchStandGutPR")) m_szFlinchStandGutPR = (char*)pBute->GetString(szTag, "FlinchStandGutPR");
	if (pBute->Exist(szTag, "FlinchStandChestPR")) m_szFlinchStandChestPR = (char*)pBute->GetString(szTag, "FlinchStandChestPR");
	if (pBute->Exist(szTag, "FlinchCrouchLArmPR")) m_szFlinchCrouchLArmPR = (char*)pBute->GetString(szTag, "FlinchCrouchLArmPR");
	if (pBute->Exist(szTag, "FlinchCrouchRArmPR")) m_szFlinchCrouchRArmPR = (char*)pBute->GetString(szTag, "FlinchCrouchRArmPR");
	if (pBute->Exist(szTag, "FlinchCrouchRBackPR")) m_szFlinchCrouchRBackPR = (char*)pBute->GetString(szTag, "FlinchCrouchRBackPR");
	if (pBute->Exist(szTag, "FlinchCrouchRSidePR")) m_szFlinchCrouchRSidePR = (char*)pBute->GetString(szTag, "FlinchCrouchRSidePR");
	if (pBute->Exist(szTag, "FlinchCrouchLBackPR")) m_szFlinchCrouchLBackPR = (char*)pBute->GetString(szTag, "FlinchCrouchLBackPR");
	if (pBute->Exist(szTag, "FlinchCrouchLSizePR")) m_szFlinchCrouchLSizePR = (char*)pBute->GetString(szTag, "FlinchCrouchLSizePR");
	if (pBute->Exist(szTag, "FlinchCrouchLowBackPR")) m_szFlinchCrouchLowBackPR = (char*)pBute->GetString(szTag, "FlinchCrouchLowBackPR");
	if (pBute->Exist(szTag, "FlinchCrouchUpBackPR")) m_szFlinchCrouchUpBackPR = (char*)pBute->GetString(szTag, "FlinchCrouchUpBackPR");
	if (pBute->Exist(szTag, "FlinchCrouchGutPR")) m_szFlinchCrouchGutPR = (char*)pBute->GetString(szTag, "FlinchCrouchGutPR");
	if (pBute->Exist(szTag, "FlinchCrouchChestPR")) m_szFlinchCrouchChestPR = (char*)pBute->GetString(szTag, "FlinchCrouchChestPR");
	if (pBute->Exist(szTag, "FlinchStandChestDist")) m_fFlinchStandChestDist = pBute->GetFloat(szTag, "FlinchStandChestDist");
	if (pBute->Exist(szTag, "FlinchStandChest2Dist")) m_fFlinchStandChest2Dist = pBute->GetFloat(szTag, "FlinchStandChest2Dist");
	if (pBute->Exist(szTag, "FlinchStandChest3Dist")) m_fFlinchStandChest3Dist = pBute->GetFloat(szTag, "FlinchStandChest3Dist");
	if (pBute->Exist(szTag, "FlinchStandBackDist")) m_fFlinchStandBackDist = pBute->GetFloat(szTag, "FlinchStandBackDist");
	if (pBute->Exist(szTag, "FlinchStandRightDist")) m_fFlinchStandRightDist = pBute->GetFloat(szTag, "FlinchStandRightDist");
	if (pBute->Exist(szTag, "FlinchStandLeftDist")) m_fFlinchStandLeftDist = pBute->GetFloat(szTag, "FlinchStandLeftDist");
	if (pBute->Exist(szTag, "FlinchStandChestTime")) m_fFlinchStandChestTime = pBute->GetFloat(szTag, "FlinchStandChestTime");
	if (pBute->Exist(szTag, "FlinchStandChest2Time")) m_fFlinchStandChest2Time = pBute->GetFloat(szTag, "FlinchStandChest2Time");
	if (pBute->Exist(szTag, "FlinchStandChest3Time")) m_fFlinchStandChest3Time = pBute->GetFloat(szTag, "FlinchStandChest3Time");
	if (pBute->Exist(szTag, "FlinchStandBackTime")) m_fFlinchStandBackTime = pBute->GetFloat(szTag, "FlinchStandBackTime");
	if (pBute->Exist(szTag, "FlinchStandRightTime")) m_fFlinchStandRightTime = pBute->GetFloat(szTag, "FlinchStandRightTime");
	if (pBute->Exist(szTag, "FlinchStandLeftTime")) m_fFlinchStandLeftTime = pBute->GetFloat(szTag, "FlinchStandLeftTime");
	if (pBute->Exist(szTag, "CrouchDodgeL")) m_szCrouchDodgeL = (char*)pBute->GetString(szTag, "CrouchDodgeL");
	if (pBute->Exist(szTag, "CrouchDodgeR")) m_szCrouchDodgeR = (char*)pBute->GetString(szTag, "CrouchDodgeR");
	if (pBute->Exist(szTag, "CrouchDodgeL2")) m_szCrouchDodgeL2 = (char*)pBute->GetString(szTag, "CrouchDodgeL2");
	if (pBute->Exist(szTag, "CrouchDodgeR2")) m_szCrouchDodgeR2 = (char*)pBute->GetString(szTag, "CrouchDodgeR2");
	if (pBute->Exist(szTag, "StandDodgeLFire")) m_szStandDodgeLFire = (char*)pBute->GetString(szTag, "StandDodgeLFire");
	if (pBute->Exist(szTag, "StandDodgeRFire")) m_szStandDodgeRFire = (char*)pBute->GetString(szTag, "StandDodgeRFire");
	if (pBute->Exist(szTag, "StandDodgeL")) m_szStandDodgeL = (char*)pBute->GetString(szTag, "StandDodgeL");
	if (pBute->Exist(szTag, "StandDodgeR")) m_szStandDodgeR = (char*)pBute->GetString(szTag, "StandDodgeR");
	if (pBute->Exist(szTag, "CrouchDodgeL3")) m_szCrouchDodgeL3 = (char*)pBute->GetString(szTag, "CrouchDodgeL3");
	if (pBute->Exist(szTag, "CrouchDodgeR3")) m_szCrouchDodgeR3 = (char*)pBute->GetString(szTag, "CrouchDodgeR3");
	if (pBute->Exist(szTag, "CrouchDodgeLDist")) m_fCrouchDodgeLDist = pBute->GetFloat(szTag, "CrouchDodgeLDist");
	if (pBute->Exist(szTag, "CrouchDodgeRDist")) m_fCrouchDodgeRDist = pBute->GetFloat(szTag, "CrouchDodgeRDist");
	if (pBute->Exist(szTag, "CrouchDodgeL2Dist")) m_fCrouchDodgeL2Dist = pBute->GetFloat(szTag, "CrouchDodgeL2Dist");
	if (pBute->Exist(szTag, "CrouchDodgeR2Dist")) m_fCrouchDodgeR2Dist = pBute->GetFloat(szTag, "CrouchDodgeR2Dist");
	if (pBute->Exist(szTag, "StandDodgeLFireDist")) m_fStandDodgeLFireDist = pBute->GetFloat(szTag, "StandDodgeLFireDist");
	if (pBute->Exist(szTag, "StandDodgeRFireDist")) m_fStandDodgeRFireDist = pBute->GetFloat(szTag, "StandDodgeRFireDist");
	if (pBute->Exist(szTag, "StandDodgeLDist")) m_fStandDodgeLDist = pBute->GetFloat(szTag, "StandDodgeLDist");
	if (pBute->Exist(szTag, "StandDodgeRDist")) m_fStandDodgeRDist = pBute->GetFloat(szTag, "StandDodgeRDist");
	if (pBute->Exist(szTag, "CrouchDodgeL3Dist")) m_fCrouchDodgeL3Dist = pBute->GetFloat(szTag, "CrouchDodgeL3Dist");
	if (pBute->Exist(szTag, "CrouchDodgeR3Dist")) m_fCrouchDodgeR3Dist = pBute->GetFloat(szTag, "CrouchDodgeR3Dist");
	if (pBute->Exist(szTag, "CrouchDodgeLSpeed")) m_fCrouchDodgeLSpeed = pBute->GetFloat(szTag, "CrouchDodgeLSpeed");
	if (pBute->Exist(szTag, "CrouchDodgeRSpeed")) m_fCrouchDodgeRSpeed = pBute->GetFloat(szTag, "CrouchDodgeRSpeed");
	if (pBute->Exist(szTag, "CrouchDodgeL2Speed")) m_fCrouchDodgeL2Speed = pBute->GetFloat(szTag, "CrouchDodgeL2Speed");
	if (pBute->Exist(szTag, "CrouchDodgeR2Speed")) m_fCrouchDodgeR2Speed = pBute->GetFloat(szTag, "CrouchDodgeR2Speed");
	if (pBute->Exist(szTag, "StandDodgeLFireSpeed")) m_fStandDodgeLFireSpeed = pBute->GetFloat(szTag, "StandDodgeLFireSpeed");
	if (pBute->Exist(szTag, "StandDodgeRFireSpeed")) m_fStandDodgeRFireSpeed = pBute->GetFloat(szTag, "StandDodgeRFireSpeed");
	if (pBute->Exist(szTag, "StandDodgeLSpeed")) m_fStandDodgeLSpeed = pBute->GetFloat(szTag, "StandDodgeLSpeed");
	if (pBute->Exist(szTag, "StandDodgeRSpeed")) m_fStandDodgeRSpeed = pBute->GetFloat(szTag, "StandDodgeRSpeed");
	if (pBute->Exist(szTag, "CrouchDodgeL3Speed")) m_fCrouchDodgeL3Speed = pBute->GetFloat(szTag, "CrouchDodgeL3Speed");
	if (pBute->Exist(szTag, "CrouchDodgeR3Speed")) m_fCrouchDodgeR3Speed = pBute->GetFloat(szTag, "CrouchDodgeR3Speed");
	if (pBute->Exist(szTag, "DoChatter")) m_nDoChatter = pBute->GetInt(szTag, "DoChatter");

	char szSkin[100];
	int i = 0;
	while (1)
	{
		sprintf(szSkin, "Skin%d", i);
		if (!pBute->Exist(szTag, szSkin)) break;
		if (pBute->Exist(szTag, szSkin)) m_aszSkins[i] = (char*)pBute->GetString(szTag, szSkin);
		i++;
	}
	if (i) m_nNumSkins = i;

	// A record without the key keeps the count it inherited
	int nProfiles = pBute->Exist(szTag, "NumAIProfiles") ? pBute->GetInt(szTag, "NumAIProfiles") : m_nNumAIProfiles;
	if (!nProfiles) return LTTRUE;
	m_nNumAIProfiles = nProfiles;

	for (i = 0; i < m_nNumAIProfiles; i++)
	{
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_MORALE], "morale", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_ACCURACY], "accuracy", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_ACCURACYINMOTION], "accuracyinMotion", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_ACCURACYPLAYERMOTION], "accuracyPlayerMotion", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_HEALTHHITSCALE], "healthHitScale", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_HEALTHHITSCALETORSO], "healthHitScaleTorso", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_SPEEDWALK], "speedWalk", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_SPEEDRUN], "speedrun", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_SPEEDLADDER], "speedladder", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_SPEEDCROUCH], "speedcrouch", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_SPEEDPOSE], "speedpose", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_SPEEDRELOAD], "speedreload", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_FIRSTREACTIONTIME], "firstReactionTime", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_FIREANGLE], "FireAngle", szTag, i, DH_DEG2RAD);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_LOWAMMO], "LowAmmo", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_YAWACC], "YawAcc", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_YAWSPEED], "YawSpeed", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_FOVDOT], "FOVDot", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_RECOGNIZEDIST], "recognizeDist", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_SEEDIST], "seeDist", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_HEARLOUDDIST], "hearLoudDist", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_HEARDIST], "hearDist", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_FLASHEDTIME], "flashedTime", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_COUGHOFTENTRESH], "coughOftenTresh", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_COUGHOFTENTIME], "coughOftenTime", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_COUGHSOMETRESH], "coughSomeTresh", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_COUGHSOMETIME], "coughSomeTime", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_PROXMIN], "proxMin", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_PROXMAX], "proxMax", szTag, i, 1.0f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_LIKECROUCH], "likeCrouch", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_LIKESUPRESSIVE], "likeSupressive", szTag, i, 0.01f);
		ReadProfileValue(pBute, &m_aProfiles[0][0].afValues[AIP_SOUNDISTHREAT], "soundIsThreat", szTag, i, 1.0f);
	}

	return LTTRUE;
}

// ----------------------------------------------------------------------- //
//	The manager
// ----------------------------------------------------------------------- //

CCharacterButeMgr::CCharacterButeMgr()
{
	m_AIButesList.Init(LTTRUE);
}

CCharacterButeMgr::~CCharacterButeMgr()
{
	Term();
}

void CCharacterButeMgr::Term()
{
	g_pCharacterButeMgr = LTNULL;
	g_pPlayerButes = LTNULL;
	m_AIButesList.Clear();
	m_pDefaultButes = LTNULL;
}

LTBOOL CCharacterButeMgr::Init(const char* szAttributeFile)
{
	if (g_pCharacterButeMgr || !szAttributeFile) return LTFALSE;

	g_pCharacterButeMgr = this;
	if (!Parse(szAttributeFile)) return LTFALSE;

	int i = 0;
	CAIAnimButes* pButes = LTNULL;

	m_pPlayerButes = g_pPlayerButes = new CPlayerButes;
	if (!g_pPlayerButes->Read(&m_buteMgr, "Player", 0)) return LTFALSE;

	char szTag[100];
	m_pDefaultButes = LTNULL;

	while (1)
	{
		sprintf(szTag, "%s%d", "Character", i);
		if (!m_buteMgr.Exist(szTag)) break;

		pButes = new CAIAnimButes;

		if (m_buteMgr.Exist(szTag, "Inherit"))
		{
			char szInherit[50];
			szInherit[0] = 0;

			CString str = m_buteMgr.GetString(szTag, "Inherit");
			if (!str.IsEmpty())
			{
				strncpy(szInherit, str, 50);
			}

			*pButes = *GetButes(szInherit);
		}

		if (pButes && pButes->Read(&m_buteMgr, szTag, i))
		{
			m_AIButesList.AddTail(pButes);
		}

		i++;
		pButes = LTNULL;
	}

	m_pDefaultButes = GetButes(0);

	m_fNormalWalkSpeed		= m_buteMgr.GetFloat("Global", "NormalWalkSpeed");
	m_fNormalRunSpeed		= m_buteMgr.GetFloat("Global", "NormalRunSpeed");
	m_fNormalLadderSpeed	= m_buteMgr.GetFloat("Global", "NormalLadderSpeed");
	m_fNormalCrouchSpeed	= m_buteMgr.GetFloat("Global", "NormalCrouchSpeed");

	m_fStandHeight	= 44.0f;
	m_fCrouchHeight	= 25.0f;
	m_fClimbHeight	= 44.0f;
	m_fBodyTime		= 30.0f;
	m_vHealthItemAmount.Init(0.2f, 0.15f, 0.1f);
	m_vPlayerHitScale.Init(0.6f, 0.8f, 1.0f);
	m_fFlinchAccUp		= 5000.0f;
	m_fFlinchAccDown	= -3000.0f;
	m_fFlinchMaxSpeed	= 500.0f;
	m_fFlinchMoveDist	= 20.0f;
	m_fFlinchMoveSpeed	= 50.0f;

	if (m_buteMgr.Exist("Global", "StandHeight")) m_fStandHeight = m_buteMgr.GetFloat("Global", "StandHeight");
	if (m_buteMgr.Exist("Global", "CrouchHeight")) m_fCrouchHeight = m_buteMgr.GetFloat("Global", "CrouchHeight");
	if (m_buteMgr.Exist("Global", "ClimbHeight")) m_fClimbHeight = m_buteMgr.GetFloat("Global", "ClimbHeight");
	if (m_buteMgr.Exist("Global", "BodyTime")) m_fBodyTime = m_buteMgr.GetFloat("Global", "BodyTime");
	if (m_buteMgr.Exist("Global", "HealthItemAmount")) m_vHealthItemAmount = m_buteMgr.GetVector("Global", "HealthItemAmount");
	if (m_buteMgr.Exist("Global", "PlayerHitScale")) m_vPlayerHitScale = m_buteMgr.GetVector("Global", "PlayerHitScale");
	if (m_buteMgr.Exist("Global", "FlinchAccUp")) m_fFlinchAccUp = m_buteMgr.GetFloat("Global", "FlinchAccUp");
	if (m_buteMgr.Exist("Global", "FlinchAccDown")) m_fFlinchAccDown = m_buteMgr.GetFloat("Global", "FlinchAccDown");
	if (m_buteMgr.Exist("Global", "FlinchMaxSpeed")) m_fFlinchMaxSpeed = m_buteMgr.GetFloat("Global", "FlinchMaxSpeed");
	if (m_buteMgr.Exist("Global", "FlinchMoveDist")) m_fFlinchMoveDist = m_buteMgr.GetFloat("Global", "FlinchMoveDist");
	if (m_buteMgr.Exist("Global", "FlinchMoveSpeed")) m_fFlinchMoveSpeed = m_buteMgr.GetFloat("Global", "FlinchMoveSpeed");

	m_buteMgr.Term();

	return LTTRUE;
}

CAIAnimButes* CCharacterButeMgr::GetButes(char* szName)
{
	for (CAIAnimButes** ppButes = m_AIButesList.GetItem(TLIT_FIRST); ppButes; ppButes = m_AIButesList.GetItem(TLIT_NEXT))
	{
		if (*ppButes && strcmp((*ppButes)->m_szName, szName) == 0) return *ppButes;
	}

	return LTNULL;
}

CAIAnimButes* CCharacterButeMgr::GetButes(int nId)
{
	for (CAIAnimButes** ppButes = m_AIButesList.GetItem(TLIT_FIRST); ppButes; ppButes = m_AIButesList.GetItem(TLIT_NEXT))
	{
		if (*ppButes && (*ppButes)->m_nId == nId) return *ppButes;
	}

	return LTNULL;
}

CPlayerButes::CPlayerButes()
{
	m_vPOVCameraOffset.Init(0.0f, 38.0f, 0.0f);
	m_fPlayerHeadOffsetY	= 35.0f;
	m_fAvoidPlayerWidth		= 50.0f;
	m_fGunOffsetY			= 20.0f;
	m_fCrouchGunOffsetY		= -5.0f;
	m_fAIHeadOffsetY		= 35.0f;
	m_fMaxPerturb			= 0.001f;
	m_fShootToPlayerOffsetY	= 30.0f;
}
