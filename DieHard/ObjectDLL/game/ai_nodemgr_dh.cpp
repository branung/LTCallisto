// The AI node manager's accessors: which volume a position is in or nearest, the nearest node,
// the door helpers that block a node or an edge, cover, paths, and the sound call that also tells the AI.


#include "characterai_dh.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>

// Other units' helpers.
int DH_ClampToVolume(LTVector* pvPos);								// ai_math_dh.cpp
LTFLOAT DH_VectorAngle(LTVector* pvA, LTVector* pvB);				// ai_math_dh.cpp
LTBOOL DH_SnapToDoor(LTVector* pvPos, int* pnVolume);				// ai_search_dh.cpp
void DH_SendOutlineObject(HOBJECT hObj);								// aiglue_dh.cpp



LTFLOAT GetRandom(LTFLOAT fMin, LTFLOAT fMax);
// Empty in retail: the loader's two progress notes
void DH_AINodeNote(const char* szNote);


DHAINodeMgr* g_pDHAINodeMgr;

// Blocks (bOpen false) or clears the node nearest pvPos (flag 0x40).
void DH_SetNodeOpen(LTVector* pvPos, LTBOOL bOpen)
{
	DHAINode* pNode = g_pDHAINodeMgr->FindNearestNodeTo(pvPos);
	if (pNode)
	{
		pNode->m_dwFlags = (pNode->m_dwFlags & ~0x40) | (bOpen ? 0 : 0x40);
	}
}

// Blocks (bOpen false) or clears the edge at pvPos of the volume nearest pvVolume (flag 0x20).
// Three arguments, as ScriptTaskCon's "aiworld occluders" passes them.
void DH_SetEdgeOpen(LTVector* pvPos, LTVector* pvVolume, LTBOOL bOpen)
{
	int nVolume = g_pDHAINodeMgr->FindNearestNode(pvVolume);
	if (nVolume != -1)
	{
		DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolumeInline(nVolume);
		if (pVolume)
		{
			int nEdge = pVolume->FindEdge(pvPos);
			if (nEdge != -1)
			{
				DHAIEdge* pEdge = &pVolume->m_pEdges[nEdge];
				pEdge->m_dwFlags = (pEdge->m_dwFlags & ~0x20) | (bOpen ? 0 : 0x20);
			}
		}
	}
}

// Plays a sound, and when bAlert is 1 tells every AI where it was heard.
LTRESULT DH_PlaySound(PlaySoundInfo* pInfo, int bAlert)
{
	LTRESULT dResult = g_pLTServer->PlaySound(pInfo);

	LTVector vPos;
	if (pInfo->m_dwFlags & PLAYSOUND_ATTACHED)
	{
		g_pLTServer->GetObjectPos(pInfo->m_hObject, &vPos);
	}
	else
	{
		vPos = pInfo->m_vPosition;
	}

	if (bAlert == 1)
	{
		DHAISense(-1, 1, vPos, pInfo->m_fOuterRadius);
	}

	return dResult;
}

void DHAINodeMgr::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	int i;
	for (i = 0; i < m_nVolumes; i++)
	{
		DHAIVolume* pVolume = &m_pVolumes[i];
		pVolume->m_dwFlags = hRead->ReadDWord();
	}

	for (i = 0; i < m_dw114; i++)
	{
		DHAINode* pNode = &m_pNodes[i];
		pNode->Load(hRead, dwLoadFlags);
	}

	m_NodePath.m_hObj = hRead->ReadObject();
	if (m_NodePath.m_hObj)
	{
		m_NodePath.m_hNode = hRead->ReadDWord();
		int nPoints = hRead->ReadDWord();

		LTVector avPoints[50];
		for (i = 0; i < nPoints; i++)
		{
			avPoints[i] = hRead->ReadVector();
		}

		SetNodePoints(m_NodePath.m_hObj, m_NodePath.m_hNode, avPoints, nPoints);
	}
	else
	{
		SetNodePoints(LTNULL, 0, LTNULL, 0);
	}
}

void DHAINodeMgr::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	int i;
	for (i = 0; i < m_nVolumes; i++)
	{
		DHAIVolume* pVolume = &m_pVolumes[i];
		hWrite->WriteDWord(pVolume->m_dwFlags);
	}

	for (i = 0; i < m_dw114; i++)
	{
		DHAINode* pNode = &m_pNodes[i];
		pNode->Save(hWrite, dwSaveFlags);
	}

	hWrite->WriteObject(m_NodePath.m_hObj);
	if (m_NodePath.m_hObj)
	{
		hWrite->WriteDWord(m_NodePath.m_hNode);
		hWrite->WriteDWord(m_NodePath.m_List.m_nPoints);
		for (i = 0; i < m_NodePath.m_List.m_nPoints; i++)
		{
			LTVector* pPoint = &m_NodePath.m_List.m_pPoints[i];
			hWrite->WriteVector(*pPoint);
		}
	}
}

// Takes a cover point: the AI's chosen point
void DHAINodeMgr::Claim(DHAICoverPoint* pPoint)
{
	GetVolumeInline(pPoint->m_nVolume)->m_pEdges[pPoint->m_nEdge].m_pn7c[pPoint->m_nPoint] = 1;
}

void DHAINodeMgr::Release(DHAICoverPoint* pPoint)
{
	if (pPoint->m_nVolume == -1) return;

	DHAIVolume* pVolume = GetVolumeInline(pPoint->m_nVolume);
	if (!pVolume) return;

	DHAIEdge* pEdge = &pVolume->m_pEdges[pPoint->m_nEdge];
	if (!pEdge) return;

	pEdge->m_pn7c[pPoint->m_nPoint] = 0;
}

// ----------------------------------------------------------------------- //
// Cover: FindCover gathers the cover points of the volumes within a few nodes of the AI
// and keeps the best scored.





int g_nDHCoverVisit;

// Enough points for a walk this deep (both CoverWalk and FindCover test it).
inline LTBOOL DH_CoverEnough(int nPoints, int nDepth)
{
	if (nPoints >= 99) return LTTRUE;
	if (nDepth >= 1 && nPoints >= 30) return LTTRUE;
	if (nDepth >= 3 && nPoints >= 10) return LTTRUE;
	if (nDepth >= 5 && nPoints >= 3) return LTTRUE;
	if (nDepth >= 10) return LTTRUE;
	return LTFALSE;
}

// A volume's cover points: on each edge flagged 8 (and not 0x20, nor 4 unless
// *pbFound), the outline corners where the sides turn from facing the threat
// to facing away. Each is walked along its side, up to three corners, until
// the side is long enough to hide behind; the point is set 21 units off the
// side and the reach along it. pvBox is not read.
LTBOOL DHAINodeMgr::CoverEdges(LTVector* pvBox, LTVector* pvFrom, LTVector* pvThreat, int nVolume, DHAICoverPoint* pOut, int* pnOut, LTBOOL* pbFound)
{
	DHAIVolume* pVolume = GetVolumeInline(nVolume);
	LTVector vAway = *pvFrom - *pvThreat;
	vAway.Normalize();

	for (int i = 0; i < pVolume->m_nEdges; i++)
	{
		DHAIEdge* pEdge = &pVolume->m_pEdges[i];
		if (!(pEdge->m_dwFlags & 8)) continue;
		if (pEdge->m_dwFlags & 0x20) continue;
		if (!*pbFound && (pEdge->m_dwFlags & 4)) continue;

		DHAIPortal* pOutline = &pEdge->m_Outline;
		DHAIPlane plane;
		LTBOOL abFacing[50];
		int j;
		for (j = 0; j < pOutline->m_nPoints; j++)
		{
			pOutline->GetSide(j, &plane);
			abFacing[j] = plane.Side(pvThreat) > 0.0f;
		}
		abFacing[pOutline->m_nPoints] = abFacing[0];

		int anPoint[2];
		int anDir[2];
		int nFound = 0;
		for (j = 0; j < pOutline->m_nPoints; j++)
		{
			int nNext = pOutline->WrapInline(j + 1);
			if (!abFacing[j] && abFacing[j + 1] && !pEdge->m_pn7c[nNext])
			{
				anDir[nFound] = 1;
				anPoint[nFound] = nNext;
			}
			else if (abFacing[j] && !abFacing[j + 1] && !pEdge->m_pn7c[j])
			{
				anDir[nFound] = -1;
				anPoint[nFound] = j;
			}
			else continue;

			nFound++;
			if (nFound == 2) break;
		}

		int* pnPoint = anPoint;
		int* pnDir = anDir;
		for (int m = 0; m < nFound; m++, pnPoint++, pnDir++)
		{
			int* pnOther = &anPoint[1 - m];
			int nTries = 0;
			int nSum;
			LTFLOAT fLen;
			LTFLOAT fReach;
			LTVector vCorner;
			LTVector vDir;
			LTVector vNormal;
		retry:
			{
				int nPoint = *pnPoint;
				nSum = *pnDir + nPoint;
				int nNext = pOutline->WrapInline(nSum);
				int* pnLinks = pOutline->m_pnLinks;
				if (pnLinks[nPoint] && pnLinks[nNext]) continue;
				if (pnLinks[nPoint] && *pnDir > 0) continue;
				if (pnLinks[nNext] && *pnDir < 0) continue;

				pOutline->GetSide(nPoint, &plane);
				vCorner = (*pnDir > 0) ? plane.m_vA : plane.m_vB;
				LTVector vSide; vSide = (*pnDir > 0) ? plane.m_vB - plane.m_vA : plane.m_vA - plane.m_vB;
				vDir = LTVector(vSide.x, 0.0f, vSide.z);
				fLen = vDir.Mag();
				vDir = vDir * (1.0f / fLen);

				LTVector vTo(vCorner.x - pvThreat->x, 0.0f, vCorner.z - pvThreat->z);
				vTo.Normalize();
				vNormal = plane.m_vNormal;

				double dAngle = acos(vTo.x * vDir.x + vTo.y * vDir.y + vTo.z * vDir.z);
				if (dAngle < 0.61086524f) goto advance;

				LTFLOAT fSin = (LTFLOAT)sin(dAngle);
				if (fSin == 0.0f) fSin = 0.0001f;
				LTFLOAT fTan = (LTFLOAT)tan(dAngle);
				if (fTan == 0.0f) fTan = 0.0001f;
				fReach = 42.0f / fTan + 20.0f / fSin;
				if (fReach > fLen + 20.0f && *pnPoint != *pnOther) goto advance;
			}

			{
				LTFLOAT fDist = ((fLen < 42.0f) ? fLen * 0.5f : fReach) + 5.0f;
				pOut->m_vPos = vCorner + vNormal * -21.0f + vDir * fDist;
				pOut->m_nVolume = nVolume;
				pOut->m_nEdge = i;
				pOut->m_nPoint = *pnPoint;
				(*pnOut)++;
				if (*pnOut >= 99) return LTTRUE;
				pOut++;
				continue;
			}

		advance:
			{
				int nNew = pOutline->WrapInline(nSum);
				if (nNew == *pnOther) continue;
				*pnPoint = nNew;
				if (pEdge->m_pn7c[nNew]) continue;
				if (++nTries < 3) goto retry;
			}
		}
	}
	return LTTRUE;
}

// Takes the cover points of nVolume, once per FindCover, then walks on
// through the nodes it may pass to the volumes nMaxDepth nodes away.
void DHAINodeMgr::CoverWalk(DHAICoverQuery* pQuery, int nVolume, LTVector* pvBox, DHAICoverPoint* pOut, int* pnOut, int nDepth, int nMaxDepth)
{
	DHAIVolume* pVolume = GetVolumeInline(nVolume);
	int nPoints = *pnOut;
	if (DH_CoverEnough(nPoints, nDepth)) return;
	if (nDepth > nMaxDepth) return;
	if (pVolume->m_dwFlags & 1) return;

	if (pVolume->m_nVisit != g_nDHCoverVisit)
	{
		if (!(m_dw198 & 0x800))
		{
			CoverEdges(pvBox, &pQuery->m_vFrom, &pQuery->m_vThreat, nVolume, &pOut[nPoints], pnOut, &pQuery->m_bFound);
		}
		pVolume->m_nVisit = g_nDHCoverVisit;
	}

	nDepth++;
	if (nDepth > nMaxDepth) return;

	for (int i = 0; i < pVolume->m_nNodes; i++)
	{
		DHAINode* pNode = GetNodeInline(pVolume->m_pnNodes[i]);
		if (pNode->m_dwFlags & 0x60) continue;

		if (pQuery->m_pTargets)
		{
			for (int j = 0; j < pQuery->m_pTargets->m_nCount; j++)
			{
				if (pQuery->m_pTargets->m_anNodes[j] == pNode->m_nId) goto next;
			}
		}

		if (!pNode->CanPass(pQuery->m_dwFlags)) continue;

		{
			int nOther = (nVolume == pNode->m_anVolumes[0]) ? pNode->m_anVolumes[1] : pNode->m_anVolumes[0];
			if (GetVolumeInline(nOther)->m_dwFlags & 1) continue;
			CoverWalk(pQuery, nOther, pvBox, pOut, pnOut, nDepth, nMaxDepth);
		}
next:	;
	}
}

// The AI's cover query: up to 100 points from the volumes within three
// nodes, scored by distance from the AI and the threat, crowding, and how far
// round from the threat each one is; the lowest under 4000 wins.
LTBOOL DHAINodeMgr::FindCover(DHAICoverQuery* pQuery)
{
	LTVector* pvFrom = &pQuery->m_vFrom;
	int nVolume = DH_ClampToVolume(pvFrom);
	if (nVolume == -1) return LTFALSE;
	DH_ClampToVolume(&pQuery->m_vThreat);

	LTVector avBox[2];
	avBox[1] = LTVector(pvFrom->x + 500.0f, pvFrom->y, pvFrom->z + 500.0f);
	avBox[0] = LTVector(pvFrom->x - 500.0f, pvFrom->y, pvFrom->z - 500.0f);

	g_nDHCoverVisit++;
	DHAICoverPoint aPoints[100];
	int nPoints = 0;
	for (int nMax = 0; nMax <= 3; nMax++)
	{
		CoverWalk(pQuery, nVolume, avBox, aPoints, &nPoints, 0, nMax);
		if (DH_CoverEnough(nPoints, nMax)) break;
	}

	LTVector vSide;
	LTVector vAway = *pvFrom - pQuery->m_vThreat;
	vAway.Normalize();

	int nBest = -1;
	LTFLOAT fBest = 1.0e11f;
	LTFLOAT fBand = (pQuery->m_fMax - pQuery->m_fMin) * 0.25f;
	LTFLOAT fLo = fBand + pQuery->m_fMin;
	LTFLOAT fHi = fBand * 3.0f + pQuery->m_fMin;

	for (int i = 0; i < nPoints; i++)
	{
		LTVector vPos = aPoints[i].m_vPos;
		int nNear = FindNearestNode(&aPoints[i].m_vPos);
		DHAICoverPoint* pPoint = &aPoints[i];
		if (nNear != pPoint->m_nVolume)
		{
			aPoints[i].m_fScore = 1.0e11f;
			continue;
		}

		LTFLOAT fFromDist = pvFrom->Dist(vPos);
		LTFLOAT fThreatDist = pQuery->m_vThreat.Dist(vPos);
		LTFLOAT fFar = fFromDist > 1000.0f ? 1.0f : 0.0f;
		LTFLOAT fClose = fThreatDist < 200.0f ? 1.0f : 0.0f;
		LTFLOAT fInBand = (fThreatDist > fLo && fThreatDist < fHi) ? 1.0f : -1.0f;

		LTFLOAT fEnemies = 0.0f;
		LTFLOAT fFriends = 0.0f;
		g_pDHAIMgr->Crowding(pQuery, &vPos, &fFriends, &fEnemies);

		aPoints[i].m_fScore = (fClose + fFar) * 1000.0f - fFriends * 10.0f + fEnemies * 20.0f
			- fInBand * 1000.0f - fThreatDist + fFromDist * 5.0f;

		vSide = vPos - pQuery->m_vThreat;
		vSide.Normalize();
		LTFLOAT fAngle = DH_VectorAngle(&vSide, &vAway);
		if (fAngle > 1.5707964f)
		{
			aPoints[i].m_fScore += (LTFLOAT)fabs(fAngle - 1.5707964f) * 2000.0f;
		}

		if (pQuery->m_dwMode & 4)
		{
			if (pPoint->m_vPos.Dist(*pvFrom) < pQuery->m_fRadius)
				aPoints[i].m_fScore -= pQuery->m_fPenalty;
			else
				aPoints[i].m_fScore = pQuery->m_fPenalty + aPoints[i].m_fScore;
		}

		if (aPoints[i].m_fScore < fBest)
		{
			fBest = aPoints[i].m_fScore;
			nBest = i;
		}
	}

	if (nBest == -1) return LTFALSE;
	if (aPoints[nBest].m_fScore > 4000.0f && !(pQuery->m_dwMode & 1)) return LTFALSE;

	DHAIVolume* pVolume = GetVolumeInline(aPoints[nBest].m_nVolume);
	pQuery->m_bFound = pVolume->m_pEdges[aPoints[nBest].m_nEdge].m_dwFlags & 4;
	pQuery->m_Point = aPoints[nBest];
	return LTTRUE;
}

// FindPath's `none' path keeps the path pointer as its LTBOOL.
// It is tested against null, because a cast would truncate it on x64.
#define DH_PATH_SET(p)	((p) != LTNULL)

// Plans a path for the query: both ends clamped into a volume (or out of a
// door), then the route the node search finds, a leg per node.
uint32 DHAINodeMgr::FindPath(DHAIPathQuery* pQuery, DHAIPath* pPath)
{
	LTVector vFrom = pQuery->m_vFrom;
	// Dead code
	{ LTVector vDead; (void)vDead.Dot(vDead); }
	{ LTVector vDead; (void)vDead.Dot(vDead); }
	LTVector vTo = pQuery->m_vTo;
	g_DHAIRoute.m_dwResult = 0;
	pPath->Clear();

	int nFrom = pQuery->m_nFromVolume = DH_ClampToVolume(&vFrom);
	int nTo = pQuery->m_nToVolume = DH_ClampToVolume(&vTo);
	if (nFrom == -1)
	{
		DH_SnapToDoor(&vFrom, &nFrom);
		pQuery->m_nFromVolume = nFrom;
	}
	if (nTo == -1)
	{
		DH_SnapToDoor(&vTo, &nTo);
		pQuery->m_nToVolume = nTo;
	}

	uint32 dwResult;
	LTBOOL bRet;
	if (nFrom == -1 || nTo == -1) goto none;

	GetVolumeInline(nFrom)->ToSlope(&vFrom);
	GetVolumeInline(nTo)->ToSlope(&vTo);
	pQuery->m_vFrom = vFrom;
	pQuery->m_vTo = vTo;
	pPath->m_pVolume = GetVolumeInline(nFrom);

	if (GetVolumeInline(nTo)->m_bDirected) goto none;
	if (GetVolumeInline(nTo)->m_dwFlags & 1) return 0x10000000;

	bRet = g_DHAIRoute.Find(pQuery);
	if (!bRet)
	{
		dwResult = g_DHAIRoute.m_dwResult | 4;
	}
	else
	{
		DHAIVolume* pVolume = GetVolumeInline(g_DHAIRoute.m_nFromVolume);
		if (!g_DHAIRoute.m_bValid)
		{
			if (g_DHAIRoute.m_nFromVolume != -1 && g_DHAIRoute.m_nToVolume != -1 &&
				g_DHAIRoute.m_nFromVolume == g_DHAIRoute.m_nToVolume)
			{
				bRet = pPath->Direct(&vFrom, &vTo, pVolume);
				if (bRet && !pPath->m_n36e8) dwResult = 9;
				else
				{
					dwResult = 0x80;
					if (pPath->m_n36e8) dwResult += 0x40;
				}
			}
			else
			{
				bRet = LTFALSE;
				dwResult = 0x800;
			}
		}
		else
		{
			DHAIPath path;
			int nStep = g_DHAIRoute.m_nLast;
			bRet = path.FromNode(&vFrom, GetNodeInline(g_DHAIRoute.m_aSteps[nStep].m_nNode), pVolume);
			if (!bRet)
			{
				dwResult = 0x90;
				goto done;
			}
			bRet = pPath->Append(&path);
			if (!bRet)
			{
				dwResult = 0x30;
				goto done;
			}

			for (int i = 0; i < g_DHAIRoute.m_nSteps - 1; i++)
			{
				DHAIVolume* pStep = GetVolumeInline(g_DHAIRoute.m_aSteps[nStep].m_nVolume);
				DHAINode* pFromNode = GetNodeInline(g_DHAIRoute.m_aSteps[nStep].m_nNode);
				nStep = g_DHAIRoute.m_aSteps[nStep].m_nPrev;
				bRet = path.FromNodes(pFromNode, GetNodeInline(g_DHAIRoute.m_aSteps[nStep].m_nNode), pStep, LTTRUE);
				if (!bRet)
				{
					dwResult = 0x90;
					goto done;
				}
				path.m_aPoints[0].m_nNode = pFromNode->m_nId;
				bRet = pPath->Append(&path);
				if (!bRet)
			{
				dwResult = 0x30;
				goto done;
			}
			}

			DHAINode* pNode = GetNodeInline(g_DHAIRoute.m_aSteps[nStep].m_nNode);
			bRet = path.ToNode(pNode, &vTo, GetVolumeInline(g_DHAIRoute.m_nToVolume));
			if (!bRet)
			{
				dwResult = 0x18;
				goto done;
			}
			path.m_aPoints[0].m_nNode = pNode->m_nId;
			bRet = pPath->Append(&path);
			if (!bRet)
			{
				dwResult = 0x30;
				goto done;
			}

			pPath->m_n36d8 = 1;
			pPath->m_n36e4 = g_DHAIRoute.m_nSteps;
			dwResult = 0x11;
		}
	}
	goto done;

none:
	bRet = DH_PATH_SET(pPath);
	dwResult = 2;

done:
	if (!(dwResult & 1)) dwResult |= 0x10000000;
	dwResult |= g_DHAIRoute.m_dwResult;

	LTBOOL bOk;
	if (pPath->m_n36d8 && !(dwResult & 0x10000000)) bOk = LTTRUE;
	else bOk = LTFALSE;

	if (dwResult & 1)
	{
		int n = 0;
		int i = 0;
		for (;;)
		{
			if (bRet) n++;
			i = pPath->m_aPoints[i].m_nNext;
			if (i <= -1) break;
			if (i >= 500 || n >= 500)
			{
				bOk = LTFALSE;
				break;
			}
			if (i == -1) break;
		}
		if (n != pPath->m_nCount) bOk = LTFALSE;
	}

	if (!bRet || !bOk) dwResult = (dwResult & ~1) | 0x10000000;
	if (dwResult & 0xf60) dwResult = (dwResult & ~1) | 0x10000000;
	return dwResult;
}

// Whether the line from vFrom to vTo leaves nFromVolume through the node
// that joins it to nToVolume; the node in *ppNode.
LTBOOL DHAINodeMgr::FindCrossing(LTVector vFrom, int nFromVolume, LTVector vTo, int nToVolume, DHAINode** ppNode, uint32 dwFlags)
{
	DHAIVolume* pVolume = GetVolumeInline(nFromVolume);
	DHAINode* pNode;
	LTBOOL bFound = LTFALSE;
	for (int i = 0; i < pVolume->m_nNodes; i++)
	{
		pNode = GetNodeInline(pVolume->m_pnNodes[i]);
		int nOther = pNode->m_anVolumes[0];
		if (pVolume->m_nIndex == nOther) nOther = pNode->m_anVolumes[1];
		if (nOther == nToVolume)
		{
			bFound = LTTRUE;
			break;
		}
	}
	if (!bFound) return LTFALSE;

	if (!pNode->CanPass(dwFlags)) return LTFALSE;

	DHAISegment segPath;
	DHAISegment segDoor;
	LTVector vHit;
	segPath.Init(&vFrom, &vTo);
	segDoor.Init(&pNode->m_vDoorA, &pNode->m_avSide[0]);
	if (!segDoor.Intersect(&segPath, &vHit)) return LTFALSE;
	if (!segDoor.Within(&vHit)) return LTFALSE;

	*ppNode = pNode;
	return LTTRUE;
}

LTBOOL DHAISegment::Init(LTVector* pvA, LTVector* pvB)
{
	m_vA = *pvA;
	m_vB = *pvB;
	m_vNormal.z = -(pvB->x - pvA->x);
	m_vNormal.x = pvB->z - pvA->z;
	m_vNormal.y = 0.0f;
	if (m_vNormal.x == 0.0f && m_vNormal.z == 0.0f) return LTFALSE;

	m_vNormal.Normalize();
	m_fDist = 0.0f;
	m_fDist = pvA->x * m_vNormal.x + m_vNormal.z * pvA->z;
	return LTTRUE;
}

LTBOOL DHAISegment::Intersect(DHAISegment* pOther, LTVector* pvOut)
{
	LTVector vDir = pOther->m_vB - pOther->m_vA;
	vDir.Normalize();

	LTFLOAT fDot = vDir.y * m_vNormal.y + vDir.z * m_vNormal.z + vDir.x * m_vNormal.x;
	if (fDot == 0.0f) return LTFALSE;

	LTVector* pA = &pOther->m_vA;
	LTFLOAT fT = -((pA->z * m_vNormal.z + pA->x * m_vNormal.x - m_fDist) / fDot);
	LTFLOAT fDX = vDir.x;
	LTFLOAT fDY = vDir.y;
	LTFLOAT fDZ = vDir.z;
	LTFLOAT fOX = fDX * fT;
	LTFLOAT fOY = fDY * fT;
	LTFLOAT fOZ = fDZ * fT;
	*pvOut = pOther->m_vA + LTVector(fOX, fOY, fOZ);
	return LTTRUE;
}

LTBOOL DHAISegment::Within(LTVector* pvPos)
{
	LTVector vDir = m_vB - m_vA;
	LTVector vTo = *pvPos - m_vA;
	LTFLOAT fLen = vDir.Mag();
	LTFLOAT fInv = 1.0f / fLen;
	vDir *= fInv;

	LTFLOAT fDX = vDir.x;
	LTFLOAT fDY = vDir.y;
	LTFLOAT fDZ = vDir.z;
	LTFLOAT fDot = fDX * vTo.x + fDY * vTo.y + fDZ * vTo.z;
	if (fDot < 0.0f || fDot >= fLen) return LTFALSE;
	return LTTRUE;
}

DHAINode* DHAINodeMgr::GetNode(int nId)
{
	if (nId < 0 || nId >= m_dw114) return LTNULL;
	return &m_pNodes[nId];
}

DHAIVolume* DHAINodeMgr::GetVolume(int nIndex)
{
	if (nIndex < 0 || nIndex >= m_nVolumes) return LTNULL;
	return &m_pVolumes[nIndex];
}

void DHAINodeMgr::SetLoaded()
{
	m_bLoaded = LTTRUE;
}

LTBOOL DHAINodeMgr::IsNamed(const char* szName)
{
	if (m_bActive && !_stricmp(szName, m_szName)) return LTTRUE;
	return LTFALSE;
}

LTBOOL DHAINodeMgr::IsActive()
{
	return m_bActive;
}

// The volume whose outline passes nearest pvPos, by its centre's distance.
int DHAINodeMgr::FindNearestVolume(LTVector* pvPos)
{
	int nBest = -1;
	LTFLOAT fBest = 1.0e11f;

	for (int i = 0; i < m_nVolumes; i++)
	{
		LTFLOAT fEdge;
		int nEdge;
		if (m_pVolumes[i].m_Poly.Nearest(pvPos, &m_pVolumes[i].m_Poly.m_vCenter, &fEdge, &nEdge))
		{
			LTFLOAT fDist = m_pVolumes[i].m_Poly.m_vCenter.DistSqr(*pvPos);
			if (fDist < fBest)
			{
				fBest = fDist;
				nBest = i;
			}
		}
	}

	return nBest;
}

// The volume pvPos is in, preferring the one it stands nearest the middle
// of in height; -1 if none is within 250.
int DHAINodeMgr::FindNearestNode(LTVector* pvPos)
{
	int nBest = -1;
	LTFLOAT fBest = 100000.0f;

	for (int i = 0; i < m_nVolumes; i++)
	{
		if (!m_pVolumes[i].IsIn(pvPos)) continue;

		DHAIList& poly = m_pVolumes[i].m_Poly;
		LTFLOAT fDist;
		if (pvPos->y < poly.m_vMin.y)
		{
			fDist = (poly.m_vMax.y - poly.m_vMin.y) * 0.33333334f + (poly.m_vMin.y - pvPos->y) * 4.0f;
		}
		else if (pvPos->y > poly.m_vMax.y)
		{
			fDist = (poly.m_vMax.y - poly.m_vMin.y) * 0.33333334f + (pvPos->y - poly.m_vMax.y);
		}
		else
		{
			fDist = (LTFLOAT)fabs(poly.m_vCenter.y - pvPos->y) * 0.5f;
		}

		if (fDist < fBest)
		{
			fBest = fDist;
			nBest = i;
			if (fDist < 50.0f) return i;
		}
	}

	if (fBest > 250.0f) return -1;
	return nBest;
}

DHAINode* DHAINodeMgr::FindNearestNodeTo(LTVector* pvPos)
{
	int nBest = -1;
	LTFLOAT fBest = 1.0e11f;

	for (int i = 0; i < m_dw114; i++)
	{
		LTFLOAT fDist = m_pNodes[i].m_vPos.DistSqr(*pvPos);
		if (fDist < fBest)
		{
			fBest = fDist;
			nBest = i;
		}
	}

	if (nBest == -1) return LTNULL;
	return &m_pNodes[nBest];
}

// The door node (flag 4, command 1) of the named region.
DHAINode* DHAINodeMgr::FindDoorNode(const char* szRegion)
{
	for (int i = 0; i < m_dw114; i++)
	{
		if ((m_pNodes[i].m_dwFlags & 4) == 4 && m_pNodes[i].m_nDoorCmd == 1 && !_stricmp((const char*)m_pNodes[i].m_pRegion, szRegion))
		{
			return &m_pNodes[i];
		}
	}

	return LTNULL;
}

LTBOOL DHAIVolume::IsLit()
{
	return m_bDirected;
}

void DHAINodeMgr::Term()
{
	m_dw114 = 0;
	m_nVolumes = 0;
	m_bActive = LTFALSE;

	if (m_pData)
	{
		free(m_pData);
		m_pData = LTNULL;
	}

	m_dwMagic = 0xbeed44b;
}

// ----------------------------------------------------------------------- //
// The node manager's loader and its upkeep

// Reads worlds\<world>.aiw: the nodes, then the volumes, then links them.
void DHAINodeMgr::DH_Load(ILTStream* pStream, char* szFile)
{
	LARGE_INTEGER liFreq, liStart, liLinked, liDone;
	QueryPerformanceFrequency(&liFreq);
	QueryPerformanceCounter(&liStart);

	Clear();
	strcpy(m_szName, szFile);
	m_bActive = LTFALSE;
	m_bLoaded = LTTRUE;
	if (m_pData)
	{
		free(m_pData);
		m_pData = LTNULL;
	}

	g_pDHAIMgr->Reset();
	m_bLoaded = LTTRUE;
	m_dwMagic = 0xbeed44a;

	pStream->Read(&m_dw114, sizeof(int));
	if (m_dw114 < 0)
	{
		pStream->Read(&m_dwMagic, sizeof(uint32));
		m_dw114 += 10000;
	}

	m_pNodes = (DHAINode*)malloc(m_dw114 * sizeof(DHAINode));
	int i;
	for (i = 0; i < m_dw114; i++)
	{
		m_pNodes[i].m_pRegion = LTNULL;
	}
	for (i = 0; i < m_dw114; i++)
	{
		m_pNodes[i].Read(pStream);
	}

	pStream->Read(&m_nVolumes, sizeof(int));
	DH_AINodeNote("Pre Regions Test");
	m_pVolumes = (DHAIVolume*)malloc(m_nVolumes * sizeof(DHAIVolume));
	DH_AINodeNote("Post Regions Test");
	for (i = 0; i < m_nVolumes; i++)
	{
		DHAIVolume* pVolume = &m_pVolumes[i];
		pVolume->m_Poly.m_pPoints = LTNULL;
		pVolume->m_pnNodes = LTNULL;
		pVolume->m_pEdges = LTNULL;
	}
	for (i = 0; i < m_nVolumes; i++)
	{
		m_pVolumes[i].Read(pStream);
	}

	QueryPerformanceCounter(&liLinked);
	Link();
	QueryPerformanceCounter(&liDone);

	m_dw198 = 0;
	if (m_nVolumes) m_bActive = LTTRUE;
}

int DHAINodeMgr::DH_FindNode(LTVector* pvPos)
{
	int nBest = -1;
	LTFLOAT fBest = 100000.0f;

	for (int i = 0; i < m_nVolumes; i++)
	{
		if (!m_pVolumes[i].IsInside(pvPos)) continue;

		DHAIList& poly = m_pVolumes[i].m_Poly;
		LTFLOAT fDist;
		if (pvPos->y < poly.m_vMin.y)
		{
			fDist = (poly.m_vMax.y - poly.m_vMin.y) * 0.33333334f + (poly.m_vMin.y - pvPos->y) * 2.0f;
		}
		else if (pvPos->y > poly.m_vMax.y)
		{
			fDist = (poly.m_vMax.y - poly.m_vMin.y) * 0.33333334f + (pvPos->y - poly.m_vMax.y);
		}
		else
		{
			fDist = (LTFLOAT)fabs(poly.m_vCenter.y - pvPos->y) * 0.5f;
		}

		if (fDist < fBest)
		{
			fBest = fDist;
			nBest = i;
			if (fDist < 50.0f) return i;
		}
	}

	if (fBest > 250.0f) return -1;
	return nBest;
}

int DHAINodeMgr::CostBytes()
{
	int nBytes = 0;
	for (int i = 0; i < m_nVolumes; i++)
	{
		nBytes += m_pVolumes[i].CostBytes();
	}
	return nBytes;
}

LTBOOL DHAINodeMgr::Link()
{
	int i;
	for (i = 0; i < m_dw114; i++)
	{
		m_pNodes[i].Link(0);
	}

	m_dw120 = CostBytes();
	m_pData = malloc(m_dw120);

	uint8* pPool = (uint8*)m_pData;
	for (i = 0; i < m_nVolumes; i++)
	{
		m_pVolumes[i].BuildCosts(&pPool);
	}
	return LTTRUE;
}

DHAINodeMgr::DHAINodeMgr()
{
	g_pDHAINodeMgr = this;
	m_bLoaded = LTFALSE;
	m_bActive = LTFALSE;
	m_pData = LTNULL;
	m_pVolumes = LTNULL;
	m_pNodes = LTNULL;
}

DHAINodeMgr::~DHAINodeMgr()
{
	if (m_pData)
	{
		free(m_pData);
		m_pData = LTNULL;
	}

	Clear();
	g_pDHAINodeMgr = LTNULL;
}

void DHAINodeMgr::Clear()
{
	int i;
	if (m_pVolumes)
	{
		for (i = 0; i < m_nVolumes; i++)
		{
			m_pVolumes[i].Term();
		}
		free(m_pVolumes);
	}

	if (m_pNodes)
	{
		for (i = 0; i < m_dw114; i++)
		{
			m_pNodes[i].Term();
		}
		free(m_pNodes);
	}
}

LTBOOL DHAINodeMgr::Update()
{
	if (m_bLoaded)
	{
		g_pDHAINodeMgr->LinkDoors();
		m_bLoaded = LTFALSE;
		DH_SendOutlineObject(m_NodePath.m_hObj);
	}
	return LTTRUE;
}

LTBOOL DHAINodeMgr::LinkDoors()
{
	LTBOOL bOk = LTTRUE;
	int i;
	for (i = 0; i < m_nVolumes; i++)
	{
		DHAIVolume* pVolume = &m_pVolumes[i];
		for (int j = 0; j < pVolume->m_nEdges; j++)
		{
		}
	}

	for (i = 0; i < m_dw114; i++)
	{
		if (!m_pNodes[i].LinkDoor()) bOk = LTFALSE;
	}
	return bOk;
}

// ----------------------------------------------------------------------- //
// The rest of the node manager: clamps and line tests

LTBOOL DHAINodeMgr::ClampToWorld(LTVector* pvPos)
{
	int nVolume = FindNearestNode(pvPos);
	if (nVolume == -1)
	{
		nVolume = FindNearestVolume(pvPos);
		if (nVolume == -1) return LTFALSE;
	}

	DHAIVolume* pVolume = GetVolumeInline(nVolume);
	int nEdge = pVolume->FindEdge(pvPos);
	if (nEdge == -1)
	{
		nEdge = pVolume->FindEdge2(pvPos);
		if (nEdge == -1)
		{
			pVolume->m_Poly.ClampIn(pvPos, pvPos, 0.1f);
			return LTTRUE;
		}
	}

	pVolume->m_pEdges[nEdge].m_Poly.Clamp(pvPos, pvPos, 1.0f);
	return LTTRUE;
}

// Retail stores the second end's volume over the first's after clamping it,
// so a second end outside every volume always fails.
LTBOOL DHAINodeMgr::IsClear(LTVector* pvA, LTVector* pvB)
{
	LTBOOL bClear = LTFALSE;
	int nA = FindNearestNode(pvA);
	int nB = FindNearestNode(pvB);
	if (nA == -1)
	{
		ClampToWorld(pvA);
		nA = FindNearestNode(pvA);
	}
	if (nB == -1)
	{
		ClampToWorld(pvB);
		nA = FindNearestNode(pvB);
	}

	if (nA != -1 && nB != -1)
	{
		DHAIVolume* pA = GetVolumeInline(nA);
		DHAIVolume* pB = GetVolumeInline(nB);
		LTVector vHit;
		if (!pA->Blocked(pvA, pvB, &vHit, -2) && !pB->Blocked(pvB, pvA, &vHit, -2)) bClear = LTTRUE;
	}
	return bClear;
}

// ----------------------------------------------------------------------- //
// DHAINode.

void DHAINode::SetOnFire(LTBOOL bSet)
{
	m_dwFlags = (m_dwFlags & ~0x800) | (bSet ? 0x800 : 0);
}

void DHAINode::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	m_dwFlags = hRead->ReadDWord();
	if ((m_dwFlags & 4) == 4 && m_pRegion) m_pRegion->Load(hRead);
}

void DHAINode::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteDWord(m_dwFlags);
	if ((m_dwFlags & 4) == 4 && m_pRegion) m_pRegion->Save(hWrite);
}

LTBOOL DHAINode::Link(int nUnused)
{
	for (int i = 0; i < 2; i++)
	{
		m_avEntry[i] = m_avSide[i];

		DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolumeInline(m_anVolumes[i]);
		if (pVolume)
		{
			int nEdge = pVolume->FindEdge(&m_avEntry[i]);
			if (nEdge != -1)
			{
				pVolume->m_pEdges[nEdge].m_Poly.Clamp(&m_avEntry[i], &m_avEntry[i], 1.0f);
			}
		}
	}

	m_dwFlags &= ~0x80;
	return LTTRUE;
}

void DHAINode::Term()
{
	if (m_pRegion && m_nDoorCmd == 1)
	{
		delete m_pRegion;
	}
}

void DHAINode::Read(ILTStream* pStream)
{
	pStream->Read(&m_nId, sizeof(int));
	pStream->Read(m_anVolumes, sizeof(m_anVolumes));
	pStream->Read(&m_vPos, sizeof(LTVector));
	pStream->Read(&m_vDoorA, sizeof(LTVector) * 4);
	pStream->Read(m_an60, sizeof(m_an60));

	m_dwFlags = 0;
	m_pRegion = LTNULL;
	pStream->Read(&m_dwFlags, sizeof(uint32));
	if (m_dwFlags & 4)
	{
		m_nDoorCmd = 1;
		if (m_dwFlags & 0x200) m_nDoorCmd = 3;
		if (m_dwFlags & 0x400) m_nDoorCmd = 6;

		if (m_nDoorCmd == 1)
		{
			if (!m_pRegion) m_pRegion = new DHAIRegion;
		}
		else
		{
			if (!m_pRegion) m_pRegion = new DHAIRegion;
		}

		m_pRegion->Read(pStream);
		m_pRegion->m_nId = m_nId;
	}

	m_f74 = m_vDoorA.Dist(m_vDoorB);
}

LTBOOL DHAINode::CanPass(uint32 dwFlags)
{
	if ((m_dwFlags & 0x800) && !(dwFlags & 0x40)) return LTFALSE;
	if (m_dwFlags & 0x20) return LTFALSE;
	if (m_dwFlags & 0x40) return LTFALSE;
	if (!(dwFlags & 2) && (m_dwFlags & 2)) return LTFALSE;
	if (m_dwFlags & 4)
	{
		if (dwFlags & 4) return LTFALSE;
		if ((dwFlags & 8) && !m_pRegion->CanUse(m_nDoorCmd)) return LTFALSE;
		if (!(dwFlags & 0x20) && m_pRegion->Touch()) return LTFALSE;
	}
	if ((dwFlags & 0x10) && (m_dwFlags & 0x18)) return LTFALSE;
	return LTTRUE;
}

// Moves pvPos (x and z) up to fDist from the node into the volume on the
// side it is nearer, keeping its height; nothing when no point 10 or more
// out is inside.
void DHAINode::Drop(LTFLOAT fDist, LTVector* pvPos)
{
	LTFLOAT fY = pvPos->y;
	LTVector vDir;
	int nVolume;
	if (m_avSide[0].DistSqr(*pvPos) < m_avSide[1].DistSqr(*pvPos))
	{
		vDir = m_avSide[0];
		nVolume = m_anVolumes[0];
	}
	else
	{
		vDir = m_avSide[1];
		nVolume = m_anVolumes[1];
	}

	DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolumeInline(nVolume);
	vDir -= m_vPos;
	vDir.Normalize();
	if (fDist > 200.0f) fDist = 200.0f;

	LTVector vTest;
	for (;;)
	{
		vTest = vDir * fDist + m_vPos;
		if (pVolume->IsIn(&vTest)) break;

		fDist -= 25.0f;
		if (fDist <= 10.0f) return;
	}

	{
		LTVector vOut;
		if (pVolume->Clip(&m_vPos, &vTest, &vOut, -2))
		{
			pvPos->x = vOut.x;
			pvPos->z = vOut.z;
			pvPos->y = fY;
			return;
		}
	}
	pvPos->x = vTest.x;
	pvPos->z = vTest.z;
	pvPos->y = fY;
}

LTBOOL DHAINode::GetEntry(int nVolume, LTVector* pvPos)
{
	if (nVolume == m_anVolumes[0])
	{
		*pvPos = m_avEntry[0];
	}
	else
	{
		*pvPos = m_avEntry[1];
	}
	return LTTRUE;
}

int DHAINode::Other(int nVolume)
{
	return (nVolume == m_anVolumes[0]) ? m_anVolumes[1] : m_anVolumes[0];
}

LTBOOL DHAINode::LinkDoor()
{
	if ((m_dwFlags & 4) == 4)
	{
		if (m_nDoorCmd != 1)
		{
			DHAINode* pDoor = g_pDHAINodeMgr->FindDoorNode((const char*)m_pRegion);
			if (pDoor)
			{
				if (m_pRegion != pDoor->m_pRegion) delete m_pRegion;
				m_pRegion = pDoor->m_pRegion;
			}
		}
		else
		{
			if (!m_pRegion->FindDoor()) m_dwFlags &= ~4;
		}

		if (!(m_dwFlags & 0x80))
		{
			LTVector vDir;
			vDir = m_avEntry[0] - m_vPos;
			vDir.Normalize();
			m_avEntry[0] += vDir * 15.0f;

			vDir = m_avEntry[1] - m_vPos;
			vDir.Normalize();
			m_avEntry[1] += vDir * 15.0f;

			m_dwFlags |= 0x80;
		}
	}
	return LTTRUE;
}

// ----------------------------------------------------------------------- //
// DHAIVolume.

void DHAIVolume::SetFlag2(LTBOOL bSet)
{
	m_dwFlags = (m_dwFlags & ~2) | (bSet ? 2 : 0);
}

void DHAIVolume::Term()
{
	if (m_Poly.m_pPoints) free(m_Poly.m_pPoints);
	m_Poly.m_pPoints = LTNULL;

	if (m_pnNodes) free(m_pnNodes);

	if (m_pEdges)
	{
		for (int i = 0; i < m_nEdges; i++)
		{
			m_pEdges[i].Term();
		}
		free(m_pEdges);
	}
}

DHAIEdge* DHAIVolume::GetEdge(int nEdge)
{
	return &m_pEdges[nEdge];
}

// Plans the path between every pair of its nodes once, into the pool.
LTBOOL DHAIVolume::BuildCosts(uint8** ppPool)
{
	DHAIPath path;
	m_bPaths = LTFALSE;
	m_pCosts = (DHAINodeCost*)*ppPool;
	DHAICostPoint* pPoint = (DHAICostPoint*)(m_pCosts + m_nNodes * m_nNodes);

	for (int i = 0; i < m_nNodes; i++)
	{
		DHAINode* pFrom = g_pDHAINodeMgr->GetNodeInline(m_pnNodes[i]);
		for (int j = 0; j < m_nNodes; j++)
		{
			int k = m_nNodes * i + j;
			if (i == j)
			{
				m_pCosts[k].m_bOk = LTFALSE;
				m_pCosts[k].m_fCost = 0.0f;
				m_pCosts[k].m_nPoints = 0;
				m_pCosts[k].m_nUsed = 0;
				m_pCosts[k].m_n4 = 0;
				m_pCosts[k].m_pPoints = LTNULL;
				continue;
			}
			path.FromNodes(pFrom, g_pDHAINodeMgr->GetNodeInline(m_pnNodes[j]), this, LTFALSE);
			if (path.m_n36d8)
			{
				m_pCosts[k].m_bOk = LTTRUE;
				m_pCosts[k].m_fCost = path.m_fLength;
				m_pCosts[k].m_nPoints = path.m_nCount;
				m_pCosts[k].m_nUsed = path.m_nUsed;
				m_pCosts[k].m_n4 = path.m_n36e4;
				m_pCosts[k].m_pPoints = pPoint;

				int n = 0;
				do
				{
					pPoint->m_nNode = path.m_aPoints[n].m_nNode;
					pPoint->m_dwFlags = path.m_aPoints[n].m_dwFlags;
					pPoint->m_vPos = path.m_aPoints[n].m_vPos;
					pPoint++;
					n = path.m_aPoints[n].m_nNext;
				} while (n != -1);
			}
			else
			{
				m_pCosts[k].m_bOk = LTFALSE;
				m_pCosts[k].m_fCost = 0.0f;
				m_pCosts[k].m_nPoints = 0;
				m_pCosts[k].m_nUsed = 0;
				m_pCosts[k].m_n4 = 0;
				m_pCosts[k].m_pPoints = LTNULL;
			}
		}
	}

	m_bPaths = LTTRUE;
	*ppPool += m_nCostBytes;
	return LTTRUE;
}

int DHAIVolume::GetNodeId(int i)
{
	return m_pnNodes[i];
}

LTBOOL DHAIVolume::BuildPath(int nFromNode, int nToNode, DHAIPath* pPath)
{
	int nFrom = IndexOf(nFromNode);
	int nTo = IndexOf(nToNode);

	DHAINodeCost* pCost = &m_pCosts[m_nNodes * nFrom + nTo];
	DHAICostPoint* pPoint = pCost->m_pPoints;
	pPath->m_n36d8 = pCost->m_bOk;
	pPath->m_fLength = pCost->m_fCost;
	pPath->m_nUsed = pPath->m_nCount = pCost->m_nPoints;
	pPath->m_n36e4 = pCost->m_n4;
	pPath->m_pVolume = this;

	int i;
	for (i = 0; i < pCost->m_nPoints; i++)
	{
		pPath->m_aPoints[i].m_nNode = pPoint->m_nNode;
		pPath->m_aPoints[i].m_dwFlags = pPoint->m_dwFlags;
		pPath->m_aPoints[i].m_vPos = pPoint->m_vPos;
		pPath->m_aPoints[i].m_n10 = 1;
		pPath->m_aPoints[i].m_nNext = i + 1;
		pPoint++;
	}
	pPath->m_aPoints[i - 1].m_nNext = -1;
	return LTTRUE;
}

int DHAIVolume::CostBytes()
{
	DHAIPath path;
	m_bPaths = LTFALSE;
	m_nCostBytes = m_nNodes * m_nNodes * sizeof(DHAINodeCost);

	for (int i = 0; i < m_nNodes; i++)
	{
		DHAINode* pFrom = g_pDHAINodeMgr->GetNodeInline(m_pnNodes[i]);
		for (int j = 0; j < m_nNodes; j++)
		{
			if (i == j) continue;

			path.FromNodes(pFrom, g_pDHAINodeMgr->GetNodeInline(m_pnNodes[j]), this, LTFALSE);
			if (path.m_n36d8) m_nCostBytes += path.m_nCount * sizeof(DHAICostPoint);
		}
	}
	return m_nCostBytes;
}

DHAISlope* DHAIVolume::GetSlope()
{
	LTVector* pPoints = m_Poly.m_pPoints;
	LTVector vA = pPoints[1] - pPoints[0];
	LTVector vB = pPoints[1] - pPoints[2];
	LTVector vNormal = vA.Cross(vB);
	if (vNormal.y < 0.0f) vNormal = -vNormal;
	vNormal.Normalize();
	m_Slope.Set(&vNormal, m_Poly.m_pPoints);
	return &m_Slope;
}

void DHAISlope::Set(LTVector* pvNormal, LTVector* pvPoint)
{
	m_vNormal = *pvNormal;
	m_fDist = pvPoint->y * pvNormal->y + pvPoint->z * pvNormal->z + pvNormal->x * pvPoint->x;
}

// Retail moves the point onto the slope only when that moves it more than 100
void DHAIVolume::ToSlope(LTVector* pvPos)
{
	if (m_bDirected) return;

	DHAISlope* pSlope = GetSlope();
	if (!pSlope) return;

	LTVector vNormal = pSlope->m_vNormal;
	LTVector vPos;
	vPos = *pvPos;
	vPos.y = (pSlope->m_fDist - (vNormal.z * pvPos->z + vNormal.x * pvPos->x)) / vNormal.y;
	if (vPos.DistSqr(*pvPos) > 10000.0f) *pvPos = vPos;
}

int DHAIVolume::FindEdge2(LTVector* pvPos)
{
	for (int i = 0; i < m_nEdges; i++)
	{
		if (m_pEdges[i].m_Outline.Contains(pvPos)) return i;
	}
	return -1;
}

int DHAIVolume::FindEdge(LTVector* pvPos)
{
	for (int i = 0; i < m_nEdges; i++)
	{
		if ((m_pEdges[i].m_dwFlags & 2) && !(m_pEdges[i].m_dwFlags & 0x20) && m_pEdges[i].m_Poly.Contains(pvPos)) return i;
	}
	return -1;
}

LTBOOL DHAIVolume::RandomPoint(LTVector* pvPos)
{
	int nTries = 0;
	while (1)
	{
		if (nTries++ >= 1000)
		{
			pvPos->Init();
			return LTFALSE;
		}
		// The draws in retail's order, last argument first, because Clang evaluates arguments left to right
		const LTFLOAT fDHArg2_z = (LTFLOAT)(GetRandom(m_Poly.m_vMin.z, m_Poly.m_vMax.z));
		const LTFLOAT fDHArg2_y = (LTFLOAT)(GetRandom(m_Poly.m_vMin.y, m_Poly.m_vMax.y));
		const LTFLOAT fDHArg2_x = (LTFLOAT)(GetRandom(m_Poly.m_vMin.x, m_Poly.m_vMax.x));
		pvPos->Init(fDHArg2_x, fDHArg2_y, fDHArg2_z);
		if (IsInside(pvPos) && g_pDHAINodeMgr->DH_FindNode(pvPos) == m_nIndex) return LTTRUE;
	}
}

LTBOOL DHAIVolume::IsIn(LTVector* pvPos)
{
	LTBOOL bIn = m_Poly.Contains(pvPos);
	if (!bIn) return LTFALSE;

	for (int i = 0; i < m_nEdges; i++)
	{
		if ((m_pEdges[i].m_dwFlags & 1) && !(m_pEdges[i].m_dwFlags & 0x20) && m_pEdges[i].m_Outline.Contains(pvPos))
		{
			bIn = LTFALSE;
			break;
		}
	}
	return bIn;
}

LTBOOL DHAIVolume::IsInside(LTVector* pvPos)
{
	LTBOOL bIn = m_Poly.Contains(pvPos);
	if (!bIn) return LTFALSE;

	for (int i = 0; i < m_nEdges; i++)
	{
		if ((m_pEdges[i].m_dwFlags & 1) && !(m_pEdges[i].m_dwFlags & 0x20) && (m_pEdges[i].m_dwFlags & 2) && m_pEdges[i].m_Poly.Contains(pvPos))
		{
			bIn = LTFALSE;
			break;
		}
	}
	return bIn;
}

void DHAIVolume::Read(ILTStream* pStream)
{
	int anNodes[100];

	Term();
	m_dwFlags = 0;
	m_Poly.Read(pStream);
	if ((int)g_pDHAINodeMgr->m_dwMagic >= 0xbeed44b)
	{
		pStream->Read(&m_dwFlags, sizeof(uint32));
		m_dwFlags &= 4;
	}

	pStream->Read(&m_nIndex, sizeof(int));
	pStream->Read(anNodes, sizeof(anNodes));
	pStream->Read(&m_nNodes, sizeof(int));
	pStream->Read(&m_nEdges, sizeof(int));
	m_pnNodes = (int*)malloc(m_nNodes * sizeof(int));
	m_pEdges = (DHAIEdge*)malloc(m_nEdges * sizeof(DHAIEdge));

	int i;
	for (i = 0; i < m_nEdges; i++)
	{
		m_pEdges[i].Reset();
	}

	memcpy(m_pnNodes, anNodes, m_nNodes * sizeof(int));

	for (i = 0; i < m_nEdges; i++)
	{
		m_pEdges[i].Read(pStream);
	}

	m_bDirected = LTFALSE;
	pStream->Read(&m_bDirected, sizeof(LTBOOL));
	pStream->Read(&m_vFrom, sizeof(LTVector));
	pStream->Read(&m_vTo, sizeof(LTVector));
}

// The edge whose opening the segment crosses nearest pvFrom (nSkip: an
// edge to leave out, or -2 for only the open ones).
LTBOOL DHAIVolume::Cross(LTVector* pvFrom, LTVector* pvTo, int* pnEdge, int* pnPoint, int nSkip)
{
	LTFLOAT fBest = 1.0e11f;
	for (int i = 0; i < m_nEdges; i++)
	{
		if (nSkip == i) continue;
		if (nSkip == -2 && (!(m_pEdges[i].m_dwFlags & 2) || (m_pEdges[i].m_dwFlags & 0x20))) continue;

		LTFLOAT fDist;
		int nPoint;
		if (m_pEdges[i].m_Poly.Nearest(pvFrom, pvTo, &fDist, &nPoint) && fDist < fBest)
		{
			fBest = fDist;
			*pnPoint = nPoint;
			*pnEdge = i;
		}
	}

	return fBest < 1.0e11f;
}

// Where the segment first crosses an edge's opening.
// Retail scales by the last edge's distance, not the nearest one's.
LTBOOL DHAIVolume::Clip(LTVector* pvFrom, LTVector* pvTo, LTVector* pvOut, int nSkip)
{
	LTFLOAT fBest = 1.0e11f;
	LTFLOAT fDist;
	int nPoint;
	for (int i = 0; i < m_nEdges; i++)
	{
		if (nSkip == i) continue;
		if (nSkip == -2 && (!(m_pEdges[i].m_dwFlags & 2) || (m_pEdges[i].m_dwFlags & 0x20))) continue;

		if (m_pEdges[i].m_Poly.Nearest(pvFrom, pvTo, &fDist, &nPoint) && fDist < fBest)
		{
			fBest = fDist;
		}
	}

	if (fBest < 1.0e11f)
	{
		LTVector vDir = *pvTo - *pvFrom;
		vDir.Normalize();
		*pvOut = vDir * fDist + *pvFrom;
		return LTTRUE;
	}
	return LTFALSE;
}

// Unlike Cross and Clip, this measures against each edge's own outline, not its opening
LTBOOL DHAIVolume::Blocked(LTVector* pvFrom, LTVector* pvTo, LTVector* pvOut, int nSkip)
{
	LTFLOAT fBest = 1.0e11f;
	LTFLOAT fDist;
	int nPoint;
	for (int i = 0; i < m_nEdges; i++)
	{
		if (nSkip == i) continue;
		if (nSkip == -2 && (!(m_pEdges[i].m_dwFlags & 2) || (m_pEdges[i].m_dwFlags & 0x20))) continue;

		if (m_pEdges[i].m_Outline.Nearest(pvFrom, pvTo, &fDist, &nPoint) && fDist < fBest)
		{
			fBest = fDist;
		}
	}

	if (fBest < 1.0e11f)
	{
		LTVector vDir = *pvTo - *pvFrom;
		vDir.Normalize();
		*pvOut = vDir * fDist + *pvFrom;
		if (!m_Poly.Contains(pvOut))
		{
			LTVector vIn;
			m_Poly.ClampIn(pvOut, &vIn, 0.1f);
			if (vIn.DistSqr(*pvOut) < 25.0f) *pvOut = vIn;
		}
		return LTTRUE;
	}
	return LTFALSE;
}

// ----------------------------------------------------------------------- //
// DHAIEdge.

void DHAIEdge::Reset()
{
	m_Outline.m_pPoints = LTNULL;
	m_Outline.m_pnLinks = LTNULL;
	m_pn7c = LTNULL;
	m_Poly.m_pPoints = LTNULL;
	m_Poly.m_pnLinks = LTNULL;
}

void DHAIEdge::Term()
{
	m_Outline.Term();
	if (m_pn7c) free(m_pn7c);
	m_Poly.Term();
}

void DHAIEdge::Read(ILTStream* pStream)
{
	int nUnused;

	Term();
	m_Outline.Read(pStream);
	pStream->Read(&m_dwFlags, sizeof(uint32));
	pStream->Read(&nUnused, sizeof(int));
	m_dw38 = (uint32)-1;
	pStream->Read(&m_v3c, sizeof(LTVector));
	m_Poly.Read(pStream);

	m_pn7c = (int*)malloc(m_Outline.m_nPoints * sizeof(int));
	memset(m_pn7c, 0, m_Outline.m_nPoints * sizeof(int));
}

// ----------------------------------------------------------------------- //
// DHAIList and DHAIPlane.

void DHAIList::Reset()
{
	m_pPoints = LTNULL;
}

void DHAIList::Term()
{
	if (m_pPoints) free(m_pPoints);
	m_pPoints = LTNULL;
}

void DHAIList::Init(int nSize)
{
	if (m_pPoints) free(m_pPoints);
	m_pPoints = (LTVector*)malloc(nSize * sizeof(LTVector));
	m_nPoints = 0;
}

DHAIPlane* DHAIList::GetSide(int i, DHAIPlane* pPlane)
{
	int j = i + 1;
	if (j >= m_nPoints) j = 0;
	pPlane->Init(&m_pPoints[i], &m_pPoints[j], &m_vCenter);
	return pPlane;
}

LTBOOL DHAIPlane::Init(LTVector* pvA, LTVector* pvB, LTVector* pvAway)
{
	m_vA = *pvA;
	m_vB = *pvB;
	m_vNormal.z = -(pvB->x - pvA->x);
	m_vNormal.x = pvB->z - pvA->z;
	m_vNormal.y = 0.0f;
	if (m_vNormal.x == 0.0f && m_vNormal.z == 0.0f) return LTFALSE;

	m_vNormal.Normalize();
	m_fDist = 0.0f;
	m_fDist = pvA->x * m_vNormal.x + m_vNormal.z * pvA->z;
	if (pvAway->z * m_vNormal.z + pvAway->x * m_vNormal.x - m_fDist < 0.0f) Flip();
	return LTTRUE;
}

void DHAIPlane::Flip()
{
	m_vNormal.z = -m_vNormal.z;
	m_vNormal.x = -m_vNormal.x;
	m_fDist = -m_fDist;
}

// The side the segment from pvFrom to pvTo crosses nearest pvFrom: how far
// along it, and which.
LTBOOL DHAIList::Nearest(LTVector* pvFrom, LTVector* pvTo, LTFLOAT* pfDist, int* pnEdge)
{
	DHAISegment seg;
	LTFLOAT fBest = 1.0e11f;
	seg.Init(pvFrom, pvTo);

	for (int i = 0; i < m_nPoints; i++)
	{
		int j = i + 1;
		if (j >= m_nPoints) j = 0;

		DHAISegment side;
		side.Init(&m_pPoints[i], &m_pPoints[j]);

		LTVector vHit;
		LTFLOAT fT;
		if (side.IntersectT(&seg, &vHit, &fT) && fT < fBest && side.Within(&vHit) && seg.Within2(&vHit))
		{
			fBest = fT;
			*pfDist = fT;
			*pnEdge = i;
		}
	}

	return fBest < 1.0e11f;
}

LTBOOL DHAISegment::IntersectT(DHAISegment* pOther, LTVector* pvOut, LTFLOAT* pfT)
{
	LTVector vDir = pOther->m_vB - pOther->m_vA;
	vDir.Normalize();

	LTFLOAT fDot = vDir.y * m_vNormal.y + vDir.z * m_vNormal.z + vDir.x * m_vNormal.x;
	if (fDot == 0.0f) return LTFALSE;

	LTVector* pA = &pOther->m_vA;
	LTFLOAT fT = -((pA->z * m_vNormal.z + pA->x * m_vNormal.x - m_fDist) / fDot);
	LTFLOAT fDX = vDir.x;
	LTFLOAT fDY = vDir.y;
	LTFLOAT fDZ = vDir.z;
	*pvOut = pOther->m_vA + LTVector(fDX * fT, fDY * fT, fDZ * fT);
	*pfT = fT;
	return LTTRUE;
}

LTBOOL DHAISegment::Within2(LTVector* pvPos)
{
	LTVector vDir = m_vB - m_vA;
	LTVector vTo = *pvPos - m_vA;
	LTFLOAT fLen = vDir.Mag();
	LTFLOAT fInv = 1.0f / fLen;
	vDir *= fInv;

	LTFLOAT fDX = vDir.x;
	LTFLOAT fDY = vDir.y;
	LTFLOAT fDZ = vDir.z;
	LTFLOAT fDot = fDX * vTo.x + fDY * vTo.y + fDZ * vTo.z;
	if (fDot < -0.0001f || fDot - 0.0001f >= fLen) return LTFALSE;
	return LTTRUE;
}

// Where the segment from pvA to pvB first leaves through a side it faces
// out of.
LTBOOL DHAIList::Intersect(LTVector* pvA, LTVector* pvB, LTVector* pvOut)
{
	DHAISegment seg;
	LTVector vHit;
	LTFLOAT fT;
	LTFLOAT fBest = 1.0e11f;
	seg.Init(pvA, pvB);
	LTVector vDir = *pvB - *pvA;

	for (int i = 0; i < m_nPoints; i++)
	{
		int j = i + 1;
		if (j >= m_nPoints) j = 0;

		DHAIPlane side;
		side.Init(&m_pPoints[i], &m_pPoints[j], &m_vCenter);
		if (side.m_vNormal.Dot(vDir) > 0.0f)
		{
			if (((DHAISegment&)side).IntersectT(&seg, &vHit, &fT) && fT < fBest &&
				((DHAISegment&)side).Within(&vHit) && seg.Within2(&vHit))
			{
				fBest = fT;
			}
		}
	}

	if (fBest == 1.0e11f) return LTFALSE;

	*pvOut = (*pvB - *pvA) * fBest * (1.0f / pvB->Dist(*pvA)) + *pvA;
	return LTTRUE;
}

LTBOOL DHAIList::Clamp(LTVector* pvIn, LTVector* pvOut, LTFLOAT fScale)
{
	int nBest = -1;
	LTFLOAT fBest = 1.0e11f;
	DHAIPlane side;

	for (int i = 0; i < m_nPoints; i++)
	{
		GetSide(i, &side);
		LTFLOAT fSide = side.Side(pvIn);
		if (fSide < fBest)
		{
			fBest = fSide;
			nBest = i;
		}
	}

	if (nBest == -1) return LTFALSE;

	GetSide(nBest, &side);
	*pvOut = side.m_vNormal * (-fBest - fScale) + *pvIn;
	return LTTRUE;
}

// Retail compares the sides by fabs but keeps the signed distance as the best
LTBOOL DHAIList::ClampIn(LTVector* pvIn, LTVector* pvOut, LTFLOAT fInset)
{
	int nBest = -1;
	LTFLOAT fBest = 1.0e11f;
	DHAIPlane side;

	for (int i = 0; i < m_nPoints; i++)
	{
		GetSide(i, &side);
		LTFLOAT fSide = side.Side(pvIn);
		LTFLOAT fAbs = (LTFLOAT)fabs(fSide);
		if (fAbs < fBest)
		{
			nBest = i;
			fBest = fSide;
		}
	}

	if (nBest == -1) return LTFALSE;

	GetSide(nBest, &side);
	*pvOut = side.m_vNormal * (-fBest - fInset) + *pvIn;
	if (!((DHAISegment&)side).Within2(pvOut))
	{
		LTFLOAT fB = side.m_vB.DistSqr(*pvOut);
		if (side.m_vA.DistSqr(*pvOut) < fB) *pvOut = side.m_vA;
		else *pvOut = side.m_vB;
	}
	return LTTRUE;
}

void DHAIList::Clear()
{
	m_nPoints = 0;
}

void DHAIList::AddPoint(LTVector* pvPoint)
{
	if (m_nPoints < 100)
	{
		m_pPoints[m_nPoints] = *pvPoint;
		m_nPoints++;
	}
}

LTVector* DHAIList::GetPoint(int i)
{
	return &m_pPoints[i];
}

// Recomputes the bounds and then the center and radius after the points change
void DHAIList::Update()
{
	CalcBounds();
	CalcCenter();
}

// Empty in retail
void DH_AINodeNote(const char* szNote)
{
}
