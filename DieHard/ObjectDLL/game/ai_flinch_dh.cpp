// The AI flinch, which plays a flinch on the upper body when an AI is hit and pushes it back.
// Also the side a hit came from, and TerroristAI's hit handler and state sTFLINCH.

#include "terroristai_dh.h"
#include <math.h>

int GetRandom(int min, int max);
int DH_GetHitBoxGroup(void* pHitbox, int nBox);
const char* DH_GetGroupName(void* pHitbox, int nGroup);

// The tweak message's globals (CPlayerObj::DH_HandleTweak): "flinch1" turns
// the flinch on, "freezeflinch2" holds its animation at a percent,
// "scaleflinch2" scales a hit reaction's.
extern int g_nDHHitFlinch;
extern LTFLOAT g_fDHFlinchFreeze;

LTFLOAT g_fDHFlinchHitScale = 1.0f;

// The three front flinches: the table index for a hit from the front
static int s_anFrontFlinch[] = { 0, 12, 13 };

// sTFLINCH's schedule
static DHAIScheduleEntry s_aFlinchTasks[] = { { 3, 2 }, { 3, 0x14 }, { 3, 100000 }, { 3, 2 } };
static DHAISchedule s_FlinchSchedule = { s_aFlinchTasks, 4 };

// ----------------------------------------------------------------------- //
// The flinch.

void DHAIFlinch::Init(HOBJECT hObj, DHAIAnimator* pAnimator, LTBOOL bLoad)
{
	m_hObject = hObj;
	m_pAnimator = pAnimator;
	if (!bLoad)
	{
		m_bActive = LTFALSE;
		m_bHit = LTFALSE;
		m_fRate = 0.0f;
		m_fTime = 0.0f;
		m_fLastHit = -1e11f;
	}
}

void DHAIFlinch::SetModel(CAIAnimButes* pModel)
{
	m_aszAnims[0] = pModel->m_szFlinchStandLArmPR;
	m_aszAnims[1] = pModel->m_szFlinchStandRArmPR;
	m_aszAnims[2] = pModel->m_szFlinchStandRBackPR;
	m_aszAnims[3] = pModel->m_szFlinchStandRSidePR;
	m_aszAnims[4] = pModel->m_szFlinchStandLBackPR;
	m_aszAnims[5] = pModel->m_szFlinchStandLSizePR;
	m_aszAnims[6] = pModel->m_szFlinchStandLowBackPR;
	m_aszAnims[7] = pModel->m_szFlinchStandUpBackPR;
	m_aszAnims[8] = pModel->m_szFlinchStandGutPR;
	m_aszAnims[9] = pModel->m_szFlinchStandChestPR;
	m_aszAnims[10] = pModel->m_szFlinchCrouchLArmPR;
	m_aszAnims[11] = pModel->m_szFlinchCrouchRArmPR;
	m_aszAnims[12] = pModel->m_szFlinchCrouchRBackPR;
	m_aszAnims[13] = pModel->m_szFlinchCrouchRSidePR;
	m_aszAnims[14] = pModel->m_szFlinchCrouchLBackPR;
	m_aszAnims[15] = pModel->m_szFlinchCrouchLSizePR;
	m_aszAnims[16] = pModel->m_szFlinchCrouchLowBackPR;
	m_aszAnims[17] = pModel->m_szFlinchCrouchUpBackPR;
	m_aszAnims[18] = pModel->m_szFlinchCrouchGutPR;
	m_aszAnims[19] = pModel->m_szFlinchCrouchChestPR;
	m_aszAnims[20] = pModel->m_szFlinchStandChest;
	m_aszAnims[21] = pModel->m_szFlinchStandBack;
	m_aszAnims[22] = pModel->m_szFlinchStandRight;
	m_aszAnims[23] = pModel->m_szFlinchStandLeft;
	m_aszAnims[24] = pModel->m_szFlinchCrouchChest;
	m_aszAnims[25] = pModel->m_szFlinchCrouchBack;
	m_aszAnims[26] = pModel->m_szFlinchCrouchRight;
	m_aszAnims[27] = pModel->m_szFlinchCrouchLeft;
	m_aszAnims[28] = pModel->m_szFlinchWallChest;
	m_aszAnims[29] = pModel->m_szFlinchWallBack;
	m_aszAnims[30] = pModel->m_szFlinchWallRight;
	m_aszAnims[31] = pModel->m_szFlinchWallLeft;
	m_aszAnims[32] = pModel->m_szFlinchStandChest2;
	m_aszAnims[33] = pModel->m_szFlinchStandChest3;
	m_aszAnims[34] = pModel->m_szFlinchRunFront;
	m_aszAnims[35] = pModel->m_szFlinchRunBack;
	m_aszAnims[36] = pModel->m_szFlinchRunRight;
	m_aszAnims[37] = pModel->m_szFlinchRunLeft;
	m_aszAnims[38] = pModel->m_szFlinchRun;
	m_afDist[0] = pModel->m_fFlinchStandChestDist;
	m_afDist[1] = pModel->m_fFlinchStandBackDist;
	m_afDist[2] = pModel->m_fFlinchStandRightDist;
	m_afDist[3] = pModel->m_fFlinchStandLeftDist;
	m_afDist[4] = 5.0f;
	m_afDist[5] = 5.0f;
	m_afDist[6] = 5.0f;
	m_afDist[7] = 5.0f;
	m_afDist[8] = 0.0f;
	m_afDist[9] = 0.0f;
	m_afDist[10] = 0.0f;
	m_afDist[11] = 0.0f;
	m_afDist[12] = pModel->m_fFlinchStandChest2Dist;
	m_afDist[13] = pModel->m_fFlinchStandChest3Dist;
	m_afSpeed[0] = pModel->m_fFlinchStandChestTime;
	m_afSpeed[1] = pModel->m_fFlinchStandBackTime;
	m_afSpeed[2] = pModel->m_fFlinchStandRightTime;
	m_afSpeed[3] = pModel->m_fFlinchStandLeftTime;
	m_afSpeed[4] = 5.0f;
	m_afSpeed[5] = 5.0f;
	m_afSpeed[6] = 5.0f;
	m_afSpeed[7] = 5.0f;
	m_afSpeed[8] = 0.0f;
	m_afSpeed[9] = 0.0f;
	m_afSpeed[10] = 0.0f;
	m_afSpeed[11] = 0.0f;
	m_afSpeed[12] = pModel->m_fFlinchStandChest2Time;
	m_afSpeed[13] = pModel->m_fFlinchStandChest3Time;
}

// The flinch for a hit: by pose, side and hit-box group.
char* DHAIFlinch::GetAnim(DHAIFlinchHit* pHit)
{
	if (pHit->m_nPose != 4)
	{
		if (pHit->m_nKind == 0 || pHit->m_nKind == 1 || pHit->m_nKind == 4 || pHit->m_nKind == 6) return LTNULL;

		if (pHit->m_nSide == 2) return m_aszAnims[3];
		if (pHit->m_nSide == 3) return m_aszAnims[5];
		if (pHit->m_nKind == 2) return !pHit->m_nSide ? m_aszAnims[9] : m_aszAnims[7];
		if (pHit->m_nKind == 3) return !pHit->m_nSide ? m_aszAnims[0] : m_aszAnims[4];
		if (pHit->m_nKind == 5) return !pHit->m_nSide ? m_aszAnims[1] : m_aszAnims[2];
	}
	else
	{
		if (pHit->m_nKind == 0 || pHit->m_nKind == 1 || pHit->m_nKind == 4 || pHit->m_nKind == 6) return LTNULL;

		if (pHit->m_nSide == 2) return m_aszAnims[13];
		if (pHit->m_nSide == 3) return m_aszAnims[15];
		if (pHit->m_nKind == 2) return !pHit->m_nSide ? m_aszAnims[19] : m_aszAnims[17];
		if (pHit->m_nKind == 3) return !pHit->m_nSide ? m_aszAnims[10] : m_aszAnims[14];
		if (pHit->m_nKind == 5) return !pHit->m_nSide ? m_aszAnims[11] : m_aszAnims[12];
	}

	return LTNULL;
}

void DHAIFlinch::GetDest(LTVector* pvDest)
{
	*pvDest = m_Hit.m_vDest;
}

// The reaction a hit plays on channel 0.
char* DHAIFlinch::GetHitAnim(DHAIFlinchHit* pHit)
{
	if (pHit->m_nMove == 2) return m_aszAnims[34 + pHit->m_nSide];

	if (pHit->m_fDist != 0.0f)
	{
		if (pHit->m_nPose != 4) return m_aszAnims[20 + pHit->m_nIndex];
		return m_aszAnims[24 + pHit->m_nSide];
	}

	if (pHit->m_nPose != 4) return m_aszAnims[28 + pHit->m_nSide];
	return m_aszAnims[24 + pHit->m_nSide];
}

// Starts the hit's flinch, or speeds up the one playing when it is the same.
void DHAIFlinch::React(DHAIFlinchHit* pHit)
{
	if (m_bActive && g_fDHFlinchFreeze == 0.0f)
	{
		if (m_Last.m_szAnim == GetAnim(pHit))
		{
			m_fAccel = g_pCharacterSettings->m_fFlinchAccUp;
		}
	}
	else
	{
		Start(GetAnim(pHit));
	}

	m_Last = *pHit;
}

// Runs the flinch's animation forward, then back, on tracker 1.
void DHAIFlinch::Update(LTFLOAT fTime, LTFLOAT fFrameTime)
{
	if (g_fDHFlinchFreeze != 0.0f)
	{
		m_fTime = g_fDHFlinchFreeze;
		m_pAnimator->SetAnimTime(1, m_fTime * 0.01f);
	}
	else if (m_bActive)
	{
		LTFLOAT fOld = m_fTime;
		m_fTime += fFrameTime * m_fRate;
		m_fRate += fFrameTime * m_fAccel;
		if (m_fAccel == g_pCharacterSettings->m_fFlinchAccUp && m_fRate >= g_pCharacterSettings->m_fFlinchMaxSpeed)
		{
			m_fAccel = g_pCharacterSettings->m_fFlinchAccDown;
			m_fRate = g_pCharacterSettings->m_fFlinchMaxSpeed;
		}

		if (m_fTime >= 100.0f)
		{
			m_fTime = 100.0f;
			if (m_fRate > 0.0f)
			{
				m_fRate = 0.0f;
				m_fAccel = g_pCharacterSettings->m_fFlinchAccDown;
			}
		}
		else if (m_fTime <= 0.0f)
		{
			m_fTime = 0.0f;
		}

		if (fOld != m_fTime)
		{
			m_pAnimator->SetAnimTime(1, (m_bHit ? g_fDHFlinchHitScale * m_fTime : m_fTime) * 0.01f);
		}

		if (m_fTime == 0.0f)
		{
			Stop();
		}
	}
}

void DHAIFlinch::Start(char* szAnim)
{
	if (!szAnim) return;

	m_Last.m_szAnim = szAnim;
	m_pAnimator->SetChanAnim(1, szAnim, LTTRUE);
	m_pAnimator->SetPlaying(1, LTFALSE);
	m_pAnimator->SetWeightSet(1, 5);
	m_pAnimator->SetLooping(1, LTFALSE);
	m_fRate = 0.0f;
	m_fAccel = g_pCharacterSettings->m_fFlinchAccUp;
	m_bActive = LTTRUE;
	m_fTime = 0.1f;
}

void DHAIFlinch::Stop()
{
	m_pAnimator->SetWeightSet(1, 0);
	m_bActive = LTFALSE;
	m_Last.m_szAnim = LTNULL;
}

void DHAIFlinch::PlayHit()
{
	char* szAnim = GetHitAnim(&m_Hit);
	m_pAnimator->SetChanAnim(0, szAnim, LTFALSE);
	m_bHit = LTTRUE;
}

// A hit with a push: where the push ends, clipped to the AI's volume, and how long it takes
void DHAIFlinch::Hit(DHAIFlinchHit* pHit)
{
	m_fLastHit = -1e11f;
	m_bHit = LTTRUE;
	m_Hit = *pHit;

	int nCrouch = (m_Hit.m_nPose == 4) ? 4 : 0;
	if (m_Hit.m_nPose != 4 && !m_Hit.m_nSide)
	{
		m_Hit.m_nIndex = s_anFrontFlinch[GetRandom(0, 2)];
	}
	else
	{
		m_Hit.m_nIndex = m_Hit.m_nSide + nCrouch;
	}

	LTFLOAT fDist = m_afDist[m_Hit.m_nIndex];

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	LTRotation rRot;
	g_pLTServer->GetObjectRotation(m_hObject, &rRot);
	LTVector vU, vR, vF;
	g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

	LTVector vDest;
	if (m_Hit.m_nSide == 0)
	{
		vDest = vPos - vF * fDist;
	}
	else if (m_Hit.m_nSide == 1)
	{
		vDest = vPos + vF * fDist;
	}
	else if (m_Hit.m_nSide == 2)
	{
		vDest = vPos - vR * fDist;
	}
	else if (m_Hit.m_nSide == 3)
	{
		vDest = vPos + vR * fDist;
	}

	LTVector vOut;
	if (g_pDHAINodeMgr->ClipMove(&vPos, &vDest, &vOut))
	{
		LTVector vBack = vPos - vDest;
		vBack.Normalize();
		vOut = vOut + vBack;
		if (fDist * 0.5f > (vOut - vPos).Mag())
		{
			fDist = 0.0f;
		}

		m_Hit.m_vDest = vOut;
	}
	else
	{
		m_Hit.m_vDest = vDest;
	}

	m_Hit.m_fSpeed = m_afSpeed[m_Hit.m_nIndex];
	m_Hit.m_fDist = fDist;
	if (m_Hit.m_nMove != 2)
	{
		m_Hit.m_fTime = (fDist == 0.0f) ? 0.0f : fDist / (m_Hit.m_fSpeed * 0.001f);
	}
}

// ----------------------------------------------------------------------- //
// The side a hit came from: 0 the front, 1 the back, 2 and 3 the sides.
// Retail normalizes the forward vector twice and the right vector never.
int DH_HitSide(LTVector* pvDir, HOBJECT hObj)
{
	LTRotation rRot;
	g_pLTServer->GetObjectRotation(hObj, &rRot);
	LTVector vU, vR, vF;
	g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

	vF.y = 0.0f;
	vF.Normalize();
	vR.y = 0.0f;
	vF.Normalize();

	LTFLOAT fFwd = -(vF.x * pvDir->x + vF.z * pvDir->z + vF.y * pvDir->y);
	LTFLOAT fRight = -(vR.x * pvDir->x + vR.z * pvDir->z + vR.y * pvDir->y);
	LTFLOAT fAbsRight = (LTFLOAT)fabs(fRight);
	LTFLOAT fAbsFwd = (LTFLOAT)fabs(fFwd);
	if (fAbsFwd >= fAbsRight)
	{
		if (fFwd >= 0.0f) return 0;
		return 1;
	}

	return (fRight >= 0.0f) ? 2 : 3;
}

// ----------------------------------------------------------------------- //
// TerroristAI's.

// A hit from pvDir: flinch with a push (sTFLINCH) when nothing stops it,
// else flinch in place.
void TerroristAI::OnHitFrom(LTVector* pvDir)
{
	if (m_dwState3c00 & 0x8000000) return;

	m_pAnimator->m_fRate = 2.0f;
	if (!m_pHitbox) return;
	if (m_n3c18 <= -1 || m_n3c18 >= 100) return;
	int nGroup = DH_GetHitBoxGroup(m_pHitbox, m_n3c18);
	if (!nGroup) return;

	DHAIFlinchHit hit;
	DH_GetGroupName(m_pHitbox, nGroup);
	int nSide = DH_HitSide(pvDir, m_hObject);
	hit.m_nKind = DH_GetHitBoxGroup(m_pHitbox, m_n3c18);
	hit.m_nPose = m_n3dec;
	hit.m_nMove = m_dw3e38;
	hit.m_nSide = nSide;
	hit.m_fTime = m_f3e40;

	bool bDodging = m_Dodge.IsDodging() && m_Dodge.m_b20;
	bool bStill = (m_dw3e38 == 2);

	bool bHit = true;
	if (m_fTime - m_Flinch.m_fLastHit < 0.5f) bHit = false;
	if (m_Flinch.m_bHit) bHit = false;
	if (!g_nDHHitFlinch) bHit = false;
	if (m_eState == 0x20) bHit = false;
	if (bDodging) bHit = false;
	if (m_n3c38 == 0x1f) bHit = false;
	if (!m_bAnimUpdate) bHit = false;
	if (m_dw3df8) bHit = false;

	if (bHit)
	{
		m_Flinch.Hit(&hit);
		if (m_eState != 0x15 && m_n3c4c != 0x15)
		{
			if (!m_n3c4c)
			{
				m_n3c50 = m_eState;
			}
			else
			{
				m_n3c50 = m_n3c4c;
			}
		}

		SetNextState(0x15, 6);
	}

	bool bReact = true;
	if (bHit) bReact = false;
	if (bStill && m_bAnimUpdate) bReact = false;
	if (bDodging) bReact = false;
	if (m_n3c38 == 0x1f) bReact = false;
	if (m_dw3df8) bReact = false;

	if (bReact)
	{
		m_Flinch.React(&hit);
	}
}

// State 21, "sTFLINCH": the push and the hit reaction.
int TerroristAI::State_Flinch(int eMsg, int nParam)
{
	if (m_eState == 0x15)
	{
		switch (eMsg)
		{
			case 1:
			{
				m_dwState3c00 |= 0x8000;
				if (m_Flinch.m_Hit.m_nMove != 2 && m_Flinch.m_Hit.m_fDist != 0.0f)
				{
					SetMoveObject(0x1c);
					DH_UpdateMove();
					m_n3c58 = 0;
					SetCover(10, 3);
				}

				SendStateMessages(0x16, 0x80);
			}
			break;

			case 2:
			{
				if (m_Flinch.m_Hit.m_nMove != 2)
				{
					m_pAnimator->HideFor2();
					DH_StopMoving();
				}
				else
				{
					SendStateMessages(0x16, 0x80);
					m_pAnimator->HideFor2();
					UpdateMoveAnim();
				}

				m_dwState3c00 &= ~0x8000;
				m_n3c48 = m_n3c50;
				m_n3c50 = 0;
				m_Flinch.EndHit();
			}
			break;

			case 3:
			{
				if (m_fTime - m_Flinch.m_fLastHit < 0.5f) return 4;

				if (m_n3c34 == 1)
				{
					m_Flinch.PlayHit();
					m_Flinch.m_fHitTime = m_fTime;
				}
				else if (m_n3c34 == 2)
				{
					if (m_Flinch.m_Hit.m_nMove != 2 && m_Flinch.m_Hit.m_fDist != 0.0f)
					{
						if (!m_dw3e38) return 4;
					}
					else
					{
						Face(3);
						if (m_fTime > m_Flinch.m_fHitTime + 0.56) return 4;
					}
				}
			}
			break;

			case 7:
			{
				static DHAISchedule* sTFLINCH_Schedule = (g_apDHTerroristSchedules[8] = &s_FlinchSchedule);
				static const char* sTFLINCH = (g_aszDHTerroristStateNames[8] = "sTFLINCH");
			}
			break;
		}
	}

	return State_Dodge(eMsg, nParam);
}

