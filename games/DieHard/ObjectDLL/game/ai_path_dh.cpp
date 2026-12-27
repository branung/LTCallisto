// AI outlines and paths: the rest of DHAIList, the edge outline's read, and the path DHAIPath
// that CharacterAI keeps (save, load, smoothing, corner rounding, the walk across volume edges and the builders).

#include "characterai_dh.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

void DH_FindGround(LTVector* pvPos, LTFLOAT fDist);
LTFLOAT DH_VectorYaw(LTVector* pvDir);
LTFLOAT DH_AngleDiff(LTFLOAT fA, LTFLOAT fB);

// The console variable CutCornerFactor (gameservershell_dh.cpp)
LTFLOAT g_fCutCornerFactor = 1.5f;




// ----------------------------------------------------------------------- //
// DHAIList, the outline.

int DHAIList::Wrap(int i)
{
	while (i >= m_nPoints) i -= m_nPoints;
	while (i < 0) i += m_nPoints;
	return i;
}

void DHAIList::CalcCenter()
{
	m_vCenter.x = 0.0f;
	m_vCenter.y = 0.0f;
	m_vCenter.z = 0.0f;

	int i;
	for (i = 0; i < m_nPoints; i++)
	{
		m_vCenter += m_pPoints[i];
	}

	m_vCenter *= 1.0f / (LTFLOAT)m_nPoints;
	m_fRadius = 0.0f;

	for (i = 0; i < m_nPoints; i++)
	{
		LTFLOAT fDist = m_vCenter.Dist(m_pPoints[i]);
		if (fDist > m_fRadius) m_fRadius = fDist;
	}
}

void DHAIList::CalcBounds()
{
	m_vMin.Init(10000000.0f, 10000000.0f, 10000000.0f);
	m_vMax.Init(-10000000.0f, -10000000.0f, -10000000.0f);

	for (int i = 0; i < m_nPoints; i++)
	{
		LTVector vPos = m_pPoints[i];
		if (vPos.x < m_vMin.x) m_vMin.x = vPos.x;
		if (vPos.y < m_vMin.y) m_vMin.y = vPos.y;
		if (vPos.z < m_vMin.z) m_vMin.z = vPos.z;
		if (vPos.x > m_vMax.x) m_vMax.x = vPos.x;
		if (vPos.y > m_vMax.y) m_vMax.y = vPos.y;
		if (vPos.z > m_vMax.z) m_vMax.z = vPos.z;
	}
}

int DHAIList::GetCount()
{
	return m_nPoints;
}

void DHAIList::Read(ILTStream* pStream)
{
	if (m_pPoints) free(m_pPoints);
	m_pPoints = LTNULL;

	pStream->Read(&m_vCenter, sizeof(LTVector));
	pStream->Read(&m_fRadius, sizeof(LTFLOAT));
	pStream->Read(&m_vMin, sizeof(LTVector) * 2);
	pStream->Read(&m_nPoints, sizeof(int));

	m_pPoints = (LTVector*)malloc(m_nPoints * sizeof(LTVector));
	for (int i = 0; i < m_nPoints; i++)
	{
		pStream->Read(&m_pPoints[i], sizeof(LTVector));
	}

	if (m_nPoints < 3 || m_nPoints >= 100)
	{
		m_vCenter.Init();
		m_fRadius = 0.0f;
		m_vMax.Init();
		m_vMin.Init();
		m_nPoints = 0;
	}
}

// Inside the outline, on the inner side of every edge.
LTBOOL DHAIList::Contains(LTVector* pvPos)
{
	if (m_vMax.x < pvPos->x) return LTFALSE;
	if (m_vMin.x > pvPos->x) return LTFALSE;
	if (m_vMax.z < pvPos->z) return LTFALSE;
	if (m_vMin.z > pvPos->z) return LTFALSE;

	for (int i = 0; i < m_nPoints; i++)
	{
		int j = i + 1;
		if (j >= m_nPoints) j = 0;

		DHAIPlane plane;
		plane.Init(&m_pPoints[i], &m_pPoints[j], &m_vCenter);
		if (plane.Side(pvPos) < 0.0f) return LTFALSE;
	}

	return LTTRUE;
}

void DHAIPortal::Term()
{
	if (m_pPoints) free(m_pPoints);
	m_pPoints = LTNULL;

	if (m_pnLinks) free(m_pnLinks);
}

void DHAIPortal::Read(ILTStream* pStream)
{
	int anLinks[100];

	Term();
	DHAIList::Read(pStream);

	m_pnLinks = (int*)malloc(m_nPoints * sizeof(int));
	pStream->Read(anLinks, sizeof(anLinks));
	memcpy(m_pnLinks, anLinks, m_nPoints * sizeof(int));
}

// ----------------------------------------------------------------------- //
// DHAIPath.

void DHAIPath::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteRaw(&m_bySaveMark + 1, 0x3b);

	int nPoint = 0;
	for (int i = 0; i < m_nCount; i++)
	{
		hWrite->WriteWord(nPoint);
		hWrite->WriteRaw(&m_aPoints[nPoint], sizeof(DHAIPathPoint));
		nPoint = m_aPoints[nPoint].m_nNext;
		if (nPoint == -1) break;
	}
}

void DHAIPath::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	hRead->ReadRawFL(&m_bySaveMark + 1, 0x3b);

	int nRead = 0;
	for (int i = 0; i < m_nCount; i++)
	{
		int nPoint = hRead->ReadWord();
		hRead->ReadRawFL(&m_aPoints[nPoint], sizeof(DHAIPathPoint));
		nRead++;
		if (m_aPoints[nPoint].m_nNext == -1)
		{
			m_nCount = nRead;
			break;
		}
	}
}

void DHAIPath::Smooth(LTVector* pvDims, int bInner, int bRound)
{
	LTVector vStart = m_aPoints[0].m_vPos;
	int nPrev = 0;
	int nMax = 1000;
	int nCur = m_aPoints[0].m_nNext;

	while (1)
	{
		if (nCur == -1) goto Merged;
		if (m_aPoints[nPrev].m_vPos.DistSqr(m_aPoints[nCur].m_vPos) < 25.0f && m_aPoints[nCur].m_nNext != -1)
		{
			if (!m_aPoints[nPrev].m_nNode || !m_aPoints[nCur].m_nNode || m_aPoints[nPrev].m_nNode == m_aPoints[nCur].m_nNode)
			{
				m_nCount--;
				m_aPoints[nPrev].m_vPos = (m_aPoints[nPrev].m_vPos + m_aPoints[nCur].m_vPos) * 0.5f;
				if (!m_aPoints[nPrev].m_nNode) m_aPoints[nPrev].m_nNode = m_aPoints[nCur].m_nNode;
				m_aPoints[nPrev].m_dwFlags |= m_aPoints[nCur].m_dwFlags;
				nCur = m_aPoints[nPrev].m_nNext = m_aPoints[nCur].m_nNext;
				if (nCur == -1) goto Merged;
			}
		}

		nPrev = nCur;
		nCur = m_aPoints[nCur].m_nNext;
		if (--nMax < 0) break;
	}

	// The reset to two points belongs to the overflow exit alone, because the list is cyclic.
	// Run every time, it cut every path to its start and end.
	m_aPoints[1].m_nNext = -1;
	m_aPoints[0].m_nNext = 1;
	m_aPoints[0].m_vPos = vStart;
	m_aPoints[1].m_vPos = m_vEnd;

Merged:
	int nLoops = 0;
	nPrev = 0;
	int nThis = 0;
	nCur = m_aPoints[0].m_nNext;
	while (nCur != -1)
	{
		if (nLoops++ > 1000) break;

		if ((m_aPoints[nThis].m_dwFlags & 0x80) && nPrev)
		{
			DHAINode* pNode = g_pDHAINodeMgr->GetNodeInline(m_aPoints[nThis].m_nNode);

			DHAISegment segPath;
			segPath.Init(&m_aPoints[nPrev].m_vPos, &m_aPoints[nCur].m_vPos);
			DHAISegment segDoor;
			segDoor.Init(&pNode->m_vDoorA, &pNode->m_vDoorB);

			LTVector vHit;
			LTBOOL bHit = segDoor.Intersect(&segPath, &vHit);

			LTVector vDoor = pNode->m_vDoorB - pNode->m_vDoorA;
			LTVector vRel; vRel = vHit - pNode->m_vDoorA;
			LTFLOAT fLen = vDoor.Mag();
			LTFLOAT fInv = 1.0f / fLen;
			vDoor *= fInv;
			LTFLOAT fAlong = vDoor.Dot(vRel);
			fLen -= 25.0f;

			if (fAlong < 25.0f)
			{
				vHit = pNode->m_vDoorA + vDoor * 25.0f;
			}
			else if (fAlong > fLen)
			{
				vHit = pNode->m_vDoorA + vDoor * fLen;
			}
			else
			{
				vHit = pNode->m_vDoorA + vDoor * fAlong;
			}

			if (bHit)
			{
				m_aPoints[nThis].m_vPos = vHit;
				m_aPoints[nThis].m_dwFlags &= ~0x80;
			}
		}

		nPrev = nThis;
		nThis = nCur;
		nCur = m_aPoints[nCur].m_nNext;
	}

	int i, n;
	if (bInner)
	{
		if (m_nCount > 2)
		{
			i = m_aPoints[0].m_nNext;
			n = 1;
			while (1)
			{
				m_aPoints[i].m_vPos += *pvDims;
				i = m_aPoints[i].m_nNext;
				if (m_aPoints[i].m_nNext == -1) break;
				if (n++ > 1000) break;
			}
		}
	}
	else
	{
		i = 0;
		n = 1;
		while (1)
		{
			m_aPoints[i].m_vPos += *pvDims;
			i = m_aPoints[i].m_nNext;
			if (i == -1) break;
			if (n++ > 1000) break;
		}
	}

	nPrev = 0;
	i = m_aPoints[0].m_nNext;
	n = 1;
	while (1)
	{
		if (i == -1) break;
		if (m_aPoints[nPrev].m_dwFlags & 0x40) m_aPoints[i].m_dwFlags |= 1;
		nPrev = i;
		i = m_aPoints[i].m_nNext;
		if (i == -1) break;
		if (n++ > 1000) break;
	}

	nPrev = 0;
	i = m_aPoints[0].m_nNext;
	n = 1;
	while (1)
	{
		if (i == -1) break;
		if (m_aPoints[i].m_dwFlags & 0x40) m_aPoints[nPrev].m_dwFlags |= 1;
		nPrev = i;
		i = m_aPoints[i].m_nNext;
		if (i == -1) break;
		if (n++ > 1000) break;
	}

	if (bRound)
	{
		Round(2.356194496154785f, 25.0f, 8.0f);
		Round(2.6179938316345215f, 10.0f, 4.0f);
	}
}

LTBOOL DHAIPath::Clear()
{
	m_nCount = 0;
	m_n36d8 = 0;
	m_fLength = 0.0f;
	m_n36e4 = 0;
	m_nUsed = 0;
	return LTTRUE;
}

// Every leg points the way the whole path does (within 0.98 on the ground).
LTBOOL DHAIPath::IsStraight()
{
	if (m_nCount < 3) return LTTRUE;

	int nCur = m_aPoints[0].m_nNext;
	int nPrev = 0;

	LTVector vPath = m_vEnd - m_aPoints[0].m_vPos;
	LTVector vDir = vPath;
	vDir.y = 0.0f;
	vDir.Normalize();

	while (nCur != -1)
	{
		LTVector vLeg = m_aPoints[nCur].m_vPos - m_aPoints[nPrev].m_vPos;
		DHAIPathPoint* pCur = &m_aPoints[nCur];
		vLeg.y = 0.0f;

		vLeg.Normalize();

		if (vDir.Dot(vLeg) < 0.98f) return LTFALSE;



		nPrev = nCur;
		nCur = pCur->m_nNext;
	}

	return LTTRUE;
}

// Shortens the path's end by fDist, dropping legs that are shorter.
LTBOOL DHAIPath::Trim(HOBJECT hObj, LTFLOAT fDist)
{
	if (m_nCount < 3)
	{
		LTVector vStart; vStart = m_aPoints[0].m_vPos;
		LTVector* pvEnd = &m_aPoints[m_aPoints[0].m_nNext].m_vPos;
		LTVector vEnd = *pvEnd;
		LTVector vLeg = vEnd - vStart;
		LTFLOAT fLen = vLeg.Mag();

		if (fLen < fDist)
		{
			*pvEnd = vStart;
			m_vEnd = vStart;
		}
		else
		{
			vLeg *= (fLen - fDist) / fLen;
			*pvEnd = vStart + vLeg;
			g_pDHAIMgr->Spread(hObj, pvEnd, 5);
			LTVector* pvE = &m_vEnd;
			*pvE = *pvEnd;
		}
	}
	else
	{
		int i = 0;
		for (int n = m_nCount - 2; n > 0; n--)
		{
			i = m_aPoints[i].m_nNext;
		}

		LTVector vStart = m_aPoints[i].m_vPos;
		LTVector* pvEnd = &m_aPoints[m_aPoints[i].m_nNext].m_vPos;
		LTVector vEnd = *pvEnd;
		LTVector vLeg; vLeg = vEnd - vStart;
		LTFLOAT fLen = vLeg.Mag();

		if (fLen < fDist)
		{
			m_aPoints[i].m_nNext = -1;
			m_nCount--;
			Trim(hObj, fDist - fLen);
		}
		else
		{
			LTVector vMul = vLeg * ((fLen - fDist) / fLen);
			*pvEnd = LTVector(vMul.x + vStart.x, vMul.y + vStart.y, vMul.z + vStart.z);
			g_pDHAIMgr->Spread(hObj, pvEnd, 5);
			m_vEnd = *pvEnd;
		}
	}

	return LTTRUE;
}

// Drops the path's points to the ground, up to the first node point that is
// not above fHeight, where it ends.
LTBOOL DHAIPath::StopAtBlocked(HOBJECT hObj, uint32 dwFlags)
{
	int i = 0;
	int nCount = 0;
	DHAINode* pNode;

	while (1)
	{
		DHAIPathPoint* pPoint = &m_aPoints[i];
		if (pPoint->m_dwFlags & 0x30)

		{
			pNode = g_pDHAINodeMgr->GetNodeInline(m_aPoints[i].m_nNode);
			if (!pNode->CanPass(dwFlags))
			{
				LTVector* pvPos = &m_aPoints[i].m_vPos;
				LTFLOAT fY = pvPos->y;
				pvPos->y += 55.0f;
				DH_FindGround(pvPos, -10000.0f);
				LTFLOAT fDrop = pvPos->y - fY;
				if (fDrop < -100.0f)
				{
					pNode->Drop(fabsf(fDrop), pvPos);

				}


				pPoint->m_nNext = -1;
				g_pDHAIMgr->Spread(hObj, &pPoint->m_vPos, 5);
				g_pDHAIMgr->Scatter(hObj, &pPoint->m_vPos, 20, (DHAISoundSource*)pNode);
				m_vEnd = pPoint->m_vPos;
				nCount++;
				break;
			}
		}

		i = m_aPoints[i].m_nNext;
		nCount++;
		if (i == -1) break;

	}

	m_nCount = nCount;
	return LTTRUE;
}

LTBOOL DHAIPath::AddPoint(LTVector* pvPoint)
{
	int n = m_nCount;
	if (n >= 500) return LTFALSE;

	if (n)
	{
		int nPrev = n - 1;
		m_aPoints[nPrev].m_nNext = n;
		m_aPoints[nPrev].m_n10 = 1;
	}


	n = m_nCount;
	m_aPoints[n].m_vPos = *pvPoint;
	m_aPoints[n].m_nNext = -1;
	m_aPoints[n].m_dwFlags = 0;
	m_aPoints[n].m_nNode = 0;
	m_aPoints[n].m_n10 = 1;


	m_nCount++;
	m_nUsed++;
	return LTTRUE;
}

LTBOOL DHAIPath::Start(LTVector* pvFrom, LTVector* pvTo, DHAIVolume* pVolume, uint32 dwFromFlags, uint32 dwToFlags, int nFromNode, int nToNode)
{
	m_vEnd = *pvTo;

	m_nEdge = pVolume->FindEdge(pvFrom);
	if (m_nEdge != -1)
	{
		pVolume->m_pEdges[m_nEdge].m_Poly.Clamp(pvFrom, pvFrom, 1.0f);
		m_nEdge = -1;
	}

	Set(0, pvFrom, 1, 0, dwFromFlags, nFromNode);
	Set(1, pvTo, -1, 0, dwToFlags, nToNode);

	m_nCur = 0;
	m_fLength = 0.0f;
	m_nCount = 2;
	m_nUsed = 2;
	m_n36d8 = 0;
	m_fDist = pvFrom->DistSqr(*pvTo);
	m_n36e8 = 0;
	m_n36e4 = 0;
	m_pVolume = pVolume;
	m_nSteps = 1000;

	return Step();
}

// Rounds the corners sharper than fAngle whose legs are at least fMinLen,
// by splitting each into two points fOffset to either side.
LTBOOL DHAIPath::Round(LTFLOAT fAngle, LTFLOAT fMinLen, LTFLOAT fOffset)
{
	int nPrev = 0;
	int nCur = m_aPoints[0].m_nNext;
	if (nCur < 0 || nCur >= 500) return LTTRUE;
	int nNext = m_aPoints[nCur].m_nNext;
	if (nNext < 0 || nNext >= 500) return LTTRUE;

	int nLoops = 0;
	while (nNext > -1)
	{
		if (nNext >= 500) break;
		if (nLoops++ > 1000) break;

		if (!(m_aPoints[nCur].m_dwFlags & 2))
		{
			int nNode = m_aPoints[nCur].m_nNode;
			if (nNode)
			{
				DHAINode* pNode = g_pDHAINodeMgr->GetNodeInline(nNode);
				if (pNode->m_dwFlags & 0x18) goto next;
			}

			{
				DHAIPathPoint* pPrev = &m_aPoints[nPrev];
				LTVector vPrev; vPrev = m_aPoints[nPrev].m_vPos;
				LTVector vCur; vCur = m_aPoints[nCur].m_vPos;
				DHAIPathPoint* pCur = &m_aPoints[nCur];
				DHAIPathPoint* pNext = &m_aPoints[nNext];
				LTVector vNext; vNext = m_aPoints[nNext].m_vPos;
				LTVector vToPrev; vToPrev = LTVector(vPrev.x - vCur.x, 0.0f, vPrev.z - vCur.z);
				LTVector vToNext; vToNext = LTVector(vNext.x - vCur.x, 0.0f, vNext.z - vCur.z);
				LTFLOAT fPrev = vToPrev.Mag();
				LTFLOAT fNext = vToNext.Mag();
				if (fPrev < fMinLen || fNext < fMinLen) goto next;

				LTVector vPrevDir = vToPrev * (1.0f / fPrev);
				LTVector vNextDir = vToNext * (1.0f / fNext);
				LTFLOAT fYawPrev = DH_VectorYaw(&vPrevDir);
				LTFLOAT fYawNext = DH_VectorYaw(&vNextDir);
				if (fabsf(DH_AngleDiff(fYawPrev, fYawNext)) >= fAngle) goto next;

				LTVector vMid = vNextDir + vPrevDir;
				LTVector vSide(-vMid.z, 0.0f, vMid.x);
				vSide.Normalize();
				LTVector vOut = vMid;
				vOut.Normalize();

				LTFLOAT fOut = fabsf(vOut.Dot(vPrevDir)) * g_fCutCornerFactor * fOffset;
				LTVector vCorner = vCur + vOut * fOut;
				LTVector vA = vCorner + vSide * fOffset;
				LTVector vB = vCorner - vSide * fOffset;

				if (vPrevDir.Dot(vSide) < 0.0f)
				{
					LTVector vSwap = vA;
					vA = vB;
					vB = vSwap;
				}

				int nNew = Insert(nCur, &vB, 0, 0, 0, 0);
				if (nNew < 0 || nNew >= 500) return LTTRUE;

				pPrev->m_n10 = 0;
				pCur->m_vPos = vA;
				nCur = nNew;
				nNext = m_aPoints[nNew].m_nNext;
			}
		}

next:
		nPrev = nCur;
		nCur = nNext;
		nNext = m_aPoints[nNext].m_nNext;
	}

	return LTTRUE;
}

// One step of the walk across the volume's edges: where the leg from the
// walk's point crosses an edge, turn it about the edge's outline.
LTBOOL DHAIPath::Step()
{
	if (--m_nSteps <= 0)
	{
		m_n36e8 = 1;
		return LTTRUE;
	}

	DHAIPathPoint* pCur = &m_aPoints[m_nCur];
	DHAIPathPoint* pNext = &m_aPoints[pCur->m_nNext];

	int nEdge, nPoint;
	if (m_pVolume->Cross(&pCur->m_vPos, &pNext->m_vPos, &nEdge, &nPoint, -2))
	{
		DHAIEdge* pEdge = &m_pVolume->m_pEdges[nEdge];

		DHAIPlane plane;
		plane.Init(&pCur->m_vPos, &pNext->m_vPos, &pEdge->m_v3c);

		int nDir, nA;
		if (plane.Side(&pEdge->m_Poly.m_pPoints[pEdge->m_Poly.WrapInline(nPoint + 1)]) < 0.0f)
		{
			nDir = 1;
			nA = pEdge->m_Poly.WrapInline(nPoint + 1);
		}
		else
		{
			nDir = -1;
			nA = nPoint;
		}
		int nB = pEdge->m_Poly.WrapInline(nA + nDir);

		int nLast = m_nCur;
		if (m_pVolume->FindEdge(&pNext->m_vPos) == nEdge)
		{
			pCur->m_nNext = pNext->m_nNext;
			pNext = &m_aPoints[pCur->m_nNext];
			m_nCount--;
		}

		while (1)
		{
			LTVector* pvA = &pEdge->m_Poly.m_pPoints[nA];
			plane.Init(pvA, &pEdge->m_Poly.m_pPoints[nB], &pEdge->m_Outline.m_vCenter);

			LTFLOAT fNext = plane.m_vNormal.z * pNext->m_vPos.z + plane.m_vNormal.x * pNext->m_vPos.x - plane.m_fDist;
			if (plane.Side(&pCur->m_vPos) > 0.0f)
			{
				LTVector vPos = *pvA;
				LTVector vOut = vPos - pEdge->m_Outline.m_vCenter;
				vPos += vOut.Normalize();

				nLast = Insert(nLast, &vPos, 0, 0, 0, 0);
				if (nLast == -1)
				{
					m_n36e8 = 1;
					return LTTRUE;
				}

				if (fNext <= 0.0f) return LTFALSE;
			}

			nA = nB;
			nB = pEdge->m_Poly.WrapInline(nB + nDir);
		}
	}

	pCur->m_n10 = 1;
	m_fLength += pCur->m_vPos.Dist(pNext->m_vPos);

	int nMax = 200;
	m_nCur = pCur->m_nNext;
	if (m_nCur == -1) goto done;
	while (m_aPoints[m_nCur].m_n10)
	{
		if (--nMax <= 0) return LTTRUE;
		m_nCur = m_aPoints[m_nCur].m_nNext;
		if (m_nCur == -1) goto done;
	}
	if (m_aPoints[m_nCur].m_nNext == -1)
	{
done:
		m_n36d8 = 1;
		return LTTRUE;
	}
	return LTFALSE;
}

LTBOOL DHAIPath::FromNodes(DHAINode* pFrom, DHAINode* pTo, DHAIVolume* pVolume, LTBOOL bDoor)
{
	if (bDoor && pVolume->m_bPaths)
	{
		return pVolume->BuildPath(pFrom->m_nId, pTo->m_nId, this);
	}

	LTVector vFrom, vMidA, vMidB, vTo;
	pFrom->GetEntry(pVolume->m_nIndex, &vFrom);
	pTo->GetEntry(pVolume->m_nIndex, &vTo);

	if (pVolume->m_bDirected)
	{
		vMidB.z = pVolume->m_vFrom.z;
		vMidA.z = pVolume->m_vFrom.z;
		vMidA.x = vMidB.x = pVolume->m_vFrom.x;
		vMidA.y = vFrom.y;
		vMidB.y = vTo.y;

		Set(0, &vFrom, 1, 1, 0x50, pFrom->m_nId);
		Set(1, &vMidA, 2, 1, 0x42, 0);
		Set(2, &vMidB, 3, 1, 0x42, 0);

		int nTo = pTo->m_nId;
		m_aPoints[3].m_vPos = vTo;
		m_aPoints[3].m_nNext = -1;
		m_aPoints[3].m_n10 = 1;
		m_aPoints[3].m_dwFlags = 0x70;
		m_aPoints[3].m_nNode = nTo;
		m_nCount = 4;
		m_nUsed = 4;

		m_fLength = (vMidB - vTo).Mag() + (vFrom - vMidA).Mag() + (vMidA - vMidB).Mag();
		m_n36e8 = 0;
		m_pVolume = pVolume;
		m_n36d8 = 1;
		return LTTRUE;
	}

	uint32 dwFrom = 0x10 | (pFrom->IsDoor() ? 8 : 0);
	uint32 dwTo = 0x30 | (pTo->IsDoor() ? 4 : 0);
	if (!Start(&vFrom, &vTo, pVolume, dwFrom, dwTo, pFrom->m_nId, pTo->m_nId))
		while (!Step()) ;
	return LTTRUE;
}

LTBOOL DHAIPath::FromNode(LTVector* pvFrom, DHAINode* pTo, DHAIVolume* pVolume)
{
	LTVector av[3];
	pTo->GetEntry(pVolume->m_nIndex, &av[0]);

	if (pVolume->m_bDirected)
	{
		av[2].z = pVolume->m_vFrom.z;
		av[1].z = pVolume->m_vFrom.z;
		av[1].x = av[2].x = pVolume->m_vFrom.x;
		av[1].y = pvFrom->y;
		av[2].y = av[0].y;

		Set(0, &av[1], 1, 1, 0x42, 0);
		Set(1, &av[2], 2, 1, 0x42, 0);
		Set(2, &av[0], -1, 1, 0x70, pTo->m_nId);
		m_nCount = 3;
		m_nUsed = 3;

		LTFLOAT fLen = pvFrom->Dist(av[1]);
		fLen += av[1].Dist(av[2]);
		fLen += av[2].Dist(av[0]);
		m_n36e8 = 0;
		m_pVolume = pVolume;
		m_n36d8 = 1;
		m_fLength = fLen;
		return LTTRUE;
	}

	if (!Start(pvFrom, &av[0], pVolume, 0, 0x30 | (pTo->IsDoor() ? 4 : 0), 0, pTo->m_nId))


		while (!Step()) ;
	return LTTRUE;
}

LTBOOL DHAIPath::ToNode(DHAINode* pFrom, LTVector* pvTo, DHAIVolume* pVolume)
{
	LTVector av[3];
	pFrom->GetEntry(pVolume->m_nIndex, &av[0]);

	if (pVolume->m_bDirected)
	{
		av[2].z = pVolume->m_vFrom.z;
		av[1].z = pVolume->m_vFrom.z;
		av[1].x = av[2].x = pVolume->m_vFrom.x;
		av[1].y = av[0].y;
		av[2].y = pvTo->y;

		Set(0, &av[0], 1, 1, 0x50, pFrom->m_nId);
		Set(1, &av[1], 2, 1, 0x42, 0);
		Set(2, &av[2], -1, 1, 0x42, 0);
		m_nCount = 3;
		m_nUsed = 3;

		LTFLOAT fLen = av[2].Dist(*pvTo);
		fLen += av[1].Dist(av[2]);
		fLen += av[0].Dist(av[1]);
		m_n36e8 = 0;
		m_pVolume = pVolume;
		m_n36d8 = 1;
		m_fLength = fLen;
		return LTTRUE;
	}

	uint32 dwFrom = 0x10 | (pFrom->IsDoor() ? 8 : 0);
	if (!Start(&av[0], pvTo, pVolume, dwFrom, 0, pFrom->m_nId, 0))

		while (!Step()) ;
	return LTTRUE;
}

LTBOOL DHAIPath::Direct(LTVector* pvFrom, LTVector* pvTo, DHAIVolume* pVolume)
{
	if (pVolume->m_bDirected)
	{
		LTVector av[2];
		av[1].z = pVolume->m_vFrom.z;
		av[0].z = pVolume->m_vFrom.z;
		av[0].x = av[1].x = pVolume->m_vFrom.x;
		av[0].y = pvFrom->y;
		av[1].y = pvTo->y;




		Set(0, &av[0], 1, 1, 0x42, 0);
		Set(1, &av[1], -1, 1, 0x42, 0);

		m_nCount = 2;
		m_nUsed = 2;
		m_fLength = pvFrom->Dist(*pvTo);
		m_n36e8 = 0;
		m_n36d8 = 1;
		m_pVolume = pVolume;
		return LTTRUE;
	}

	if (!Start(pvFrom, pvTo, pVolume, 0, 0, 0, 0))
		while (!Step()) ;
	return LTTRUE;
}

// Joins another path onto this one's end. When pOther starts at a door node
// (flag 0x10) that is a plain door (no flag 0x1e, neither m_an60 pair in use,
// m_f74 at least 50), the crossing is moved to where the two paths' line
// meets the door, kept 25 from its ends, and pulled clear of the edge outline
// on each side; this path is re-walked from its last point and pOther from
// its first. Then pOther's points are inserted after this path's last one.
LTBOOL DHAIPath::Append(DHAIPath* pOther)
{
	int nLast = 0;
	DHAIPath* pThis = this;
	m_vEnd = pOther->m_vEnd;

	int i = 0;
	int nPrev = 0;
	int n;
	for (n = 0; n < m_nCount; n++)
	{
		int nNext = m_aPoints[nLast].m_nNext;
		if (nNext == -1) break;
		nPrev = nLast;
		nLast = nNext;
	}

	if (!m_nCount)
	{
		for (n = 0; n < pOther->m_nCount; n++)
		{
			m_aPoints[i] = pOther->m_aPoints[i];
			i = pOther->m_aPoints[i].m_nNext;
		}
		m_nCount = pOther->m_nCount;
		m_nUsed = pOther->m_nUsed;
	}
	else
	{
		if ((pOther->m_aPoints[0].m_dwFlags & 0x10) && m_nCount > 1 && pOther->m_nCount > 1)
		{
			DHAINode* pNode = g_pDHAINodeMgr->GetNodeInline(pOther->m_aPoints[0].m_nNode);
			if (!(pNode->m_dwFlags & 0x1e) &&
				!(pNode->m_an60[0][0] == pNode->m_an60[0][1] && pNode->m_an60[0][0] != -1) &&
				!(pNode->m_an60[1][0] == pNode->m_an60[1][1] && pNode->m_an60[1][0] != -1) &&
				pNode->m_f74 >= 50.0f)
			{
				DHAISegment segPath;
				LTVector vFrom = m_aPoints[nPrev].m_vPos;
				LTVector vTo = pOther->m_aPoints[pOther->m_aPoints[0].m_nNext].m_vPos;
				segPath.Init(&vFrom, &vTo);
				DHAISegment segDoor;
				segDoor.Init(&pNode->m_vDoorA, &pNode->m_vDoorB);

				LTVector vHit;
				if (segDoor.Intersect(&segPath, &vHit))
				{
					LTVector vDoor = pNode->m_vDoorB - pNode->m_vDoorA;
					LTVector vRel = vHit - pNode->m_vDoorA;
					LTFLOAT fLen = vDoor.Mag();
					LTFLOAT fInv = 1.0f / fLen;
					vDoor *= fInv;
					LTFLOAT fAlong = vDoor.Dot(vRel);
					fLen -= 25.0f;

					if (fAlong < 25.0f)
					{
						vHit = vDoor * 25.0f + pNode->m_vDoorA;
					}
					else if (fAlong > fLen)
					{
						vHit = vDoor * fLen + pNode->m_vDoorA;
					}
					else
					{
						vHit = vDoor * fAlong + pNode->m_vDoorA;
					}

					LTVector vNode; vNode = pNode->m_vPos;
					int bSide = ((pNode->m_vDoorA - vNode).Dot(vHit - vNode) < 0.0f) ? 1 : 0;
					int nSide = (pNode->m_anVolumes[0] == pOther->m_pVolume->m_nIndex) ? 1 : 0;

					LTVector vOut;

					DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolumeInline(pNode->m_anVolumes[nSide]);
					int nEdge = pNode->m_an60[nSide][bSide];
					DHAIEdge* pEdge = (nEdge != -1) ? &pVolume->m_pEdges[nEdge] : LTNULL;
					if (pEdge && pEdge->m_Poly.Intersect(&(&pNode->m_vDoorA)[1 - bSide], &(&pNode->m_vDoorA)[bSide], &vOut))
					{
						LTVector vAway = vNode - (&pNode->m_vDoorA)[bSide];
						vOut += vAway.Normalize();
						if (vOut.DistSqr(vNode) > vHit.DistSqr(vNode))
						{
							vOut = vHit;
						}
					}
					else
					{
						vOut = vHit;
					}

					m_aPoints[nLast].m_vPos = vOut;
					m_aPoints[nLast].m_dwFlags |= 0x80;
					m_aPoints[nLast].m_nNode = pNode->m_nId;
					m_n36d8 = 0;
					m_nCur = nPrev;
					m_nSteps = 100;
					m_pVolume = pVolume;
					while (!pThis->Step()) ;

					if (pThis->m_n36d8)
					{
						int i = m_aPoints[nLast].m_nNext;
						while (i != -1)
						{
							nLast = i;
							i = m_aPoints[i].m_nNext;
						}

						nSide = (nSide == 0);
						pVolume = g_pDHAINodeMgr->GetVolumeInline(pNode->m_anVolumes[nSide]);
						nEdge = pNode->m_an60[nSide][bSide];
						pEdge = (nEdge != -1) ? &pVolume->m_pEdges[nEdge] : LTNULL;
						if (pEdge && pEdge->m_Poly.Intersect(&(&pNode->m_vDoorA)[1 - bSide], &(&pNode->m_vDoorA)[bSide], &vOut))
						{
							LTVector vAway = vNode - (&pNode->m_vDoorA)[bSide];
							vOut += vAway.Normalize();
							if (vOut.DistSqr(vNode) > vHit.DistSqr(vNode))
							{
								vOut = vHit;
							}
						}
						else
						{
							vOut = vHit;
						}

						pOther->m_aPoints[0].m_vPos = vOut;
						pOther->m_aPoints[0].m_dwFlags |= 0x80;
						pOther->m_n36d8 = 0;
						pOther->m_nCur = 0;
						pOther->m_aPoints[0].m_nNode = pNode->m_nId;
						pOther->m_nSteps = 100;
						while (!pOther->Step()) ;
					}
				}
			}
		}

		int i = 0;
		while (1)
		{
			nLast = pThis->Insert(nLast, &pOther->m_aPoints[i].m_vPos, 1, 1, pOther->m_aPoints[i].m_dwFlags, pOther->m_aPoints[i].m_nNode);
			if (nLast == -1) return LTFALSE;
			i = pOther->m_aPoints[i].m_nNext;
			if (i == -1) break;
		}
	}

	m_fLength += pOther->m_fLength;
	return LTTRUE;
}
