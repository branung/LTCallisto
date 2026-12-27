// The terrorist AI's states 33 to 36: "sTSTAND_ATTACKFLASHBANG" and
// "sTCROUCH_ATTACKFLASHBANG" (throwing one), "sTFLASHED" (blinded by one) and
// "sTFLASHCOVER" (covering from one), the two senses that start the last two,
// and the timer that spaces the throws.

#include "terroristai_dh.h"

LTFLOAT GetRandom(LTFLOAT min, LTFLOAT max);
int GetRandom(int min, int max);
LTFLOAT DH_YawTo(HOBJECT hFrom, HOBJECT hTo);


// The four states' schedules
static DHAIScheduleEntry s_aStandFlashbangTasks[] = { { 0x1f, 0 }, { 3, 100000 }, { 3, 100000 } };
static DHAISchedule s_StandFlashbangSchedule = { s_aStandFlashbangTasks, 3 };
static DHAIScheduleEntry s_aCrouchFlashbangTasks[] = { { 0x1f, 0 }, { 3, 100000 }, { 3, 100000 } };
static DHAISchedule s_CrouchFlashbangSchedule = { s_aCrouchFlashbangTasks, 3 };
static DHAIScheduleEntry s_aFlashedTasks[] = { { 3, 10000 }, { 3, 10000 }, { 3, 10000 } };
static DHAISchedule s_FlashedSchedule = { s_aFlashedTasks, 3 };
static DHAIScheduleEntry s_aFlashCoverTasks[] = { { 3, 3000 } };
static DHAISchedule s_FlashCoverSchedule = { s_aFlashCoverTasks, 1 };

// A flashbang landed near: cover from it, nine times in ten, if it is seen,
// in the open and close.
void TerroristAI::OnFlashbangLanded(HOBJECT hSource, void* pData)
{
	if (m_bScripted) return;
	if (GetRandom(1, 100) > 90) return;

	LTVector vEye;
	g_pLTServer->GetObjectPos(m_hObject, &vEye);
	vEye.y += g_pPlayerButes->m_fPlayerHeadOffsetY;

	LTFLOAT fFOV = 0.5f;
	int bThrowing;
	if (m_eState == 0x22 || m_eState == 0x21)
	{
		bThrowing = 1;
	}
	else
	{
		bThrowing = 0;
	}

	LTBOOL bBlocked = IsBlockedBy(&vEye, (LTVector*)pData, LTNULL);
	LTBOOL bInFOV = InFOV(LTNULL, (LTVector*)pData, &fFOV);
	LTBOOL bNear = ((LTVector*)pData)->DistSqr(m_vPos) < 250000.0f ? 1 : 0;

	if (!bBlocked && bInFOV && bNear && !bThrowing)
	{
		SetNextState(0x24, 6);
	}
}

// A flashbang went off in view: blinded.
void TerroristAI::OnFlashbangSeen(LTVector* pvPos)
{
	if (m_bScripted) return;

	LTVector vEye;
	g_pLTServer->GetObjectPos(m_hObject, &vEye);
	vEye.y += g_pPlayerButes->m_fPlayerHeadOffsetY;

	LTFLOAT fFOV = 0.5f;
	LTBOOL bBlocked = IsBlockedBy(&vEye, pvPos, LTNULL);
	LTBOOL bInFOV = InFOV(LTNULL, pvPos, &fFOV);
	if (!bBlocked && bInFOV)
	{
		SetNextState(0x23, 6);
	}
}

// Whether to throw one: a target seen in the last three seconds, and the
// wait after the last throw over (or flag 0x4000).
LTBOOL TerroristAI::DH_FlashReady()
{
	if (m_bScripted) return LTFALSE;
	if (!m_pMemory->GetTarget()) return LTFALSE;
	if (!(m_dwState3c00 & 0x1000000)) return LTFALSE;
	if (m_fTime - m_pMemory->GetTargetTime() > 3.0f) return LTFALSE;
	if (TestFlag(0x4000)) return LTTRUE;
	if (m_fTime - m_f42e0 < m_f42d8) return LTFALSE;
	return LTTRUE;
}

void TerroristAI::DH_StartFlash()
{
	m_f42e0 = m_fTime;
	m_f42d8 = GetRandom(0.7f, 1.3f) * m_f42dc;
	if (m_n3dec == 4)
	{
		SetNextState(0x22, 6);
	}
	else
	{
		SetNextState(0x21, 6);
	}
}

int TerroristAI::State_Flash(int eMsg, int nParam)
{
	switch (m_eState)
	{
		case 0x21:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_f4288 = 1.0f;
					g_DHAIGroups.Spotted(m_n3c08, m_pMemory->GetTargetSource());
					SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
				}
				break;

				case 2:
				{
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
					if (!m_bScripted)
					{
						m_n3c48 = 0x1a;
					}
					else
					{
						m_n3c48 = 4;
					}
				}
				break;

				case 3:
				{
					if (m_n3c34 == 1)
					{
						LTVector vTarget;
						g_pLTServer->GetObjectPos(m_pMemory->GetTarget(), &vTarget);
						if (vTarget.Dist(m_vPos) < 500.0f)
						{
							m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandThrowClose, 0, 0);
						}
						else
						{
							m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandThrowFar, 0, 0);
						}

						DH_SetAnimDirty();
						goto flashtail;
					}
					else if (m_n3c34 == 2)
					{
						if (IsAnimDone(0)) return 4;
						if (m_fTime - m_f3c20 > 3.0f) return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTSTAND_ATTACKFLASHBANG_Schedule = (g_apDHTerroristSchedules[20] = &s_StandFlashbangSchedule);
					static const char* sTSTAND_ATTACKFLASHBANG = (g_aszDHTerroristStateNames[20] = "sTSTAND_ATTACKFLASHBANG");
				}
				break;
			}
		}
		break;

		case 0x22:
		{
			switch (eMsg)
			{
				case 1:
				{
					m_f4288 = 1.0f;
					g_DHAIGroups.Spotted(m_n3c08, m_pMemory->GetTargetSource());
					SetDestYaw(DH_YawTo(m_hObject, m_pMemory->GetTarget()));
				}
				break;

				case 2:
				{
					m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
					if (!m_bScripted)
					{
						m_n3c48 = 0x1a;
					}
					else
					{
						m_n3c48 = 4;
					}
				}
				break;

				case 3:
				{
					if (m_n3c34 == 1)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchThrowFar, 0, 0);
						DH_SetAnimDirty();
					}
					else if (m_n3c34 == 2)
					{
						if (IsAnimDone(0)) return 4;
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTCROUCH_ATTACKFLASHBANG_Schedule = (g_apDHTerroristSchedules[21] = &s_CrouchFlashbangSchedule);
					static const char* sTCROUCH_ATTACKFLASHBANG = (g_aszDHTerroristStateNames[21] = "sTCROUCH_ATTACKFLASHBANG");
				}
				break;
			}
		}
		break;

		case 0x23:
		{
			switch (eMsg)
			{
				case 1:
				{
					SetMoveTarget(0, 0);
					m_dwState3c00 |= 0x8000;
					DH_StopMoving();
					m_dwState3c00 &= ~0x8000;
					if (m_n3dec == 4)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchFlashHit, 0, 0);
					}
					else
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandFlashHit, 0, 0);
					}

					m_f3c24 = m_fTime;
				}
				break;

				case 2:
				{
					if (nParam == 4)
					{
						m_n3c48 = 0x1a;
					}
				}
				goto flashtail;

				case 3:
				{
					if (m_n3dec == 4)
					{
						if (m_n3c34 == 0)
						{
							if (m_fTime - m_f3c24 >= 0.799f)
							{
								m_pAnimator->SetSkeleton("Crch1_Flash_Hit_2", 1, 0);
								DH_SetAnimDirty();
								m_f3c24 = m_fTime;
							}
						}
						else if (m_n3c34 == 1)
						{
							if (m_fTime - m_f3c24 >= m_pAttrib->afValues[AIP_FLASHEDTIME] - 2.332f)
							{
								m_pAnimator->SetSkeleton("Crch1_Flash_Hit_3", 0, 0);
								return 4;
							}
						}
					}
					else
					{
						if (m_n3c34 == 0)
						{
							if (m_fTime - m_f3c24 >= 0.499f)
							{
								m_pAnimator->SetSkeleton("Stand2_Flash_Hit_2", 1, 0);
								DH_SetAnimDirty();
								m_f3c24 = m_fTime;
							}
						}
						else if (m_n3c34 == 1)
						{
							if (m_fTime - m_f3c24 >= m_pAttrib->afValues[AIP_FLASHEDTIME] - 1.998f)
							{
								m_pAnimator->SetSkeleton("Stand2_Flash_Hit_3", 0, 0);
								return 4;
							}
						}
					}
				}
				break;

				case 7:
				{
					static DHAISchedule* sTFLASHED_Schedule = (g_apDHTerroristSchedules[22] = &s_FlashedSchedule);
					static const char* sTFLASHED = (g_aszDHTerroristStateNames[22] = "sTFLASHED");
				}
				break;
			}
		}
		break;

		case 0x24:
		{
			switch (eMsg)
			{
				case 1:
				{
					SendStateMessages(0x11, 1);
					SetMoveTarget(0, 0);
					m_dwState3c00 |= 0x8000;
					DH_StopMoving();
					m_dwState3c00 &= ~0x8000;
					if (m_n3dec == 4)
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCrouchFlashCover, 0, 0);
					}
					else
					{
						m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandFlashCover, 0, 0);
					}
				}
				break;

				case 2:
				{
					if (nParam == 4)
					{
						m_n3c48 = 0x1a;
					}
				}
				break;

				case 3:
				{
					if (IsAnimDone(0)) return 4;
				}
				break;

				case 7:
				{
					static DHAISchedule* sTFLASHCOVER_Schedule = (g_apDHTerroristSchedules[23] = &s_FlashCoverSchedule);
					static const char* sTFLASHCOVER = (g_aszDHTerroristStateNames[23] = "sTFLASHCOVER");
				}
				break;
			}
		}
		break;
	}

	flashtail:
	return CharacterAI::SetState(eMsg, nParam);
}
