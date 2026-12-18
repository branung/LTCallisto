// CharacterAI, Die Hard's own AI with no NOLF counterpart: the state and task names, the sight helpers,
// the engine messages, the update, the base states, animation, pose, speech and death.

#include "characterai_dh.h"
#include "iltmodel.h"
#include "iltphysics.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "iltmath.h"

#define MID_SFX_MESSAGE		0xe7
#define SFX_CHARACTER_ID	0x18

// Elsewhere in the module.
LTBOOL IsMainWorld(HOBJECT hObj);
LTBOOL IsPlayer(HOBJECT hObject);
LTBOOL IsAI(HOBJECT hObject);
LTBOOL IsHostageAI(HOBJECT hObject);
void DH_GetPlayerViewPos(LTVector* pvPos);
int DH_GetDifficulty();
LTFLOAT GetRandom(LTFLOAT min, LTFLOAT max);
int GetRandom(int lo, int hi);
char* DH_GetScriptAnim(int nId);							// script_dh.cpp

// Die Hard's property reader
void SetPropSource(uint32 dwUserData);
LTBOOL GetPropString(const char* szName, char* szBuf);
LTBOOL DH_GetPropBool(const char* szName, LTBOOL* pbVal);

// The AI's support code
LTFLOAT DH_YawTo(HOBJECT hFrom, HOBJECT hTo);
LTFLOAT DH_YawToPos(HOBJECT hFrom, LTVector* pvPos);
LTFLOAT DH_AngleDiff(LTFLOAT fA, LTFLOAT fB);
int DH_GetRelation(int nTeam, int nOtherTeam);				// bit 0 hostile
LTBOOL DH_CanHear(HOBJECT hListener, HOBJECT hSource);
LTFLOAT DH_VectorYaw(LTVector* pvDir);
LTFLOAT DH_WrapAngle(LTFLOAT fAngle);
void DH_SetCharTrackers(CHARCREATESTRUCT* pCS, int nTrackers, int a, int b);
LTBOOL DH_HitboxHasGoal(void* pHitbox);
// The object handle whole, because x64's sits elsewhere and is eight bytes
LTBOOL DH_HitboxFindGoal(void* pHitbox, HOBJECT hObj, LTVector* pvPos, struct DHAIGoal* pA, struct DHAIGoal* pB);
int DH_HitboxGoalId(void* pHitbox);
void* DH_GetHitboxProp(char* szName);
void* DH_GetHitboxPropById(int nId);
int DH_GetHitboxId(void* pHitbox);

struct DHAIGoal
{
	uint8		m_Pad[0x1c];
	int			m_nId;
};

#include "dh/SurfaceMgr.h"	// g_pSurfaceMgr

// Set by the destructor, read by the AI manager
CharacterAI* g_pDHCurAI;
// Set from a load request until the client enters the world (gameservershell_dh.cpp).
// The destructor leaves the AI lists alone meanwhile.
extern uint32 g_dwDHLoadRequested;
// commonutilities_dh.cpp's.
extern ILTMath* g_pMathLT;
// An up vector another unit initializes
extern LTVector g_vDHUp;
// playerobj_dh.cpp's
extern LTFLOAT g_fDHAIFogLevel;

// ----------------------------------------------------------------------- //
// The state and task names. Each definition fills its table's slot and a variable of its own with the same string.
// TerroristAI and HostageAI take every state from 13 and every task from 0x23, so these tables hold 13 states and 35 tasks.

const char* g_aszDHTaskNames[35];
const char* g_aszDHStateNames[13];
DHAISchedule* g_apDHSchedules[13];

#define DH_TASK(name, id)	const char* name = (g_aszDHTaskNames[id] = #name)
#define DH_STATE(name, id)	const char* name = (g_aszDHStateNames[id] = #name)

DH_TASK(tNONE, 0);
DH_TASK(tSTART_THREAD, 1);
DH_TASK(tEVENT, 2);
DH_TASK(tWAIT_TIME, 3);
DH_TASK(tWAIT_STIME, 4);
DH_TASK(tWAIT_EVENT, 5);
DH_TASK(tOBJECT_FIND, 7);
DH_TASK(tOBJECT_DELETE, 8);
DH_TASK(tOBJECT_SPAWN, 9);
DH_TASK(tTRIGGER, 10);
DH_TASK(tMUSIC_FADE_IN, 11);
DH_TASK(tLAST_SCRIPT, 12);
DH_TASK(tPATH_WALK, 12);
DH_TASK(tPATH_RUN, 13);
DH_TASK(tFACE, 14);
DH_TASK(tDO, 15);
DH_TASK(tPATH, 16);
DH_TASK(tSAVE, 17);
DH_TASK(tANIM, 18);
DH_TASK(tSCHEDULE, 19);
DH_TASK(tSTATE, 20);
DH_TASK(tSAY, 21);
DH_TASK(tFLAGOFF, 22);
DH_TASK(tFLAGON, 23);
DH_TASK(tCHECK_CROUCH, 29);
DH_TASK(tPATH_RUN_CNT, 30);
DH_TASK(tMEM, 24);
DH_TASK(tFORGET, 25);
DH_TASK(tWAIT_COMPLETE, 6);
DH_TASK(tWAIT_COND, 26);
DH_TASK(tWAIT_COND_ANY, 27);
DH_TASK(tSETPOSE, 31);

// sFAIL's schedule: wait a second, then reschedule
static DHAIScheduleEntry s_aFailTasks[] = { { 3, 1000 }, { 19, 2 } };
static DHAISchedule s_FailSchedule = { s_aFailTasks, 2 };
DHAISchedule* sFAIL_Schedule = (g_apDHSchedules[1] = &s_FailSchedule);
DH_STATE(sFAIL, 1);

// ----------------------------------------------------------------------- //
// Sight.

// Lets a sight line pass through what can be seen through: the "glass"
// surfaces (1, 3, 4) and the 0x200/0x400/0x700 user-flag kinds stop it, and
// any other surface stops it unless it is see-through.
bool DH_SightFilterFn(HOBJECT hObj, void* pUserData)
{
	if (IsMainWorld(hObj)) return LTTRUE;

	uint32 dwFlags = g_pLTServer->GetObjectUserFlags(hObj);
	SurfaceType eType = (SurfaceType)(dwFlags & 0xff);

	if (eType == 1 || eType == 3 || eType == 4) return LTFALSE;

	uint32 dwKind = dwFlags & 0xff00;
	if (dwKind == 0x200 || dwKind == 0x400 || dwKind == 0x700) return LTFALSE;

	SURFACE* pSurf = g_pSurfaceMgr->GetSurface(eType);
	if (!pSurf) return LTTRUE;

	return !pSurf->bCanSeeThrough;
}

LTBOOL CharacterAI::IsBlocked(LTVector* pvFrom, LTVector* pvTo)
{
	IntersectQuery IQuery;
	IntersectInfo IInfo;

	IQuery.m_Flags		= INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;
	IQuery.m_FilterFn	= DH_SightFilterFn;
	IQuery.m_From		= *pvFrom;
	IQuery.m_To			= *pvTo;

	return !!g_pLTServer->IntersectSegment(&IQuery, &IInfo);
}

// Blocked by anything but hTarget itself.
LTBOOL CharacterAI::IsBlockedBy(LTVector* pvFrom, LTVector* pvTo, HOBJECT hTarget)
{
	IntersectQuery IQuery;
	IntersectInfo IInfo;

	IQuery.m_Flags		= INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;
	IQuery.m_FilterFn	= DH_SightFilterFn;
	IQuery.m_From		= *pvFrom;
	IQuery.m_To			= *pvTo;

	const LTBOOL bHit = g_pLTServer->IntersectSegment(&IQuery, &IInfo);
	if (!bHit) return LTFALSE;
	if (IInfo.m_hObject && IInfo.m_hObject == hTarget) return LTFALSE;
	if (!hTarget) return LTFALSE;
	return LTTRUE;
}

// Is the target (or the position) inside the head's field of view, flattened
// to the horizontal.
LTBOOL CharacterAI::InFOV(HOBJECT hTarget, LTVector* pvPos, LTFLOAT* pfFOV)
{
	HMODELNODE hNode;
	g_pLTServer->GetModelLT()->GetNode(m_hObject, "Bip01 Head", hNode);

	LTransform tf;
	g_pLTServer->GetModelLT()->GetNodeTransform(m_hObject, hNode, tf, LTTRUE);

	tf.m_Pos += LTVector(0.0f, 8.0f, 0.0f);

	LTVector vU, vR, vF;
	g_pLTServer->GetRotationVectors(&tf.m_Rot, &vU, &vR, &vF);

	LTVector vTarget;
	if (hTarget)
	{
		g_pLTServer->GetObjectPos(hTarget, &vTarget);
		vTarget.y += g_pPlayerButes->m_fPlayerHeadOffsetY;
	}
	else if (pvPos)
	{
		vTarget = *pvPos;
	}

	LTVector vDir;
	vDir = LTVector(vTarget.x - tf.m_Pos.x, 0.0f, vTarget.z - tf.m_Pos.z);
	vF.y = 0.0f;
	vDir.Normalize();

	LTFLOAT fDot = vDir.x * vF.x + vDir.z * vF.z;
	LTFLOAT fFY = vF.y;
	fDot += fFY * vDir.y;
	LTFLOAT fFOV = pfFOV ? *pfFOV : m_pAttrib->afValues[AIP_FOVDOT];

	if (fDot * m_fFOVScale > fFOV) return LTTRUE;
	return LTFALSE;
}

// ai_region_dh.cpp reads it too
LTVector g_vDHAIUp(0.0f, 1.0f, 0.0f);

LTVector CharacterAI::GetEyePos()
{
	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	vPos.y += g_pPlayerButes->m_fGunOffsetY;
	return vPos;
}

LTBOOL CharacterAI::CanSeeTarget(HOBJECT hObj)
{
	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	LTVector vEye;
	vEye.y = vPos.y + g_pPlayerButes->m_fGunOffsetY;
	vEye.x = vPos.x;
	vEye.z = vPos.z;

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

	LTBOOL bBlocked = IsBlockedBy(&vEye, &vTarget, m_pMemory->GetTarget());
	if (!bBlocked)
	{
		m_pMemory->Seen(hObj, m_fTime);
	}

	return !bBlocked;
}

LTBOOL CharacterAI::CanSeeTargetCrouched(HOBJECT hObj)
{
	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	vPos.y += g_pPlayerButes->m_fCrouchGunOffsetY;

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

	LTBOOL bBlocked = IsBlockedBy(&vPos, &vTarget, m_pMemory->GetTarget());
	if (!bBlocked)
	{
		m_pMemory->Seen(hObj, m_fTime);
	}

	return !bBlocked;
}

// Can the AI shoot hTarget from a step to either side? *pnSide answers which
// (2 or 4 to the right, 1 or 3 to the left; the lower pair when crouched,
// eType 4), 0 for neither.
LTBOOL CharacterAI::CanShootTarget(HOBJECT hTarget, int eType, int* pnSide)
{
	LTVector vTarget, vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	g_pLTServer->GetObjectPos(hTarget, &vTarget);

	vTarget.y += g_pPlayerButes->m_fPlayerHeadOffsetY;
	if (eType != 4)
	{
		vPos.y += g_pPlayerButes->m_fGunOffsetY;
	}
	else
	{
		vPos.y -= 5.0f;
	}

	LTVector vDir; vDir = vTarget - vPos;
	vDir.Normalize();
	LTVector vRight; vRight = vDir.Cross(g_vDHAIUp);

	LTVector vStart; vStart = vPos + vRight * 20.0f;
	if (!IsBlockedBy(&vStart, &vTarget, hTarget) && !IsBlocked(&vPos, &vStart))
	{
		*pnSide = (eType != 4) ? 4 : 2;
	}
	else
	{
		vStart = vPos - vRight * 20.0f;
		if (IsBlockedBy(&vStart, &vTarget, hTarget) || IsBlocked(&vPos, &vStart))
		{
			*pnSide = 0;
			return LTFALSE;
		}

		*pnSide = (eType != 4) ? 3 : 1;
	}

	m_pMemory->Seen(hTarget, m_fTime);
	return LTTRUE;
}

const char* CharacterAI::GetTaskName(int eTask)
{
	return g_aszDHTaskNames[eTask];
}

char* CharacterAI::GetDialogSound(int nSound)
{
	switch (nSound)
	{
		case 2:
			return LTNULL;
	}

	return LTNULL;
}

void CharacterAI::GetPosition(LTVector* pvPos)
{
	*pvPos = m_vPos;

	if (m_n3dec != 4)
	{
		pvPos->y += g_pPlayerButes->m_fAIHeadOffsetY;
	}
}

DHAISchedule* CharacterAI::GetSchedule(int eState)
{
	if (!g_apDHSchedules[eState])
	{
		SetState(7, 0);
	}

	return g_apDHSchedules[eState];
}

int CharacterAI::GetStateIndex(const char* szName)
{
	for (int i = 1; i < m_nNumStates; i++)
	{
		const char* szState = GetStateName(i);
		if (szState && _stricmp(szState, szName) == 0)
		{
			return i;
		}
	}

	return 2;
}

const char* CharacterAI::GetStateName(int eState)
{
	if (!g_aszDHStateNames[eState])
	{
		int eOld = m_eState;
		m_eState = eState;
		SetState(7, 0);
		m_eState = eOld;
	}

	return g_aszDHStateNames[eState];
}

// Chooses whether to flinch away (state 12) now and then while hurt.
void CharacterAI::MaybeFlinchAway()
{
	bool bCan = true;

	if (m_dwState3c00 & 0x20000000) bCan = false;
	if (m_eState == 12) bCan = false;
	if (m_n3c4c) bCan = false;
	if (m_fTime - m_f3c20 < 0.1f) bCan = false;
	if (m_n3c50) bCan = false;
	if (m_dw3e38) bCan = false;


	if (bCan)
	{
		if (g_fDHAIFogLevel > m_pAttrib->afValues[AIP_COUGHOFTENTRESH])
		{
			if (m_fTime - m_f415c > m_pAttrib->afValues[AIP_COUGHOFTENTIME])
			{
				m_n3c50 = m_eState;
				m_f415c = GetRandom(0.0f, 5.0f) + m_fTime;
				m_n3c4c = 12;
				m_n3c54 = 6;
			}
		}
		else if (g_fDHAIFogLevel > m_pAttrib->afValues[AIP_COUGHSOMETRESH])
		{
			if (m_fTime - m_f415c > m_pAttrib->afValues[AIP_COUGHOFTENTIME])
			{
				m_n3c50 = m_eState;
				m_f415c = GetRandom(0.0f, 5.0f) + m_fTime;
				m_n3c4c = 12;
				m_n3c54 = 6;
			}
		}
		else
		{
			m_f415c = GetRandom(0.0f, 10.0f) + m_fTime;
		}
	}

	if (!m_eState)
	{
		if (m_bScripted)
		{
			m_n3c4c = 4;
		}
		else
		{
			m_n3c4c = GetIdleState();
		}

		m_n3c54 = 6;
	}
}

int DH_GetTeam(HOBJECT hObj)
{
	return ((CCharacter*)g_pLTServer->HandleToObject(hObj))->m_nTeam;
}

BEGIN_CLASS(CharacterAI)
	ADD_STRINGPROP(Weapon, "mp5")
END_CLASS_DEFAULT_FLAGS(CharacterAI, CCharacter, LTNULL, LTNULL, CF_HIDDEN)

// How many AIs have started, from -1 (FirstUpdate counts them; nothing reads it).
static int s_nDHAIs = -1;

void CharacterAI::PreCreateSpecialFX(CHARCREATESTRUCT& cs)
{
	int nTrackers = m_pAnimator->GetNumTrackers();
	if (m_nForceNumTrackers)
	{
		nTrackers--;
	}

	DH_SetCharTrackers(&cs, nTrackers, 0, 0);
}

CharacterAI::CharacterAI()
{
	try
	{
		m_f3a68			= 0.0f;
		m_dw134			= 0;
		m_pAnimator		= new DHAIAnimator;
		m_pMemory		= new DHAIMemory;
		m_n3c08			= -1;
		m_Cover.m_Point.m_nVolume			= -1;
		m_n3e9c			= -1;
		m_p130			= LTNULL;
		m_hSaySound			= 0;
		m_szName[0]		= '\0';
		m_dwState3c00	= 0;
		m_f3bf8			= -1.0e11f;
		m_pRegion		= LTNULL;
		m_dw3bfc		= 0;
	}
	catch (...)
	{
		GameBase::OnLoad();
	}
}

CharacterAI::~CharacterAI()
{
	g_pDHCurAI = this;

	try
	{
		if (!g_dwDHLoadRequested)
		{
			if (!m_bDead)
			{
				m_hKiller = 0;
				DH_Release(false, false);
			}

			KillDlgSnd();
		}

		if (m_pAnimator)
		{
			delete m_pAnimator;
			m_pAnimator = LTNULL;
		}

		if (m_pMemory)
		{
			delete m_pMemory;
			m_pMemory = LTNULL;
		}

		if (!g_dwDHLoadRequested)
		{
			g_pDHAIMgr->RemoveAI(g_pDHCurAI);
		}
	}
	catch (...)
	{
		GameBase::OnLoad();
	}
}

LTBOOL CharacterAI::HandleSense(DHAISense* pSense)
{
	if (m_dwState3c00 & 0x2000)
	{
		m_dwState3c00 &= ~0x2000;
	}
	else switch (pSense->m_eType)
	{
		case 1:
		{
			LTFLOAT fDist = pSense->m_vPos.Dist(m_vPos);
			if (fDist >= m_pAttrib->afValues[AIP_HEARDIST]) break;
			if (fDist >= pSense->m_fRadius) break;

			m_dwFlags |= 2;
			m_vLastSeen = pSense->m_vPos;
		}
		break;

		case 3:
		{
			if (!IsAI(pSense->m_hSource)) break;

			m_pMemory->Remove(pSense->m_hSource);

			CharacterAI* pSource = (CharacterAI*)g_pLTServer->HandleToObject(pSense->m_hSource);
			CharacterAI* pOther = (CharacterAI*)g_pLTServer->HandleToObject(pSense->m_hOther);
			int nTeam = pSource->m_nTeam;

			if (m_vPos.Dist(pSource->m_vPos) >= m_pAttrib->afValues[AIP_RECOGNIZEDIST]) break;
			int nMyTeam = m_nTeam;
			if (!(DH_GetRelation(nMyTeam, nTeam) & 1)) break;
			if (!pSense->m_hOther) break;
			if (!IsAI(pSense->m_hOther) && !IsPlayer(pSense->m_hOther)) break;

			m_dwFlags |= 0x40;
			HOBJECT hEnemy = pOther->m_hObject;
			if (m_pMemory->GetTarget() == hEnemy) break;
			m_pMemory->SetTarget(hEnemy, LTTRUE);
		}
		break;

		case 2:
		{
			LTFLOAT fDist = pSense->m_vPos.Dist(m_vPos);
			if (fDist >= m_pAttrib->afValues[AIP_HEARLOUDDIST]) break;
			if (fDist >= pSense->m_fRadius) break;

			DHAISoundSource* pSource = g_pDHAIMgr->GetSource(pSense->m_n2c);
			if (!pSource) break;

			HOBJECT hSource = pSource->m_hObj;
			if (!hSource) break;

			if (DH_CanHear(m_hObject, hSource))
			{
				m_dwFlags |= 4;
				m_vLastSeen = pSense->m_vPos;
				if (m_pMemory->GetTarget() == hSource) break;
				m_pMemory->SetTarget(hSource, LTTRUE);
				break;
			}

			if (IsAI(hSource))
			{
				CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(hSource);
				hSource = pAI->m_pMemory->GetTarget();
				if (DH_CanHear(m_hObject, hSource))
				{
					m_pMemory->SetTarget(hSource, LTFALSE);
					m_vLastSeen = pSense->m_vPos;
					break;
				}
			}

			m_dwFlags |= 2;
			m_vLastSeen = pSense->m_vPos;
		}
		break;

		case 5:
		{
			SetAttribByHealth(pSense->m_fRadius);
		}
		break;

		case 10:
		{
			if ((int)pSense->m_fRadius == 1) break;
		}
		// fall through

		case 11:
		{
		// The data is a DHAIRegion (characterai2_dh.cpp sends it), read by name because x64 moves m_nId
			m_n3e9c = ((DHAIRegion*)pSense->m_pData)->m_nId;
			m_n3ea0 = pSense->m_n2c;
			if (m_eState != 5)
			{
				m_n3c50 = m_eState;
			}
			m_n3c4c = 5;
			m_n3c54 = 6;
		}
		break;

		case 13:
		{
			m_pMemory->Remove(pSense->m_hSource);
			m_pMemory->Forget(pSense->m_hSource);
		}
		break;
	}

	return LTTRUE;
}

void CharacterAI::SetFlag(uint32 dwFlag)
{
	m_dwFlags |= dwFlag;
}

void CharacterAI::ClearFlag(uint32 dwFlag)
{
	m_dwFlags &= ~dwFlag;
}

uint32 CharacterAI::TestFlag(uint32 dwFlag)
{
	return m_dwFlags & dwFlag;
}

uint32 CharacterAI::TestAndClearFlag(uint32 dwFlag)
{
	uint32 dwRet = m_dwFlags & dwFlag;
	m_dwFlags &= ~dwFlag;
	return dwRet;
}

void CharacterAI::SetGoal(int nGoal)
{
	m_n3c14 = 0;
	m_n3c18 = nGoal;
}

LTBOOL CharacterAI::UpdateGoal(DHAIGoal* pGoal, LTVector* pvDest)
{
	if (!DH_HitboxHasGoal(m_pHitbox))
	{
		m_n3c14 = 0;
		m_n3c18 = -1;
		return LTTRUE;
	}

		// pGoal is the vector's IntersectInfo (CProjectile::DoVector, the only caller).
		// Its object is read by name, because on x64 retail's offset is padding.
	LTBOOL bRet = DH_HitboxFindGoal(m_pHitbox, ((IntersectInfo*)pGoal)->m_hObject, pvDest, pGoal, pGoal);
	if (bRet)
	{
		m_n3c18 = DH_HitboxGoalId(m_pHitbox);

		LTVector vDir = m_vPos - *pvDest;
		vDir.Normalize();

		LTFLOAT fAngle = DH_WrapAngle(DH_VectorYaw(&vDir) + MATH_PI - m_fYaw + MATH_PI / 8.0f);
		m_n3c14 = 1 - (int)(fAngle * (-4.0f / MATH_PI));
	}
	else
	{
		m_n3c14 = 0;
		m_n3c18 = -1;
	}

	return bRet;
}

LTBOOL CharacterAI::ReadProp(ObjectCreateStruct *pStruct)
{
	if (!pStruct) return LTFALSE;

	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropBool("Scripted", &m_bScripted);
	DH_GetPropBool("AnimUpdate", &m_bAnimUpdate);

	char szHitbox[256];
	szHitbox[0] = '\0';
	GetPropString("HitboxProp", szHitbox);
	if (!szHitbox[0])
	{
		strcpy(szHitbox, "Character");
	}

	m_pHitbox = DH_GetHitboxProp(szHitbox);
	m_n3c0c = DH_GetHitboxId(m_pHitbox);

	GetPropString("Weapon", m_szWeapon);
	if (GetPropString("cname", pStruct->m_Name))
	{
		strcpy(m_szName, pStruct->m_Name);
	}

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}

	return CCharacter::ReadProp(pStruct);
}

void CharacterAI::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	m_n3bd8 = g_pDHAINodeMgr->FindNearestNode(&m_vPos);

	uint8 nModel = DH_AI_MODEL8->m_nId;
	uint8 nTeam = (uint8)m_nTeam;
	uint16 nTrackers = (uint16)m_nForceNumTrackers;

	// By its members, because the 32-bit offsets move on x64
	hWrite->WriteRaw(&m_bySaveMark + 1, (uint8*)(m_Pad4198) - (uint8*)(&m_bySaveMark + 1));
	hWrite->WriteString(m_szModelName);
	hWrite->WriteByte(DH_AI_MODELID);
	hWrite->WriteFloat(m_fDimsY);
	hWrite->WriteWord(m_pRegion ? m_pRegion->m_nId : -1);

	m_Path.Save(hWrite, dwSaveFlags);
	m_pAnimator->Save(hWrite, dwSaveFlags);
	m_Targets.Save(hWrite, dwSaveFlags);
	hWrite->WriteRaw(&m_Cover.m_Point, sizeof(m_Cover.m_Point));
	m_pMemory->Save(hWrite, dwSaveFlags);

	hWrite->WriteByte(nModel);
	hWrite->WriteByte(nTeam);
	hWrite->WriteWord((uint16)m_bDead);
	hWrite->WriteWord(nTrackers);
	hWrite->WriteObject(m_h3a4c);
}

void CharacterAI::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	uint16 nDead = (uint16)m_bDead;
	uint16 nNode;
	uint8 nModel, nTeam;
	uint16 nTrackers;

	// By its members, because the 32-bit offsets move on x64
	hRead->ReadRawFL(&m_bySaveMark + 1, (uint8*)(m_Pad4198) - (uint8*)(&m_bySaveMark + 1));
	hRead->ReadStringFL(m_szModelName, 0x32);
	hRead->ReadByteFL(DH_AI_MODELID);
	hRead->ReadFloatFL(m_fDimsY);
	hRead->ReadWordFL(nNode);

	m_Path.Load(hRead, dwLoadFlags);
	m_pAnimator->Load(hRead, dwLoadFlags);
	m_Targets.Load(hRead, dwLoadFlags);
	hRead->ReadRawFL(&m_Cover.m_Point, sizeof(m_Cover.m_Point));
	m_pMemory->Load(hRead, dwLoadFlags);

	hRead->ReadByteFL(nModel);
	hRead->ReadByteFL(nTeam);
	hRead->ReadWordFL(nDead);
	hRead->ReadWordFL(nTrackers);
	hRead->ReadObjectFL(m_h3a4c);

	m_nForceNumTrackers = nTrackers;
	m_Flinch.Init(m_hObject, m_pAnimator, LTTRUE);
	m_Dodge.Init(m_hObject, LTTRUE);
	m_bDead = nDead;

	m_pRegion = LTNULL;
	if (nNode != 0xffff)
	{
		m_pRegion = g_pDHAINodeMgr->GetNode(nNode)->m_pRegion;
	}

	m_nTeam = nTeam;
	m_pHitbox = DH_GetHitboxPropById(m_n3c0c);

	DH_AI_MODEL4 = g_pCharacterSettings->GetModel(DH_AI_MODELID);
	DH_AI_MODEL8 = g_pCharacterSettings->GetModel(nModel);
	m_Dodge.SetModel(DH_AI_MODEL8);
	m_Flinch.SetModel(DH_AI_MODEL8);

	m_pAttrib = &DH_AI_MODEL4->m_aProfiles[0][0] + DH_GetDifficulty() + m_nAttrib * 3;
	m_pMemory->m_pAttrib = m_pAttrib;

	m_pSchedule = GetSchedule(m_eState);
	m_pTask = &m_pSchedule->m_pEntries[m_n3c34];
	m_hSaySound = 0;

	m_pAnimator->m_pModel = DH_AI_MODEL8;
	m_pAnimator->SetTime(g_pLTServer->GetTime(), 0.0f);
	m_Cover.m_n0 = m_n3c08;
}

void CharacterAI::CreateAttachments()
{
	m_p130 = LTNULL;
	m_pAttachments = LTNULL;
}

void CharacterAI::SetAttribByHealth(LTFLOAT fHealth)
{
	int nDifficulty = DH_GetDifficulty();

	LTFLOAT f = fHealth;
	if (fHealth > 1.0f) f = 1.0f;
	if (f < 0.0f) f = 0.0f;

	CAIAnimButes* pModel = DH_AI_MODEL4;
	for (int i = 0; i < pModel->m_nNumAIProfiles; i++)
	{
		m_pAttrib = &pModel->m_aProfiles[0][0] + nDifficulty + i * 3;
		if (f >= m_pAttrib->afValues[AIP_MORALE])
		{
			m_nAttrib = i;
			break;
		}
	}

	if (m_pMemory)
	{
		m_pMemory->m_pAttrib = m_pAttrib;
	}

	ReadShootingAttribs();
}

// ----------------------------------------------------------------------- //
// The engine's messages, the update and its parts.

// Set on PRECREATE: a savegame restore skips the model setup.
// ai_animator_dh.cpp and terroristai_dh.cpp read it too
LTBOOL g_bDHAIRestoring;
#define s_bDHRestoring g_bDHAIRestoring

uint32 CharacterAI::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			if (fData == PRECREATE_SAVEGAME)
			{
				s_bDHRestoring = LTTRUE;
			}
			else
			{
				s_bDHRestoring = LTFALSE;
			}

			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
			CCharacter::EngineMessageFn(messageID, pData, fData);

			if (!s_bDHRestoring)
			{
				CAIAnimButes* pModel = g_pCharacterSettings->FindModel(m_szModelName);
				if (!pModel)
				{
					strcpy(m_szModelName, "char0");
					pModel = g_pCharacterSettings->FindModel("char0");
				}

				DH_AI_MODEL4 = pModel;
				DH_AI_MODEL8 = pModel;
				DH_AI_MODELID = pModel->m_nId;
				m_Dodge.SetModel(pModel);
				m_Flinch.SetModel(DH_AI_MODEL8);

				pStruct->m_Filename[0] = '\0';
				pStruct->m_SkinNames[0][0] = '\0';
				pStruct->m_SkinNames[1][0] = '\0';
				pStruct->m_SkinNames[2][0] = '\0';

				if (pModel->m_szModelFileName)
				{
					strncpy(pStruct->m_Filename, pModel->m_szModelFileName, 127);
					pStruct->m_Filename[127] = '\0';
				}

				for (int i = 0; i < pModel->m_nNumSkins && i < 10; i++)
				{
					char* szSkin = pStruct->m_SkinNames[i];
					strncpy(szSkin, pModel->m_aszSkins[i], 127);
					szSkin[127] = '\0';
				}

				if (pModel->m_szName)
				{
					char* szName = pStruct->m_Name;
					strncpy(szName, pModel->m_szName, 127);
					szName[127] = '\0';
				}

				m_bScripted = LTFALSE;
				ReadProp(pStruct);
				m_dw124 = 2;
				m_dw128 = 2;
				m_bAnimUpdate = LTTRUE;
				m_pAnimator->m_dw94 = 1;
			}

			pStruct->m_Flags = 0x20088081;
			return 1;
		}

		case MID_INITIALUPDATE:
		{
			uint32 dwRet = GameBase::EngineMessageFn(messageID, pData, fData);
			FirstUpdate();
			return dwRet;
		}

		case MID_UPDATE:
		{
			if (m_n3c60 == 6)
			{
				DH_DeadUpdate();
			}
			else
			{
				Update();
			}
			return 1;
		}

		case MID_TOUCHNOTIFY:
		{
			if (m_n3c60 != 6 && m_n3c60 != 5)
			{
				OnPlayerTouch(pData, fData);
			}
		}
		break;
	}

	return CCharacter::EngineMessageFn(messageID, pData, fData);
}

// The player, as far as this unit calls it
#include "playerobj_dh.h"
extern CPlayerObj* g_pDHPlayerObj;

// The game's statistics
#include "gameservershell_dh.h"
void* DH_GetGameStats();
LTBOOL IsCharacter(HOBJECT hObject);
LTBOOL IsFire(HOBJECT hObject);
LTBOOL DH_SetRelationFlags(int nTeam, int nOtherTeam, int nFlags);
int DH_GetHitBoxGroup(void* pHitbox, int nBox);
const char* DH_GetGroupName(void* pHitbox, int nGroup);
LTFLOAT DH_GetGroupHitScale(void* pHitbox, int nGroup);

// What ObjectMessageFn keeps of a damage message's second half (its stores are kept).
struct DHAIDamageInfo
{
	LTVector	vPos;
	LTFLOAT		fImpulse;
};

// A touch passed on as a message, and damage.
uint32 CharacterAI::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	switch (messageID)
	{
		case MID_TOUCHNOTIFY:
		{
			if (m_n3c60 != 6 && m_n3c60 != 5)
			{
				OnPlayerTouch(hSender, 0.0f);
			}
		}
		break;

		case MID_DAMAGE:
		{
#if 1
			LTVector vDir;
			g_pLTServer->ReadFromMessageVector(hRead, &vDir);
			g_pLTServer->ReadFromMessageFloat(hRead);
			LTFLOAT fDamage = g_pLTServer->ReadFromMessageFloat(hRead) * 0.01f;
			int eType = g_pLTServer->ReadFromMessageByte(hRead);
			HOBJECT hDamager = g_pLTServer->ReadFromMessageObject(hRead);
			g_pLTServer->ReadFromMessageObject(hRead);
			DHAIDamageInfo info;
			g_pLTServer->ReadFromMessageVector(hRead, &info.vPos);
			info.fImpulse = g_pLTServer->ReadFromMessageFloat(hRead);
			LTVector vShake;
			g_pLTServer->ReadFromMessageVector(hRead, &vShake);
			g_pLTServer->ReadFromMessageFloat(hRead);
			int eKind = g_pLTServer->ReadFromMessageByte(hRead);

			LTFLOAT fOldHealth = m_fHealth;

			if (eType == 7)
			{
				m_n3c18 = -1;
			}

			if (eKind == 6)
			{
				fDamage *= 0.1f;
			}

			if (m_n3c60 == 6 || m_n3c60 == 5 || m_fHealth < 0.0f)
			{
			}
			else
			{
				m_dw3e88 = 0;
				fDamage *= m_pAttrib->afValues[AIP_HEALTHHITSCALE];

				if ((m_nTeam == 1 && IsPlayer(hDamager)) || (m_nTeam == 2 && IsPlayer(hDamager)))
				{
					g_pDHPlayerObj->SendAutoEvent("ShouldDie");
				}

				if (m_pHitbox && eType == 2)
				{
					int nGroup = DH_GetHitBoxGroup(m_pHitbox, m_n3c18);
					if (nGroup)
					{
						const char* szGroup = DH_GetGroupName(m_pHitbox, nGroup);
						m_dw3e88 = !_stricmp(szGroup, "Head");
						if ((m_dw3c04 & 1) && m_dw3e88)
						{
							m_dw3e88 = 0;
						}
						else
						{
							fDamage *= DH_GetGroupHitScale(m_pHitbox, nGroup);
						}

						((DHStats*)DH_GetGameStats())->AddHit(m_dw3e88, fDamage);
					}
				}
				else if (eType == 3 || eType == 5)
				{
					m_n3c18 = -1;
				}

				m_fHealth -= fDamage;

				HCONVAR hVar = g_pLTServer->GetGameConVar("AITakeDamage");
				if (hVar && g_pLTServer->GetVarValueFloat(hVar) == 0.0f)
				{
					m_fHealth = 0.9f;
				}

				if (m_fHealth <= 0.0f && (m_dw3c04 & 0x10))
				{
					m_fHealth = 0.01f;
					SendAutoEvent("WouldDie");
				}

				if (m_fHealth <= 0.0f && !m_dw3e90)
				{
					if (IsCharacter(hDamager))
					{
						m_hKiller = hDamager;
					}
					else
					{
						m_hKiller = LTNULL;
					}

					m_n3c4c = 3;
					m_n3c54 = 6;
					((DHStats*)DH_GetGameStats())->EndLevel();
					ProcessStateChanges();
				}
				else
				{
					int nTenths = (int)(m_fHealth * 10.0f);
					if ((int)(fOldHealth * 10.0f) != nTenths)
					{
						char szEvent[100];
						for (int i = -1 - (int)(fOldHealth * -10.0f); i >= nTenths; i--)
						{
							sprintf(szEvent, "%d", i * 10);
							SendAutoEvent(szEvent);
						}
					}

					if (eType != 3)
					{
						OnHitFrom(&vDir);
					}

					g_DHAIGroups.Damaged(m_n3c08);
				}

				if (m_dw3c04 & 0x100)
				{
					if (m_fHealth > 0.7f)
					{
						m_dwFlags |= 0x10;
					}
					else
					{
						m_dwFlags |= 0x8;
					}
				}
				else if (IsFire(hDamager))
				{
					g_pLTServer->GetObjectPos(hDamager, &m_v3c84);
					m_dwFlags |= 0x800;
				}
				else
				{
					m_dwFlags |= 0x10;
				}

				if (m_pMemory->GetTarget() != hDamager && IsCharacter(hDamager))
				{
					int nOtherTeam = ((CCharacter*)g_pLTServer->HandleToObject(hDamager))->m_nTeam;
					if (DH_SetRelationFlags(m_nTeam, nOtherTeam, 2))
					{
						m_pMemory->SetTarget(hDamager, LTTRUE);
					}
				}
			}

			if (m_dw3e90)
			{
				m_fHealth = fOldHealth;
			}
#endif
		}
		break;
	}

	return CCharacter::ObjectMessageFn(hSender, messageID, hRead);
}

void DHAIMemory::Init(HOBJECT hOwner)
{
	m_n1c			= -1;
	m_hTarget		= LTNULL;
	m_hLastTarget	= LTNULL;
	m_fCa8			= 0.0f;
	m_dw10			= 0;
	m_dw14			= 0;
	m_dwCa0			= 0;
	m_hOwner		= hOwner;
	m_fCa4			= 1.0e11f;
	m_fCac			= 0.0f;
	m_fCb4			= 0.2f;
	m_fCb0			= 0.1f;
}

void CharacterAI::SendTracerFX(HOBJECT hTarget, uint8 nType)
{
	HSTRING hStr = g_pLTServer->CreateString("i dont exists");

	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, MID_SFX_MESSAGE);
	g_pLTServer->WriteToMessageByte(hMessage, SFX_CHARACTER_ID);
	g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
	g_pLTServer->WriteToMessageByte(hMessage, 3);
	g_pLTServer->WriteToMessageObject(hMessage, hTarget);
	g_pLTServer->WriteToMessageHString(hMessage, hStr);
	g_pLTServer->WriteToMessageFloat(hMessage, 130.0f);
	g_pLTServer->WriteToMessageFloat(hMessage, 1.0e11f);
	g_pLTServer->WriteToMessageByte(hMessage, nType);
	g_pLTServer->EndMessage2(hMessage, 2);

	g_pLTServer->FreeString(hStr);
}

void CharacterAI::SetNextState(int eState, int nParam)
{
	m_n3c4c = eState;
	m_n3c54 = nParam;
}

// Runs the pending state changes, at most four in one update.
void CharacterAI::ProcessStateChanges()
{
	int eRet;

	if (!m_n3c4c)
	{
		eRet = m_n3c58;
		if (!eRet)
		{
			eRet = SetState(3, 0);
		}
		else
		{
			m_n3c58 = 0;
		}
	}

	for (int i = 4; i > 0; i--)
	{
		if (eRet != 4 && eRet != 8 && !m_n3c4c) return;

		int eNext = m_n3c4c;
		if (eNext)
		{
			if (m_n3c60 == 6) return;

			int nParam = m_n3c54;
			m_n3c4c = 0;
			m_dwState3c00 |= 0x80000;
			eRet = SetState(2, nParam);
			m_dwState3c00 &= ~0x80000;
			eRet = StateChanged(eNext, nParam);
		}

		if ((eRet == 4 || eRet == 8) && !m_n3c4c)
		{
			if (m_n3c60 == 6) return;

			m_dwState3c00 |= 0x80000;
			eRet = SetState(2, eRet);
			m_dwState3c00 &= ~0x80000;
			eRet = StateChanged(m_n3c48, 4);
		}
	}
}

int CharacterAI::GetState()
{
	return m_eState;
}

int CharacterAI::GetNextState()
{
	return m_n3c4c;
}

void CharacterAI::UpdateAnimator()
{
	m_pAnimator->SetTime(m_fTime, m_fFrameTime);
}

void CharacterAI::Face(int eFace)
{
	switch (eFace)
	{
		case 1:
			SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
			break;

		case 5:
			SetDestYaw(DH_YawToPos(m_hObject, &m_vLastSeen));
			break;

		case 6:
			SetDestYaw(m_fDestYaw - MATH_HALFPI);
			break;

		case 7:
			SetDestYaw(m_fDestYaw + MATH_HALFPI);
			break;

		case 8:
			SetDestYaw(m_fDestYaw + MATH_PI - 0.0001f);
			break;

		case 9:
			SetDestYaw(m_fDestYaw - MATH_PI - 0.0001f);
			break;

		case 11:
			SetDestYaw(m_f3e78 + MATH_PI);
			break;

		case 10:
			SetDestYaw(m_f3e78);
			break;

		case 12:
			SetDestYaw(DH_YawTo(m_hObject, m_pMemory->m_hTarget));
			break;

		case 13:
			SetDestYaw(DH_YawTo(m_hObject, m_pMemory->m_hLastTarget));
			break;

		case 3:
			if (m_dw3e38 && m_dw3dc0)
			{
				SetDestYaw(DH_VectorYaw(&m_v3e64));
			}
			break;
	}
}

void CharacterAI::SetDestYaw(LTFLOAT fYaw)
{
	LTFLOAT fDiff = (LTFLOAT)fabs(DH_AngleDiff(fYaw, m_fDestYaw));
	if (fDiff < 0.01f) return;

	if (m_dw3df8)
	{
		fYaw = m_f3e00;
	}

	m_fDestYaw = DH_WrapAngle(fYaw);
	m_fYawRate = (DH_AngleDiff(m_fYaw, m_fDestYaw) > 0.0f) ? m_pAttrib->afValues[AIP_YAWACC] : -m_pAttrib->afValues[AIP_YAWACC];
}

// Turns toward m_fDestYaw, accelerating by m_fYawRate up to the attribute's limit.
void CharacterAI::UpdateYaw()
{
	if (m_n3c60 == 6 && !(m_dw3c04 & 4)) return;
	if (m_fDestYaw == m_fYaw) return;

	LTFLOAT fDest = m_fDestYaw;
	LTFLOAT fYaw = m_fYaw;
	LTFLOAT fDelta = m_fFrameTime;
	fDelta *= m_fYawSpeed;
	LTFLOAT fLimit = m_pAttrib->afValues[AIP_YAWSPEED];
	LTFLOAT fAccel = m_fFrameTime;
	fAccel *= m_fYawRate;

	if (m_dw3e38 != 1 && m_dw3e38 != 12)
	{
		LTFLOAT fScale = g_pCharacterSettings->m_fNormalRunSpeed / g_pCharacterSettings->m_fNormalWalkSpeed;
		fLimit *= fScale;
		fAccel = fAccel * fScale * 100.0f;
	}

	m_fYaw += fDelta;
	m_fYawSpeed += fAccel;

	LTFLOAT fSpeed = (LTFLOAT)fabs(m_fYawSpeed);
	if (fSpeed > fLimit)
	{
		if (m_fYawSpeed > 0.0f)
		{
			m_fYawSpeed = fLimit;
		}
		else
		{
			m_fYawSpeed = -fLimit;
		}
	}

	if (m_fYaw < 0.0f)
	{
		if (fDest > fYaw) fDest -= MATH_CIRCLE;
	}
	else if (m_fYaw > MATH_CIRCLE)
	{
		if (fDest < fYaw) fDest += MATH_CIRCLE;
	}

	LTFLOAT fDiff = (LTFLOAT)fabs(fYaw - fDest);
	LTFLOAT fStep = (LTFLOAT)fabs(fDelta);
	if (fDiff < fStep)
	{
		fDelta = fDest - fYaw;
		m_fYaw = DH_WrapAngle(fDest);
		m_fYawSpeed = 0.0f;
		m_fYawRate = 0.0f;
	}

	LTRotation rRot;
	g_pLTServer->GetObjectRotation(m_hObject, &rRot);
	LTFLOAT fTurn = fDelta;
	g_pMathLT->RotateAroundAxis(rRot, g_vDHUp, fTurn);
	g_pLTServer->SetObjectRotation(m_hObject, &rRot);
}

void CharacterAI::UpdateTime()
{
	m_dwSensed = 0;
	m_fFrameTime = g_pLTServer->GetFrameTime();
	m_fTime = g_pLTServer->GetTime();

	if (m_dwState3c00 & 0x2000)
	{
		m_dwState3c00 &= ~0x2000;
	}
}

void CharacterAI::SetUpdateSoon()
{
	m_dwFlags &= ~0x200;
	g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
}

void CharacterAI::UpdateMemory()
{
	if (m_n3c60 == 6) return;

	try
	{
		m_pMemory->Update();
	}
	catch (...)
	{
		m_pMemory->Init(m_hObject);
	}
}

void CharacterAI::UpdateHead()
{
	if (!IsHostageAI(m_hObject))
	{
		m_Flinch.Update(m_fTime, m_fFrameTime);
	}
}

void CharacterAI::UpdateWeapons()
{
	if (!IsHostageAI(m_hObject))
	{
		m_Dodge.Update(m_fTime, m_fFrameTime, m_n3dec == 4);
	}
}

void CharacterAI::Update()
{
	try
	{
		UpdateTime();
		PreUpdateAI();
		UpdateMemory();
		ProcessStateChanges();
		DH_UpdateMove();
		DH_UpdateMoveTo(0);
		m_pAnimator->SetTime(m_fTime, m_fFrameTime);
		UpdateYaw();
		UpdateShooting();

		if (m_dw3dd8)
		{
			m_dw3dd8 = 0;
		}

		UpdateHead();
		UpdateWeapons();
		MaybeFlinchAway();
		DH_UpdateLast();
		SetUpdateSoon();
	}
	catch (...)
	{
		GameBase::OnLoad();
	}
}

// Refreshes the senses asked for whose interval has passed: 4 cover, 2 the
// node's light, 0x10 the head's sight line, 0x20 unless moving in modes 1, 2
// or 12, 8 slot 32's answer.
void CharacterAI::UpdateSenses(uint32* pdwSenses)
{
	if (*pdwSenses & 4)
	{
		m_dwSensed |= 4;
		*pdwSenses &= ~4;
		if (m_afSenseRate[1] + m_afSenseTime[1] <= m_fTime)
		{
			m_dwSenses &= ~4;
			LTVector vPos;
			g_pLTServer->GetObjectPos(m_hObject, &vPos);
			m_dwSenses |= g_pDHAIMgr->InCover(m_hObject, &vPos) ? 4 : 0;
			m_afSenseTime[1] = m_fTime;
		}
	}

	if (*pdwSenses & 2)
	{
		m_dwSensed |= 2;
		*pdwSenses &= ~2;
		if (m_afSenseRate[0] + m_afSenseTime[0] <= m_fTime)
		{
			int nNode = g_pDHAINodeMgr->FindNearestNode(&m_vPos);
			if (nNode != -1)
			{
				DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(nNode);
				m_dwSenses &= ~2;
				m_dwSenses |= pVolume->IsLit() ? 2 : 0;
				m_afSenseTime[0] = m_fTime;
			}
		}
	}

	if (*pdwSenses & 0x10)
	{
		m_dwSensed |= 0x10;
		*pdwSenses &= ~0x10;
		if (m_afSenseRate[3] + m_afSenseTime[3] <= m_fTime)
		{
			LTVector& vEnd = m_Path.m_vEnd;
			LTVector vHead = LTVector(vEnd.x, vEnd.y + 40.0f, vEnd.z);
			m_dwSenses &= ~0x10;
			m_afSenseTime[3] = m_fTime;
			if (!IsBlocked(&m_vPos, &vHead))
			{
				m_dwSenses |= 0x10;
			}
		}
	}

	if (*pdwSenses & 0x20)
	{
		m_dwSensed |= 0x20;
		*pdwSenses &= ~0x20;
		*pdwSenses |= (m_dw3e38 == 12 || m_dw3e38 == 1 || m_dw3e38 == 2) ? 0 : 0x20;
	}

	if (*pdwSenses & 8)
	{
		m_dwSensed |= 8;
		*pdwSenses &= ~8;
		if (m_afSenseRate[2] + m_afSenseTime[2] <= m_fTime)
		{
			m_dwSenses |= HasThreat() ? 8 : 0;
			m_afSenseTime[0] = m_fTime;
		}
	}
}

LTBOOL CharacterAI::HasSense(void* p)
{
	return CheckSense((uint32)(uintptr_t)p);
}

LTBOOL CharacterAI::CheckSense(uint32 dwSense)
{
	if (m_dwSenseOn & dwSense) return LTTRUE;

	if ((m_dwSensed & dwSense) != dwSense)
	{
		uint32 dwAsk = dwSense;
		UpdateSenses(&dwAsk);
	}

	uint32 dwSenses = m_dwSenseOff ? (m_dwSenses & ~m_dwSenseOff) : m_dwSenses;
	return !!(dwSenses & dwSense);
}

LTBOOL CharacterAI::CheckAllSenses(uint32 dwSenses)
{
	if ((m_dwSensed & dwSenses) != dwSenses)
	{
		uint32 dwAsk = ~m_dwSensed & dwSenses;
		UpdateSenses(&dwAsk);
	}

	return (m_dwSenses & dwSenses) == dwSenses;
}

void CharacterAI::SetUpdateSoon2()
{
	g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
}

void CharacterAI::ResetMemory()
{
	m_pMemory->Init(m_hObject);
	m_dwState3c00 |= 0x2000;
	m_dwFlags &= 0xffffffa1;
	m_dw3dc8 = 0;
}

// The field of view scale of each mode, one array: modes 7-10 are the four 1.0s after the first seven
static LTFLOAT s_afDHModeFOV[] = { 0.01f, 1.0f, 1.0f, 1.25f, 1.75f, 0.01f, 0.01f, 1.0f, 1.0f, 1.0f, 1.0f };

void CharacterAI::SetMode(int eMode)
{
	if (m_n3c60 == eMode) return;

	m_n3c60 = eMode;
	m_f3c1c = m_fTime;
	m_fFOVScale = s_afDHModeFOV[eMode];
	g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
}

int CharacterAI::StateChanged(int eState, int nParam)
{
	if (m_dwState3c00 & 0x40000)
	{
		m_dwState3c00 &= ~0x40000;
	}
	else
	{
		m_dwState3c00 |= 0x20000;
		if (m_bScripted && !IsAlertState(eState))
		{
			eState = 4;
		}
	}

	DH_StateExit();
	m_f3c20 = m_fTime;
	m_eLastState = m_eState;
	m_eState = eState;
	m_pSchedule = GetSchedule(eState);
	m_dw4168 = 0;
	return SetState(1, nParam);
}

LTBOOL CharacterAI::IsAlertState(int eState)
{
	if (eState == 3) return LTTRUE;
	else if (eState == 12) return LTTRUE;
	else return eState == 5;
}

// ----------------------------------------------------------------------- //
// The base states.


// Makes an entry of the schedule the current task (none for null).
#define DH_SET_TASK(p)	\
	{	\
		DHAIScheduleEntry* pEntry = (p);	\
		if (!pEntry)	\
		{	\
			m_n3c38 = 0;	\
			m_pTask = LTNULL;	\
		}	\
		else	\
		{	\
			int eTask = pEntry->m_eTask;	\
			m_pTask = pEntry;	\
			m_n3c38 = eTask;	\
		}	\
	}

// The base states' schedules
static DHAIScheduleEntry s_aNoneTasks[] = { { 4, 0x15 } };
static DHAISchedule s_NoneSchedule = { s_aNoneTasks, 1 };				// state 0
static DHAIScheduleEntry s_aScriptedTasks[] = { { 4, 0x15 } };
static DHAISchedule s_ScriptedSchedule = { s_aScriptedTasks, 1 };		// state 4
static DHAIScheduleEntry s_aIdleTasks[] = { { 3, 5000 } };
static DHAISchedule s_IdleSchedule = { s_aIdleTasks, 1 };				// state 2
static DHAIScheduleEntry s_aRatTasks[] = { { 3, 10 }, { 0x10, 0x19 }, { 0xd, 3 }, { 6, 2 } };
static DHAISchedule s_RatSchedule = { s_aRatTasks, 4 };				// state 9
static DHAIScheduleEntry s_aRatEatTasks[] = { { 3, 5000000 } };
static DHAISchedule s_RatEatSchedule = { s_aRatEatTasks, 1 };			// state 10
static DHAIScheduleEntry s_aRatSniffTasks[] = { { 3, 5000000 } };
static DHAISchedule s_RatSniffSchedule = { s_aRatSniffTasks, 1 };		// state 11
static DHAIScheduleEntry s_aLunitic2Tasks[] = { { 3, 50 }, { 6, 2 } };
static DHAISchedule s_Lunitic2Schedule = { s_aLunitic2Tasks, 2 };		// state 7
static DHAIScheduleEntry s_aLunitic1Tasks[] = { { 3, 50 }, { 6, 2 } };
static DHAISchedule s_Lunitic1Schedule = { s_aLunitic1Tasks, 2 };		// state 6
static DHAIScheduleEntry s_aMoveAwayTasks[] = { { 0x10, 0x18 }, { 0xc, 1 }, { 6, 2 }, { 3, 100 } };
static DHAISchedule s_MoveAwaySchedule = { s_aMoveAwayTasks, 4 };		// state 5
static DHAIScheduleEntry s_aCoughTasks[] = { { 3, 1500 } };
static DHAISchedule s_CoughSchedule = { s_aCoughTasks, 1 };			// state 12

// Slot 45: the base states by message (1 the state's own, 2 a task ended with
// nParam, 3 update, 7 register the schedule and name), any other state to
// sDIE's; then the schedule: message 1 starts its first task, 2 ends the
// current one, 3 updates it and, while a task answers 4 (done), starts the
// next. Answers 4 when the schedule runs out, else 5.
int CharacterAI::SetState(int eMsg, int nParam)
{
	switch (m_eState)
	{
		case 0:
		{
			switch (eMsg)
			{
				case 7:
				{
					static DHAISchedule* sNONE_Schedule = (g_apDHSchedules[0] = &s_NoneSchedule);
					static const char* sNONE = (g_aszDHStateNames[0] = "sNONE");
				}
				break;
			}
		}
		break;

		case 4:
		{
			switch (eMsg)
			{
				case 7:
				{
					static DHAISchedule* sSCRIPTED_Schedule = (g_apDHSchedules[4] = &s_ScriptedSchedule);
					static const char* sSCRIPTED = (g_aszDHStateNames[4] = "sSCRIPTED");
				}
				break;
			}
		}
		break;

		case 2:
		{
			switch (eMsg)
			{
				case 2:
				{
					if (nParam == 4) m_n3c48 = 2;
				}
				break;

				case 7:
				{
					static DHAISchedule* sIDLE_Schedule = (g_apDHSchedules[2] = &s_IdleSchedule);
					static const char* sIDLE = (g_aszDHStateNames[2] = "sIDLE");
				}
				break;
			}
		}
		break;

		case 9:
		{
			switch (eMsg)
			{
				case 1:
				{
					DH_StopMoving();
					SetCover(0, 3);
				}
				break;

				case 2:
				{
					LTFLOAT fSniff = 0.0f;
					LTFLOAT fEat = 0.0f;

					if (m_f4144 + 1.0f < m_fTime)
					{
						fSniff = 1.0f;
					}
					else if (m_f4144 + 5.0f < m_fTime)
					{
						fSniff = 2.0f;
					}

					if (m_f4148 + 5.0f < m_fTime)
					{
						fEat = 1.0f;
					}
					else if (m_f4148 + 10.0f < m_fTime)
					{
						fEat = 2.0f;
					}

					LTFLOAT fA = GetRandom(0.0f, fSniff);
					LTFLOAT fB = GetRandom(0.0f, fEat);
					if (fA > fB && fA > 0.3f)
					{
						m_n3c48 = 0xb;
					}
					else if (fB > fA && fB > 0.3f)
					{
						m_n3c48 = 0xa;
					}
					else
					{
						m_n3c48 = 9;
					}
				}
				break;

				case 3:
				{
					if (m_fTime - m_f414c > 1.0f && m_fTime - m_f4150 > 5.0f)
					{
						m_f414c = m_fTime;
						ResetMemory();
						g_pDHAIMgr->AlertEnemies(m_pMemory, 300.0f);
						if (m_pMemory->GetTarget())
						{
							m_f4150 = m_fTime;
							m_n3c4c = 9;
							m_n3c54 = 6;
						}
					}
					else if (m_fTime - m_f3c20 > 3.0f)
					{
						return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sRATAI_Schedule = (g_apDHSchedules[9] = &s_RatSchedule);
					static const char* sRATAI = (g_aszDHStateNames[9] = "sRATAI");
				}
				break;
			}
		}
		break;

		case 10:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_f4148 = m_fTime;
					DH_StopMoving();
					SetCover(0, 3);
					m_pAnimator->SetSkeleton("Rat_Eat", 1, 0);
					m_f4158 = GetRandom(2.0f, 5.0f);
				}
				break;

				case 3:
				{
					if (m_fTime - m_f3c20 > m_f4158)
					{
						m_n3c4c = 9;
						m_n3c54 = 6;
					}
					else if (m_fTime - m_f414c > 1.0f && m_fTime - m_f4150 > 5.0f)
					{
						m_f414c = m_fTime;
						ResetMemory();
						g_pDHAIMgr->AlertEnemies(m_pMemory, 100.0f);
						if (m_pMemory->GetTarget())
						{
							m_f4150 = m_fTime;
							m_n3c4c = 9;
							m_n3c54 = 6;
						}
					}
					else if (m_fTime - m_f4154 > 3.0f)
					{
						SetDestYaw(GetRandom(0.0f, 6.2831855f));
						m_f4154 = GetRandom(0.0f, 3.0f) + m_fTime;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sRATAI_EAT_Schedule = (g_apDHSchedules[10] = &s_RatEatSchedule);
					static const char* sRATAI_EAT = (g_aszDHStateNames[10] = "sRATAI_EAT");
				}
				break;
			}
		}
		break;

		case 11:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_f4144 = m_fTime;
					DH_StopMoving();
					SetCover(0, 3);
					m_pAnimator->SetSkeleton("Rat_Sniff", 1, 0);
					m_f4158 = GetRandom(2.0f, 5.0f);
				}
				break;

				case 3:
				{
					if (m_fTime - m_f3c20 > m_f4158)
					{
						m_n3c4c = 9;
						m_n3c54 = 6;
					}
					else if (m_fTime - m_f414c > 1.0f && m_fTime - m_f4150 > 2.0f)
					{
						m_f414c = m_fTime;
						ResetMemory();
						g_pDHAIMgr->AlertEnemies(m_pMemory, 100.0f);
						if (m_pMemory->GetTarget())
						{
							m_f4150 = m_fTime;
							m_n3c4c = 9;
							m_n3c54 = 6;
						}
					}
					else if (m_fTime - m_f4154 > 3.0f)
					{
						SetDestYaw(GetRandom(0.0f, 6.2831855f));
						m_f4154 = GetRandom(0.0f, 3.0f) + m_fTime;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sRATAI_SNIFF_Schedule = (g_apDHSchedules[11] = &s_RatSniffSchedule);
					static const char* sRATAI_SNIFF = (g_aszDHStateNames[11] = "sRATAI_SNIFF");
				}
				break;
			}
		}
		break;

		case 7:
		{
			switch (eMsg)
			{
				case 1:
				{
					DH_FollowPath(0x19, 0);
					SetCover(2, 3);
				}
				break;

				case 2:
				{
					m_n3c48 = 7;
				}
				break;

				case 7:
				{
					static DHAISchedule* sLUNITIC2_Schedule = (g_apDHSchedules[7] = &s_Lunitic2Schedule);
					static const char* sLUNITIC2 = (g_aszDHStateNames[7] = "sLUNITIC2");
				}
				break;
			}
		}
		break;

		case 6:
		{
			switch (eMsg)
			{
				case 1:
				{
					DH_FollowPath(0x1a, 0);
					SetCover(2, 3);
				}
				break;

				case 2:
				{
					m_n3c48 = 6;
				}
				break;

				case 7:
				{
					static DHAISchedule* sLUNITIC1_Schedule = (g_apDHSchedules[6] = &s_Lunitic1Schedule);
					static const char* sLUNITIC1 = (g_aszDHStateNames[6] = "sLUNITIC1");
				}
				break;
			}
		}
		break;

		case 5:
		{
			switch (eMsg)
			{
				case 2:
				{
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
					m_n3c48 = m_n3c50;
					m_n3c50 = 0;
				}
				break;

				case 7:
				{
					static DHAISchedule* sMOVEAWAY_Schedule = (g_apDHSchedules[5] = &s_MoveAwaySchedule);
					static const char* sMOVEAWAY = (g_aszDHStateNames[5] = "sMOVEAWAY");
				}
				break;
			}
		}
		break;

		case 12:
		{
			switch (eMsg)
			{
				case 1:
				{
					PlaySound("Sound\\Characters\\GenericTerrorist\\coughing.wav", 1500.0f, 1);
					if (m_n3dec == 4)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchCough, 0, 0);
					}
					else
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandCough, 0, 0);
					}
				}
				break;

				case 2:
				{
					if (m_n3dec == 4)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszCrouchI[GetRandom(0, DH_AI_MODEL8->m_nCrouchICount - 1)], 1, 0);
					}
					else
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
					}
					m_n3c48 = m_n3c50;
					m_n3c50 = 0;
				}
				break;

				case 3:
				{
					if (m_pAnimator->IsDone(0, 0)) return 4;
				}
				break;

				case 7:
				{
					static DHAISchedule* sCOUGH_Schedule = (g_apDHSchedules[12] = &s_CoughSchedule);
					static const char* sCOUGH = (g_aszDHStateNames[12] = "sCOUGH");
				}
				break;
			}
		}
		break;

		default:
			State_Die(eMsg, nParam);
			break;
	}

	switch (eMsg)
	{
		case 1:
		{
			m_n3c34 = 0;
			if (m_pSchedule)
			{
				DH_SET_TASK(m_pSchedule->m_pEntries);
			}

			while (HandleTask(1, m_pTask->m_nParam) == 4)
			{
				HandleTask(2, 0);
				m_n3c34++;
				if (m_n3c34 >= m_pSchedule->m_nEntries)
				{
					DH_SET_TASK(LTNULL);
					return 4;
				}

				DH_SET_TASK(&m_pSchedule->m_pEntries[m_n3c34]);
			}
		}
		break;

		case 2:
		{
			HandleTask(2, 0);
		}
		break;

		case 3:
		{
			int eRet = HandleTask(3, 0);
			if (m_dw3e84)
			{
				m_dw3e84 = 0;
				eRet = 4;
			}

			while (eRet == 4)
			{
				HandleTask(2, 0);
				m_n3c34++;
				if (m_pSchedule && m_n3c34 >= m_pSchedule->m_nEntries)
				{
					DH_SET_TASK(LTNULL);
					return 4;
				}

				if (m_pSchedule)
				{
					DH_SET_TASK(&m_pSchedule->m_pEntries[m_n3c34]);
				}

				eRet = HandleTask(1, m_pTask->m_nParam);
			}
		}
		break;
	}

	return 5;
}


// Slot 25: the first update. A fresh AI (not a savegame restore) clears its
// state, takes a random idle skeleton, finds the floor and its node, and
// starts in m_dw124's state with m_dw128's mode (4 and 10 when scripted);
// then it registers with the AI manager as a sound source and takes a name
// "CAI<n>" if it has none.
LTFLOAT DH_ObjectYaw(HOBJECT hObj);


void CharacterAI::FirstUpdate()
{
	if (m_dw134) return;

	if (!s_bDHRestoring)
	{
		m_f416c = 0.0f;
		m_v4170.Init();
		m_dw3c04 = 0;
		m_dw4168 = 0;
		m_n4160 = 0;
		m_f4164 = 0.0f;
		m_f4144 = 0.0f;
		m_f4148 = 0.0f;
		m_f414c = 0.0f;
		m_f4150 = 0.0f;
		m_f4158 = 0.0f;
		m_f4154 = 0.0f;
		m_f415c = GetRandom(0.0f, 5.0f);
		m_n3c50 = 0;
		m_h3a4c = LTNULL;
		m_v3c84.Init();
		m_vCoverPos.Init();
		m_fCoverRadius = 0.0f;
		m_Flinch.Init(m_hObject, m_pAnimator, s_bDHRestoring);
		m_Dodge.Init(m_hObject, s_bDHRestoring);
		m_n3a70 = -1;
		m_bDead = LTFALSE;
		m_fDimsY = 49.0f;
		m_f3bdc = 0.0f;
		m_szWalkAnim[0] = 0;
		m_bWalkAnim = 0;
		m_szRunAnim[0] = 0;
		m_bRunAnim = 0;
		m_dwState3c00 = 0x200;

		DeleteFileA("c:\\schedule_task.txt");
		DeleteFileA("c:\\schedule.txt");
		DeleteFileA("c:\\excel_paths.txt");
		s_nDHAIs++;

		m_Path.Clear();

		// Retail's loop writes [-1] to [18] of both four float arrays, inside the pads the header declares
		// around them. The same stores go through the object's bytes, because GCC may assume the indexed form stops at [3].
		{
			LTFLOAT* pTime = (LTFLOAT*)((uint8*)m_afSenseTime - sizeof(LTFLOAT));
			LTFLOAT* pRate = (LTFLOAT*)((uint8*)m_afSenseRate - sizeof(LTFLOAT));
			for (int i = 0; i < 20; i++)
			{
				pTime[i] = 0.0f;
				pRate[i] = 0.2f;
			}
		}

		m_v3e64.Init(99999997952.0f, 99999997952.0f, 99999997952.0f);
		m_dw3e8c = 0;
		m_dw3dfc = 0;
		m_nClaimed = 0;
		m_dw3e88 = 0;
		m_dw3e84 = 0;
		m_dwSenseOn = 0;
		m_dwSenseOff = 0;
		m_vLastSeen.Init();
		m_v3c6c.Init();
		m_hSaySound = LTNULL;
		m_fFOVScale = 1.0f;
		m_fHealth = 1.0f;
		m_f12c = 1.0f;
		SetAttribByHealth(1.0f);
		m_fHealth = 1.0f;
		m_f12c = 1.0f;
		m_dw3e90 = 0;
		m_f3e94 = 0.0f;
		m_n3e98 = 0;
		m_f3c1c = 0.0f;
		m_n3c34 = 0;
		m_eState = 0;
		m_eLastState = 0;
		m_n3c60 = 0;
		m_n3c5c = 0;
		m_pTask = LTNULL;
		m_pSchedule = LTNULL;
		m_pRegion = LTNULL;
		m_f3c98 = 0.0f;
		m_dwFlags = 0;
		m_dwSenses = 0;
		m_dw3dd8 = 0;
		m_n3ddc = 0;
		m_n3c48 = 0;
		m_n3c54 = 0;
		m_n3c4c = 0;
		m_fDestYaw = m_fYaw = DH_ObjectYaw(m_hObject);
		m_dw3e3c = 0;
		m_dw3e38 = 0;
		m_fYawSpeed = 0.0f;
		m_n3dec = 0;
		m_dw3dc0 = 0;
		m_fTime = 0.0f;
		m_fFrameTime = 0.0f;
		m_f3e40 = 0.0f;
		m_dw3dc4 = 0;
		m_dw3df4 = 1;
		m_dw3df8 = 0;
		m_dw3dc8 = 0;
		m_n3c58 = 0;
		g_pLTServer->GetObjectPos(m_hObject, &m_vPos);
		m_n3e80 = -1;
		m_n4180 = 0;
		m_dw13c = 0;
	}

	m_pAnimator->Init(this);
	m_pMemory->Init(m_hObject);

	if (!s_bDHRestoring)
	{
		m_pAnimator->m_dw90 = 0;
		m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
		m_dwState3c00 &= ~0x40;
		DH_FindFloor(&m_vPos);
		m_dwState3c00 |= 0x40;
		m_f3be0 = m_f3be4 = m_vPos.y;
		m_v4184 = m_vPos;
		m_n4190 = 0;
		m_n4194 = 3;
		m_n3bd8 = g_pDHAINodeMgr->FindNearestNode(&m_vPos);
		g_pLTServer->SetObjectPos(m_hObject, &m_vPos);
		m_dwState3c00 |= 0x200;
		m_pRegion = LTNULL;
	}

	CreateSpecialFX(LTFALSE);

	uint32 dwModel = s_bDHRestoring ? 0 : (DH_AI_MODEL4->m_nId << 24);
	g_pLTServer->SetObjectUserFlags(m_hObject, g_pLTServer->GetObjectUserFlags(m_hObject) | dwModel | 0xa0002);

	if (!s_bDHRestoring)
	{
		g_pLTServer->Physics()->SetObjectMass(m_hObject, 10.0f);
		g_pLTServer->Physics()->SetForceIgnoreLimit(m_hObject, 10.0f);
		g_pLTServer->Physics()->SetFrictionCoefficient(m_hObject, 5.0f);
		g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
		m_n3c38 = 0;
		m_eState = 0;
		if (m_bScripted)
		{
			m_dw124 = 4;
			m_dw128 = 10;
		}

		SetMode(m_dw128);
		StateChanged(m_dw124, 4);
	}

	if (s_bDHRestoring)
	{
		g_pLTServer->SetNextUpdate(m_hObject, 0.0001f);
	}

	if (!s_bDHRestoring)
	{
		m_Cover.m_n0 = m_n3c08 = g_pDHAIMgr->AddSource(this);
		DHAISoundSource* pSource = g_pDHAIMgr->GetSource(m_n3c08);
		pSource->Init(m_hObject, m_n3c08, &m_vPos, 0);
		pSource->m_dw44 = 0;
		g_DHAIGroups.Clear(m_n3c08);
		if (!m_szName[0])
		{
			sprintf(m_szName, "CAI%d", m_n3c08);
		}
	}
	else
	{
		m_n3c08 = -1;
	}

	m_dw134 = 1;
}

void CharacterAI::DH_SetAnimDirty()
{
	m_dw3e84 = 1;
}

// ----------------------------------------------------------------------- //
// Animation, pose, speech.

LTBOOL CharacterAI::SetAnimation(char* szAnim, LTBOOL bLoop, LTFLOAT fRate, LTBOOL bSetDims, int nStartPercent)
{
	uint32 dwSaved94 = m_pAnimator->m_dw94;
	uint32 dwSaved90 = m_pAnimator->m_dw90;
	m_pAnimator->m_dw90 = bSetDims;
	m_pAnimator->m_dw94 = 1;
	m_pAnimator->SetAnim("base", 1);

	m_pAnimator->m_fRate = fRate;
	LTBOOL bRet = m_pAnimator->SetAnim(szAnim, 1);
	m_pAnimator->SetLooping(0, bLoop);

	if (nStartPercent)
	{
		m_pAnimator->SetAnimTime(0, nStartPercent * 0.01f);
	}

	m_pAnimator->SetTime(m_fTime, 0.0f);
	m_pAnimator->m_dw94 = dwSaved94;
	m_pAnimator->m_dw90 = dwSaved90;
	return bRet;
}

// A wait time by id: fixed seconds, a random span, or forever.
LTFLOAT DH_GetWaitTime(int nId)
{
	switch (nId)
	{
		case 1:		return 1.0f;
		case 2:		return 2.0f;
		case 3:		return 3.0f;
		case 4:		return 4.0f;
		case 5:		return 5.0f;
		case 6:		return GetRandom(0.0f, 1.0f);
		case 7:		return GetRandom(0.0f, 2.0f);
		case 8:		return GetRandom(0.0f, 3.0f);
		case 9:		return GetRandom(0.0f, 4.0f);
		case 10:	return GetRandom(0.0f, 5.0f);
		case 11:	return GetRandom(1.0f, 2.0f);
		case 12:	return GetRandom(1.0f, 3.0f);
		case 13:	return GetRandom(1.0f, 4.0f);
		case 14:	return GetRandom(1.0f, 5.0f);
		case 15:	return GetRandom(2.0f, 3.0f);
		case 16:	return GetRandom(2.0f, 4.0f);
		case 17:	return GetRandom(2.0f, 5.0f);
		case 18:	return GetRandom(3.0f, 4.0f);
		case 19:	return GetRandom(3.0f, 5.0f);
		case 20:	return GetRandom(4.0f, 5.0f);
		case 21:	return 1.0e11f;
	}

	return 0.0f;
}

void CharacterAI::SetMoveTarget(int nTarget, int nParam)
{
	m_dw3dc8 = nTarget;
	m_dw3dcc = 0;
	m_dw3dd0 = nParam;
	m_f3dd4 = m_fTime;

	if (m_dw3df8)
	{
		m_dw3dc8 = 0;
	}
}

// Stands (0), crouches (4) or whatever ePose names; crouching swaps the
// model's tracker. Answers TRUE when nothing had to change.
LTBOOL CharacterAI::SetPose(int ePose)
{
	m_f3bdc = m_fTime;

	if (ePose == 11)
	{
		if ((m_dwFlags & 1) || ShouldCrouch())
		{
			ePose = 4;
		}
	}

	if (m_n3dec == ePose) return LTTRUE;

	m_n3df0 = m_n3dec;
	m_n3dec = ePose;

	if (ePose == 4)
	{
		m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandCrouch, 0, 0);
	}
	else if (m_n3df0 == 4)
	{
		m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchStand, 0, 0);
	}
	else
	{
		return LTTRUE;
	}

	m_pAnimator->SetTime(m_fTime, m_fFrameTime);
	m_f3bf8 = m_fTime;
	return LTFALSE;
}

LTBOOL CharacterAI::IsPoseDone()
{
	if (m_fTime - m_f3bdc > 1.5f) return LTTRUE;

	return !!m_pAnimator->IsDone(0, 0);
}

LTBOOL CharacterAI::IsAnimDone(DH_ANIMARG nTracker)
{
	return m_pAnimator->IsDone(0, nTracker);
}

void CharacterAI::SendStateMessages(int n3c38, int nParam)
{
	int nOld = m_n3c38;
	m_n3c38 = n3c38;
	HandleTask(1, nParam);
	HandleTask(3, nParam);
	HandleTask(2, nParam);
	m_n3c38 = nOld;
}

// Slot 46: the current schedule task (m_n3c38) by message (1 starts it with
// its parameter, 3 updates it). Answers 4 when the task is done, else 5.
// Tasks 17, 32 and 34 run on into the next case, as retail's do, so that
// task 17's update is tWAIT_COMPLETE's. Task 34 looks for a tLABEL (0x20)
// entry, but tests the current entry's task, which is never 0x20, so it
// only ever clears its count, as retail.
int CharacterAI::HandleTask(int eMsg, int nParam)
{
	switch (m_n3c38)
	{
		case 12:
			switch (eMsg)
			{
				case 1:
					SetCover(1, nParam);
					return 4;
			}
			break;

		case 33:
			switch (eMsg)
			{
				case 1:
					SetCover(0xc, nParam);
					return 4;
			}
			break;

		case 13:
			switch (eMsg)
			{
				case 1:
					SetCover(2, nParam);
					return 4;
			}
			break;

		case 28:
			switch (eMsg)
			{
				case 1:
					SetCover(0, nParam);
					return 4;
			}
			break;

		case 14:
			switch (eMsg)
			{
				case 1:
					Face(nParam);
					break;
			}
			return 4;

		case 16:
			switch (eMsg)
			{
				case 1:
					SetMoveObject(nParam);
					return 4;
			}
			break;

		case 18:
			switch (eMsg)
			{
				case 1:
					m_pAnimator->SetAnim(DH_GetScriptAnim(nParam), 1);
					return 4;
			}
			break;

		case 31:
			switch (eMsg)
			{
				case 1:
					return SetPose(nParam) ? 4 : 5;

				case 3:
					return IsPoseDone() ? 4 : 5;
			}
			break;

		case 21:
			switch (eMsg)
			{
				case 1:
					m_dw3dd8 = nParam;
					return 4;
			}
			break;

		case 17:
			switch (eMsg)
			{
				case 1:
					switch (nParam)
					{
						case 1:
							g_pLTServer->GetObjectPos(m_hObject, &m_v3c6c);
							break;

						case 2:
							g_pDHAIMgr->m_aSources[0].GetPosOf(m_pMemory->GetTarget(), &m_v3c6c);
							break;
					}
					return 4;
			}

		case 32:
			switch (eMsg)
			{
				case 1:
					return 4;
			}

		case 34:
			switch (eMsg)
			{
				case 1:
				{
					DHAIScheduleEntry* pTask = &m_pSchedule->m_pEntries[m_n3c34];
					LTBOOL bFound = LTFALSE;
					for (int i = 0; i < m_pSchedule->m_nEntries; i++)
					{
						if (pTask->m_eTask == 0x20 && pTask->m_nParam == m_pSchedule->m_pEntries[i].m_nParam)
						{
							m_dw4168++;
							m_n3c34 = i;
							if ((int)m_dw4168 <= (uint16)pTask->m_nParam) bFound = LTTRUE;
							break;
						}
					}
					if (!bFound) m_dw4168 = 0;
					return 4;
				}
			}

		case 6:
			switch (eMsg)
			{
				case 1:
					m_n3de4 = nParam;
					break;

				case 3:
					switch (m_n3de4)
					{
						case 1:
							{
							LTFLOAT fDiff = (LTFLOAT)fabs(m_fYaw - m_fDestYaw);
							if (fDiff < 0.01f) return 4;
						}
							break;

						case 2:
							if (!m_dw3e38) return 4;
							break;

						case 3:
							return 4;

						case 4:
							return 4;

						case 5:
							if (!m_dw3dc8) return 4;
							break;
					}
					break;
			}
			break;

		case 26:
			switch (eMsg)
			{
				case 1:
					m_dw3de8 = nParam;
					return 5;

				case 3:
					if (CheckAllSenses(m_dw3de8)) return 4;
					break;
			}
			break;

		case 27:
			switch (eMsg)
			{
				case 1:
					m_dw3de8 = nParam;
					break;

				case 3:
					if (CheckSense(m_dw3de8)) return 4;
					break;
			}
			break;

		case 3:
			switch (eMsg)
			{
				case 1:
					m_f3de0 = (LTFLOAT)(uint32)nParam * 0.001f + m_fTime;
					break;

				case 3:
					if (m_fTime >= m_f3de0) return 4;
					break;
			}
			break;

		case 4:
			switch (eMsg)
			{
				case 1:
					m_f3de0 = DH_GetWaitTime(nParam) + m_fTime;
					m_n3c38 = 3;
					break;
			}
			break;

		case 19:
			switch (eMsg)
			{
				case 1:
					m_n3c48 = nParam;
					return 4;
			}
			break;

		case 20:
			switch (eMsg)
			{
				case 1:
					SetMode(nParam);
					return 4;
			}
			break;

		case 22:
			switch (eMsg)
			{
				case 1:
					g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) & ~nParam);
					return 4;
			}
			break;

		case 23:
			switch (eMsg)
			{
				case 1:
					g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) | nParam);
					return 4;
			}
			break;

		case 24:
			switch (eMsg)
			{
				case 1:
					m_dwFlags |= nParam;
					return 4;
			}
			break;

		case 25:
			switch (eMsg)
			{
				case 1:
					m_dwFlags &= ~nParam;
					return 4;
			}
			break;

		case 0:
			return 4;

		case 1:
		case 2:
		case 5:
		case 7:
		case 8:
		case 9:
		case 10:
		case 11:
		case 15:
		case 29:
		case 30:
			return 5;
	}

	return 5;
}

void CharacterAI::Say(int nSound)
{
	KillDlgSnd();
	m_n3ddc = nSound;
	m_hSaySound = PlayDialogSound(GetDialogSound(nSound), 3);
}

void CharacterAI::SaySound(char* szSound)
{
	KillDlgSnd();

	if (!szSound)
	{
		m_n3ddc = 0;
		m_hSaySound = LTNULL;
	}
	else
	{
		m_hSaySound = PlayDialogSound(szSound, 3);
		m_n3ddc = 1;
	}
}

void CharacterAI::StopSaying()
{
	KillDlgSnd();
}

void CharacterAI::SayString(HSTRING hString)
{
	SaySound(g_pLTServer->GetStringData(hString));
}

// ----------------------------------------------------------------------- //
// Death.

inline void DHDeathAnim::Set(int nType, char* szAnim, LTVector* pvA, LTVector* pvB, LTVector* pvC)
{
	m_nType = nType;
	strcpy(m_szAnim, szAnim);
	m_vA = *pvA;
	m_vB = *pvB;
	m_vC = *pvC;
}

// The death animations: kind, animation, the direction it falls and two
// bounds, which DHDeathAnims::Choose tests. 23 of the 25
// entries are filled; Choose starts from 18 of each count.
DHDeathAnims::DHDeathAnims()
{
	m_ndac = 0x12;
	m_ndb0 = 0x12;
	m_ndb4 = 0;

	m_aAnims[0].Set(0x23, "Death1_Gut_Shot", &LTVector(0.0f, 0.0f, 1.0f), &LTVector(-30.0f, 0.0f, -45.0f), &LTVector(30.0f, 0.0f, 45.0f));
	m_aAnims[1].Set(0x20, "Death1_Fall_Forward", &LTVector(0.0f, 0.0f, 1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[2].Set(0x20, "Death1_Fall_Backward", &LTVector(0.0f, 0.0f, -1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[3].Set(0x20, "Death1_Fall_Right", &LTVector(1.0f, 0.0f, 0.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[4].Set(0x20, "Death1_Fall_Left", &LTVector(-1.0f, 0.0f, 0.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[5].Set(0x20, "Death1_Gut_Shot", &LTVector(0.0f, 0.0f, 1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[6].Set(0x20, "Die_B", &LTVector(0.0f, 0.0f, -1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[7].Set(0x20, "Die_F", &LTVector(0.0f, 0.0f, 1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[8].Set(0x28, "Die_Head_B", &LTVector(0.0f, 0.0f, -1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[9].Set(0x28, "Die_Head_F", &LTVector(0.0f, 0.0f, 1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[10].Set(0x10, "Die_Crch_F", &LTVector(0.0f, 0.0f, 1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[11].Set(0x10, "Die_Crch_B", &LTVector(0.0f, 0.0f, -1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[12].Set(0x10, "Die_Crch_R", &LTVector(1.0f, 0.0f, 0.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[13].Set(0x10, "Die_Crch_L", &LTVector(-1.0f, 0.0f, 0.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[14].Set(0x18, "Die_Crch_Head_F", &LTVector(0.0f, 0.0f, 1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[15].Set(0x18, "Die_Crch_Head_B", &LTVector(0.0f, 0.0f, -1.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[16].Set(0x18, "Die_Crch_Head_R", &LTVector(1.0f, 0.0f, 0.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[17].Set(0x18, "Die_Crch_Head_L", &LTVector(-1.0f, 0.0f, 0.0f), &LTVector(-20.0f, 0.0f, 0.0f), &LTVector(20.0f, 0.0f, 90.0f));
	m_aAnims[18].Set(0x18, "Climb1_Die_Hit", &LTVector(-1.0f, 0.0f, 0.0f), &LTVector(-5.0f, 0.0f, 0.0f), &LTVector(5.0f, 0.0f, 5.0f));
	m_aAnims[19].Set(0, "Fall_Into_Vent", &LTVector(-1.0f, 0.0f, 0.0f), &LTVector(-5.0f, 0.0f, 0.0f), &LTVector(5.0f, 0.0f, 5.0f));
	m_aAnims[20].Set(0, "Terrorist_Fall_Railing_Forward_A", &LTVector(-1.0f, 0.0f, 0.0f), &LTVector(-5.0f, 0.0f, 0.0f), &LTVector(5.0f, 0.0f, 5.0f));
	m_aAnims[21].Set(0, "Terrorist_Fall_Railing_Back_A", &LTVector(-1.0f, 0.0f, 0.0f), &LTVector(-5.0f, 0.0f, 0.0f), &LTVector(5.0f, 0.0f, 5.0f));
	m_aAnims[22].Set(0, "Die_Stair_First", &LTVector(-1.0f, 0.0f, 0.0f), &LTVector(-5.0f, 0.0f, 0.0f), &LTVector(5.0f, 0.0f, 5.0f));
}


bool DH_MoveFilterFn(HOBJECT hObj, void* pUserData);	// characterai2_dh.cpp

// The order Choose tries the 18 ordinary entries in: three shuffles, one picked at random
static int s_aDHDeathOrder[3][18] =
{
	{ 5, 17, 16, 4, 10, 12, 0, 2, 11, 7, 15, 8, 3, 9, 6, 14, 1, 13 },
	{ 12, 6, 9, 2, 11, 17, 14, 10, 15, 3, 4, 8, 16, 5, 7, 13, 0, 1 },
	{ 9, 2, 14, 13, 4, 6, 15, 12, 1, 0, 17, 8, 7, 5, 11, 10, 3, 16 },
};

// Picks a death animation for an AI and returns its name. Sets m_nChosen to
// what kind of death it is (2 climbing, 3 and 4 a fall over a drop ahead or
// behind, 5 down a stair) and, for those, where it lands and which way.
static inline LTVector DH_Vec3(LTFLOAT x, LTFLOAT y, LTFLOAT z) { return LTVector(x, y, z); }
char* DHDeathAnims::Choose(HOBJECT hObj, int nNode, uint32 dwHitNode, uint32 dwClimbing, int nGoal,
	int nSide, uint32 dwMove, int ePose, uint32 dwRunning, uint32 dwRailing)
{
	int nAnim = -1;
	m_nChosen = 0;

	if (dwClimbing)
	{
		nAnim = m_ndb0;
		m_nChosen = 2;

		LTVector vPos;
		g_pLTServer->GetObjectPos(hObj, &vPos);

		IntersectQuery IQuery;
		IntersectInfo IInfo;
		IQuery.m_From = vPos;
		IQuery.m_Flags = 7;
		IQuery.m_FilterFn = DH_MoveFilterFn;
		IQuery.m_To = IQuery.m_From + DH_Vec3(0.0f, -10000.0f, 0.0f);

		m_vChosenA = vPos;
		if (g_pLTServer->IntersectSegment(&IQuery, &IInfo))
		{
			m_vChosenA = IInfo.m_Point;
		}
	}

	if (dwRailing)
	{
		if (ePose == 4)
		{
			nAnim = 11;
		}
		else
		{
			nAnim = 8;
		}
	}

	if (nAnim == -1)
	{
		DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(nNode);
		if (pVolume && (pVolume->m_dwFlags & 4))
		{
			m_nChosen = 5;
			nAnim = 0x16;
		}
		else
		{
			LTVector vPos;
			g_pLTServer->GetObjectPos(hObj, &vPos);
			LTRotation rRot;
			g_pLTServer->GetObjectRotation(hObj, &rRot);
			LTVector vU, vR, vF;
			g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

			uint32 dwCrouch;
			if (ePose == 4)
			{
				dwCrouch = 0x10;
			}
			else
			{
				IntersectQuery IQuery;
				IntersectInfo IInfo;
				IQuery.m_Flags = 7;
				IQuery.m_FilterFn = DH_MoveFilterFn;

				IQuery.m_From = LTVector(vPos.x, vPos.y + 50.0f, vPos.z);
				IQuery.m_To = IQuery.m_From + vF * 50.0f;
				if (!g_pLTServer->IntersectSegment(&IQuery, &IInfo))
				{
					IQuery.m_From = IQuery.m_To;
					LTVector vDown;
					vDown = LTVector(IQuery.m_To.x, IQuery.m_To.y - 100000.0f, IQuery.m_To.z);
					IQuery.m_To = vDown;
					IInfo.m_Point = vDown;
					g_pLTServer->IntersectSegment(&IQuery, &IInfo);
					if (IQuery.m_From.y - IInfo.m_Point.y > 150.0f)
					{
						m_nChosen = 3;
						m_vChosenA = IInfo.m_Point;
						m_vChosenB = vF;
						nAnim = 0x14;
						m_vChosenB.y = -1.0f;
						m_vChosenB.Normalize();
						m_vChosenB *= 50.0f;
						return m_aAnims[nAnim].m_szAnim;
					}
				}

				IQuery.m_From = LTVector(vPos.x, vPos.y + 50.0f, vPos.z);
				IQuery.m_To = IQuery.m_From - vF * 50.0f;
				if (!g_pLTServer->IntersectSegment(&IQuery, &IInfo))
				{
					IQuery.m_From = IQuery.m_To;
					LTVector vDown;
					vDown = DH_Vec3(IQuery.m_To.x, IQuery.m_To.y - 100000.0f, IQuery.m_To.z);
					IQuery.m_To = vDown;
					IInfo.m_Point = vDown;
					g_pLTServer->IntersectSegment(&IQuery, &IInfo);
					if (IQuery.m_From.y - IInfo.m_Point.y > 150.0f)
					{
						m_vChosenA = IInfo.m_Point;
						m_nChosen = 4;
						nAnim = 0x15;
						m_vChosenB = -vF;
						m_vChosenB.y = -0.7f;
						m_vChosenB.Normalize();
						m_vChosenB *= 70.0f;
						return m_aAnims[nAnim].m_szAnim;
					}
				}

				dwCrouch = 0;
			}

			uint32 dwFlags = (dwHitNode ? 8 : 0) | (dwClimbing ? 4 : 0) | (ePose != 4 ? 0x20 : 0) | dwCrouch;

			int nOrder = GetRandom(0, 2);
			int nStart = GetRandom(0, m_ndac - 1);

			DHAIList* pList = LTNULL;
			DHAIRegion* pRegion = g_pDHAINodeMgr->FindRegion(nNode, &vPos);
			if (pRegion)
			{
				pList = pRegion->GetCurList();
			}

			for (;;)
			{
				for (int i = 0; i < m_ndac - 1; i++)
				{
					int nTry = s_aDHDeathOrder[nOrder][(i + nStart) % m_ndac];
					DHDeathAnim* pAnim = &m_aAnims[nTry];
					if ((pAnim->m_nType & dwFlags) != dwFlags) continue;

					LTVector vDir; vDir = pAnim->m_vA;
					LTVector vNear1; vNear1 = vPos + vF * vDir.z * pAnim->m_vB.z + vR * vDir.x * pAnim->m_vB.z;
					LTVector vFar1 = vPos + vF * vDir.z * pAnim->m_vC.z + vR * vDir.x * pAnim->m_vC.z;
					LTVector vNear2 = vPos + vF * vDir.x * pAnim->m_vB.x + vR * vDir.z * pAnim->m_vB.x;
					LTVector vFar2 = vPos + vF * vDir.x * pAnim->m_vC.x + vR * vDir.z * pAnim->m_vC.x;

					bool bClear = true;
					LTVector vHit;
					if (pList)
					{
						if (pList->Intersect(&vNear1, &vFar1, &vHit) || pList->Intersect(&vNear2, &vFar2, &vHit))
						{
							bClear = false;
						}
					}

					if (g_pDHAINodeMgr->IsClear(&vNear1, &vFar1) && g_pDHAINodeMgr->IsClear(&vNear2, &vFar2) && bClear)
					{
						nAnim = nTry;
						break;
					}
				}

				if (nAnim != -1) break;

				if (!(dwFlags & 8))
				{
					nAnim = m_ndb4;
					break;
				}

				dwFlags &= ~8;
			}
		}
	}

	return m_aAnims[nAnim].m_szAnim;
}

DHDeathAnims g_DHDeathAnims;

void CharacterAI::Kill(char* szSkeleton, bool bSilent)
{
	if (_stricmp(szSkeleton, "none"))
	{
		m_pAnimator->SetSkeleton(szSkeleton, 0, 0);
		m_pAnimator->SetTime(m_fTime, 0.0f);
	}

	m_hKiller = LTNULL;
	SendTracerFX(LTNULL, 0);
	Say(0);
	DH_Release(!bSilent, true);

	if (!bSilent)
	{
		DropWeapons();
	}

	SetMode(6);
	m_f3c1c = g_pLTServer->GetTime();
	m_dwState3c00 |= 8;
	m_dw4118 = 0;
}

void CharacterAI::DH_Release(bool bDied, bool bSilent)
{
	if (bDied && !bSilent)
	{
		SendAutoEvent("Die");
	}

	if (m_dw3bfc == 1 || m_dw3bfc == 2)
	{
		g_pDHAINodeMgr->Release(&m_Cover.m_Point);
		m_dw3bfc = 0;
	}

	DH_StateExit();
	m_dw3dfc = 0;

	if (bDied)
	{
		bool bLeft = false;
		DHAIRegion* pRegion = g_pDHAINodeMgr->FindRegion(m_n3bd8, &m_vPos);
		if (pRegion)
		{
			pRegion->Leave(&m_vPos);
			bLeft = true;
		}

		if (m_pRegion && m_pRegion != pRegion)
		{
			m_pRegion->Leave(&m_vPos);
			bLeft = true;
		}

		if (bLeft)
		{
			m_dwState3c00 |= 0x400000;
		}
	}

	DH_DropWeapons();
	m_bDead = LTTRUE;
	g_pDHAIMgr->AIDied(this, m_hKiller, bDied, bSilent);
	m_n3c08 = -1;
	m_dwState3c00 &= ~0x2000000;
}

// sDIE's schedule: wait for good
static DHAIScheduleEntry s_aDieTasks[] = { { 3, 100000 } };
static DHAISchedule s_DieSchedule = { s_aDieTasks, 1 };

// The death state: picks a death animation and lets go of everything.
int CharacterAI::State_Die(int eMsg, int nParam)
{
	if (m_eState == 3)
	{
		switch (eMsg)
		{
			case 1:
			{
				g_pLTServer->GetObjectPos(m_hObject, &m_vDeathPos);
				SendTracerFX(LTNULL, 0);

				if (m_dw3c04 & 2)
				{
					m_dw4118 = 0;
				}
				else
				{
					m_bAnimUpdate = LTTRUE;
					m_pAnimator->m_dw94 = 1;

					char* szAnim = g_DHDeathAnims.Choose(m_hObject, m_n3bd8, m_dw3e88, m_dw3df8,
						m_n3c18, m_n3c14, m_dw3e38, m_n3dec, m_dwState3c00 & 0x80, m_dw3c04 & 0x40);

					m_dw4118 = g_DHDeathAnims.m_nChosen;
					m_v411c = g_DHDeathAnims.m_vChosenA;
					m_v4134 = g_DHDeathAnims.m_vChosenB;
					m_dw4140 = 0;
					m_pAnimator->SetAnim(szAnim, 0);
				}

				Say(0);
				g_DHAIGroups.Died(m_n3c08, m_dw3df8);
				DH_Release(true, false);
				DropWeapons();
				SetMode(6);
				m_f3c1c = g_pLTServer->GetTime();
			}
			break;

			case 7:
			{
				static DHAISchedule* sDIE_Schedule = (g_apDHSchedules[3] = &s_DieSchedule);
				static const char* sDIE = (g_aszDHStateNames[3] = "sDIE");
			}
			break;
		}
	}

	return 5;
}

// The dead AI's update: the falls Choose set up (m_dw4118: 2 off a ladder, 5
// down a stair, 3 and 4 over a railing ahead or behind) play out to their
// landing; then, unless the body is to stay (m_dwState3c00 0x8), it fades
// once its time is up and is removed.
extern LTFLOAT g_fDHAITime;

void CharacterAI::DH_DeadUpdate()
{
	UpdateTime();
	UpdateHead();
	UpdateAnimator();
	UpdateYaw();
	UpdateShooting();

	if (m_dwState3c00 & 1)
	{
		DH_FindFloor(&m_vPos);
		g_pLTServer->SetObjectPos(m_hObject, &m_vPos);
	}

	if (m_dw4118 == 2)
	{
		LTFLOAT fTime = g_pLTServer->GetTime();
		if (!m_dw4140 && fTime - m_f3c1c > 0.5)
		{
			uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
			g_pLTServer->SetObjectFlags(m_hObject, (dwFlags & ~0x2000) | 0x220000);
			m_dw4140 = 1;
		}

		if (fTime - m_f3c1c > 0.8 && m_dw4140 == 1)
		{
			SetAnimation("Climb1_Die_Fall", 1, g_fDHAITime, 0, 0);
			m_dw4140 = 2;
		}

		m_dwState3c00 &= ~0x40;

		LTVector vPos;
		g_pLTServer->GetObjectPos(m_hObject, &vPos);
		if (m_fDimsY + m_v411c.y > vPos.y && m_dw4140 == 2)
		{
			m_dw3df8 = 0;
			g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) & ~0x22000);
			SetAnimation("Climb1_Die_Land", 0, g_fDHAITime, 0, 0);
			SaySound("Sound\\BodyFalls\\Fallimpact.wav");
			m_dw4118 = 1;
			m_v411c.y = m_fDimsY + m_v411c.y;
			g_pLTServer->SetObjectPos(m_hObject, &m_v411c);
			m_v411c.y -= m_fDimsY;

			LTVector vVel(0.0f, 0.0f, 0.0f);
			g_pLTServer->Physics()->SetVelocity(m_hObject, &vVel);
			SetUpdateSoon2();
			return;
		}

		g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
		return;
	}

	if (m_dw4118 == 5)
	{
		LTFLOAT fTime = g_pLTServer->GetTime();
		if (!m_dw4140)
		{
			m_dw3c04 |= 4;
			DH_FollowPath(0x1e, 0);
			m_dwState3c00 |= 0x8000;
			SetCover(0xd, 3);

			LTVector vDir = m_Path.m_vEnd - m_vPos;
			vDir.y = 0.0f;
			vDir.Normalize();
			SetDestYaw(DH_VectorYaw(&vDir));
			m_dw4140 = 1;
		}

		DH_UpdateMoveTo(1);

		if (m_dw4140 == 1 && fTime - m_f3c1c > 0.2f)
		{
			uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
			g_pLTServer->SetObjectFlags(m_hObject, dwFlags & ~0x80);
			m_dw4140 = 2;
		}

		if (fTime - m_f3c1c > 0.9f && m_dw4140 == 2)
		{
			SetAnimation("Die_Stair_Fall_Cycle", 1, g_fDHAITime, 0, 0);
			m_dw4140 = 3;
		}

		if (!m_dw3e38)
		{
			m_dw3c04 &= ~4;
			SetAnimation("Die_Stair_Last", 0, g_fDHAITime, 0, 0);
			SaySound("Sound\\BodyFalls\\Fallimpact.wav");
			m_dw4118 = 1;
			m_v411c = m_vPos;
			m_v411c.y -= m_fDimsY;
			SetUpdateSoon2();
			return;
		}

		g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
		return;
	}

	if (m_dw4118 == 3 || m_dw4118 == 4)
	{
		LTFLOAT fCurTime = g_pLTServer->GetTime();
		LTFLOAT fTime = 1.4f;
		if (m_dw4118 != 3) fTime = 0.7f;

		if (!m_dw4140)
		{
			LTVector vPos;
			g_pLTServer->GetObjectPos(m_hObject, &vPos);
			vPos += m_v4134 * m_fFrameTime;
			g_pLTServer->SetObjectPos(m_hObject, &vPos);

			if (fCurTime - m_f3c1c > fTime)
			{
				uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
				g_pLTServer->SetObjectFlags(m_hObject, (dwFlags & ~0x2080) | 0x220000);
				m_dw4140 = 1;
			}
		}

		if (fCurTime - m_f3c1c > 2.0f && m_dw4118 == 3)
		{
			SetAnimation("Terrorist_Fall_Railing_Forward_B", 1, g_fDHAITime, 0, 0);
		}

		if (fCurTime - m_f3c1c > 1.0f && m_dw4118 == 4)
		{
			SetAnimation("Terrorist_Fall_Railing_Back_B", 1, g_fDHAITime, 0, 0);
		}

		m_dwState3c00 &= ~0x40;

		LTVector vPos;
		g_pLTServer->GetObjectPos(m_hObject, &vPos);
		if (m_v411c.y + 10.0f > vPos.y && fCurTime - m_f3c1c > 0.5)
		{
			uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
			g_pLTServer->SetObjectFlags(m_hObject, (dwFlags & ~0x220000) | 0x2000);
			vPos.y = m_fDimsY + m_v411c.y;

			LTVector vVel(0.0f, 0.0f, 0.0f);
			g_pLTServer->Physics()->SetVelocity(m_hObject, &vVel);
			g_pLTServer->SetObjectPos(m_hObject, &vPos);
			m_vPos = vPos;

			if (m_dw4118 == 3)
			{
				SetAnimation("Terrorist_Fall_Railing_Forward_C", 0, g_fDHAITime, 0, 0);
			}
			else if (m_dw4118 == 4)
			{
				SetAnimation("Terrorist_Fall_Railing_Back_C", 0, g_fDHAITime, 0, 0);
			}

			SaySound("Sound\\BodyFalls\\Fallimpact.wav");
			m_dw4118 = 1;
			SetUpdateSoon2();
			return;
		}

		g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
		return;
	}

	if (m_dw4118 == 1)
	{
		LTVector vPos;
		g_pLTServer->GetObjectPos(m_hObject, &vPos);
		vPos.y = m_v411c.y + m_fDimsY;
		g_pLTServer->SetObjectPos(m_hObject, &vPos);
		m_dw4118 = 0;
	}

	if (m_n3c60 == 6 && !(m_dwState3c00 & 8))
	{
		LTFLOAT fDelay = g_pCharacterSettings->m_fBodyTime / g_fDHAITime;
		if (m_dwState3c00 & 0x400000)
		{
			fDelay = 3.0f / g_fDHAITime;
		}

		m_fTime = g_pLTServer->GetTime();
		if (m_fTime - m_f3c1c > fDelay)
		{
			uint32 dwFlags2;
			g_pLTServer->Common()->GetObjectFlags(m_hObject, OFT_Flags2, dwFlags2);
			// Die Hard's 0x2000 is Jupiter's FLAG2_MIRRORVISIBLE, so the fade has a bit of its own
			if (!(dwFlags2 & FLAG2_LT2_5FADE))
			{
				dwFlags2 |= FLAG2_LT2_5FADE;
				g_pLTServer->Common()->SetObjectFlags(m_hObject, OFT_Flags2, dwFlags2);
			}

			LTFLOAT fTime = m_fTime - m_f3c1c - fDelay;
			if (fTime > 5.0f)
			{
				g_pLTServer->SetNextUpdate(m_hObject, 0.0f);
				Remove();
				return;
			}

			LTFLOAT r, g, b, a;
			g_pLTServer->GetObjectColor(m_hObject, &r, &g, &b, &a);
			a = 1.0f - fTime * 0.2f;
			if (a < 0.0f) a = 0.0f;
			if (a > 1.0f) a = 1.0f;
			g_pLTServer->SetObjectColor(m_hObject, r, g, b, a);
			g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
			return;
		}
	}

	SetUpdateSoon2();
}


// Empty in retail
void CharacterAI::PreUpdateAI()
{
}

// Empty in retail, and HostageAI inherits it
void CharacterAI::UpdateShooting()
{
}

