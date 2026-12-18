// Die Hard's hostage AI, a CharacterAI. Its states 13 to 24 and tasks from 35 live in tables
// of its own, and a hostage follows the player once it is activated or sees a target.

#include "characterai_dh.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

int GetRandom(int min, int max);
LTBOOL IsAI(HOBJECT hObject);


// The player, as CPlayerObj's unit keeps it
extern HOBJECT g_hDHPlayerObject;
// The player's movement direction
void DH_GetPlayerMoveDir(LTVector* pvDir);

const char* g_aszDHHostageTaskNames[100];
const char* g_aszDHHostageStateNames[100];
DHAISchedule* g_apDHHostageSchedules[100];

// Cleared at startup
static void* s_pDHHostageInit = (memset(g_apDHHostageSchedules, 0, sizeof(g_apDHHostageSchedules)),
	memset(g_aszDHHostageStateNames, 0, sizeof(g_aszDHHostageStateNames)));

class HostageAI : public CharacterAI
{
public:

	HostageAI() { m_nNumStates = 0x19; }
	virtual ~HostageAI();

	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	virtual void UpdateMoveAnim();
	virtual void FirstUpdate();
	virtual char* GetDialogSound(int nSound);
	virtual void OnPlayerTouch(void* pData, LTFLOAT fData);
	virtual const char* GetStateName(int eState);
	virtual const char* GetTaskName(int eTask);
	virtual DHAISchedule* GetSchedule(int eState);
	virtual int GetIdleState() { return 0x12; }
	virtual LTBOOL HandleSense(DHAISense* pSense);
	virtual void UpdateSenses(uint32* pdwSenses);
	virtual void PreUpdateAI();
	virtual int SetState(int eMsg, int nParam);
	virtual int HandleTask(int eMsg, int nParam);
	virtual LTBOOL IsAlertState(int eState);

	void DH_UpdateFollow();
	void DH_SetFollow(int bFollow);
};

DHAISchedule* HostageAI::GetSchedule(int eState)
{
	int i = eState - 13;
	if (i >= 0)
	{
		if (!g_apDHHostageSchedules[i])
		{
			SetState(7, 0);
		}

		return g_apDHHostageSchedules[i];
	}

	return CharacterAI::GetSchedule(eState);
}

const char* HostageAI::GetTaskName(int eTask)
{
	int i = eTask - 0x23;
	if (i >= 0)
	{
		return g_aszDHHostageTaskNames[i];
	}

	return CharacterAI::GetTaskName(eTask);
}

const char* HostageAI::GetStateName(int eState)
{
	int i = eState - 13;
	if (i >= 0)
	{
		if (!g_aszDHHostageStateNames[i])
		{
			int eOld = m_eState;
			m_eState = eState;
			SetState(7, 0);
			m_eState = eOld;
		}

		return g_aszDHHostageStateNames[i];
	}

	return CharacterAI::GetStateName(eState);
}

BEGIN_CLASS(HostageAI)
END_CLASS_DEFAULT_FLAGS(HostageAI, CharacterAI, LTNULL, LTNULL, CF_HIDDEN)

HostageAI::~HostageAI()
{
}

LTBOOL HostageAI::IsAlertState(int eState)
{
	if (eState >= 13 && eState < 25) return LTTRUE;
	return CharacterAI::IsAlertState(eState);
}

// Stops following when the target has been out of sight ten seconds.
void HostageAI::DH_UpdateFollow()
{
	if (m_pMemory->GetTarget())
	{
		DH_SetFollow(1);
	}

	if (m_fTime - m_f4164 > 10.0f)
	{
		DH_SetFollow(0);
	}
}

void HostageAI::DH_SetFollow(int bFollow)
{
	int bOld = m_n4160;
	m_n4160 = bFollow;
	if (bFollow == 1)
	{
		m_f4164 = m_fTime;
	}

	if (bFollow != bOld)
	{
		SetNextState(m_eState, 6);
	}
}

void HostageAI::UpdateSenses(uint32* pdwSenses)
{
	CharacterAI::UpdateSenses(pdwSenses);
}

void HostageAI::PreUpdateAI()
{
	DH_UpdateFollow();
	if (TestAndClearFlag(0x800))
	{
		DH_SetFollow(1);
		SetNextState(0x18, 6);
	}
}

void HostageAI::FirstUpdate()
{
	if (m_dw134) return;

	m_dw124 = 0x12;
	m_dw128 = 2;
	m_nTeam = 2;
	CharacterAI::FirstUpdate();

	uint32 dwFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
	g_pLTServer->SetObjectUserFlags(m_hObject, (dwFlags & ~0xf500) | 0x100a00);
}

char* HostageAI::GetDialogSound(int nSound)
{
	static char s_szSound[64];

	switch (nSound)
	{
		case 3:		return "Characters\\Sound\\greet1.wav";
		case 4:		return "Characters\\Sound\\whoareyou.wav";
		case 5:
			sprintf(s_szSound, "Characters\\Sound\\letsgo%d.wav", GetRandom(1, 5));
			return s_szSound;
		case 6:
			sprintf(s_szSound, "Characters\\Sound\\okugo%d.wav", GetRandom(1, 2));
			return s_szSound;
		case 7:		return "Characters\\Sound\\leavemealone.wav";
		case 8:		return "Characters\\Sound\\goahead.wav";
	}

	return CharacterAI::GetDialogSound(nSound);
}

// "ACTIVATE" sets an activatable hostage following (state 16 or 17).
void HostageAI::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (!m_bScripted && (g_pLTServer->GetObjectUserFlags(m_hObject) & 0x100000))
	{
		if (!_stricmp(szMsg, "ACTIVATE"))
		{
			if (m_n3c60 != 7)
			{
				SetNextState(0x11, 6);
			}
			else
			{
				SetNextState(0x10, 6);
			}
		}
	}

	CCharacter::TriggerMsg(hSender, szMsg);
}

// Touched by a moving player: step aside (state 20).
void HostageAI::OnPlayerTouch(void* pData, LTFLOAT fData)
{
	if ((HOBJECT)pData != g_hDHPlayerObject) return;
	if (m_eState == 0x14) return;

	m_pMemory->m_hLastTarget = g_hDHPlayerObject;
	if (!g_hDHPlayerObject) return;

	LTVector vDir;
	DH_GetPlayerMoveDir(&vDir);
	if (vDir.x * vDir.x + vDir.z * vDir.z + vDir.y * vDir.y != 0.0f)
	{
		SetNextState(0x14, 6);
	}
}

void HostageAI::UpdateMoveAnim()
{
	CharacterAI::UpdateMoveAnim();
}

void HostageAI::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	CharacterAI::Save(hWrite, dwSaveFlags);
}

void HostageAI::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	CharacterAI::Load(hRead, dwLoadFlags);
}

// A hostage starts following on a sense: the player within 1000 units (2), an
// AI it can see (3), or a sound it can see the source of (8). Sense 7 runs the
// same sight test and a 500 unit range test and then uses neither answer.
LTBOOL HostageAI::HandleSense(DHAISense* pSense)
{
	switch (pSense->m_eType)
	{
		case 8:
		{
			LTVector vTarget = pSense->m_vPos;
			LTVector vPos;
			g_pLTServer->GetObjectPos(m_hObject, &vPos);
			vPos.y += g_pPlayerButes->m_fPlayerHeadOffsetY;
			LTFLOAT fFOV = 0.5f;
			LTBOOL bBlocked = IsBlockedBy(&vPos, &vTarget, LTNULL);
			LTBOOL bInFOV = InFOV(LTNULL, &vTarget, &fFOV);
			if (!bBlocked && bInFOV) goto follow;
		}
		break;

		case 7:
		{
			LTVector vTarget = *(LTVector*)pSense->m_dw18;
			LTVector vPos;
			g_pLTServer->GetObjectPos(m_hObject, &vPos);
			vPos.y += g_pPlayerButes->m_fPlayerHeadOffsetY;
			LTFLOAT fFOV = 0.5f;
			IsBlockedBy(&vPos, &vTarget, LTNULL);
			InFOV(LTNULL, &vTarget, &fFOV);
			if (vTarget.DistSqr(m_vPos) < 250000.0f) break;
		}
		break;

		case 3:
		{
			if (!IsAI(pSense->m_hSource)) break;

			CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(pSense->m_hSource);
			LTVector vTarget;
			g_pLTServer->GetObjectPos(pAI->m_hObject, &vTarget);
			LTVector vPos;
			LTFLOAT fFOV = 0.5f;
			g_pLTServer->GetObjectPos(m_hObject, &vPos);
			LTBOOL bBlocked = IsBlockedBy(&vPos, &vTarget, LTNULL);
			LTBOOL bInFOV = InFOV(LTNULL, &vTarget, &fFOV);
			if (!bBlocked && bInFOV) goto follow;
		}
		break;

		case 2:
		{
			if (pSense->m_vPos.DistSqr(m_vPos) < 1000000.0f) goto follow;
		}
		break;

		follow:
			DH_SetFollow(1);
			break;
	}

	return CharacterAI::HandleSense(pSense);
}


LTFLOAT DH_YawTo(HOBJECT hFrom, HOBJECT hTo);
LTFLOAT DH_AngleDiff(LTFLOAT fA, LTFLOAT fB);
LTFLOAT DH_VectorYaw(LTVector* pvDir);
LTBOOL DH_InPlayerView(HOBJECT hObj);
LTBOOL DH_InPlayerView2(HOBJECT hObj, LTFLOAT fYaw);
extern LTVector g_vDHInvalidPos;	// The player's position
inline void DH_Nop() {}

// The states' schedules
static DHAIScheduleEntry s_aPauseTasks[] = { { 0x3, 2000 }, { 0x13, 0x13 } };
static DHAISchedule s_PauseSchedule = { s_aPauseTasks, 2 };	// State 0x15
static DHAIScheduleEntry s_aAvoidTasks[] = { { 0x15, 8 }, { 0x10, 0x11 }, { 0xc, 0xc }, { 0x6, 2 }, { 0xe, 0xd }, { 0x6, 1 } };
static DHAISchedule s_AvoidSchedule = { s_aAvoidTasks, 6 };	// State 0x14
static DHAIScheduleEntry s_aStartFollowTasks[] = { { 0x14, 7 }, { 0x15, 5 } };
static DHAISchedule s_StartFollowSchedule = { s_aStartFollowTasks, 2 };	// State 0x11
static DHAIScheduleEntry s_aFindPlayerTasks[] = { { 0x14, 7 }, { 0x10, 0x14 }, { 0xc, 3 }, { 0x6, 2 } };
static DHAISchedule s_FindPlayerSchedule = { s_aFindPlayerTasks, 4 };	// State 0x16
static DHAIScheduleEntry s_aGetInFaceTasks[] = { { 0x4, 0x15 } };
static DHAISchedule s_GetInFaceSchedule = { s_aGetInFaceTasks, 1 };	// State 0x17
static DHAIScheduleEntry s_aEndFollowTasks[] = { { 0x14, 2 }, { 0x15, 6 } };
static DHAISchedule s_EndFollowSchedule = { s_aEndFollowTasks, 2 };	// State 0x10
static DHAIScheduleEntry s_aFaceTasks[] = { { 0xe, 0xc }, { 0x6, 1 } };
static DHAISchedule s_FaceSchedule = { s_aFaceTasks, 2 };	// State 0xd
static DHAIScheduleEntry s_aWalkToLeaderTasks[] = { { 0x6, 2 } };
static DHAISchedule s_WalkToLeaderSchedule = { s_aWalkToLeaderTasks, 1 };	// State 0xe
static DHAIScheduleEntry s_aRunToLeaderTasks[] = { { 0x6, 2 } };
static DHAISchedule s_RunToLeaderSchedule = { s_aRunToLeaderTasks, 1 };	// State 0xf
static DHAIScheduleEntry s_aIdleFollowTasks[] = { { 0x3, 5000 } };
static DHAISchedule s_IdleFollowSchedule = { s_aIdleFollowTasks, 1 };	// State 0x13
static DHAIScheduleEntry s_aBurnMoveAwayTasks[] = { { 0x14, 2 }, { 0x1f, 0 }, { 0x10, 0x1d }, { 0xd, 3 }, { 0x6, 2 }, { 0xe, 0xb }, { 0x13, 0x12 } };
static DHAISchedule s_BurnMoveAwaySchedule = { s_aBurnMoveAwayTasks, 7 };	// State 0x18
static DHAIScheduleEntry s_aIdleTasks[] = { { 0x3, 5000 } };
static DHAISchedule s_IdleSchedule = { s_aIdleTasks, 1 };	// State 0x12

// Stand idle: the follow pose while following the player, else a random idle.
// Retail repeats it in place in five states.
#define DH_STAND_IDLE()	\
	if (m_n4160 == 1)	\
	{	\
		m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCowerStandI, 1, 0);	\
	}	\
	else	\
	{	\
		m_pAnimator->SetAnim(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1);	\
	}

// Slot 45: the twelve states 13 to 24, by message (1 the state's own, 2 a task
// ended with nParam, 3 update, 7 register the schedule and name). Every
// message then goes on to CharacterAI's.
int HostageAI::SetState(int eMsg, int nParam)
{
	switch (m_eState)
	{
		case 0x15:
		{
			switch (eMsg)
			{
				case 1:
				{
					DH_STAND_IDLE();
				}
				break;

				case 2:
				DH_Nop();
				break;

				case 7:
				{
					static DHAISchedule* sHPAUSE_Schedule = (g_apDHHostageSchedules[8] = &s_PauseSchedule);
					static const char* sHPAUSE = (g_aszDHHostageStateNames[8] = "sHPAUSE");
				}
				break;
			}
		}
		break;

		case 0x14:
		{
			switch (eMsg)
			{
				case 1:
				{
					PushMoveMode();
					SetMode(8);
					DH_STAND_IDLE();
				}
				break;

				case 2:
				{
					PopMoveMode();
					DH_STAND_IDLE();
				}
				break;

				case 7:
				{
					static DHAISchedule* sHAVOID_Schedule = (g_apDHHostageSchedules[7] = &s_AvoidSchedule);
					static const char* sHAVOID = (g_aszDHHostageStateNames[7] = "sHAVOID");
				}
				break;
			}
		}
		break;

		case 0x11:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_pMemory->m_hTarget = g_hDHPlayerObject;
					m_b417c = 0;
					return CharacterAI::SetState(eMsg, nParam);
				}
				break;

				case 2:
				{
					if (nParam == 4) m_n3c48 = 0xd;
				}
				break;

				case 7:
				{
					static DHAISchedule* sHSTARTFOLLOW_Schedule = (g_apDHHostageSchedules[4] = &s_StartFollowSchedule);
					static const char* sHSTARTFOLLOW = (g_aszDHHostageStateNames[4] = "sHSTARTFOLLOW");
				}
				break;
			}
		}
		break;

		case 0x16:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_pMemory->m_hTarget = g_hDHPlayerObject;
				}
				break;

				case 2:
				{
					if (nParam == 4)
					{
						SendAutoEvent("foundplayer");
						SetNextState(0x17, 6);
					}
				}
				break;

				case 3:
				{
					if (g_vDHInvalidPos.Dist(m_vPos) < 110.0f)
					{
						SendAutoEvent("foundplayer");
						SetNextState(0x17, 6);
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sHFIND_PLAYER_Schedule = (g_apDHHostageSchedules[9] = &s_FindPlayerSchedule);
					static const char* sHFIND_PLAYER = (g_aszDHHostageStateNames[9] = "sHFIND_PLAYER");
				}
				break;
			}
		}
		break;

		case 0x17:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_pMemory->m_hTarget = g_hDHPlayerObject;
					goto done;
				}
				break;

				case 2:
				{
					if (nParam == 4) m_n3c48 = 0x16;
				}
				break;

				case 3:
				{
					// In the player's face: standing still, near, in the
					// player's view and facing the player. Out of range or
					// view it moves in again; out of the player's sight
					// line it turns to face the player.
					if (m_fTime - m_f3c20 > 1.0f)
					{
						LTFLOAT fLast;
						LTBOOL bInFace = LTTRUE;
						if (m_dw3e38) goto notinface;

						if (g_vDHInvalidPos.Dist(m_vPos) > 150.0f || !DH_InPlayerView(m_hObject))
						{
							SetMoveObject(0x15);
							SetCover(1, 3);
							bInFace = LTFALSE;
						}

						if (m_dw3e38) goto notinface;

						if (!DH_InPlayerView2(m_hObject, m_fYaw))
						{
							LTFLOAT fTurn = (LTFLOAT)fabs(m_fYaw - m_fDestYaw);
							if (fTurn < 0.01f)
							{
								LTVector vPos;
								g_pLTServer->GetObjectPos(m_hObject, &vPos);
								LTVector vDir = g_vDHInvalidPos - m_vPos;
								vDir.y = 0.0f;
								vDir.Normalize();
								SetDestYaw(DH_VectorYaw(&vDir));
								bInFace = LTFALSE;
							}
						}

						if (m_dw3e38) goto notinface;

						fLast = (LTFLOAT)fabs(m_fYaw - m_fDestYaw);
						if (fLast > 0.01f)
						{
notinface:
							bInFace = LTFALSE;
						}

						if (bInFace)
						{
							SendAutoEvent("inplayerface");
							SetNextState(2, 6);
						}
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sHGETINFACE_Schedule = (g_apDHHostageSchedules[10] = &s_GetInFaceSchedule);
					static const char* sHGETINFACE = (g_aszDHHostageStateNames[10] = "sHGETINFACE");
				}
				break;
			}
		}
		break;

		case 0x10:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_b417c = 0;
					SendTracerFX(LTNULL, 1);
				}
				break;

				case 2:
				{
					if (nParam == 4) m_n3c48 = 0x12;
				}
				break;

				case 7:
				{
					static DHAISchedule* sHENDFOLLOW_Schedule = (g_apDHHostageSchedules[3] = &s_EndFollowSchedule);
					static const char* sHENDFOLLOW = (g_aszDHHostageStateNames[3] = "sHENDFOLLOW");
				}
				break;
			}
		}
		break;

		case 0xd:
		{
			switch (eMsg)
			{
				case 1:
				{
					LTFLOAT fDiff = DH_AngleDiff(m_fYaw, DH_YawTo(m_hObject, m_pMemory->m_hTarget));
					if (m_n4160 == 1)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCowerStandI, 1, 0);
					}
					else if (fDiff > 0.0f)
					{
						m_pAnimator->SetAnim(DH_AI_MODEL8->m_szStandTurnR, 1);
					}
					else
					{
						m_pAnimator->SetAnim(DH_AI_MODEL8->m_szStandTurnL, 1);
					}
				}
				break;

				case 2:
				{
					if (nParam == 4)
					{
						DH_STAND_IDLE();
						m_n3c48 = 0x13;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sHFACE_Schedule = (g_apDHHostageSchedules[0] = &s_FaceSchedule);
					static const char* sHFACE = (g_aszDHHostageStateNames[0] = "sHFACE");
				}
				break;
			}
		}
		break;

		case 0xe:
		case 0xf:
		{
			switch (eMsg)
			{
				case 1:
				{
					SetMoveObject(0x14);
					DH_UpdateMove();
					if (m_eState == 0xe)
					{
						SetCover(1, 3);
						m_b417c = 1;
					}
					else if (m_eState == 0xf)
					{
						SetCover(2, 3);
						m_b417c = 2;
					}

					DH_UpdateMoveTo(0);
				}
				break;

				case 2:
				{
					uint32 dwMove = m_dw3e38;
					if (m_b417c == 1) m_b417c = 0;
					if (dwMove != 2 && m_b417c == 2) m_b417c = 0;

					if (nParam == 4)
					{
						LTVector vLeader;
						g_pDHAIMgr->m_aSources[0].GetPosOf(g_hDHPlayerObject, &vLeader);
						LTFLOAT fDist = m_vPos.DistSqr(vLeader);
						if (fDist > 90000.0f)
						{
							m_n3c48 = 0xf;
						}
						else if (fDist > 22500.0f)
						{
							m_n3c48 = 0xe;
						}
						else
						{
							m_dw3c04 &= ~0x400;
							DH_StopMoving();
							m_n3c48 = 0x13;
						}

						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->m_hTarget));
					}
					else if (nParam == 8)
					{
						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->m_hTarget));
						m_dw3c04 &= ~0x400;
						m_n3c48 = 0x15;
						DH_StopMoving();
					}
				}
				break;

				case 3:
				{
					LTFLOAT fLeader = m_Path.m_vEnd.DistSqr(g_vDHInvalidPos);
					LTFLOAT fSelf = m_Path.m_vEnd.DistSqr(m_vPos);
					if (fLeader > fSelf && fLeader > 30625.0f)
					{
						m_dw3c04 |= 0x400;
						DH_SetAnimDirty();
						break;
					}

					if (g_vDHInvalidPos.DistSqr(m_vPos) < 14400.0f || fSelf < 110.0f)
					{
						m_dw3c04 |= 0x400;
						DH_SetAnimDirty();
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sHWALKTOLEADER_Schedule = (g_apDHHostageSchedules[1] = &s_WalkToLeaderSchedule);
					static const char* sHWALKTOLEADER = (g_aszDHHostageStateNames[1] = "sHWALKTOLEADER");
					static DHAISchedule* sHRUNTOLEADER_Schedule = (g_apDHHostageSchedules[2] = &s_RunToLeaderSchedule);
					static const char* sHRUNTOLEADER = (g_aszDHHostageStateNames[2] = "sHRUNTOLEADER");
				}
				break;
			}
		}
		break;

		case 0x13:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_b417c = 0;
					DH_STAND_IDLE();
					SendTracerFX(m_pMemory->m_hTarget, 1);
				}
				break;

				case 2:
				{
					if (nParam == 4) m_n3c48 = 0x13;
				}
				break;

				case 3:
				{
					LTVector vLeader, vSelf;
					g_pDHAIMgr->m_aSources[0].GetPosOf(m_pMemory->m_hTarget, &vLeader);
					g_pDHAIMgr->m_aSources[0].GetPosOf(m_hObject, &vSelf);
					LTFLOAT fDist = vSelf.DistSqr(vLeader);
					if (fDist > 90000.0f)
					{
						SetNextState(0xf, 6);
					}
					else if (fDist > 22500.0f)
					{
						SetNextState(0xe, 6);
					}
					else
					{
						LTFLOAT fTurn = (LTFLOAT)fabs(DH_AngleDiff(m_fYaw, DH_YawTo(m_hObject, m_pMemory->m_hTarget)));
						if (fTurn > 1.2217305f)
						{
							SetNextState(0xd, 6);
						}
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sHIDLEFOLLOW_Schedule = (g_apDHHostageSchedules[6] = &s_IdleFollowSchedule);
					static const char* sHIDLEFOLLOW = (g_aszDHHostageStateNames[6] = "sHIDLEFOLLOW");
				}
				break;
			}
		}
		break;

		case 0x18:
		{
			switch (eMsg)
			{
				case 2:
				{
					ClearFlag(0x800);
				}
				break;

				case 7:
				{
					static DHAISchedule* sHBURN_MOVEAWAY_Schedule = (g_apDHHostageSchedules[11] = &s_BurnMoveAwaySchedule);
					static const char* sHBURN_MOVEAWAY = (g_aszDHHostageStateNames[11] = "sHBURN_MOVEAWAY");
				}
				break;
			}
		}
		break;

		case 0x12:
		{
			switch (eMsg)
			{
				case 1:
				{
					DH_STAND_IDLE();
				}
				break;

				case 2:
				{
					if (nParam == 4) m_n3c48 = 0x12;
				}
				break;

				case 7:
				{
					static DHAISchedule* sHIDLE_Schedule = (g_apDHHostageSchedules[5] = &s_IdleSchedule);
					static const char* sHIDLE = (g_aszDHHostageStateNames[5] = "sHIDLE");
				}
				break;
			}
		}
		break;
	}

done:
	return CharacterAI::SetState(eMsg, nParam);
}


int HostageAI::HandleTask(int eMsg, int nParam)
{
	return CharacterAI::HandleTask(eMsg, nParam);
}
