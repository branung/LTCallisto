// The terrorist AI's attack states: the burst counter, the turn and fire step the attack
// states run each update, and the attack states' handler, which SetState hands its other states to.

#include "terroristai_dh.h"
#include <math.h>
#include <string.h>

int GetRandom(int min, int max);
LTFLOAT GetRandom(LTFLOAT min, LTFLOAT max);
LTFLOAT DH_YawTo(HOBJECT hFrom, HOBJECT hTo);
LTFLOAT DH_AngleDiff(LTFLOAT fA, LTFLOAT fB);
int DH_GetAIAmmo(void* pAttachments);
int DH_GetHeightClass(HOBJECT hFrom, HOBJECT hTo);


// The name of the 92F draw animation, which sTATTACK92F waits on, kept in the class's padding
#define DH_DRAW_ANIM()		((char*)m_Pad42f0)

// The attack states' schedules
static DHAIScheduleEntry s_aAttack92FTasks[] = { { 3, 100000 }, { 3, 6000 }, { 3, 100 }, { 3, 100000 } };
static DHAISchedule s_Attack92FSchedule = { s_aAttack92FTasks, 4 };
static DHAIScheduleEntry s_aStandAttackTasks[] = { { 0xe, 1 }, { 6, 2 }, { 0x1f, 0 }, { 3, 50000 }, { 0x13, 0x17 } };
static DHAISchedule s_StandAttackSchedule = { s_aStandAttackTasks, 5 };
static DHAIScheduleEntry s_aLeanAttackTasks[] = { { 3, 10 }, { 3, 10 }, { 3, 50000 }, { 3, 1000 }, { 0x13, 0x1a } };
static DHAISchedule s_LeanAttackSchedule = { s_aLeanAttackTasks, 5 };
static DHAIScheduleEntry s_aSuppress1Tasks[] = { { 3, 10 }, { 0xe, 1 }, { 6, 1 }, { 3, 10 }, { 3, 2000 }, { 0x13, 0x1a } };
static DHAISchedule s_Suppress1Schedule = { s_aSuppress1Tasks, 6 };
static DHAIScheduleEntry s_aSuppress2Tasks[] = { { 3, 10 }, { 0xe, 1 }, { 6, 1 }, { 3, 10 }, { 3, 50000 }, { 0x13, 0x1a } };
static DHAISchedule s_Suppress2Schedule = { s_aSuppress2Tasks, 6 };
static DHAIScheduleEntry s_aCrouchAttackTasks[] = { { 0xe, 1 }, { 6, 2 }, { 0x1f, 4 }, { 3, 50000 }, { 0x13, 0x18 } };
static DHAISchedule s_CrouchAttackSchedule = { s_aCrouchAttackTasks, 5 };

// DHAIGroups is characterai_dh.h's; this unit also asks the AI glue.
void DH_AIDeselectLeft(void* pAttachments);
int DH_GetCrouchHeightClass(HOBJECT hFrom, HOBJECT hTo);

// A statement that compiles to nothing keeps an empty case in the dispatch.
inline void DH_Nop() {}

// How many rounds the next burst fires: 4 to 15, no more than the clip holds.
void TerroristAI::DH_StartBurst()
{
	int nAmmo = DH_GetAIAmmo(m_p130);
	int nMax = nAmmo;
	if (nMax > 15) nMax = 15;
	m_n428c = GetRandom(4, nMax);
	m_n4290 = nAmmo;
}

bool TerroristAI::DH_BurstDone()
{
	if (CharacterAI::HasSense((void*)0x80))
	{
		int nLeft = m_n4290 - DH_GetAIAmmo(m_p130);
		int nShots = GetRandom(1, 2) + nLeft;
		if (nShots < m_n428c) m_n428c = nShots;
	}

	if (m_n4290 - DH_GetAIAmmo(m_p130) > m_n428c) return true;
	return false;
}

// Each update of an attack state: turn to the target (step 1, with a turn
// animation), then fire a burst at it (step 2) when it is within the aim
// cone, or leave for another state when the senses say so.
void TerroristAI::DH_UpdateAttack()
{
	int nStep = m_n3c28;
	if (nStep != 0)
	{
		if (nStep == 2)
		{
			SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
			if (!DH_BurstDone()) return;
			m_n3c28 = 0; nStep = 2;
		}
		else if (nStep == 1)
		{
			SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
			LTFLOAT fDiff = (LTFLOAT)fabs(m_fDestYaw - m_fYaw);
			if (fDiff < 0.01f)
			{
				int nHeight = DH_GetHeightClass(m_hObject, m_pMemory->GetTarget());
				if (nHeight == 0)
				{
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandReadyDown, 0, 1);
				}
				else if (nHeight == 1)
				{
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandReady[0], 0, 1);
				}
				else if (nHeight == 2)
				{
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandReadyUp, 0, 1);
				}
				else if (nHeight == 3)
				{
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandReadyWayUp, 0, 1);
				}
			}

			if (m_fTime <= m_f3c24) return;
			m_n3c28 = 0; nStep = 1;
		}
		else
		{
			return;
		}
	}

	LTFLOAT fYaw = DH_YawTo(m_hObject, m_pMemory->GetTarget());
	LTFLOAT fCone = 10.0f;
	LTVector vSource;
	m_pMemory->GetTargetSourcePos(&vSource);
	vSource.y = m_vPos.y;
	if (vSource.DistSqr(m_vPos) < 100.0f)
	{
		fCone = 30.0f;
	}

	bool bAimed;
	LTFLOAT fDiff = (LTFLOAT)fabs(fYaw - m_fYaw);
	if (fDiff < (fCone * MATH_PI) / 180.0f)
	{
		bAimed = true;
	}
	else
	{
		bAimed = false;
	}

	if ((TestFlag(0x2000) && TestAndClearFlag(0x80)) || TestFlag(0x4000))
	{
		SetNextState(0x2b, 6);
		return;
	}

	if (TestFlag(0x2000))
	{
		SetNextState(0x19, 6);
		return;
	}

	if (CharacterAI::HasSense((void*)0x80))
	{
		SetNextState(0x1a, 6);
		return;
	}

	if (nStep != 2 && bAimed)
	{
		m_n3c28 = 2;
		DH_StartBurst();

		int nHeight = DH_GetHeightClass(m_hObject, m_pMemory->GetTarget());
		if (nHeight == 0)
		{
			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandFDown, 1, 1);
		}
		else if (nHeight == 1)
		{
			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandF, 1, 1);
		}
		else if (nHeight == 2)
		{
			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandFUp, 1, 1);
		}
		else if (nHeight == 3)
		{
			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandFWayUp, 1, 1);
		}

		return;
	}

	m_n3c28 = 1;
	m_f3c24 = GetRandom(0.1f, 0.3f) + m_fTime;
	SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));

	LTFLOAT fTurn = DH_AngleDiff(m_fDestYaw, m_fYaw);
	if (fTurn > MATH_PI / 4)
	{
		m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandTurnL2, 1, 0);
	}
	else if (fTurn < -MATH_PI / 4)
	{
		m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandTurnR2, 1, 0);
	}
	else if (fTurn > MATH_PI / 18000.0)
	{
		m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandTurnL, 1, 0);
	}
	else if (fTurn < -MATH_PI / 18000.0)
	{
		m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandTurnR, 1, 0);
	}
}

// The attack states: sTATTACK92F (drawing and firing the pistol), sTSTAND_ATTACK,
// sTLEAN_ATTACK (out of cover to the side m_dw41fc names), the two
// suppressions, and sTCROUCH_ATTACK (the turn-and-fire step of
// DH_UpdateAttack again, written out with the crouched poses). Any other
// state goes on to State_Flinch.
int TerroristAI::State_Attack(int eMsg, int nParam)
{
	switch (m_eState)
	{
		case 0x20:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_dwState3c00 |= 0x8000;
					DH_StopMoving();
					m_dwState3c00 &= ~0x8000;
					m_f4288 = 1.0f;
					SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
					if (m_n3dec == 4)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchSecDraw, 0, 0);
						strcpy(DH_DRAW_ANIM(), DH_AI_MODEL8->m_szCrouchSecDraw);
					}
					else
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandSecDraw, 0, 0);
						strcpy(DH_DRAW_ANIM(), DH_AI_MODEL8->m_szStandSecDraw);
					}

					m_n3dec = 0;
				}
				break;

				case 2:
				{
					if (m_dwState3c00 & 0x20)
					{
						DH_AIDeselectLeft(m_p130);
						m_dwState3c00 &= ~0x20;
					}

					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
					if (m_bScripted)
					{
						m_n3c48 = 4;
					}
					else
					{
						m_n3c48 = 0x1d;
					}
				}
				break;

				case 3:
				{
					int nStep = m_n3c34;
					if (nStep == 0)
					{
						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
						if (IsAnimDone((DH_ANIMARG)DH_DRAW_ANIM()))
						{
							m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandSecF, 1, 0);
							DH_SetAnimDirty();
						}
					}
					else if (nStep == 1)
					{
						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
						if (!DH_TargetNear())
						{
							DH_SetAnimDirty();
						}
						else if (!CharacterAI::HasSense((void*)0x40))
						{
							m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandSecReady, 1, 0);
						}
						else
						{
							m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandSecF, 1, 0);
						}
					}
					else if (nStep == 2)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandSecHolster, 0, 0);
						DH_SetAnimDirty();
					}
					else if (nStep == 3)
					{
						if (IsAnimDone((DH_ANIMARG)DH_AI_MODEL8->m_szStandSecHolster)) return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTATTACK92F_Schedule = (g_apDHTerroristSchedules[19] = &s_Attack92FSchedule);
					static const char* sTATTACK92F = (g_aszDHTerroristStateNames[19] = "sTATTACK92F");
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
					m_f4288 = 0.9f;
					g_DHAIGroups.Spotted(m_n3c08, m_pMemory->GetTargetSource());
					m_n3c28 = 0;
					SetCover(0, 3);
				}
				break;

				case 2:
				{
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandReady[0], 0, 1);
				}
				break;

				case 3:
				{
					if (m_n3c34 >= 3)
					{
						if (!m_pMemory->GetTarget())
						{
							SetNextState(0x11, 6);
							break;
						}

						DH_UpdateAttack();
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTSTAND_ATTACK_Schedule = (g_apDHTerroristSchedules[10] = &s_StandAttackSchedule);
					static const char* sTSTAND_ATTACK = (g_aszDHTerroristStateNames[10] = "sTSTAND_ATTACK");
				}
				break;
			}
		}
		break;

		case 0x1b:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_f4288 = 0.75f;
					g_DHAIGroups.Spotted(m_n3c08, m_pMemory->GetTargetSource());
					m_dwState3c00 |= 0x8000;
					DH_StopMoving();
					m_dwState3c00 &= ~0x8000;
				}
				break;

				case 2:
				DH_Nop();
				break;

				case 3:
				{
					int nStep = m_n3c34;
					if (nStep < 1) break;

					if (nStep == 1)
					{
						switch (m_dw41fc)
						{
							case 1:
								m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchFLeanL, 0, 0);
							break;

							case 2:
								m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchFLeanR, 0, 0);
							break;

							case 3:
								m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandFLeanL, 0, 0);
							break;

							case 4:
								m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandFLeanR, 0, 0);
							break;
						}

						DH_SetAnimDirty();
					}

					if (m_n3c34 == 2)
					{
						if (!m_pMemory->GetTarget())
						{
							SetNextState(0x11, 6);
							break;
						}

						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
						if (IsAnimDone(0) || TestFlag(0x4000))
						{
							if (m_n3dec == 4)
							{
								m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszCrouchI[GetRandom(0, DH_AI_MODEL8->m_nCrouchICount - 1)], 1, 0);
							}
							else
							{
								m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
							}

							DH_SetAnimDirty();
						}
					}

					if (m_n3c34 == 3)
					{
						if (CharacterAI::HasSense((void*)0x40))
						{
							SetNextState(0x1a, 6);
						}
						else if (TestFlag(0x2000))
						{
							SetNextState(0x1c, 6);
						}
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTLEAN_ATTACK_Schedule = (g_apDHTerroristSchedules[14] = &s_LeanAttackSchedule);
					static const char* sTLEAN_ATTACK = (g_aszDHTerroristStateNames[14] = "sTLEAN_ATTACK");
				}
				break;
			}
		}
		break;

		case 0x1e:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_f4288 = 0.5f;
					g_DHAIGroups.Spotted(m_n3c08, m_pMemory->GetTargetSource());
					m_dwState3c00 |= 0x8000;
					DH_StopMoving();
					m_dwState3c00 &= ~0x8000;
				}
				break;

				case 2:
				DH_Nop();
				break;

				case 3:
				{
					int nStep = m_n3c34;
					if (nStep < 3) break;

					if (nStep == 3)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchFStand, 0, 0);
					}
					else if (nStep == 4)
					{
						if (!m_pMemory->GetTarget())
						{
							SetNextState(0x11, 6);
							break;
						}

						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
						if (IsAnimDone(0) || TestFlag(0x4000))
						{
							if (m_n3dec == 4)
							{
								m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszCrouchI[GetRandom(0, DH_AI_MODEL8->m_nCrouchICount - 1)], 1, 0);
							}
							else
							{
								m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
							}

							DH_SetAnimDirty();
						}
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTSUPPRESS1_ATTACK_Schedule = (g_apDHTerroristSchedules[17] = &s_Suppress1Schedule);
					static const char* sTSUPPRESS1_ATTACK = (g_aszDHTerroristStateNames[17] = "sTSUPPRESS1_ATTACK");
				}
				break;
			}
		}
		break;

		case 0x1f:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_f4288 = 0.2f;
					g_DHAIGroups.Spotted(m_n3c08, m_pMemory->GetTargetSource());
					m_dwState3c00 |= 0x8000;
					DH_StopMoving();
					m_dwState3c00 &= ~0x8000;
				}
				break;

				case 2:
				DH_Nop();
				break;

				case 3:
				{
					int nStep = m_n3c34;
					if (nStep < 3) break;

					if (nStep == 3)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchFOverHead, 0, 0);
					}
					else if (nStep == 4)
					{
						if (!m_pMemory->GetTarget())
						{
							SetNextState(0x11, 6);
							break;
						}

						SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
						if (IsAnimDone(0) || TestFlag(0x4000))
						{
							if (m_n3dec == 4)
							{
								m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszCrouchI[GetRandom(0, DH_AI_MODEL8->m_nCrouchICount - 1)], 1, 0);
							}
							else
							{
								m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
							}

							DH_SetAnimDirty();
						}
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTSUPPRESS2_ATTACK_Schedule = (g_apDHTerroristSchedules[18] = &s_Suppress2Schedule);
					static const char* sTSUPPRESS2_ATTACK = (g_aszDHTerroristStateNames[18] = "sTSUPPRESS2_ATTACK");
				}
				break;
			}
		}
		break;

		case 0x18:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_f4288 = 1.0f;
					g_DHAIGroups.Spotted(m_n3c08, m_pMemory->GetTargetSource());
					m_n3c28 = 0;
					m_dwState3c00 |= 0x8000;
					DH_StopMoving();
					m_dwState3c00 &= ~0x8000;
				}
				break;

				case 2:
				{
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszCrouchReady[0], 0, 1);
				}
				break;

				case 3:
				{
					if (m_n3c34 < 3) break;

					if (!m_pMemory->GetTarget())
					{
						SetNextState(0x11, 6);
						break;
					}

					LTFLOAT fYaw, fCone;
					int nStep = m_n3c28;
					if (nStep != 0)
					{
						if (nStep == 2)
						{
							SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
							if (!DH_BurstDone()) break;
							m_n3c28 = 0; nStep = 2;
						}
						else if (nStep == 1)
						{
							SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
							LTFLOAT fDiff = (LTFLOAT)fabs(m_fDestYaw - m_fYaw);
							if (fDiff < 0.01f)
							{
								int nHeight = DH_GetCrouchHeightClass(m_hObject, m_pMemory->GetTarget());
								if (nHeight == 0 || nHeight == 1)
								{
									m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszCrouchReady[0], 1, 0);
								}
								else if (nHeight == 3)
								{
									m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchReadyWayUp, 1, 0);
								}
								else
								{
									m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchReadyUp, 1, 0);
								}
							}

							if (m_fTime <= m_f3c24) break;
							m_n3c28 = 0; nStep = 1;
						}
						else
						{
							break;
						}
					}

					fYaw = DH_YawTo(m_hObject, m_pMemory->GetTarget());
					fCone = 10.0f;
					LTVector vSource;
					m_pMemory->GetTargetSourcePos(&vSource);
					vSource.y = m_vPos.y;
					if (vSource.DistSqr(m_vPos) < 100.0f)
					{
						fCone = 30.0f;
					}

					bool bAimed;
					LTFLOAT fOff = (LTFLOAT)fabs(fYaw - m_fYaw);
					if (fOff < (fCone * MATH_PI) / 180.0f)
					{
						bAimed = true;
					}
					else
					{
						bAimed = false;
					}

					if (TestFlag(0x2000) && TestFlag(0x80) && (TestFlag(0x4000) || !TestFlag(0x1000)))
					{
						SetNextState(0x2b, 6);
						ClearFlag(0x80);
						break;
					}

					if (TestFlag(0x1000))
					{
						if (TestFlag(0x4000) || CharacterAI::HasSense((void*)0x80))
						{
							SetNextState(0x1c, 6);
							break;
						}
					}
					else
					{
						if (TestFlag(0x2000))
						{
							SetNextState(0x19, 6);
							break;
						}

						if (CharacterAI::HasSense((void*)0x80))
						{
							SetNextState(0x1a, 6);
							break;
						}
					}

					if (nStep != 2 && bAimed)
					{
						m_n3c28 = 2;
						DH_StartBurst();
						int nHeight = DH_GetCrouchHeightClass(m_hObject, m_pMemory->GetTarget());
						if (nHeight == 0 || nHeight == 1)
						{
							m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchF, 1, 1);
						}
						else if (nHeight == 2)
						{
							m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchFUp, 1, 1);
						}
						else if (nHeight == 3)
						{
							m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchFWayUp, 1, 1);
						}

						break;
					}

					m_n3c28 = 1;
					m_f3c24 = GetRandom(0.1f, 0.3f) + m_fTime;
					SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
					LTFLOAT fTurn = DH_AngleDiff(m_fDestYaw, m_fYaw);
					if (fTurn > MATH_PI / 18000.0)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchTurnL, 1, 0);
					}
					else if (fTurn < -MATH_PI / 18000.0)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchTurnR, 1, 0);
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTCROUCH_ATTACK_Schedule = (g_apDHTerroristSchedules[11] = &s_CrouchAttackSchedule);
					static const char* sTCROUCH_ATTACK = (g_aszDHTerroristStateNames[11] = "sTCROUCH_ATTACK");
				}
				break;
			}
		}
		break;
	}

	return State_Flinch(eMsg, nParam);
}
