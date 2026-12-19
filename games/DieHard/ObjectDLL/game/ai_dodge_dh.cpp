// The AI dodge and TerroristAI's state sTDODGE: when the player aims at an AI's head or chest,
// it may step or roll aside along a two point path.

#include "terroristai_dh.h"
#include "iltmodel.h"
#include <math.h>
#include <stdlib.h>

int GetRandom(int min, int max);
LTFLOAT GetRandom(LTFLOAT min, LTFLOAT max);
LTBOOL DH_IsTeam1(HOBJECT hObj);
LTFLOAT DH_VectorYaw(LTVector* pvDir);
void DH_GetAimPos(HOBJECT hObj, LTVector* pvPos);

// The player
extern HOBJECT g_hDHPlayerObject;
// The player's last view yaw and pitch, from the client
extern LTFLOAT g_fDHPlayerYaw;
extern LTFLOAT g_fDHPlayerPitch;

// The dodge path's points as AddPoint writes them, and the flag that says a path was found
struct DHAIPathNode
{
	uint32		m_dw0;
	LTVector	m_vPos;
	int			m_nNext;
	uint32		m_dw14;
	uint32		m_dw18;
};

struct DHAIPathNodes
{
	DHAIPathNode	m_aNodes[500];
	uint8			m_Pad36b0[0x36d8 - 0x36b0];
	int				m_bFound;
	uint8			m_Pad36dc[0x36f4 - 0x36dc];
};

// A DHAIPath by name, because x64 makes its first member a pointer and moves its points 4 bytes in
#define DH_DODGE_NODES	m_aPoints
#define DH_DODGE_FOUND	m_n36d8
DHAIPath g_DHDodgePath;

// The dodge's tunables
LTFLOAT g_fDHDodgeCheckRate = 0.1f;
LTFLOAT g_fDHDodgeTryRate = 0.5f;
LTFLOAT g_fDHDodgeAimTime = 2.0f;
LTFLOAT g_fDHCrouchDodgeChance = 70.0f;
LTFLOAT g_fDHDodgeFireChance = 50.0f;
LTFLOAT g_fDHCrouchDodge3Chance = 70.0f;
LTFLOAT g_fDHDodgeAnimRate = 1.4f;
LTFLOAT g_fDHDodgeMoveRate = 0.15f;
LTFLOAT g_fDHDodgeHitTime = 0.3f;
LTFLOAT g_fDHDodgeFaceTime = 0.5f;
LTFLOAT g_fDHDodgeMoveTime = 0.3f;

// sTDODGE's schedule
static DHAIScheduleEntry s_aDodgeTasks[] = { { 3, 2 }, { 3, 50000 } };
static DHAISchedule s_DodgeSchedule = { s_aDodgeTasks, 2 };

void DHAIDodge::SetModel(CAIAnimButes* pModel)
{
	m_aKinds[0].m_szAnim = pModel->m_szCrouchDodgeL;
	m_aKinds[0].m_fB = pModel->m_fCrouchDodgeLDist;
	m_aKinds[0].m_fC = pModel->m_fCrouchDodgeLSpeed;
	m_aKinds[1].m_szAnim = pModel->m_szCrouchDodgeR;
	m_aKinds[1].m_fB = pModel->m_fCrouchDodgeRDist;
	m_aKinds[1].m_fC = pModel->m_fCrouchDodgeRSpeed;
	m_aKinds[2].m_szAnim = pModel->m_szCrouchDodgeL2;
	m_aKinds[2].m_fB = pModel->m_fCrouchDodgeL2Dist;
	m_aKinds[2].m_fC = pModel->m_fCrouchDodgeL2Speed;
	m_aKinds[3].m_szAnim = pModel->m_szCrouchDodgeR2;
	m_aKinds[3].m_fB = pModel->m_fCrouchDodgeR2Dist;
	m_aKinds[3].m_fC = pModel->m_fCrouchDodgeR2Speed;
	m_aKinds[4].m_szAnim = pModel->m_szStandDodgeLFire;
	m_aKinds[4].m_fB = pModel->m_fStandDodgeLFireDist;
	m_aKinds[4].m_fC = pModel->m_fStandDodgeLFireSpeed;
	m_aKinds[5].m_szAnim = pModel->m_szStandDodgeRFire;
	m_aKinds[5].m_fB = pModel->m_fStandDodgeRFireDist;
	m_aKinds[5].m_fC = pModel->m_fStandDodgeRFireSpeed;
	m_aKinds[6].m_szAnim = pModel->m_szStandDodgeL;
	m_aKinds[6].m_fB = pModel->m_fStandDodgeLDist;
	m_aKinds[6].m_fC = pModel->m_fStandDodgeLSpeed;
	m_aKinds[7].m_szAnim = pModel->m_szStandDodgeR;
	m_aKinds[7].m_fB = pModel->m_fStandDodgeRDist;
	m_aKinds[7].m_fC = pModel->m_fStandDodgeRSpeed;
	m_aKinds[8].m_szAnim = pModel->m_szCrouchDodgeL3;
	m_aKinds[8].m_fB = pModel->m_fCrouchDodgeL3Dist;
	m_aKinds[8].m_fC = pModel->m_fCrouchDodgeL3Speed;
	m_aKinds[9].m_szAnim = pModel->m_szCrouchDodgeR3;
	m_aKinds[9].m_fB = pModel->m_fCrouchDodgeR3Dist;
	m_aKinds[9].m_fC = pModel->m_fCrouchDodgeR3Speed;
}

// Which animation: kinds 0-3 and 8-9 crouched, 6-7 standing; the low bit
// is the side.
void DHAIDodge::ChooseKind()
{
	m_nKind = -1;

	if (m_bCrouched && m_b20 && m_nSide) m_nKind = 0;
	else if (m_bCrouched && m_b20 && !m_nSide) m_nKind = 1;
	else if (m_bCrouched && m_b28 && m_nSide) m_nKind = 2;
	else if (m_bCrouched && m_b28 && !m_nSide) m_nKind = 3;
	else if (m_bCrouched && m_b24 && m_nSide) m_nKind = 8;
	else if (m_bCrouched && m_b24 && !m_nSide) m_nKind = 9;
	else if (!m_bCrouched && m_nSide) m_nKind = 6;
	else if (!m_bCrouched && !m_nSide) m_nKind = 7;
}

// How the player aims at an object: 2 at its head, 1 at its chest, else 0

static int DH_PlayerAimsAt(HOBJECT hObj)
{
	LTVector vEye;
	DH_GetAimPos(g_hDHPlayerObject, &vEye);

	HMODELNODE hNode;
	g_pLTServer->GetModelLT()->GetNode(hObj, "Bip01 Head", hNode);
	LTransform tf;
	g_pLTServer->GetModelLT()->GetNodeTransform(hObj, hNode, tf, LTTRUE);
	LTVector vHead(tf.m_Pos);
	vHead.y -= 3.0f;

	g_pLTServer->GetModelLT()->GetNode(hObj, "Bip01 Spine1", hNode);
	g_pLTServer->GetModelLT()->GetNodeTransform(hObj, hNode, tf, LTTRUE);
	LTVector vChest(tf.m_Pos);
	vChest.y -= 8.0f;

	LTRotation rRot;
	g_pLTServer->SetupEuler(&rRot, g_fDHPlayerPitch, g_fDHPlayerYaw, 0.0f);
	LTVector vU, vR, vF;
	g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

	LTFLOAT fHead, fChest;
	fHead = fChest = 1000.0f;

	LTVector vDir = vHead - vEye;
	LTFLOAT fMag = (LTFLOAT)sqrt(vDir.Dot(vDir));
	if (fMag == 0.0f) fMag = 1.0f;
	vDir = vDir * (1.0f / fMag);
	LTFLOAT fDot = vDir.Dot(vF);
	LTFLOAT fAbs = (LTFLOAT)fabs(fDot);
	if (fAbs > 0.001f)
	{
		LTVector vAt;
		vAt = vF * (fMag / fDot) + vEye;
		fHead = (vAt - vHead).Mag();
	}

	vDir = vChest - vEye;
	fMag = (LTFLOAT)sqrt(vDir.Dot(vDir));
	if (fMag == 0.0f) fMag = 1.0f;
	vDir = vDir * (1.0f / fMag);
	fDot = vDir.Dot(vF);
	fAbs = (LTFLOAT)fabs(fDot);
	if (fAbs > 0.001f)
	{
		LTVector vAt;
		vAt = vF * (fMag / fDot) + vEye;
		fChest = (vAt - vChest).Mag();
	}

	if (fHead < 7.0f) return 2;
	if (fChest < 27.0f) return 1;
	return 0;
}

LTBOOL DHAIDodge::CanDodge(LTFLOAT fTime)
{
	if (fTime - m_f58 < m_f5c) return LTFALSE;
	if (fTime - m_f60 < m_f64) return LTFALSE;
	if (fTime - m_fLastCheck >= g_fDHDodgeCheckRate)
	{
		int nAim = DH_PlayerAimsAt(m_hObject);
		if (nAim == 2)
		{
			return m_bAimed = 1;
		}

		LTFLOAT fAimed = fTime - m_fStart;
		if (fAimed < g_fDHDodgeAimTime) return LTFALSE;

		m_fLastCheck = fTime;
		m_bAimed = 0;
		if (nAim == 1)
		{
			m_bAimed = 1;
		}
		else if (m_bHit == 1)
		{
			m_bAimed = 1;
		}
		else if (fAimed > g_fDHDodgeAimTime + g_fDHDodgeAimTime)
		{
			m_bAimed = 1;
		}
	}

	return m_bAimed;
}

LTBOOL DHAIDodge::DH_IsReady()
{
	if (m_bDodging) return LTFALSE;
	if (g_pLTServer->GetTime() < m_fNext) return LTFALSE;
	if (g_pLTServer->GetTime() < m_f64 + m_f60) return LTFALSE;
	return LTTRUE;
}

// Picks a way out from the states that allow one, plans it, and starts it.
LTBOOL DHAIDodge::TryDodge(LTFLOAT fTime, LTBOOL bCrouched)
{
	if (fTime - m_fLastTry < g_fDHDodgeTryRate) return LTFALSE;

	m_fLastTry = fTime;
	CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(m_hObject);

	int eState = pAI->GetState();
	if (eState != 0x17 && eState != 0x18 && eState != 0x1a && eState != 0x1e && eState != 0x1f) return LTFALSE;

	int eNext = pAI->GetNextState();
	if (eNext != 0 && eNext != 0x17 && eNext != 0x18 && eNext != 0x1a && eNext != 0x1e && eNext != 0x1f) return LTFALSE;

	int b20, b1c, b24;
	b20 = GetRandom(0.0f, 100.0f) < g_fDHCrouchDodgeChance ? 1 : 0;
	b1c = GetRandom(0.0f, 100.0f) < g_fDHDodgeFireChance ? 1 : 0;
	b24 = GetRandom(0.0f, 100.0f) < g_fDHCrouchDodge3Chance ? 1 : 0;
	if (DH_IsTeam1(m_hObject))
	{
		b20 = 0;
		b1c = 0;
	}

	int nDir = GetRandom(0, 1);
	int b28 = !b24;
	Setup(nDir, bCrouched, b1c, b20, b24, b28);
	pAI->DH_FollowPath(2, (DH_PATHARG)&g_DHDodgePath);
	if (!g_DHDodgePath.DH_DODGE_FOUND)
	{
		Setup(!nDir, bCrouched, b1c, b20, b24, b28);
		pAI->DH_FollowPath(2, (DH_PATHARG)&g_DHDodgePath);
		if (!g_DHDodgePath.DH_DODGE_FOUND) return LTFALSE;
	}

	m_vDest = pAI->m_vPos;
	int i = 0;
	do
	{
		if (g_DHDodgePath.DH_DODGE_NODES[i].m_nNext == -1)
		{
			m_vDest = g_DHDodgePath.DH_DODGE_NODES[i].m_vPos;
		}

		i = g_DHDodgePath.DH_DODGE_NODES[i].m_nNext;
	}
	while (i != -1);

	m_fStart = fTime;
	return m_bDodging = LTTRUE;
}

DHAIDodge::DHAIDodge()
{
	m_hObject = LTNULL;
	m_bDodging = LTFALSE;
}

void DHAIDodge::Init(HOBJECT hObj, LTBOOL bLoad)
{
	m_hObject = hObj;
	if (bLoad) return;

	m_bDodging = LTFALSE;
	m_fLastCheck = 0.0f;
	m_bHit = LTFALSE;
	m_bAimed = LTFALSE;
	m_fLastTry = 0.0f;
	m_fStart = 0.0f;
	m_fHitTime = 0.0f;
	m_fNext = 0.0f;
	m_fLastMove = 0.0f;
	m_f58 = 0.0f;
	m_f5c = GetRandom(0.5f, 2.0f);
	m_f64 = GetRandom(0.5f, 2.0f);
}

void DHAIDodge::SetHit(LTFLOAT fTime)
{
	m_bHit = LTTRUE;
	m_fHitTime = fTime;
}

LTBOOL DHAIDodge::Update(LTFLOAT fTime, LTFLOAT fFrameTime, LTBOOL bCrouched)
{
	if (!m_bDodging)
	{
		if (fTime - m_fHitTime > g_fDHDodgeHitTime)
		{
			m_bHit = LTFALSE;
		}

		if (CanDodge(fTime) && TryDodge(fTime, bCrouched))
		{
			CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(m_hObject);
			pAI->SetNextState(0x16, 6);
			return LTTRUE;
		}
	}

	return LTFALSE;
}

LTBOOL DHAIDodge::IsDodging()
{
	return m_bDodging;
}

LTFLOAT DHAIDodge::GetKindC()
{
	return m_aKinds[m_nKind].m_fC;
}

LTFLOAT DHAIDodge::GetKindB()
{
	return m_aKinds[m_nKind].m_fB;
}

int DHAIDodge::Setup(int nDir, LTBOOL bCrouched, int b1c, int b20, int b24, int b28)
{
	m_nDir = nDir;
	m_nSide = nDir;
	if (nDir == 2)
	{
		m_nSide = GetRandom(0, 1);
	}

	m_bCrouched = bCrouched;
	m_b24 = b24;
	m_b28 = b28;
	m_b1c = b1c;
	m_b20 = b20;

	if (bCrouched)
	{
		if (b20 && b1c) m_b1c = 0;
	}
	else if (b20)
	{
		m_b20 = 0;
	}

	if (b28 && b24) m_b28 = 0;
	if (!m_b28 && !b24) m_b24 = 1;
	if (!bCrouched && m_b28)
	{
		m_b28 = 0;
		m_b24 = 1;
	}

	if (m_b1c)
	{
		if (((TerroristAI*)g_pLTServer->HandleToObject(m_hObject))->DH_DropWeapon() < 5)
		{
			m_b1c = 0;
		}
	}

	ChooseKind();
	return 1;
}

// sTDODGE: play the kind's animation along the planned path, turned square to
// the way the player looks.
int TerroristAI::State_Dodge(int eMsg, int nParam)
{
	if (m_eState == 0x16)
	{
		switch (eMsg)
		{
			case 1:
			{
				m_dwState3c00 |= 0x18000;
				m_Path.Clear();
				m_Path.AddPoint(&m_vPos);
				m_Path.AddPoint(&m_Dodge.m_vDest);
				m_dw3dc4 = 0;
				m_dw3dc0 = 2;
				SetCover(3, 0);
				SendStateMessages(0x16, 0x80);
			}
			break;

			case 2:
			{
				m_dwState3c00 |= 0x8000;
				SendStateMessages(0x17, 0x80);
				DH_StopMoving();
				m_dwState3c00 &= ~0x18000;
				m_n3c48 = 0x1a;
				m_Dodge.Done();
			}
			break;

			case 3:
			{
				if (m_n3c34 == 0)
				{
					m_pAnimator->SetRate(g_fDHDodgeAnimRate);
					m_pAnimator->SetSkeleton(m_Dodge.m_aKinds[m_Dodge.m_nKind].m_szAnim, 0, 1);
					DH_SetAnimDirty();
				}
				else if (m_n3c34 == 1)
				{
					LTFLOAT fLeft = m_pAnimator->GetTimeLeft(0);
					if (fLeft < g_fDHDodgeFaceTime)
					{
						Face(1);
					}
					else
					{
						int nSide = m_Dodge.m_nSide;
						SetDestYaw(DH_VectorYaw(&m_v3e64) + (nSide ? 1 : -1) * MATH_HALFPI);
					}

					if (IsAnimDone(0)) return 4;

					if (m_Dodge.m_b1c || fLeft < g_fDHDodgeMoveTime)
					{
						if (CharacterAI::HasSense((void*)0x40) && m_fTime - m_Dodge.m_fLastMove > g_fDHDodgeMoveRate)
						{
							SetMoveTarget(2, 1);
							m_Dodge.m_fLastMove = m_fTime;
						}
					}
				}
			}
			break;

			case 7:
			{
				static DHAISchedule* sTDODGE_Schedule = (g_apDHTerroristSchedules[9] = &s_DodgeSchedule);
				static const char* sTDODGE = (g_aszDHTerroristStateNames[9] = "sTDODGE");
			}
			break;
		}
	}

	return State_Flash(eMsg, nParam);
}
