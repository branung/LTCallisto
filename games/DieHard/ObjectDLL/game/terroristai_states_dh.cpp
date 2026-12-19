// The terrorist AI's states: its SetState slot, the cover test it asks, and its TriggerMsg

#include "terroristai_dh.h"
#include <string.h>

LTBOOL DH_CanHear(HOBJECT hListener, HOBJECT hSource);

// How near a target must be to its source for the cover test, as a share of
// the source's distance, clamped
LTFLOAT g_fDHCoverNearMax = 400.0f;
LTFLOAT g_fDHCoverNearMin = 100.0f;

#include <math.h>

int GetRandom(int min, int max);
LTFLOAT GetRandom(LTFLOAT min, LTFLOAT max);
int DH_GetRelation(int nTeam, int nOtherTeam);
LTFLOAT DH_YawTo(HOBJECT hFrom, HOBJECT hTo);
LTFLOAT DH_AngleDiff(LTFLOAT fA, LTFLOAT fB);
LTFLOAT DH_GetPlayerClimbLerp();
LTBOOL DH_IsInFire(HOBJECT hObj);	// Passed a position here

// The player, as CPlayerObj's unit keeps it
extern HOBJECT g_hDHPlayerObject;
extern LTVector g_vDHInvalidPos;

#include "ai_music_dh.h"


inline void DH_SetDodgeTime(DHAIDodge* pDodge, LTFLOAT f) { pDodge->m_f58 = f; }
inline void DH_SetDodgeTime2(DHAIDodge* pDodge, LTFLOAT f) { pDodge->m_f60 = f; }
inline void DH_Nop() {}

// The states' schedules
static DHAIScheduleEntry s_aStartTasks[] = { { 0x1f, 0 }, { 0x3, 10 } };
static DHAISchedule s_StartSchedule = { s_aStartTasks, 2 };	// State 0xd
static DHAIScheduleEntry s_aSpotEnemyAgainTasks[] = { { 0x14, 4 }, { 0x13, 26 } };
static DHAISchedule s_SpotEnemyAgainSchedule = { s_aSpotEnemyAgainTasks, 2 };	// State 0x2d
static DHAIScheduleEntry s_aIdleTasks[] = { { 0x14, 4 }, { 0x3, 5000 } };
static DHAISchedule s_IdleSchedule = { s_aIdleTasks, 2 };	// State 0xe
static DHAIScheduleEntry s_aInvestigateSoundTasks[] = { { 0xe, 5 }, { 0x3, 2000 }, { 0x13, 14 } };
static DHAISchedule s_InvestigateSoundSchedule = { s_aInvestigateSoundTasks, 3 };	// State 0x12
static DHAIScheduleEntry s_aSpotSomebodyTasks[] = { { 0x14, 4 }, { 0xe, 1 }, { 0x15, 3 }, { 0x3, 50000 }, { 0x13, 26 } };
static DHAISchedule s_SpotSomebodySchedule = { s_aSpotSomebodyTasks, 5 };	// State 0x10
static DHAIScheduleEntry s_aSpotEnemyTasks[] = { { 0x14, 4 }, { 0x15, 3 }, { 0x3, 5000 }, { 0x13, 26 } };
static DHAISchedule s_SpotEnemySchedule = { s_aSpotEnemyTasks, 4 };	// State 0xf
static DHAIScheduleEntry s_aPrepareAttackTasks[] = { { 0x4, 21 } };
static DHAISchedule s_PrepareAttackSchedule = { s_aPrepareAttackTasks, 1 };	// State 0x1a
static DHAIScheduleEntry s_aLostEnemyTasks[] = { { 0xe, 1 }, { 0x3, 500 }, { 0xe, 1 }, { 0x3, 500 } };
static DHAISchedule s_LostEnemySchedule = { s_aLostEnemyTasks, 4 };	// State 0x30
static DHAIScheduleEntry s_aKilledLastEnemyTasks[] = { { 0x6, 5 }, { 0x1f, 0 }, { 0x11, 1 }, { 0x10, 14 }, { 0xc, 3 }, { 0x6, 2 }, { 0x3, 1000 }, { 0x3, 2000 }, { 0x15, 6 }, { 0x3, 2000 }, { 0x13, 14 } };
static DHAISchedule s_KilledLastEnemySchedule = { s_aKilledLastEnemyTasks, 11 };	// State 0x11
static DHAIScheduleEntry s_aPlayerDeadFromMeTasks[] = { { 0x6, 5 }, { 0x11, 1 }, { 0x10, 14 }, { 0xc, 1 }, { 0x6, 2 }, { 0x3, 1000 }, { 0x15, 6 }, { 0x3, 400 }, { 0x10, 8 }, { 0x3, 1000 }, { 0x3, 10000000 } };
static DHAISchedule s_PlayerDeadFromMeSchedule = { s_aPlayerDeadFromMeTasks, 11 };	// State 0x31
static DHAIScheduleEntry s_aPlayerDeadFromOtherTasks[] = { { 0x6, 5 }, { 0x11, 1 }, { 0x10, 15 }, { 0xc, 1 }, { 0x6, 2 }, { 0x3, 1000 }, { 0x3, 200 }, { 0x10, 8 }, { 0x3, 1000 }, { 0x3, 10000000 } };
static DHAISchedule s_PlayerDeadFromOtherSchedule = { s_aPlayerDeadFromOtherTasks, 10 };	// State 0x32
static DHAIScheduleEntry s_aFindSeeEnemyTasks[] = { { 0x10, 19 }, { 0xd, 3 }, { 0x6, 2 }, { 0xe, 1 }, { 0x6, 1 }, { 0x3, 2000 }, { 0x6, 2 } };
static DHAISchedule s_FindSeeEnemySchedule = { s_aFindSeeEnemyTasks, 7 };	// State 0x2a
static DHAIScheduleEntry s_aFindEnemyCanLooseTasks[] = { { 0x10, 31 }, { 0xd, 3 }, { 0x3, 1 }, { 0x1b, 48 }, { 0x3, 500 }, { 0x1c, 0 }, { 0x3, 1 }, { 0x3, 1000 }, { 0x10, 31 }, { 0xc, 3 }, { 0x6, 2 }, { 0x3, 1 }, { 0x3, 1000 }, { 0x20, 0 }, { 0x10, 32 }, { 0x21, 3 }, { 0x6, 2 }, { 0x3, 1 }, { 0x3, 1000 }, { 0x22, 327680 } };
static DHAISchedule s_FindEnemyCanLooseSchedule = { s_aFindEnemyCanLooseTasks, 20 };	// State 0x3a
static DHAIScheduleEntry s_aDecideFindEnemyTasks[] = { { 0x3, 5000 } };
static DHAISchedule s_DecideFindEnemySchedule = { s_aDecideFindEnemyTasks, 1 };	// State 0x28
static DHAIScheduleEntry s_aMoveBackTasks[] = { { 0x1f, 0 }, { 0x10, 23 }, { 0xd, 3 }, { 0x6, 2 }, { 0xe, 11 } };
static DHAISchedule s_MoveBackSchedule = { s_aMoveBackTasks, 5 };	// State 0x27
static DHAIScheduleEntry s_aBurnMoveAwayTasks[] = { { 0x1f, 0 }, { 0x10, 29 }, { 0xd, 3 }, { 0x6, 2 }, { 0xe, 11 }, { 0x13, 14 } };
static DHAISchedule s_BurnMoveAwaySchedule = { s_aBurnMoveAwayTasks, 6 };	// State 0x25
static DHAIScheduleEntry s_aGetAndHoldTasks[] = { { 0x3, 10000000 } };
static DHAISchedule s_GetAndHoldSchedule = { s_aGetAndHoldTasks, 1 };	// State 0x14
static DHAIScheduleEntry s_aHoldPositionTasks[] = { { 0x3, 3000 } };
static DHAISchedule s_HoldPositionSchedule = { s_aHoldPositionTasks, 1 };	// State 0x13
static DHAIScheduleEntry s_aFindEnemyTasks[] = { { 0x1f, 0 }, { 0x10, 5 }, { 0xd, 3 }, { 0x6, 2 }, { 0xe, 1 }, { 0x4, 7 } };
static DHAISchedule s_FindEnemySchedule = { s_aFindEnemyTasks, 6 };	// State 0x29
static DHAIScheduleEntry s_aReloadTasks[] = { { 0xe, 1 }, { 0x1f, 4 }, { 0x25, 0 }, { 0x13, 26 } };
static DHAISchedule s_ReloadSchedule = { s_aReloadTasks, 4 };	// State 0x1c
static DHAIScheduleEntry s_aReloadInPoseTasks[] = { { 0xe, 1 }, { 0x25, 0 }, { 0x13, 26 } };
static DHAISchedule s_ReloadInPoseSchedule = { s_aReloadInPoseTasks, 3 };	// State 0x1d
static DHAIScheduleEntry s_aBadCoverReloadTasks[] = { { 0x3, 10 }, { 0x10, 22 }, { 0xd, 3 }, { 0x6, 2 }, { 0xe, 1 }, { 0x1f, 4 }, { 0x25, 0 }, { 0x13, 26 } };
static DHAISchedule s_BadCoverReloadSchedule = { s_aBadCoverReloadTasks, 8 };	// State 0x2b
static DHAIScheduleEntry s_aCoverTasks[] = { { 0x14, 4 }, { 0x11, 1 }, { 0x10, 6 }, { 0xd, 3 }, { 0x6, 2 }, { 0xe, 1 }, { 0x1f, 11 }, { 0x25, 0 }, { 0x13, 26 } };
static DHAISchedule s_CoverSchedule = { s_aCoverTasks, 9 };	// State 0x19
static DHAIScheduleEntry s_aMoveAwayTasks[] = { { 0x1c, 1 }, { 0x3, 1 }, { 0x10, 24 }, { 0xc, 3 }, { 0x6, 2 }, { 0x3, 100 } };
static DHAISchedule s_MoveAwaySchedule = { s_aMoveAwayTasks, 6 };	// State 0x26
static DHAIScheduleEntry s_aPauseTasks[] = { { 0x3, 2000 }, { 0x13, 57 } };
static DHAISchedule s_PauseSchedule = { s_aPauseTasks, 2 };	// State 0x33
static DHAIScheduleEntry s_aStartFollowTasks[] = { { 0x14, 7 }, { 0x15, 7 } };
static DHAISchedule s_StartFollowSchedule = { s_aStartFollowTasks, 2 };	// State 0x34
static DHAIScheduleEntry s_aEndFollowTasks[] = { { 0x14, 2 }, { 0x15, 8 } };
static DHAISchedule s_EndFollowSchedule = { s_aEndFollowTasks, 2 };	// State 0x35
static DHAIScheduleEntry s_aFaceTasks[] = { { 0xe, 12 }, { 0x6, 1 } };
static DHAISchedule s_FaceSchedule = { s_aFaceTasks, 2 };	// State 0x36
static DHAIScheduleEntry s_aWalkToLeaderTasks[] = { { 0x10, 20 }, { 0xc, 3 }, { 0x6, 2 } };
static DHAISchedule s_WalkToLeaderSchedule = { s_aWalkToLeaderTasks, 3 };	// State 0x38
static DHAIScheduleEntry s_aRunToLeaderTasks[] = { { 0x10, 20 }, { 0xd, 3 }, { 0x6, 2 } };
static DHAISchedule s_RunToLeaderSchedule = { s_aRunToLeaderTasks, 3 };	// State 0x37
static DHAIScheduleEntry s_aIdleFollowTasks[] = { { 0x3, 5000 } };
static DHAISchedule s_IdleFollowSchedule = { s_aIdleFollowTasks, 1 };	// State 0x39


// Whether to break cover: 0 waits for a clear line to a close target (and
// stamps the time), 1 confirms it 0.4 s later, 2 holds until the target
// fires or is lost from view.
LTBOOL TerroristAI::DH_CheckCover()
{
	LTVector vSource, vTarget;
	m_pMemory->GetTargetSourcePos(&vSource);
	m_pMemory->GetTargetPos(&vTarget);

	LTFLOAT fNear = vSource.Dist(m_vPos) * 0.3f;
	if (fNear < g_fDHCoverNearMin) fNear = g_fDHCoverNearMin;
	if (fNear > g_fDHCoverNearMax) fNear = g_fDHCoverNearMax;

	bool bNear;
	if (vTarget.Dist(vSource) < fNear)
	{
		bNear = true;
	}
	else
	{
		bNear = false;
	}

	LTBOOL bClear = !IsBlocked(&GetEyePos(), &vTarget);

	int nStep = m_dw42e8;
	if (nStep == 0)
	{
		if (bClear && bNear)
		{
			m_dw42e8 = 1;
			m_f42e4 = m_fTime;
		}

		return LTFALSE;
	}

	if (nStep == 1)
	{
		if (m_fTime - m_f42e4 <= 0.4f) return LTFALSE;

		if (bClear && bNear)
		{
			m_dw42e8 = 2;
			return LTTRUE;
		}

		m_dw42e8 = 0;
		return LTFALSE;
	}

	if (nStep == 2)
	{
		if (!m_pMemory->GetTarget()) return LTFALSE;

		bool bFired = true;
		if (!TestAndClearFlag(8) && !TestAndClearFlag(0x10)) bFired = false;
		if (CharacterAI::HasSense((void*)0x40)) return LTFALSE;
		if (!bNear) return LTFALSE;
		return !bFired;
	}

	return LTFALSE;
}

// Slot 45: the 31 states this unit owns, by message (2 a task ended with
// nParam, 3 update, 7 register the schedule and name; 1 is the state's own).
// Any other state, and any message a state ignores, goes on to State_Attack.
int TerroristAI::SetState(int eMsg, int nParam)
{
	switch (m_eState)
	{
		case 0xd:
		{
			switch (eMsg)
			{
				case 2:
				{
					if (nParam == 4) m_n3c48 = 0xe;
				}
				break;

				case 7:
				{
					static DHAISchedule* sTSTART_Schedule = (g_apDHTerroristSchedules[0] = &s_StartSchedule);
					static const char* sTSTART = (g_aszDHTerroristStateNames[0] = "sTSTART");
				}
				break;
			}
		}
		break;

		case 0x2d:
		{
			switch (eMsg)
			{
				case 1:
				DH_Nop();
				break;

				case 7:
				{
					static DHAISchedule* sTSPOT_ENEMY_AGAIN_Schedule = (g_apDHTerroristSchedules[32] = &s_SpotEnemyAgainSchedule);
					static const char* sTSPOT_ENEMY_AGAIN = (g_aszDHTerroristStateNames[32] = "sTSPOT_ENEMY_AGAIN");
				}
				break;
			}
		}
		break;

		case 0xe:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_pAnimator->SetRate(1.0f);
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
				}
				break;

				case 2:
				{
					if (nParam == 4) m_n3c48 = 0xe;
				}
				break;

				case 3:
				{
					if (TestAndClearFlag(0x800) && DH_IsInFire((HOBJECT)&m_vPos))
					{
						SetNextState(0x25, 6);
						return 4;
					}

					if (TestAndClearFlag(0x40))
					{
						SetNextState(0x1a, 6);
						return 4;
					}

					if (TestAndClearFlag(4) || TestAndClearFlag(8) || TestAndClearFlag(0x10))
					{
						SetNextState(0x1a, 6);
						return 4;
					}

					if (TestAndClearFlag(0x20) && (DH_GetRelation(m_nTeam, 0) & 2))
					{
						if (m_pMemory->GetTarget() != g_hDHPlayerObject)
						{
							m_pMemory->SetTarget(g_hDHPlayerObject, 1);
						}

						SetNextState(0x1a, 6);
						return 4;
					}

					if (m_pMemory->GetTarget())
					{
						LTVector vSource;
						m_pMemory->GetTargetSourcePos(&vSource);
						if (vSource.Dist(m_vPos) > m_pAttrib->afValues[AIP_RECOGNIZEDIST])
						{
							SetNextState(0x10, 6);
						}
						else
						{
							SetNextState(0xf, 6);
						}

						return 4;
					}

					if (TestAndClearFlag(2))
					{
						SetNextState(0x12, 6);
						return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTIDLE_Schedule = (g_apDHTerroristSchedules[1] = &s_IdleSchedule);
					static const char* sTIDLE = (g_aszDHTerroristStateNames[1] = "sTIDLE");
				}
				break;
			}
		}
		break;

		case 0x12:
		{
			switch (eMsg)
			{
				case 3:
				{
					if (CharacterAI::HasSense((void*)0x40) || TestAndClearFlag(4))
					{
						SetNextState(0x1a, 6);
						return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTINVESTIGATE_SOUND_Schedule = (g_apDHTerroristSchedules[5] = &s_InvestigateSoundSchedule);
					static const char* sTINVESTIGATE_SOUND = (g_aszDHTerroristStateNames[5] = "sTINVESTIGATE_SOUND");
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
				DH_Nop();
				break;

				case 2:
				DH_Nop();
				break;

				case 3:
				{
					if (m_n3c34 >= 2)
					{
						LTFLOAT fWait = DH_GetPlayerClimbLerp() * 1.5f + m_pAttrib->afValues[AIP_FIRSTREACTIONTIME];
						if (m_fTime - m_f3c20 <= fWait) break;

						DH_SetDodgeTime(&m_Dodge, m_fTime);
						m_f4298 = m_fTime;
						if (!CharacterAI::HasSense((void*)0x80))
						{
							if (ShouldCrouch())
							{
								SetNextState(0x18, 6);
							}
							else
							{
								SetNextState(0x17, 6);
							}

							return 4;
						}

						m_pMemory->RemoveAt(-1);
						SetNextState(0xe, 6);
						return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTSPOT_SOMEBODY_FIRSTTIME_Schedule = (g_apDHTerroristSchedules[3] = &s_SpotSomebodySchedule);
					static const char* sTSPOT_SOMEBODY_FIRSTTIME = (g_aszDHTerroristStateNames[3] = "sTSPOT_SOMEBODY_FIRSTTIME");
				}
				break;
			}
		}
		break;

		case 0xf:
		{
			switch (eMsg)
			{
				case 1:
				{
					if (m_pMemory->GetTarget() == g_hDHPlayerObject)
					{
						g_DHAIMusic.StampTime();
					}
				}
				break;

				case 2:
				DH_Nop();
				break;

				case 3:
				{
					LTFLOAT fWait = DH_GetPlayerClimbLerp() * 1.5f + m_pAttrib->afValues[AIP_FIRSTREACTIONTIME];
					if (m_fTime - m_f3c20 > fWait && m_n3c34 == 2)
					{
						if (CharacterAI::HasSense((void*)0x80))
						{
							m_pMemory->RemoveAt(-1);
							SetNextState(0xe, 6);
							return 4;
						}

						DH_SetDodgeTime(&m_Dodge, m_fTime);
						m_f4298 = m_fTime;
						if (m_pMemory->GetTarget() == g_hDHPlayerObject && !m_dw4214)
						{
							m_dw4214 = 1;
							g_DHAIMusic.AddCombat();
						}

						if (ShouldCrouch())
						{
							SetNextState(0x18, 6);
						}
						else
						{
							SetNextState(0x17, 6);
						}

						return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTSPOT_ENEMY_FIRSTTIME_Schedule = (g_apDHTerroristSchedules[2] = &s_SpotEnemySchedule);
					static const char* sTSPOT_ENEMY_FIRSTTIME = (g_aszDHTerroristStateNames[2] = "sTSPOT_ENEMY_FIRSTTIME");
				}
				break;
			}
		}
		break;

		case 0x1a:
		{
			switch (eMsg)
			{
				case 1:
				{
					if (!m_p130)
					{
						SetScripted(1);
						break;
					}

					SetMode(4);
					if (!m_dw429c)
					{
						m_f42a0 = m_fTime + 3.0f;
					}

					m_dw429c++;
					if (m_pMemory->GetTarget() == g_hDHPlayerObject && !m_dw4214)
					{
						m_dw4214 = 1;
						g_DHAIMusic.AddCombat();
					}

					if (TestAndClearFlag(0x800) && DH_IsInFire((HOBJECT)&m_vPos))
					{
						SetNextState(0x25, 6);
						break;
					}

					if (!m_pMemory->GetTarget())
					{
						SetNextState(0x11, 6);
						break;
					}

					if (DH_FlashReady())
					{
						DH_StartFlash();
						break;
					}

					if (TestFlag(0x4000))
					{
						SetNextState(0x1c, 6);
						break;
					}

					LTBOOL bNear;
					{
					LTVector vSource;
					m_pMemory->GetTargetSourcePos(&vSource);
					LTFLOAT fDist = vSource.Dist(m_vPos);
					if (fDist < 200.0f)
					{
						bNear = 1;
					}
					else
					{
						bNear = 0;
					}

					if (fDist < m_f3bf4 && fDist > m_f3bf0)
					{
						m_f42cc = m_fTime;
					}

					if (m_fTime - m_f42cc > m_f42c8 && !TestFlag(0x8000))
					{
						m_f42c8 = m_fTime + 3.0f;
						if (fDist > m_f3bf4)
						{
							SetNextState(0x28, 6);
							SetNextState(0x28, 6);
							return 4;
						}
						else if (fDist < m_f3bf0 && m_fTime < m_f42a0)
						{
							SetNextState(0x27, 6);
							SetNextState(0x28, 6);
							return 4;
						}

						SetNextState(0x28, 6);
						return 4;
					}
					}

					if (CharacterAI::HasSense((void*)0x40) || (!CharacterAI::HasSense((void*)0x80) && bNear) || TestFlag(0x8000))
					{
						ClearFlag(0x8000);
						if (ShouldCrouch())
						{
							SetNextState(0x18, 6);
							return 4;
						}

						SetNextState(0x17, 6);
						return 4;
					}

					if (!CharacterAI::HasSense((void*)0x80))
					{
						SetNextState(0x28, 6);
						return 4;
					}

					int nSide;
					if (CanShootTarget(m_pMemory->GetTarget(), m_n3dec, &nSide))
					{
						m_dw41fc = nSide;
						SetNextState(0x1b, 6);
						return 4;
					}

					if (m_n3dec == 4)
					{
						if (!CanSeeTarget(m_pMemory->GetTarget()))
						{
							SetNextState(0x28, 6);
							return 4;
						}

						if (DH_WantsSuppress())
						{
							if (GetRandom(-100, 200) <= (int)(m_f42c4 * 100.0f))
							{
								SetNextState(0x1f, 6);
							}
							else
							{
								SetNextState(0x1e, 6);
							}

							return 4;
						}

						SetNextState(0x17, 6);
						return 4;
					}

					if (CanSeeTargetCrouched(m_pMemory->GetTarget()))
					{
						SetNextState(0x18, 6);
						return 4;
					}

					SetNextState(0x28, 6);
					return 4;
				}
				break;

				case 2:
				{
					ClearFlag(0x100);
				}
				break;

				case 7:
				{
					static DHAISchedule* sTPREPARE_ATTACK_Schedule = (g_apDHTerroristSchedules[13] = &s_PrepareAttackSchedule);
					static const char* sTPREPARE_ATTACK = (g_aszDHTerroristStateNames[13] = "sTPREPARE_ATTACK");
				}
				break;
			}
		}
		break;

		case 0x30:
		{
			switch (eMsg)
			{
				case 1:
				{
					g_DHAIGroups.Event4(m_n3c08, m_pMemory->GetTargetSource());
				}
				break;

				case 2:
				{
					if (nParam == 4) m_n3c48 = 0x1a;
				}
				break;

				case 3:
				{
					if (CharacterAI::HasSense((void*)0x40))
					{
						SetNextState(0x2d, 6);
						return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTLOSTENEMY_Schedule = (g_apDHTerroristSchedules[35] = &s_LostEnemySchedule);
					static const char* sTLOSTENEMY = (g_aszDHTerroristStateNames[35] = "sTLOSTENEMY");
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
				DH_Nop();
				break;

				case 2:
				{
					m_n3c48 = 0xe;
				}
				break;

				case 3:
				{
					if (m_pMemory->GetTarget())
					{
						SetNextState(0x1a, 6);
					}

					if (m_n3c34 == 6)
					{
						DH_SetAnimDirty();
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandReady[0], 1, 0);
					}

					if (m_n3c34 == 8)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTKILLED_LAST_ENEMY_Schedule = (g_apDHTerroristSchedules[4] = &s_KilledLastEnemySchedule);
					static const char* sTKILLED_LAST_ENEMY = (g_aszDHTerroristStateNames[4] = "sTKILLED_LAST_ENEMY");
				}
				break;
			}
		}
		break;

		case 0x31:
		{
			switch (eMsg)
			{
				case 1:
				DH_Nop();
				break;

				case 2:
				DH_Nop();
				break;

				case 7:
				{
					static DHAISchedule* sTPLAYER_DEAD_FROM_ME_Schedule = (g_apDHTerroristSchedules[36] = &s_PlayerDeadFromMeSchedule);
					static const char* sTPLAYER_DEAD_FROM_ME = (g_aszDHTerroristStateNames[36] = "sTPLAYER_DEAD_FROM_ME");
				}
				break;
			}
		}
		break;

		case 0x32:
		{
			switch (eMsg)
			{
				case 1:
				DH_Nop();
				break;

				case 2:
				DH_Nop();
				break;

				case 7:
				{
					static DHAISchedule* sTPLAYER_DEAD_FROM_OTHER_Schedule = (g_apDHTerroristSchedules[37] = &s_PlayerDeadFromOtherSchedule);
					static const char* sTPLAYER_DEAD_FROM_OTHER = (g_aszDHTerroristStateNames[37] = "sTPLAYER_DEAD_FROM_OTHER");
				}
				break;
			}
		}
		break;

		case 0x2a:
		{
			switch (eMsg)
			{
				case 1:
				DH_Nop();
				break;

				case 2:
				{
					if (nParam == 4)
					{
						if (!CharacterAI::HasSense((void*)0x40))
						{
							m_n3c48 = 0x2a;
						}
						else
						{
							m_n3c48 = 0x1a;
						}
					}
					else if (nParam == 8)
					{
						m_n3c48 = 0x30;
					}
				}
				break;

				case 3:
				{
					if (CheckAllSenses(0x140) && !CharacterAI::HasSense((void*)2) && !CharacterAI::HasSense((void*)4))
					{
						SetCover(0, 1);
						SetNextState(0x1a, 6);
						return 4;
					}

					if (CharacterAI::HasSense((void*)0x40) && !CharacterAI::HasSense((void*)2) && !CharacterAI::HasSense((void*)4))
					{
						SetCover(0, 1);
						SetNextState(0x1a, 6);
						return 4;
					}

					LTVector vTarget;
					g_pLTServer->GetObjectPos(m_pMemory->GetTarget(), &vTarget);
					if (vTarget.DistSqr(m_vPos) < 10000.0f && !CharacterAI::HasSense((void*)0x80) && !CharacterAI::HasSense((void*)2) && !CharacterAI::HasSense((void*)4))
					{
						SetCover(0, 1);
						SetNextState(0x1a, 6);
						return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTFINDSEEENEMY_Schedule = (g_apDHTerroristSchedules[29] = &s_FindSeeEnemySchedule);
					static const char* sTFINDSEEENEMY = (g_aszDHTerroristStateNames[29] = "sTFINDSEEENEMY");
				}
				break;
			}
		}
		break;

		case 0x3a:
		{
			switch (eMsg)
			{
				case 7:
				{
					static DHAISchedule* sTFINDENEMY_CAN_LOOSE_Schedule = (g_apDHTerroristSchedules[45] = &s_FindEnemyCanLooseSchedule);
					static const char* sTFINDENEMY_CAN_LOOSE = (g_aszDHTerroristStateNames[45] = "sTFINDENEMY_CAN_LOOSE");
				}
				break;
			}
		}
		break;

		case 0x28:
		{
			switch (eMsg)
			{
				case 1:
				{
					if (m_dwState3c00 & 0x100000)
					{
						SetNextState(0x13, 6);
					}
					else
					{
						SetNextState(0x29, 6);
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTDECIDEFINDENENMY_Schedule = (g_apDHTerroristSchedules[27] = &s_DecideFindEnemySchedule);
					static const char* sTDECIDEFINDENENMY = (g_aszDHTerroristStateNames[27] = "sTDECIDEFINDENENMY");
				}
				break;
			}
		}
		break;

		case 0x27:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_f42cc = m_fTime;
				}
				break;

				case 2:
				{
					if (nParam == 4)
					{
						m_n3c48 = 0x1a;
					}
					else if (nParam == 8)
					{
						m_n3c48 = 0x2a;
					}
				}
				break;

				case 3:
				{
					if (CheckAllSenses(0x140) || CharacterAI::HasSense((void*)0x40))
					{
						if (!CharacterAI::HasSense((void*)2) && !CharacterAI::HasSense((void*)4))
						{
							SetCover(0, 1);
							SetNextState(0x1a, 6);
							return 4;
						}

						break;
					}

					LTVector vTarget;
					g_pLTServer->GetObjectPos(m_pMemory->GetTarget(), &vTarget);
					if (vTarget.DistSqr(m_vPos) < 10000.0f && !CharacterAI::HasSense((void*)0x80))
					{
						if (!CharacterAI::HasSense((void*)2) && !CharacterAI::HasSense((void*)4))
						{
							SetCover(0, 1);
							SetNextState(0x1a, 6);
							return 4;
						}
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTMOVEBACK_Schedule = (g_apDHTerroristSchedules[26] = &s_MoveBackSchedule);
					static const char* sTMOVEBACK = (g_aszDHTerroristStateNames[26] = "sTMOVEBACK");
				}
				break;
			}
		}
		break;

		case 0x25:
		{
			switch (eMsg)
			{
				case 1:
				DH_Nop();
				break;

				case 2:
				{
					ClearFlag(0x800);
				}
				break;

				case 3:
				DH_Nop();
				break;

				case 7:
				{
					static DHAISchedule* sTBURN_MOVEAWAY_Schedule = (g_apDHTerroristSchedules[24] = &s_BurnMoveAwaySchedule);
					static const char* sTBURN_MOVEAWAY = (g_aszDHTerroristStateNames[24] = "sTBURN_MOVEAWAY");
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
					g_DHAIGroups.Event9(m_n3c08, m_pMemory->GetTargetSource());
					DH_StopMoving();
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandReady[GetRandom(0, DH_AI_MODEL8->m_nStandReadyCount - 1)], 1, 0);
				}
				break;

				case 2:
				{
					m_n3c48 = 0x1a;
					DH_SetDodgeTime2(&m_Dodge, m_fTime);
					m_f42e4 = m_fTime;
				}
				break;

				case 3:
				{
					if (!DH_CheckCover())
					{
						SetNextState(0x1a, 6);
						return 4;
					}

					SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
				}
				break;

				case 7:
				{
					static DHAISchedule* sTGET_AND_HOLDPOSITION_Schedule = (g_apDHTerroristSchedules[7] = &s_GetAndHoldSchedule);
					static const char* sTGET_AND_HOLDPOSITION = (g_aszDHTerroristStateNames[7] = "sTGET_AND_HOLDPOSITION");
				}
				break;
			}
		}
		break;

		case 0x13:
		{
			switch (eMsg)
			{
				case 2:
				{
					if (nParam == 4)
					{
						m_n3c48 = 0x1a;
						m_f4294 = m_fTime;
					}
				}
				break;

				case 3:
				{
					if (m_pMemory->GetTarget())
					{
						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
						if (CharacterAI::HasSense((void*)0x40) && m_fTime - m_f4294 > 1.0f)
						{
							SetNextState(0x1a, 6);
							return 4;
						}
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTHOLDPOSITION_Schedule = (g_apDHTerroristSchedules[6] = &s_HoldPositionSchedule);
					static const char* sTHOLDPOSITION = (g_aszDHTerroristStateNames[6] = "sTHOLDPOSITION");
				}
				break;
			}
		}
		break;

		case 0x29:
		{
			switch (eMsg)
			{
				case 1:
				{
					g_DHAIGroups.Event5(m_n3c08, m_pMemory->GetTargetSource());
					m_f42cc = m_fTime;
					LTFLOAT fRange = (m_f3bf4 - m_f3bf0) * 0.25f;
					m_f42d0 = GetRandom(fRange, fRange * 3.0f) + m_f3bf0;
					if (m_f42d0 < 200.0f)
					{
						m_f42d0 = 200.0f;
					}
				}
				break;

				case 2:
				{
					if (nParam == 4)
					{
						if (!CharacterAI::HasSense((void*)0x40))
						{
							m_n3c48 = 0x29;
							break;
						}

						m_dw42e8 = 0;
						m_n3c48 = 0x1a;
					}
					else if (nParam == 8)
					{
						m_dw42e8 = 0;
						m_n3c48 = 0x2a;
					}
				}
				break;

				case 3:
				{
					if (!m_pMemory->GetTarget())
					{
						SetNextState(0x11, 6);
						break;
					}

					if (DH_CheckCover())
					{
						SetNextState(0x14, 6);
						return 4;
					}

					LTVector vTarget;
					g_pLTServer->GetObjectPos(m_pMemory->GetTarget(), &vTarget);
					LTFLOAT fRange = m_f42d0;
					if (m_vPos.DistSqr(vTarget) > fRange * fRange) break;

					if (CharacterAI::HasSense((void*)0x40))
					{
						if (!CharacterAI::HasSense((void*)2) && !CharacterAI::HasSense((void*)4))
						{
							SetCover(0, 1);
							SetNextState(0x1a, 6);
							return 4;
						}

						break;
					}

					if (vTarget.DistSqr(m_vPos) < 40000.0f && !CharacterAI::HasSense((void*)0x80) && !CharacterAI::HasSense((void*)2) && !CharacterAI::HasSense((void*)4))
					{
						SetCover(0, 1);
						SetFlag(0x8000);
						SetNextState(0x1a, 6);
						return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTFINDENEMY_Schedule = (g_apDHTerroristSchedules[28] = &s_FindEnemySchedule);
					static const char* sTFINDENEMY = (g_aszDHTerroristStateNames[28] = "sTFINDENEMY");
				}
				break;
			}
		}
		break;

		case 0x1c:
		{
			switch (eMsg)
			{
				case 1:
				DH_Nop();
				break;

				case 2:
				DH_Nop();
				break;

				case 3:
				{
					if (DH_TargetNear())
					{
						SetNextState(0x20, 6);
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTRELOAD_Schedule = (g_apDHTerroristSchedules[15] = &s_ReloadSchedule);
					static const char* sTRELOAD = (g_aszDHTerroristStateNames[15] = "sTRELOAD");
				}
				break;
			}
		}
		break;

		case 0x1d:
		{
			switch (eMsg)
			{
				case 1:
				DH_Nop();
				break;

				case 2:
				DH_Nop();
				break;

				case 3:
				{
					if (DH_TargetNear())
					{
						SetNextState(0x20, 6);
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTRELOAD_INPOSE_Schedule = (g_apDHTerroristSchedules[16] = &s_ReloadInPoseSchedule);
					static const char* sTRELOAD_INPOSE = (g_aszDHTerroristStateNames[16] = "sTRELOAD_INPOSE");
				}
				break;
			}
		}
		break;

		case 0x2b:
		{
			switch (eMsg)
			{
				case 1:
				{
					ClearFlag(0x80);
				}
				break;

				case 2:
				{
					if (nParam == 8)
					{
						SetFlag(0x1000);
						m_n3c48 = 0x1a;
					}
				}
				break;

				case 3:
				{
					if (DH_TargetNear())
					{
						SetNextState(0x20, 6);
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTBADCOVERRELOAD_Schedule = (g_apDHTerroristSchedules[30] = &s_BadCoverReloadSchedule);
					static const char* sTBADCOVERRELOAD = (g_aszDHTerroristStateNames[30] = "sTBADCOVERRELOAD");
				}
				break;
			}
		}
		break;

		case 0x19:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_f4200 = m_fTime;
					ClearFlag(0x80);
					ClearFlag(1);
					g_pLTServer->GetObjectPos(m_pMemory->GetTarget(), &m_vLastSeen);
				}
				break;

				case 2:
				{
					if (nParam == 8)
					{
						SetFlag(0x80);
						if (TestFlag(0x4000))
						{
							m_n3c48 = 0x1c;
						}
						else
						{
							m_n3c48 = 0x18;
						}
					}
				}
				break;

				case 3:
				{
					if (m_n3c34 >= 6)
					{
						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
						if (DH_TargetNear())
						{
							SetNextState(0x20, 6);
						}

						if (m_n3c34 == 2 && CharacterAI::HasSense((void*)0x40))
						{
							SetNextState(0x1a, 6);
						}
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTCOVER_Schedule = (g_apDHTerroristSchedules[12] = &s_CoverSchedule);
					static const char* sTCOVER = (g_aszDHTerroristStateNames[12] = "sTCOVER");
				}
				break;
			}
		}
		break;

		case 0x26:
		{
			switch (eMsg)
			{
				case 1:
				{
					if (nParam == 8) m_n3c48 = 0x26;
				}
				break;

				case 2:
				{
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
					if (m_n3c60 == 4)
					{
						m_n3c48 = 0x1a;
					}
					else
					{
						m_n3c48 = m_n3c50;
					}

					m_n3c50 = 0;
				}
				break;

				case 3:
				{
					if (TestAndClearFlag(8) || TestAndClearFlag(0x10))
					{
						SetNextState(0x1a, 6);
						return 4;
					}

					if (TestAndClearFlag(0x20) && DH_CanHear(m_hObject, g_hDHPlayerObject))
					{
						if (m_pMemory->GetTarget() != g_hDHPlayerObject)
						{
							m_pMemory->SetTarget(g_hDHPlayerObject, 1);
						}

						SetNextState(0x1a, 6);
						return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTMOVEAWAY_Schedule = (g_apDHTerroristSchedules[25] = &s_MoveAwaySchedule);
					static const char* sTMOVEAWAY = (g_aszDHTerroristStateNames[25] = "sTMOVEAWAY");
				}
				break;
			}
		}
		break;

		case 0x33:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_pAnimator->SetAnim(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1);
				}
				break;

				case 2:
				DH_Nop();
				break;

				case 7:
				{
					static DHAISchedule* sTPAUSE_Schedule = (g_apDHTerroristSchedules[38] = &s_PauseSchedule);
					static const char* sTPAUSE = (g_aszDHTerroristStateNames[38] = "sTPAUSE");
				}
				break;
			}
		}
		break;

		case 0x34:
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
					if (nParam == 4) m_n3c48 = 0x36;
				}
				break;

				case 7:
				{
					static DHAISchedule* sTSTARTFOLLOW_Schedule = (g_apDHTerroristSchedules[39] = &s_StartFollowSchedule);
					static const char* sTSTARTFOLLOW = (g_aszDHTerroristStateNames[39] = "sTSTARTFOLLOW");
				}
				break;
			}
		}
		break;

		case 0x35:
		{
			switch (eMsg)
			{
				case 1:
				{
					SendTracerFX(LTNULL, 1);
				}
				break;

				case 2:
				{
					if (nParam == 4) m_n3c48 = 2;
				}
				break;

				case 7:
				{
					static DHAISchedule* sTENDFOLLOW_Schedule = (g_apDHTerroristSchedules[40] = &s_EndFollowSchedule);
					static const char* sTENDFOLLOW = (g_aszDHTerroristStateNames[40] = "sTENDFOLLOW");
				}
				break;
			}
		}
		break;

		case 0x36:
		{
			switch (eMsg)
			{
				case 1:
				{
					if (DH_AngleDiff(m_fYaw, DH_YawTo(m_hObject, m_pMemory->m_hTarget)) > 0.0f)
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
						m_pAnimator->SetAnim(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1);
						m_n3c48 = 0x39;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTFACE_Schedule = (g_apDHTerroristSchedules[41] = &s_FaceSchedule);
					static const char* sTFACE = (g_aszDHTerroristStateNames[41] = "sTFACE");
				}
				break;
			}
		}
		break;

		case 0x37:
		case 0x38:
		{
			switch (eMsg)
			{
				case 2:
				{
					if (nParam == 4)
					{
						LTVector vLeader;
						g_pDHAIMgr->m_aSources[0].GetPosOf(g_hDHPlayerObject, &vLeader);
						LTFLOAT fDist = m_vPos.DistSqr(vLeader);
						if (fDist > 90000.0f)
						{
							m_n3c48 = 0x37;
						}
						else if (fDist > 22500.0f)
						{
							m_n3c48 = 0x38;
						}
						else
						{
							m_n3c48 = 0x39;
						}

						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->m_hTarget));
					}
					else if (nParam == 8)
					{
						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->m_hTarget));
						m_n3c48 = 0x33;
					}
				}
				break;

				case 3:
				{
					LTFLOAT fLeft = m_Path.m_vEnd.DistSqr(g_vDHInvalidPos);
					if (m_Path.m_vEnd.DistSqr(m_vPos) < fLeft && fLeft > 30625.0f)
					{
						DH_SetAnimDirty();
						break;
					}

					if (g_vDHInvalidPos.DistSqr(m_vPos) < 14400.0f)
					{
						DH_SetAnimDirty();
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTWALKTOLEADER_Schedule = (g_apDHTerroristSchedules[43] = &s_WalkToLeaderSchedule);
					static const char* sTWALKTOLEADER = (g_aszDHTerroristStateNames[43] = "sTWALKTOLEADER");
					static DHAISchedule* sTRUNTOLEADER_Schedule = (g_apDHTerroristSchedules[42] = &s_RunToLeaderSchedule);
					static const char* sTRUNTOLEADER = (g_aszDHTerroristStateNames[42] = "sTRUNTOLEADER");
				}
				break;
			}
		}
		break;

		case 0x39:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_pAnimator->SetAnim(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1);
					SendTracerFX(m_pMemory->m_hTarget, 1);
				}
				break;

				case 2:
				{
					if (nParam == 4) m_n3c48 = 0x39;
				}
				break;

				case 3:
				{
					LTVector vLeader, vSelf;
					g_pDHAIMgr->m_aSources[0].GetPosOf(m_pMemory->m_hTarget, &vLeader);
					g_pDHAIMgr->m_aSources[0].GetPosOf(m_hObject, &vSelf);
					LTFLOAT fDist = vSelf.DistSqr(vLeader);
					if (TestAndClearFlag(0x800))
					{
						if (DH_IsInFire((HOBJECT)&m_vPos))
						{
							SetNextState(0x25, 6);
							return 4;
						}
					}
					else if (fDist > 90000.0f)
					{
						SetNextState(0x37, 6);
					}
					else if (fDist > 22500.0f)
					{
						SetNextState(0x38, 6);
					}
					else
					{
						LTFLOAT fTurn = (LTFLOAT)fabs(DH_AngleDiff(m_fYaw, DH_YawTo(m_hObject, m_pMemory->m_hTarget)));
						if (fTurn > 1.2217305f)
						{
							SetNextState(0x36, 6);
						}
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTIDLEFOLLOW_Schedule = (g_apDHTerroristSchedules[44] = &s_IdleFollowSchedule);
					static const char* sTIDLEFOLLOW = (g_aszDHTerroristStateNames[44] = "sTIDLEFOLLOW");
				}
				break;
			}
		}
		break;
	}

	return State_Attack(eMsg, nParam);
}

// Heard the sender: it is the target. Otherwise "ACTIVATE" starts a follower
// following (state 52 or 53).
void TerroristAI::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (!m_bScripted)
	{
		if (DH_CanHear(m_hObject, hSender))
		{
			m_pMemory->SetTarget(hSender, LTTRUE);
		}
		else if ((m_dwState3c00 & 0x4000000) && !_stricmp(szMsg, "ACTIVATE"))
		{
			if (m_n3c60 != 7)
			{
				SetNextState(0x34, 6);
			}
			else
			{
				SetNextState(0x35, 6);
			}
		}
	}

	CCharacter::TriggerMsg(hSender, szMsg);
}
