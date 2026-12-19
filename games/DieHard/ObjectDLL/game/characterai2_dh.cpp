// CharacterAI's second unit: movement along paths, the node claims, the state handlers and the property list

#include "characterai_dh.h"
#include "iltmodel.h"
#include "iltphysics.h"
#include "iltcommon.h"
#include <string.h>
#include <math.h>

// The "MarkDeathAll" flag
int g_bDHMarkDeathAll;

LTBOOL IsKindOf(HOBJECT hObj, const char* szClass);

// Lets a movement probe stop on the world and world models, never on the player.
bool DH_MoveFilterFn(HOBJECT hObj, void* pUserData)
{
	if (IsKindOf(hObj, "CPlayerObj")) return LTFALSE;

	if (g_pLTServer->Physics()->IsWorldObject(hObj) != LT_YES)
	{
		g_pLTServer->Common()->GetObjectType(hObj, (uint32*)&hObj);
		if ((uint32)(uintptr_t)hObj != OT_WORLDMODEL) return LTFALSE;
	}

	return LTTRUE;
}

void CharacterAI::SetMoveObject(int nObj)
{
	m_dw3dc0 = 0;
	m_dw3dc4 = nObj;
}

void CharacterAI::SetCover(int nCover, int nParam)
{
	m_dw3e3c = nCover;
	m_dw3e74 = nParam;
}

void CharacterAI::DH_UpdateMove()
{
	if (m_n3c60 == 6) return;
	if (!m_dw3dc4) return;

	DH_FollowPath(m_dw3dc4, 0);
	m_dw3dc4 = 0;

	if (!m_Path.m_n36d8)
	{
		m_n3c58 = 8;
	}

	DH_CHECK_PATH(m_Path);
}

void CharacterAI::BuildPath(void* pFrom, void* pTo)
{
	OnBuildPath();

	uint32 dwResult;
	{
		DHAIPathQuery Query((LTVector*)pFrom, (LTVector*)pTo, 0, 0);
		Query.m_szName = m_szName;
		if (m_Targets.m_nCount)
		{
			Query.m_pTargets = &m_Targets;
		}

		dwResult = g_pDHAINodeMgr->FindPath(&Query, &m_Path);
	}

	if (dwResult & 0x10000000)
	{
		m_dw3dc0 = 0x1b;
	}
	else
	{
		LTVector vDims(0.0f, m_fDimsY, 0.0f);
		m_Path.Smooth(&vDims, 0, (~m_dwState3c00 >> 16) & 1);
		ClaimPathNodes();
		m_dw3dc0 = 1;
		m_v4184 = m_Path.m_vEnd;
	}

	DH_CHECK_PATH(m_Path);
}


// DH_FollowPath's view of a few out-of-line helpers.
LTFLOAT GetRandom(LTFLOAT min, LTFLOAT max);
int GetRandom(int min, int max);
int DH_ClampToVolume(LTVector* pvPos);							// ai_math_dh.cpp
LTBOOL DH_SnapToDoor(LTVector* pvPos, int* pnVolume);			// ai_search_dh.cpp
LTBOOL IsAI(HOBJECT hObj);
void DH_GetPlayerMoveDir(LTVector* pvDir);						// aiglue_dh.cpp
LTBOOL DH_IsInFire(HOBJECT hObj);	// aiglue_dh.cpp; passed a position here

// prox_min, which the attribute copy writes as a dword
#define DH_PROX_MIN		DH_AI_PROXMIN

// The path DH_FollowPath fills: its second argument, which it overwrites.
#define DH_PATH			((DHAIPath*)n)

// Plans a path to a move target (2-32) into n's DHAIPath, or m_Path when n is 0: picks the target's point
// by the target's rule, asks the node manager for the path from the AI's position (or the door node m_n3e80's
// near side), smooths it and applies the target's trim. Target 4 plans for itself. A target that cannot be
// placed sets m_dw3dc0 to 0x1b when the path is m_Path.
void CharacterAI::DH_FollowPath(int nTarget, DH_PATHARG n)
{
	if (!n) n = (DH_PATHARG)&m_Path;

	int nMove = nTarget;
	if (DH_PATH == &m_Path) m_dw3dc0 = nTarget;

	DHAIPathQuery Query;
	LTRotation rRot;
	LTVector vUp, vRight, vForward;
	g_pLTServer->GetObjectRotation(m_hObject, &rRot);
	g_pLTServer->GetRotationVectors(&rRot, &vUp, &vRight, &vForward);

	Query.m_dwFlags = 0;
	Query.m_szName = m_szName;
	if (m_Targets.m_nCount)
	{
		Query.m_pTargets = &m_Targets;
	}

	if (m_n3e80 != -1)
	{
		DHAINode* pNode = g_pDHAINodeMgr->GetNode(m_n3e80);
		if (pNode->m_avSide[0].DistSqr(m_vPos) < pNode->m_avSide[1].DistSqr(m_vPos))
		{
			m_vPos = Query.m_vFrom = pNode->m_avEntry[0];
		}
		else
		{
			m_vPos = Query.m_vFrom = pNode->m_avEntry[1];
		}
	}
	else
	{
		Query.m_vFrom = m_vPos;
	}

	int nVolume = DH_ClampToVolume(&Query.m_vFrom);
	if (nVolume == -1)
	{
		Query.m_vFrom = m_vPos;
		if (!DH_SnapToDoor(&Query.m_vFrom, &nVolume))
		{
			if (DH_PATH == &m_Path) m_dw3dc0 = 0x1b;
			nTarget = 0;
		}
	}

	uint32 dwResult;
	switch (nTarget)
	{
		// Anywhere: a random point inside the bounds of every volume, until
		// one has a node near it and a path.
		case 25:
		{
			uint32 dwPath;
			{
				LTVector vMin(1.0e11f, 1.0e11f, 1.0e11f);
				LTVector vMax(-1.0e11f, -1.0e11f, -1.0e11f);
				int nTries = 0;
				int nGuard = 0;
				for (int i = 0; i < g_pDHAINodeMgr->m_nVolumes; i++)
				{
					if (nGuard++ > 1000) break;

					DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(i);
					if (vMin.x > pVolume->m_Poly.m_vMin.x) vMin.x = pVolume->m_Poly.m_vMin.x;
					if (vMin.y > pVolume->m_Poly.m_vMin.y) vMin.y = pVolume->m_Poly.m_vMin.y;
					if (vMin.z > pVolume->m_Poly.m_vMin.z) vMin.z = pVolume->m_Poly.m_vMin.z;
					if (vMax.x < pVolume->m_Poly.m_vMax.x) vMax.x = pVolume->m_Poly.m_vMax.x;
					if (vMax.y < pVolume->m_Poly.m_vMax.y) vMax.y = pVolume->m_Poly.m_vMax.y;
					if (vMax.z < pVolume->m_Poly.m_vMax.z) vMax.z = pVolume->m_Poly.m_vMax.z;
				}

				do
				{
					int nNode = -1;
					LTVector vPoint;
					for (int j = 0; j < 10; j++)
					{
						// The draws in retail's order, last argument first, because Clang evaluates arguments left to right
						const LTFLOAT fDHArg1_z = (LTFLOAT)(GetRandom(vMin.z, vMax.z));
						const LTFLOAT fDHArg1_x = (LTFLOAT)(GetRandom(vMin.x, vMax.x));
						vPoint.Init(fDHArg1_x, 0.0f, fDHArg1_z);
						for (int k = 0; k < 3; k++)
						{
							vPoint.y = GetRandom(vMin.y, vMax.y);
							nNode = g_pDHAINodeMgr->FindNearestNode(&vPoint);
							if (nNode != -1) break;
						}
						if (nNode != -1) break;
					}
					if (nNode == -1)
					{
						nTries++;
						continue;
					}

					Query.m_vTo = vPoint;
					Query.m_dwFlags = 0x18;
					dwPath = g_pDHAINodeMgr->FindPath(&Query, &m_Path);
					if (!(dwPath & 0x10000000)) break;
					nTries += 30;
				}
				while (nTries < 100);
			}

			// A target that is not one, and no place found: retail's default label sits inside this test
			if (dwPath & 0x10000000)
			{
		default:
				if (DH_PATH == &m_Path) m_dw3dc0 = 0x1b;
				nTarget = 0;
			}
			break;
		}

		// A random point in the volume m_n3bd8.
		case 26:
		{
			DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(m_n3bd8);
			pVolume->RandomPoint(&Query.m_vTo);
			break;
		}

		// Near the center of the door region m_n3e9c's list m_n3ea0, 60-200
		// away on each axis.
		case 24:
		{
			DHAIRegion* pRegion = g_pDHAINodeMgr->GetNode(m_n3e9c)->m_pRegion;
			LTVector vCenter;
			if (!pRegion->GetCenter(&vCenter, m_n3ea0)) goto nopath;

			for (int k = 0; k < 20; k++)
			{
				LTFLOAT fX = GetRandom(0, 1) ? GetRandom(60.0f, 200.0f) : GetRandom(-60.0f, -200.0f);
				LTFLOAT fZ = GetRandom(0, 1) ? GetRandom(60.0f, 200.0f) : GetRandom(-60.0f, -200.0f);
				Query.m_vTo = LTVector(vCenter.x + fX, vCenter.y, vCenter.z + fZ);
				g_pDHAIMgr->Spread(m_hObject, &Query.m_vTo, 10);
				if (g_pDHAINodeMgr->FindNearestNode(&Query.m_vTo) != -1)
				{
					Query.m_dwFlags = 20;
					goto makepath;
				}
			}
			goto nopath;
		}

		// Within prox_min-prox_max of the target, across the line to it.
		case 23:
		{
			LTVector vTarget;
			g_pLTServer->GetObjectPos(m_pMemory->GetTarget(), &vTarget);
			LTFLOAT& fMin = DH_PROX_MIN;
			LTFLOAT& fMax = m_f3bf4;
			LTFLOAT fMid = (fMin + fMax) * 0.5f;
			LTFLOAT fSpan = fMax - fMin;
			LTFLOAT fHalf = fSpan * 0.5f;
			LTVector vDir; vDir = m_vPos - vTarget;
			vDir.y = 0.0f;
			vDir.Normalize();
			LTVector vSide; vSide = vDir.Cross(LTVector(0.0f, 1.0f, 0.0f));
			LTVector vBase; vBase = vDir * fMid + vTarget;

			for (int k = 0; k < 5; k++)
			{
				LTFLOAT fA = GetRandom(-fSpan, fSpan);
				LTFLOAT fB = GetRandom(-fHalf, fHalf);
				Query.m_vTo = vBase + vSide * fA + vDir * fB;
				g_pDHAIMgr->Spread(m_hObject, &Query.m_vTo, 5);
				if (g_pDHAINodeMgr->FindNearestNode(&Query.m_vTo) != -1)
				{
					Query.m_dwFlags = 0;
					if (g_pDHAINodeMgr->GetVolume(nVolume)->IsLit()) Query.m_dwFlags &= ~0x10;
					goto makepath;
				}
			}
			goto nopath;
		}

		// Backwards, 50-100, with a path of two points.
		case 4:
		{
			LTRotation rRot2;
			LTVector vU, vR, vF;
			g_pLTServer->GetObjectRotation(m_hObject, &rRot2);
			g_pLTServer->GetRotationVectors(&rRot2, &vU, &vR, &vF);
			LTVector vBack; vBack = -vForward;

			for (int k = 0; k < 5; k++)
			{
				int j = 0;
				for (;;)
				{
					LTFLOAT fDist = GetRandom(50.0f, 100.0f);
					Query.m_vTo = vBack * fDist + Query.m_vFrom;
					g_pDHAIMgr->Spread(m_hObject, &Query.m_vTo, 5);
					if (g_pDHAINodeMgr->FindNearestNode(&Query.m_vTo) != -1) break;
					if (++j >= 5) { if (DH_PATH == &m_Path) m_dw3dc0 = 0x1b; nTarget = 0; goto makepath; }
				}

				Query.m_dwFlags |= 0x18;
				if (g_pDHAINodeMgr->GetVolume(nVolume)->IsLit()) Query.m_dwFlags &= ~0x10;

				uint32 dwState = m_dwState3c00;
				m_dwState3c00 &= ~0x40;
				DH_FindFloor(&Query.m_vFrom);
				DH_FindFloor(&Query.m_vTo);
				m_dwState3c00 = dwState;
				DH_StateExit();
				dwResult = g_pDHAINodeMgr->FindPath(&Query, &m_Path);
				if (m_Path.m_nCount == 2 && dwResult != 0x10000000) break;
			}
			break;
		}

		// A dodge sideways: the dodge kind's distance along the right vector.
		case 2:
		{
			LTVector vTarget;
			g_pLTServer->GetObjectPos(m_pMemory->GetTarget(), &vTarget);
			vTarget.DistSqr(m_vPos);

			int k = 0;
			do
			{
				LTFLOAT fB = m_Dodge.GetKindB();
				LTFLOAT fAbsB = (LTFLOAT)fabs(fB);
				GetRandom(-10.0f, 10.0f);
				LTVector vOff; vOff = vRight * fB;
				Query.m_vTo = vOff + Query.m_vFrom;
				g_pDHAIMgr->Spread(m_hObject, &Query.m_vTo, 5);

				LTVector vA = Query.m_vFrom;
				vA.y = 0.0f;
				LTVector vB = Query.m_vTo;
				vB.y = 0.0f;
				LTFLOAT fErr = (LTFLOAT)fabs(vA.Dist(vB) - fAbsB);
				if (fErr > 0.1f)
				{
					LTVector vDir; vDir = vB - vA;
					vDir.Normalize();
					vB = vDir * fAbsB + vA;
					Query.m_vTo.x = vB.x;
					Query.m_vTo.z = vB.z;
				}

				if (g_pDHAINodeMgr->FindNearestNode(&Query.m_vTo) != -1)
				{
					Query.m_dwFlags |= 0x18;
					if (g_pDHAINodeMgr->GetVolume(nVolume)->IsLit()) Query.m_dwFlags &= ~0x10;
					goto makepath;
				}
			}
			while (++k < 5);
			goto nopath;
		}

		// The target, or the last target when it is an AI.
		case 31:
		case 32:
		{
			HOBJECT hTarget = m_pMemory->GetTarget();
			if (!hTarget)
			{
				HOBJECT hLast = m_pMemory->GetLastTarget();
				if (!IsAI(hLast)) goto nopath;
				Query.m_vTo = ((CharacterAI*)g_pLTServer->HandleToObject(hLast))->m_vPos;
			}
			else
			{
				if (!g_pDHAIMgr->m_aSources[0].GetPosOf(hTarget, &Query.m_vTo))
				{
					LTVector vPos;
					g_pLTServer->GetObjectPos(hTarget, &vPos);
					goto nopath;
				}
			}

			LTVector vSave; vSave = Query.m_vTo;
			g_pDHAIMgr->Spread(m_hObject, &Query.m_vTo, 5);
			if (g_pDHAINodeMgr->FindNearestNode(&Query.m_vTo) != -1) break;
			Query.m_vTo = vSave;
			break;
		}

		// The memory's current target.
		case 20:
		{
			HOBJECT hTarget = m_pMemory->m_hTarget;
			if (!g_pDHAIMgr->m_aSources[0].GetPosOf(hTarget, &Query.m_vTo))
			{
				LTVector vPos;
				g_pLTServer->GetObjectPos(hTarget, &vPos);
				goto nopath;
			}

			LTVector vSave; vSave = Query.m_vTo;
			g_pDHAIMgr->Spread(m_hObject, &Query.m_vTo, 5);
			if (g_pDHAINodeMgr->FindNearestNode(&Query.m_vTo) != -1) break;
			Query.m_vTo = vSave;
			break;
		}

		case 19:
			Query.m_dwFlags |= 2;

		case 5:
		case 14:
		case 15:
		{
			HOBJECT hTarget = m_pMemory->GetTarget();
			if (!hTarget)
			{
				HOBJECT hLast = m_pMemory->GetLastTarget();
				if (!IsAI(hLast)) goto nopath;
				Query.m_vTo = ((CharacterAI*)g_pLTServer->HandleToObject(hLast))->m_vPos;
			}
			else
			{
				if (!g_pDHAIMgr->m_aSources[0].GetPosOf(hTarget, &Query.m_vTo))
				{
					LTVector vPos;
					g_pLTServer->GetObjectPos(hTarget, &vPos);
					goto nopath;
				}
			}

			LTVector vSave; vSave = Query.m_vTo;
			g_pDHAIMgr->Spread(m_hObject, &Query.m_vTo, 5);
			if (g_pDHAINodeMgr->FindNearestNode(&Query.m_vTo) != -1) break;
			Query.m_vTo = vSave;
			break;
		}

		// Ahead of the target, 50-110 along its forward vector and up to 30
		// to either side.
		case 21:
		{
			HOBJECT hTarget = m_pMemory->m_hTarget;
			if (!g_pDHAIMgr->m_aSources[0].GetPosOf(hTarget, &Query.m_vTo)) goto nopath;

			LTVector vSave; vSave = Query.m_vTo;
			for (int k = 0; k < 5; k++)
			{
				LTRotation rRot2;
				LTVector vU, vR, vF;
				g_pLTServer->GetObjectRotation(hTarget, &rRot2);
				g_pLTServer->GetRotationVectors(&rRot2, &vU, &vR, &vF);
				Query.m_vTo += vF * (GetRandom(-50.0f, 10.0f) + 100.0f);
				Query.m_vTo += vR * GetRandom(-30.0f, 30.0f);
				g_pDHAIMgr->Spread(m_hObject, &Query.m_vTo, 5);
				if (g_pDHAINodeMgr->FindNearestNode(&Query.m_vTo) != -1) goto makepath;
				Query.m_vTo = vSave;
			}
			goto nopath;
		}

		// Flanking the player: nine points beside and ahead of where it is
		// heading, the first with a node.
		case 17:
		{
			LTFLOAT fDist = g_pPlayerButes->m_fAvoidPlayerWidth;
			LTVector vPlayer;
			g_pDHAIMgr->m_aSources[0].GetPosOf(m_pMemory->m_hLastTarget, &vPlayer);
			LTVector vMove;
			DH_GetPlayerMoveDir(&vMove);
			vMove.Normalize();
			LTVector vPerp(-vMove.z, 0.0f, vMove.x);
			vPerp.Normalize();

			LTVector vRel; vRel = m_vPos - vPlayer;
			LTVector vToMe(vRel.x, 0.0f, vRel.z);
			vToMe.Normalize();
			if (vToMe.Dot(vPerp) < 0.0f) vPerp = -vPerp;

			LTFLOAT fProj = vRel.x * vMove.x + vMove.z * vRel.z;
			LTVector vAhead; vAhead = vMove * fProj + vPlayer;

			LTVector av[9];
			LTVector vSide; vSide = vPerp * fDist + vAhead;
			LTVector vFwd; vFwd = vMove * fDist;
			av[0] = vSide;
			av[1] = vSide + vFwd;
			av[2] = vSide - vFwd;
			vSide = -vPerp * fDist + vAhead;
			av[3] = vSide;
			av[4] = vSide + vFwd;
			av[5] = vSide - vFwd;
			av[6] = vFwd + vAhead;
			av[7] = vFwd * 2.0f + vAhead;
			av[8] = vFwd * 3.0f + vAhead;

			for (int k = 0; k < 9; k++)
			{
				if (g_pDHAINodeMgr->DH_FindNode(&av[k]) != -1)
				{
					Query.m_vTo = av[k];
					goto makepath;
				}
			}
			goto nopath;
		}

		case 8:
			Query.m_vTo = m_v3c6c;
			break;

		// Cover from where the target was last seen, near CoverPos when the
		// AI has one.
		case 6:
		{
			LTVector vLast; vLast = m_vLastSeen;
			m_Cover.m_pTargets = &m_Targets;
			m_Cover.m_bFound = 1;
			if (m_fCoverRadius != 0.0f)
			{
				m_Cover.m_vFrom = m_vCoverPos;
				m_Cover.m_dwMode |= 4;
				m_Cover.m_fRadius = m_fCoverRadius;
				m_Cover.m_fPenalty = m_fCoverPenalty;
			}
			else
			{
				m_Cover.m_vFrom = Query.m_vFrom;
			}
			m_Cover.m_vThreat = vLast;
			m_Cover.m_dwMode = 0;
			m_Cover.m_dwFlags = 0;
			if (g_pDHAINodeMgr->GetVolume(nVolume)->IsLit()) m_Cover.m_dwFlags &= ~0x10;
			m_Cover.m_fMin = DH_PROX_MIN;
			m_Cover.m_fMax = m_f3bf4;
			m_Cover.m_hTarget = m_pMemory->GetTarget();
			LTBOOL bFound = g_pDHAINodeMgr->FindCover(&m_Cover);
			if (m_Cover.m_bFound) SetFlag(1);
			if (!bFound) goto nopath;

			Query.m_vTo = m_Cover.m_Point.m_vPos;
			Query.m_dwFlags |= m_Cover.m_dwFlags;
			break;
		}

		// Cover from the last sighting, from where the AI is.
		case 22:
		{
			LTVector vLast; vLast = m_vLastSeen;
			m_Cover.m_bFound = 1;
			m_Cover.m_pTargets = &m_Targets;
			m_Cover.m_vFrom = Query.m_vFrom;
			m_Cover.m_vThreat = vLast;
			m_Cover.m_dwFlags = 0;
			m_Cover.m_fMin = DH_PROX_MIN;
			m_Cover.m_dwMode = 1;
			m_Cover.m_fMax = m_f3bf4;
			m_Cover.m_hTarget = m_pMemory->GetTarget();
			if (!g_pDHAINodeMgr->FindCover(&m_Cover)) goto nopath;

			Query.m_vTo = m_Cover.m_Point.m_vPos;
			Query.m_dwFlags |= m_Cover.m_dwFlags;
			break;
		}

		case 13:
		nopath:
			if (DH_PATH == &m_Path) m_dw3dc0 = 0x1b;
			goto nopath2;

		// Where the flinch's push ends.
		case 28:
			m_Flinch.GetDest(&Query.m_vTo);
			break;

		// Away from m_v3c84: 200-500 back and up to 50 aside, off fire.
		case 29:
		{
			LTVector vAway; vAway = m_v3c84 - m_vPos;
			LTVector vDir; vDir = vAway;
			vDir.y = 0.0f;
			vDir.Normalize();

			bool bFound = false;
			int k = 0;
			do
			{
				LTVector vBack = -vDir;
				vAway.x = vDir.z;
				vAway.z = -vDir.z;
				LTFLOAT fBack = GetRandom(200.0f, 500.0f);
				LTFLOAT fSide = GetRandom(-50.0f, 50.0f);
				LTVector vSide(fSide * vAway.x, 0.0f, fSide * vAway.z);
				LTVector vTest; vTest = vBack * fBack + m_vPos + vSide;
				if (g_pDHAINodeMgr->FindNearestNode(&vTest) != -1 && !DH_IsInFire((HOBJECT)&vTest))
				{
					Query.m_vTo = vTest;
					bFound = true;
					break;
				}
			}
			while (++k < 10);

			Query.m_dwFlags = 0;
			if (!bFound) { if (DH_PATH == &m_Path) m_dw3dc0 = 0x1b; nTarget = 0; goto makepath; }
			break;
		}

		// Down the slope of the AI's volume: from the mean of its low points,
		// across to the AI's line, 50 along the slope.
		case 30:
		{
			DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(nVolume);
			int i;
			LTFLOAT fLow = 1.0e11f;
			LTFLOAT fHigh = -1.0e11f;
			int nGuard = 0;
			for (i = 0; i < pVolume->m_Poly.GetCount(); i++)
			{
				if (nGuard++ > 1000) break;

				LTVector* pv = pVolume->m_Poly.GetPoint(i);
				if (pv->y < fLow) fLow = pv->y;
				if (pv->y > fHigh) fHigh = pv->y;
			}
			fLow += 30.0f;
			fHigh -= 30.0f;

			int nLow = 0;
			int nHigh = 0;
			nGuard = 0;
			LTVector vLow(0.0f, 0.0f, 0.0f);
			LTVector vHigh(0.0f, 0.0f, 0.0f);
			for (i = 0; i < pVolume->m_Poly.GetCount(); i++)
			{
				if (nGuard++ > 1000) break;

				LTVector* pv = pVolume->m_Poly.GetPoint(i);
				if (pv->y < fLow)
				{
					vLow += *pv;
					nLow++;
				}
				if (pv->y > fHigh)
				{
					vHigh += *pv;
					nHigh++;
				}
			}

			LTVector vLowC; vLowC = vLow * (1.0f / nLow);
			LTVector vHighC; vHighC = vHigh * (1.0f / nHigh);
			LTVector vSlope; vSlope = vLowC - vHighC;
			vSlope.Normalize();
			LTVector vAcross; vAcross = vSlope.Cross(LTVector(0.0f, 1.0f, 0.0f));
			LTVector vFlat; vFlat = vSlope;
			vFlat.y = 0.0f;
			vFlat.Normalize();

			LTFLOAT fD = (m_vPos - vLowC).Dot(vAcross);
			Query.m_dwFlags = 0;
			Query.m_vTo = vAcross * fD + vLowC + vFlat * 50.0f;
			break;
		}
	}
makepath:

	if (!nTarget)
	{
	nopath2:
		dwResult = 0x10000000;
	}
	else if (nTarget != 4)
	{
		uint32 dwState = m_dwState3c00;
		m_dwState3c00 &= ~0x40;
		DH_FindFloor(&Query.m_vFrom);
		DH_FindFloor(&Query.m_vTo);
		m_dwState3c00 = dwState;
		DH_StateExit();
		dwResult = g_pDHAINodeMgr->FindPath(&Query, DH_PATH);
	}

	uint32 dwFail = dwResult & 0x10000000;
	if (dwFail)
	{
		if (DH_PATH == &m_Path) m_dw3dc0 = 0x1b;
		if (nMove == 6) ClearFlag(1);
	}

	if ((dwResult & 1) && !dwFail)
	{
		if (DH_PATH == &m_Path) m_dw3dc0 = nMove;

		LTVector vDims(0.0f, m_fDimsY, 0.0f);
		DH_PATH->Smooth(&vDims, 1, (~m_dwState3c00 >> 16) & 1);

		if (nMove == 2)
		{
			if (!DH_PATH->IsStraight())
			{
				if (DH_PATH == &m_Path) m_dw3dc0 = 0x1b;
				dwResult |= 0x10000000;
			}
		}
		else if (nMove == 14 || nMove == 20)
		{
			DH_PATH->Trim(m_hObject, 90.0f);
		}
		else if (nMove == 15)
		{
			DH_PATH->Trim(m_hObject, 290.0f);
		}
		else if (nMove == 19)
		{
			DH_PATH->StopAtBlocked(m_hObject, 1);
		}
		else if (nMove == 6)
		{
			if (m_dw3bfc == 1 || m_dw3bfc == 2) g_pDHAINodeMgr->Release(&m_Cover.m_Point);
			m_dw3bfc = 1;
			g_pDHAINodeMgr->Claim(&m_Cover.m_Point);
		}

		if (m_n3e80 != -1) m_n3e80 = -1;
		if (DH_PATH == &m_Path) ClaimPathNodes();
	}

	if ((dwResult & 1) && !(dwResult & 0x10000000))
	{
		DH_PATH->m_n36d8 = 1;
	}
	else
	{
		DH_PATH->m_n36d8 = 0;
	}
}

// Lets go of the nodes ClaimPathNodes took.
void CharacterAI::DH_StateExit()
{
	if (!g_pDHAINodeMgr) return;
	if (!g_pDHAINodeMgr->IsActive()) return;
	if (!g_pDHAINodeMgr->m_dw114) return;

	int nGuard = 0;
	for (int i = 0; i < m_nClaimed; i++)
	{
		if (nGuard++ > 1000) break;

		DHAINode* pNode = g_pDHAINodeMgr->GetNode(m_anClaimed[i]);
		if (pNode)
		{
			pNode->m_dwFlags &= ~0x20;
		}
	}

	m_nClaimed = 0;
	m_dw3dfc = 0;
}

// ---------------------------------------------------------------------------
// Walking a path.
// ---------------------------------------------------------------------------

// The move's acceleration per unit of top speed
LTFLOAT g_fDHMoveAccel = 3.0f;

// Slot 24 unless the AI keeps its animation (m_dwState3c00 bit 0x8000)
#define DH_IDLE()	if (!(m_dwState3c00 & 0x8000)) UpdateMoveAnim()

int GetRandom(int min, int max);
LTFLOAT DH_VectorYaw(LTVector* pvDir);
LTFLOAT DH_YawTo(HOBJECT hFrom, HOBJECT hTo);
LTFLOAT DH_YawToPos(HOBJECT hFrom, LTVector* pvPos);
LTBOOL DH_VolumeYaw(LTVector* pvPos, LTFLOAT* pfYaw);
void DH_GetPlayerViewPos(LTVector* pvPos);
void DH_DamageObject(HOBJECT hObj, LTVector vDir);


// Retail expands MagSqr in place here
inline LTFLOAT DH_MagSqr(const LTVector& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }

// Takes the nodes about every door and node point on m_Path (flags 0x10),
// at most ten, so that no other AI plans through them: the nodes of the
// volume on the door's lit side (or its far side), flag 0x20.
void CharacterAI::ClaimPathNodes()
{
	int i = 0;
	int nGuard = 0;
	while (i != -1)
	{
		if (nGuard++ > 1000) return;

		if (!(m_Path.m_aPoints[i].m_dwFlags & 0x10))
		{
			i = m_Path.m_aPoints[i].m_nNext;
			continue;
		}

		{
			DHAINode* pNode = g_pDHAINodeMgr->GetNode(m_Path.m_aPoints[i].m_nNode);
			if (!(pNode->m_dwFlags & 0x20) && (pNode->m_dwFlags & 0x18))
			{
				int nVolume = pNode->m_anVolumes[0];
				if (!g_pDHAINodeMgr->GetVolume(nVolume)->IsLit())
				{
					nVolume = pNode->m_anVolumes[1];
				}

				DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(nVolume);
				int nGuard2 = 0;
				for (int j = 0; j < pVolume->m_nNodes; j++)
				{
					if (nGuard2++ > 1000) break;

					DHAINode* pOther = g_pDHAINodeMgr->GetNode(pVolume->GetNodeId(j));
					if (!(pOther->m_dwFlags & 0x20))
					{
						pOther->m_dwFlags |= 0x20;
						m_anClaimed[m_nClaimed] = pOther->m_nId;
						if (++m_nClaimed >= 10) return;
					}
				}
			}
		}

		i = m_Path.m_aPoints[i].m_nNext;
	}
}

// Slot 24: the move's facing and animation. Faces the move (3), away from
// it (4) or the target (1), or the slope's yaw on a slope point; then, by
// the move, plays the slope, door, idle, walk or run skeleton.
void CharacterAI::UpdateMoveAnim()
{
	LTFLOAT fYaw = m_fDestYaw;
	if (m_dw3e38 && m_dw3e74)
	{
		if (m_dw3e74 == 3)
		{
			fYaw = DH_VectorYaw(&m_v3e64);
		}
		else if (m_dw3e74 == 4)
		{
			LTVector vBack = -m_v3e64;
			fYaw = DH_VectorYaw(&vBack);
		}
		else if (m_dw3e74 == 1)
		{
			fYaw = DH_YawTo(m_hObject, m_pMemory->GetTarget());
		}
	}

	if (m_dw3df8)
	{
		fYaw = m_f3e00;
	}

	SetDestYaw(fYaw);

	CAIAnimButes* pAnims;
	if (m_dw3df8)
	{
		if (m_dw3e38)
		{
			m_pAnimator->m_dw90 = 0;
			m_pAnimator->SetRate(m_pAttrib->afValues[AIP_SPEEDLADDER]);
			m_pAnimator->SetSkeleton(m_dw3e04 ? DH_AI_MODEL8->m_szClimbU : DH_AI_MODEL8->m_szClimbD, 1, 0);
			m_pAnimator->SetRate(1.0f);
			return;
		}
		else
		{
			m_pAnimator->m_dw90 = 0;
			m_pAnimator->SetRate(1.0f);
			m_pAnimator->SetAnim(DH_AI_MODEL8->m_szClimbI, 1);
			return;
		}
	}
	else if (m_pRegion)
	{
		m_pAnimator->SetRate(1.0f);
		if (m_n4160)
		{
			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCowerStandI, 1, 0);
		}
		else
		{
			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szStandAtDoor, 1, 0);
		}
		return;
	}
	else if (!m_dw3e38)
	{
		m_pAnimator->SetRate(1.0f);
		if (m_n4160)
		{
			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCowerStandI, 1, 0);
		}
		else
		{
			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
		}
		return;
	}
	else if (m_dw3e38 == 1 || m_dw3e38 == 12)
	{
		m_pAnimator->SetRate(1.0f);
		m_pAnimator->SetRate(m_pAttrib->afValues[AIP_SPEEDWALK]);
		if (m_bWalkAnim)
		{
			m_pAnimator->SetSkeleton(m_szWalkAnim, 1, 0);
		}
		else if (m_n4160)
		{
			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCowerWalkF, 1, 0);
		}
		else
		{
			char* szAnim = m_pAnimator->GetAnim();
			pAnims = DH_AI_MODEL8;
			for (int i = 0; i < pAnims->m_nWalkFCount; i++)
			{
				if (!strcmp(pAnims->m_aszWalkF[i], szAnim)) goto Done;
				pAnims = DH_AI_MODEL8;
			}

			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszWalkF[GetRandom(0, DH_AI_MODEL8->m_nWalkFCount - 1)], 1, 0);
		}
		m_pAnimator->SetRate(1.0f);
		return;
	}
	else if (m_dw3e38 == 2)
	{
		m_pAnimator->SetRate(1.0f);
		m_pAnimator->SetRate(m_pAttrib->afValues[AIP_SPEEDRUN]);
		if (m_bRunAnim)
		{
			m_pAnimator->SetSkeleton(m_szRunAnim, 1, 0);
		}
		else if (m_n4160)
		{
			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_szCowerRunF, 1, 0);
		}
		else
		{
			char* szAnim = m_pAnimator->GetAnim();
			pAnims = DH_AI_MODEL8;
			for (int i = 0; i < pAnims->m_nRunFCount; i++)
			{
				if (!strcmp(pAnims->m_aszRunF[i], szAnim)) goto Done;
				pAnims = DH_AI_MODEL8;
			}

			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszRunF[GetRandom(0, DH_AI_MODEL8->m_nRunFCount - 1)], 1, 0);
		}
		m_pAnimator->SetRate(1.0f);
		return;
	}
	else
	{
		return;
	}

Done:
	m_pAnimator->SetRate(1.0f);
}

// Walks to path point nPoint: its position, the direction there, whether it
// is on the floor (bit 1 clear) or a slope (bit 2, which turns the AI to
// the slope's yaw), the speed, the facing.
LTBOOL CharacterAI::DH_SetPathPoint(int nPoint)
{
	m_n3e34 = nPoint;
	m_v3e4c = m_Path.m_aPoints[nPoint].m_vPos;
	m_v3e64 = m_v3e4c - m_vPos;

	uint32 dwFlags = m_Path.m_aPoints[m_n3e34].m_dwFlags;
	uint32 dwFloor = m_dw3df4;
	m_dw3df4 = ~dwFlags & 1;
	if (!dwFloor && m_dw3df4)
	{
		m_f3be0 = m_f3be4 = m_vPos.y;
	}

	uint32 dwSlope = m_dw3df8;
	m_dw3df8 = dwFlags & 2;
	if (m_dw3df8 != dwSlope && m_dw3df8)
	{
		m_dw3dfc = 1;
	}

	if (m_dw3df8)
	{
		m_dw3e04 = m_v3e64.y > 0.0f;
		if (!DH_VolumeYaw(&m_v3e4c, &m_f3e00))
		{
			m_f3e00 = 0.0f;
		}
	}

	DH_SetMoveSpeed();

	if (DH_MagSqr(m_v3e64) != 0.0f)
	{
		if (DH_MagSqr(m_v3e64) > 25.0f)
		{
			m_v3e64.Normalize();
			DH_IDLE();
			m_f3e78 = DH_VectorYaw(&m_v3e64);
		}
		else
		{
			m_v3e64.Normalize();
			m_f3e78 = DH_VectorYaw(&m_v3e64);
		}
	}
	else
	{
		m_v3e64.Init();
	}

	return LTTRUE;
}


void CharacterAI::DH_Idle()
{
	DH_IDLE();
}


// The point reached: through its door (4), into its node's far volume (0x10),
// then on to the next point. FALSE at the path's end.
LTBOOL CharacterAI::DH_NextPoint()
{
	if (m_Path.m_aPoints[m_n3e34].m_dwFlags & 4)
	{
		m_n3a6c = m_n3e34;
		DH_UseDoor(m_Path.m_aPoints[m_n3e34].m_nNode);
	}

	if (m_Path.m_aPoints[m_n3e34].m_dwFlags & 0x10)
	{
		DHAINode* pNode = g_pDHAINodeMgr->GetNode(m_Path.m_aPoints[m_n3e34].m_nNode);
		m_n3bd8 = pNode->Other(m_n3bd8);
	}

	m_n3e34 = m_Path.m_aPoints[m_n3e34].m_nNext;
	if (m_n3e34 == -1) return LTFALSE;

	DH_SetPathPoint(m_n3e34);
	return LTTRUE;
}

// The move's top speed and acceleration (g_fDHMoveAccel times the speed): a script's SETMOVESPEED,
// else a slope's, else by the move (1 and 12 walk, 2 run, 10 the flinch push, 13 a fixed 180, 3 the dodge's).
// A move left at under 1 takes 100 and 300.
void CharacterAI::DH_SetMoveSpeed()
{
	if (m_f3a68 != 0.0f)
	{
		m_f3e48 = m_f3a68;
		m_f3e44 = g_fDHMoveAccel * m_f3a68;
	}
	else if (m_dw3df8)
	{
		m_f3e48 = m_pAttrib->afValues[AIP_SPEEDLADDER] * g_pCharacterSettings->m_fNormalLadderSpeed;
		m_f3e44 = m_f3e48 * g_fDHMoveAccel;
	}
	else
	{
		uint32 dwMove = m_dw3e38;
		if (!dwMove)
		{
			m_f3e48 = 0.0f;
			m_f3e44 = 0.0f;
		}
		else if (dwMove == 1 || dwMove == 12)
		{
			m_f3e48 = m_pAttrib->afValues[AIP_SPEEDWALK] * g_pCharacterSettings->m_fNormalWalkSpeed;
			m_f3e44 = m_f3e48 * g_fDHMoveAccel;
		}
		else if (dwMove == 2)
		{
			m_f3e48 = m_pAttrib->afValues[AIP_SPEEDRUN] * g_pCharacterSettings->m_fNormalRunSpeed;
			m_f3e44 = m_f3e48 * g_fDHMoveAccel;
		}
		else if (dwMove == 10)
		{
			LTFLOAT fSpeed = m_Flinch.m_Hit.m_fTime;
			LTFLOAT fAbs = (LTFLOAT)fabs(fSpeed);
			if (fAbs > 1.0f)
			{
				m_f3e48 = fSpeed;
				m_f3e44 = g_fDHMoveAccel * fSpeed;
			}
		}
		else if (dwMove == 13)
		{
			m_f3e48 = 180.0f;
			m_f3e44 = g_fDHMoveAccel * (180.0f * 0.3f);
		}
		else if (dwMove == 3)
		{
			LTFLOAT fSpeed = m_Dodge.GetKindC();
			LTFLOAT fAbs = (LTFLOAT)fabs(fSpeed);
			if (fAbs > 1.0f)
			{
				m_f3e48 = fSpeed;
				m_f3e44 = g_fDHMoveAccel * fSpeed;
			}
		}
	}

	if (m_dw3e38)
	{
		LTFLOAT fAbs = (LTFLOAT)fabs(m_f3e48);
		if (fAbs < 1.0f) m_f3e48 = 100.0f;
		fAbs = (LTFLOAT)fabs(m_f3e44);
		if (fAbs < 1.0f) m_f3e44 = 300.0f;
	}
}

// Takes up the move m_dw3e3c along m_Path from its first point.
LTBOOL CharacterAI::DH_StartMove()
{
	if (m_dw3bfc == 2)
	{
		g_pDHAINodeMgr->Release(&m_Cover.m_Point);
		m_dw3bfc = 0;
	}

	m_n3df0 = m_dw3e38;
	if (m_n3dec != 4) m_n3dec = m_dw3e3c;
	m_dw3e38 = m_dw3e3c;
	DH_SetMoveSpeed();
	m_n3e70 = 0;
	m_n3bd8 = g_pDHAINodeMgr->FindNearestNode(&m_vPos);
	DH_SetPathPoint(0);
	if (m_n4180) m_n4180 = 0;
	return LTTRUE;
}

// Stops the move: lets go of the door, idles, and finds the node the AI
// stands at (or the door node nearest it, as m_n3e80).
LTBOOL CharacterAI::DH_StopMoving()
{
	m_n4180 = 0;
	m_dw3dc0 = 0;
	if (m_dw3bfc == 1) m_dw3bfc = 2;
	m_n3df0 = m_dw3e38;
	if (m_n3dec != 4) m_n3dec = 0;
	m_dw3e38 = 0;
	m_dw3e3c = 0;
	DH_DropWeapons();

	if (m_n3dec != 4 && !(m_dw3c04 & 0x400))
	{
		DH_IDLE();
	}

	if (g_pDHAINodeMgr->IsActive())
	{
		int nNode = g_pDHAINodeMgr->FindNearestNode(&m_vPos);
		if (nNode == -1)
		{
			DHAINode* pNode = g_pDHAINodeMgr->FindNearestNodeTo(&m_vPos);
			if (pNode)
			{
				m_n3e80 = pNode->m_nId;
			}
			else
			{
				m_n3e80 = -1;
			}
		}
		else
		{
			m_n3bd8 = nNode;
			m_n3e80 = -1;
		}
	}

	return LTTRUE;
}


// "fakeattach": the AI stands at the socket m_dw3a50 of m_h3a4c.
void CharacterAI::DH_FollowAttach()
{
	LTransform tf;
	g_pLTServer->GetModelLT()->GetSocketTransform(m_h3a4c, (HMODELSOCKET)m_dw3a50, tf, LTTRUE);
	g_pLTServer->SetObjectPos(m_hObject, &tf.m_Pos);
	g_pLTServer->SetObjectRotation(m_hObject, &tf.m_Rot);
}


// Each update's move: the standing height eased towards the floor's, the
// door being worked, a change of move, then the step along the path at the
// speed, which accelerates to its top; a stopped AI slows down.
void CharacterAI::DH_UpdateMoveTo(int n)
{
	if (m_dwState3c00 & 0x10000000)
	{
		DH_FollowAttach();
		return;
	}

	LTBOOL bHeight = LTFALSE;
	if (m_dwState3c00 & 0x40)
	{
		LTFLOAT fDiff = (LTFLOAT)fabs(m_f3be4 - m_f3be0);
		if (fDiff > 0.01f)
		{
			if (m_dw3e38 == 2)
			{
				m_f3be4 = (m_f3be4 + m_f3be0) * 0.5f;
			}
			else if (m_dw3e38 == 13)
			{
				m_f3be4 = m_f3be4 * 0.4f + m_f3be0 * 0.6f;
			}
			else
			{
				m_f3be4 = m_f3be4 * 0.8f + m_f3be0 * 0.2f;
			}

			bHeight = LTTRUE;
		}
	}

	if (m_n3c60 == 6 && !(uint8)n) goto End;

	if (m_dw3dfc && !m_dw3df8 && !CharacterAI::HasSense((void*)2))
	{
		DH_StateExit();
	}

	if (m_pRegion)
	{
		if (m_fTime - m_f3e7c > 2.0f)
		{
			if (!DH_UseDoor(m_Path.m_aPoints[m_n3a6c].m_nNode))
			{
				DHAISense sense;
				sense.m_eType = 11;
				sense.m_pData = (DHAISenseData*)m_pRegion;
				sense.m_n2c = m_pRegion->m_eDir;
				DH_DropWeapons();
				DH_StopMoving();
				HandleSense(&sense);
			}
		}
		else if (m_pRegion->CanUse(m_n3a70))
		{
			DH_DoorDone();
		}
	}

	if (m_dw3e3c != m_dw3e38)
	{
		if (!m_dw3e3c)
		{
			DH_StopMoving();
		}
		else
		{
			if (!m_dw3dc0) goto End;
			if (m_dw3dc0 == 0x1b)
			{
				m_dw3e3c = 0;
				if (m_dw3e38) DH_StopMoving();
				goto End;
			}

			DH_StartMove();
		}
	}

	if (m_dw3e38 && !m_pRegion)
	{
		LTFLOAT fTime = m_fFrameTime;
		m_f3e40 += fTime * m_f3e44;
		if (m_f3e40 > m_f3e48)
		{
			m_f3e40 = m_f3e48;
			m_f3e44 = 0.0f;
		}

		m_v3e64 = m_v3e4c - m_vPos;
		if (DH_MagSqr(m_v3e64) != 0.0f)
		{
			m_v3e64.Normalize();
		}
		else
		{
			m_v3e64.Init();
		}

		LTFLOAT fFrame = m_fFrameTime;
		LTFLOAT fStep = fFrame * m_f3e40;
		LTFLOAT fDist = m_v3e4c.Dist(m_vPos);
		if (fDist <= fStep)
		{
			m_vPos = m_vPos + m_v3e64 * fDist;
			g_pDHAIMgr->FindNear(m_hObject, &m_vPos);
			if (!DH_NextPoint())
			{
				if (m_n3e70)
				{
					DH_SetPathPoint(0);
				}
				else
				{
					DH_StopMoving();
				}
			}
		}
		else
		{
			m_vPos = m_vPos + m_v3e64 * fStep;
		}

		goto SetPos;
	}

	if (m_f3e40 > 0.0f)
	{
		if (m_f3e44 < 1.0f) DH_SetMoveSpeed();
		m_f3e40 = m_f3e40 - m_fFrameTime * m_f3e44;
		if (m_f3e40 < 0.0f) m_f3e40 = 0.0f;
	}

End:
	if (bHeight || (m_dwState3c00 & 1))
	{
SetPos:
		DH_SetPos(&m_vPos);
	}
}

// Works the door of node nNode: faces its point and, unless another door is
// being worked, asks the region to open or close it. A blocked request puts
// the door's point back on the path to wait at (false); an AI already at a
// door it cannot use is told so (sense 11).
bool CharacterAI::DH_UseDoor(int nNode)
{
	DHAINode* pNode = g_pDHAINodeMgr->GetNode(nNode);
	DHAIRegion* pRegion = pNode->m_pRegion;
	int nCmd = pNode->m_nDoorCmd;
	if (!pRegion) return true;

	bool bOk = true;
	LTVector vPoint;
	pRegion->GetPoint(&vPoint, nCmd);
	SetDestYaw(DH_YawToPos(m_hObject, &vPoint));

	if ((!m_pRegion || m_pRegion == pRegion) && pRegion->CannotUse(nCmd))
	{
		bool bBlocked;
		bOk = pRegion->Request(this, pNode->m_nId, &bBlocked, &vPoint);
		if (bBlocked)
		{
			m_Path.Insert(m_n3e34, &vPoint, 1, 1, 4, nNode);
			return false;
		}

		m_n3a70 = nCmd;
		m_f3e7c = m_fTime;
		m_pRegion = pRegion;
		m_n3df0 = m_n3dec;
		m_n3dec = 0;
		DH_IDLE();
	}
	else if (m_pRegion)
	{
		DHAISense sense;
		sense.m_eType = 11;
		sense.m_pData = (DHAISenseData*)pRegion;
		sense.m_n2c = pRegion->m_eDir;
		HandleSense(&sense);
	}

	return bOk;
}


// The door is open: let go of it and take up the move again.
void CharacterAI::DH_DoorDone()
{
	if (!m_pRegion) return;

	DH_DropWeapons();
	if (m_n3c60 == 6) return;

	m_n3df0 = m_n3dec;
	m_n3dec = m_dw3e38;
	DH_IDLE();
}

void CharacterAI::DH_DropWeapons()
{
	if (m_pRegion) m_pRegion->Release(this);
	m_pRegion = LTNULL;
}


// A script's PORTENABLE: the nodes nearest the path's points may be used again.
void CharacterAI::DH_PortEnable(DHAIPath* pPath)
{
	int i = 0;
	int nGuard = 0;
	while (i != -1)
	{
		if (nGuard++ > 1000) break;

		DHAINode* pNode = g_pDHAINodeMgr->FindNearestNodeTo(&pPath->m_aPoints[i].m_vPos);
		if (pNode) m_Targets.Remove(pNode->m_nId);
		i = pPath->m_aPoints[i].m_nNext;
	}
}

// PORTDISABLE: they may not.
void CharacterAI::DH_PortDisable(DHAIPath* pPath)
{
	int i = 0;
	int nGuard = 0;
	while (i != -1)
	{
		if (nGuard++ > 1000) break;

		DHAINode* pNode = g_pDHAINodeMgr->FindNearestNodeTo(&pPath->m_aPoints[i].m_vPos);
		if (pNode) m_Targets.Add(pNode->m_nId);
		i = pPath->m_aPoints[i].m_nNext;
	}
}


// PATH=SET: a script's path becomes m_Path, smoothed, and the AI walks it.
void CharacterAI::DH_SetScriptPath(DHAIPath* pPath)
{
	int i = 0;
	int nGuard = 0;
	LTVector vEnd;
	while (i != -1)
	{
		if (nGuard++ > 1000) break;

		m_Path.m_aPoints[i] = pPath->m_aPoints[i];
		if (m_Path.m_aPoints[i].m_nNext == -1)
		{
			vEnd = m_Path.m_aPoints[i].m_vPos;
		}

		i = pPath->m_aPoints[i].m_nNext;
	}

	m_Path.m_nUsed = m_Path.m_nCount = pPath->m_nCount;
	LTVector vDims(0.0f, m_fDimsY, 0.0f);
	m_Path.Smooth(&vDims, 0, (~m_dwState3c00 >> 16) & 1);
	m_v4184 = m_Path.m_vEnd = vEnd;
	m_dw3dc0 = 1;
}


// Another AI pushes this one from pvFrom: a step away (a random one when
// they stand at the same spot), 52 units a second, kept inside the volume's
// edges and out of a door's area, and not within 40 of the player. Not
// while m_dwState3c00 bit 0x400 is set or the AI works a door.
void CharacterAI::DH_PushAway(LTVector* pvFrom)
{
	if (m_dwState3c00 & 0x400) return;
	m_dwState3c00 |= 0x200;
	if (m_pRegion && m_pRegion->m_pUser == this) return;

	LTVector vDir = m_vPos - *pvFrom;
	LTFLOAT fMag = vDir.Mag();
	if (fMag != 0.0f)
	{
		LTFLOAT fInv = 1.0f / fMag;
		vDir.x *= fInv;
		vDir.y *= fInv;
		vDir.z *= fInv;
	}
	else
	{
		int nA = GetRandom(0, 1);
		int nB = GetRandom(0, 1);
		vDir.x = (LTFLOAT)((nA == 0) - nB);
		vDir.y = 0.0f;
		vDir.z = (LTFLOAT)((nA == 1) - nB);
	}

	LTVector vTo = m_vPos + vDir * 52.0f * m_fFrameTime;
	LTFLOAT fY = vTo.y = m_vPos.y;
	if (m_n3bd8 == -1) return;

	DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(m_n3bd8);
	DHAINode* pDoor = g_pDHAINodeMgr->FindDoorIn(m_n3bd8, &vTo);
	DHAIRegion* pRegion = pDoor ? pDoor->m_pRegion : LTNULL;
	DHAIList* pList = pRegion ? pRegion->GetCurList() : LTNULL;

	for (int i = 0; i < 3; i++)
	{
		int nEdge = pVolume->FindEdge(&vTo);
		if (nEdge != -1)
		{
			DHAIEdge* pEdge = pVolume->GetEdge(nEdge);
			pEdge->m_Poly.Clamp(&vTo, &vTo, 1.0f);
		}
		else if (pList && pList->Contains(&vTo))
		{
			pList->Clamp(&vTo, &vTo, 1.0f);
		}
		else
		{
			break;
		}
	}

	if (!pVolume->IsInside(&vTo)) return;
	if (pList && pList->Contains(&vTo)) return;

	LTVector vPlayer;
	DH_GetPlayerViewPos(&vPlayer);
	if (vPlayer.DistSqr(vTo) < 1600.0f) return;

	LTVector vFloor = vTo;
	DH_FindFloor(&vFloor);
	m_f3be0 = vFloor.y;
	vFloor.y = fY;
	m_vPos = vFloor;
	DH_SetPos(&m_vPos);
}

// After the update's move: pushes the AIs about this one aside once it has been pushed
// (unless m_dwState3c00 bit 0x1000), and with m_dw3c04 bit 0x20 keeps it on the node path,
// hurting it once the path has pushed it 50 units.
void CharacterAI::DH_UpdateLast()
{
	if (m_dwState3c00 & 0x200)
	{
		m_dwState3c00 &= ~0x200;
		if (!(m_dwState3c00 & 0x1000))
		{
			g_pDHAIMgr->PushAway(m_n3c08, &m_vPos);
		}
	}

	if (!(m_dw3c04 & 0x20)) return;

	LTVector vOld = m_vPos;
	LTVector vZero(0.0f, 0.0f, 0.0f);
	LTVector vNew = m_vPos;
	if (g_pDHAINodeMgr->ClampToNodePath(&vNew, (int)(intptr_t)&vZero))
	{
		m_vPos = vNew;
		m_v4170 += m_vPos - vOld;
		m_f416c = m_fTime;
	}
	else if (m_fTime - m_f416c > 2.0f)
	{
		m_v4170.Init();
	}

	if (DH_MagSqr(m_v4170) > 2500.0f)
	{
		m_dw3c04 |= 0x40;
		DH_DamageObject(m_hObject, m_v4170);
	}
}

// Puts the AI at pvPos: on the floor when its point is, and never within 40
// of the player's eye.
void CharacterAI::DH_SetPos(LTVector* pvPos)
{
	LTVector vPos = *pvPos;
	if (m_dw3df4) DH_FindFloor(&vPos);

	LTFLOAT fY = vPos.y;
	LTVector vPlayer;
	DH_GetPlayerViewPos(&vPlayer);
	if (vPlayer.DistSqr(vPos) < 1600.0f)
	{
		LTVector vDir = vPos - vPlayer;
		vDir.y = 0.0f;
		vDir.Normalize();
		vPos = vPlayer + vDir * 40.0f;
		vPos.y = fY;
	}

	m_dwState3c00 |= 0x200;
	g_pLTServer->SetObjectPos(m_hObject, &vPos);
}

// DH_SetProps' "cpos": the engine object put at the vector
void CharacterAI::DH_SetObjectPos(LTVector& vPos)
{
	g_pLTServer->SetObjectPos(m_hObject, &vPos);
}



