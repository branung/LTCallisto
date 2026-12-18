// AI path search: the path's two point writers, the node search and the route it leaves, the path query,
// the AI's list of nodes to avoid, and the node manager's node path and door helpers.

#include "characterai_dh.h"
#include <stdlib.h>

LTFLOAT DH_DistSqrToPlayer(LTVector* pvPos);



DHAISearch g_DHAISearch;

DHAIRoute g_DHAIRoute;

// ----------------------------------------------------------------------- //
// The path's point writers.

// Adds a point after nAfter; the new point takes nAfter's link.
int DHAIPath::Insert(int nAfter, LTVector* pvPos, int nAfter10, int n10, uint32 dwFlags, int nNode)
{
	int n = m_nUsed;
	if (n >= 500) return -1;

	m_aPoints[n].m_vPos = *pvPos;
	m_aPoints[n].m_nNext = m_aPoints[nAfter].m_nNext;
	m_aPoints[n].m_n10 = n10;
	m_aPoints[n].m_dwFlags = dwFlags;
	m_aPoints[n].m_nNode = nNode;
	m_aPoints[nAfter].m_nNext = n;
	m_aPoints[nAfter].m_n10 = nAfter10;
	m_nCount++;
	m_nUsed++;
	return n;
}

void DHAIPath::Set(int nPoint, LTVector* pvPos, int nNext, int n10, uint32 dwFlags, int nNode)
{
	m_aPoints[nPoint].m_vPos = *pvPos;
	m_aPoints[nPoint].m_nNext = nNext;
	m_aPoints[nPoint].m_n10 = n10;
	m_aPoints[nPoint].m_dwFlags = dwFlags;
	m_aPoints[nPoint].m_nNode = nNode;
}

// ----------------------------------------------------------------------- //
// The search.

// Seeds the search with the nodes the start volume's edges hold, costed by
// the path from the start position to each.
LTBOOL DHAISearch::Start(DHAIPathQuery* pQuery)
{
	DHAIPath path;

	m_bUseCosts = LTTRUE;
	m_Query = *pQuery;
	m_dwResult = 0;
	m_nOpen = 0;
	m_nFromVolume = pQuery->m_nFromVolume;
	m_nToVolume = pQuery->m_nToVolume;

	if (m_nFromVolume == m_nToVolume)
	{
		m_dwResult = 8;
		return LTFALSE;
	}

	if (m_nFromVolume == -1 || m_nToVolume == -1)
	{
		m_dwResult = 2;
		return LTFALSE;
	}

	m_vFrom = m_Query.m_vFrom;
	m_vTo = m_Query.m_vTo;
	m_nBest = -1;
	m_fBest = 1e11f;
	m_bDone = LTFALSE;
	m_bFound = LTFALSE;

	for (int i = 0; i < g_pDHAINodeMgr->m_dw114; i++)
	{
		m_aNodes[i].m_nNode = i;
		m_aNodes[i].m_fCost = 1e11f;
		m_aNodes[i].m_bOpen = LTFALSE;
		m_aNodes[i].m_nParent = -1;
		m_aNodes[i].m_nVolume = -1;
	}

	DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolumeInline(m_nFromVolume);
	DHAINode* pNodes = g_pDHAINodeMgr->GetNodeInline(0);

	for (int j = 0; j < pVolume->m_nNodes; j++)
	{
		DHAINode* pNode = &pNodes[pVolume->m_pnNodes[j]];
		if (!pNode->CanPass(m_Query.m_dwFlags)) continue;

		DHAITargets* pTargets = m_Query.m_pTargets;
		if (pTargets)
		{
			int nTargets = pTargets->m_nCount;
			for (int k = 0; k < nTargets; k++)
			{
				if (pTargets->m_anNodes[k] == pNode->m_nId) goto next;
			}
		}

		{
			int nOther = pNode->m_anVolumes[0];
			if (pVolume->m_nIndex == nOther)
			{
				nOther = pNode->m_anVolumes[1];
			}

			if (nOther != -1)
			{
				DHAIVolume* pOther = g_pDHAINodeMgr->GetVolumeInline(nOther);
				if (pOther && (pOther->m_dwFlags & 1)) continue;
			}
		}

		path.FromNode(&m_vFrom, pNode, pVolume);
		if (path.m_n36d8)
		{
			m_aNodes[pNode->m_nId].m_fCost = path.m_fLength;
			if (pNode->m_dwFlags & 2)
			{
				m_aNodes[pNode->m_nId].m_fCost += DH_DistSqrToPlayer(&pNode->m_vPos);
			}

			m_aNodes[pNode->m_nId].m_nParent = -1;
			m_aNodes[pNode->m_nId].m_nVolume = (pVolume->m_nIndex == pNode->m_anVolumes[0]) ? pNode->m_anVolumes[1] : pNode->m_anVolumes[0];
			int nNext = m_aNodes[pNode->m_nId].m_nVolume;
			if (nNext >= 0 && nNext < g_pDHAINodeMgr->m_nVolumes)
			{
				m_aNodes[pNode->m_nId].m_bOpen = LTTRUE;
				Push(pNode->m_nId);
				continue;
			}
		}

		if (path.m_n36e8)
		{
			m_dwResult |= 0x40;
		}
		m_dwResult |= 0x80;
next:	;
	}

	return LTTRUE;
}

// Expands the node on top of the open list: into the goal when its volume is
// the goal's, else into each node of its volume that it improves.
LTBOOL DHAISearch::Step()
{
	DHAIPath path;

	if (m_nOpen <= 0)
	{
		m_bDone = m_bFound;
		return LTTRUE;
	}

	int nNode = Pop();
	if (nNode < 0 || nNode >= g_pDHAINodeMgr->m_dw114)
	{
		m_dwResult |= 0x100;
		return LTFALSE;
	}

	DHAISearchNode* pEntry = &m_aNodes[nNode];
	pEntry->m_bOpen = LTFALSE;
	if (m_fBest < pEntry->m_fCost) return LTFALSE;

	int nVolume = pEntry->m_nVolume;
	DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolumeInline(nVolume);
	if (!pVolume)
	{
		m_dwResult |= 0x200;
		return LTFALSE;
	}

	DHAINode* pCur = g_pDHAINodeMgr->GetNodeInline(nNode);
	if (nVolume == m_nToVolume)
	{
		path.FromNode(&m_vTo, pCur, pVolume);
		if (!path.m_n36d8)
		{
			if (path.m_n36e8)
			{
				m_dwResult |= 0x40;
			}
			m_dwResult |= 0x80;
			return LTFALSE;
		}

		LTFLOAT fCost = path.m_fLength + pEntry->m_fCost;
		if (fCost < m_fBest)
		{
			m_fBest = fCost;
			m_nBest = pEntry->m_nNode;
		}

		m_bFound = LTTRUE;
		return LTFALSE;
	}

	{
		int nIndex = pVolume->IndexOf(pEntry->m_nNode);

		int nRow = pVolume->m_nNodes * nIndex;
		for (int j = 0; j < pVolume->m_nNodes; j++)
		{
			int nId = pVolume->m_pnNodes[j];
			if (pEntry->m_nNode == nId || pEntry->m_nParent == nId) continue;

			DHAINode* pNode = g_pDHAINodeMgr->GetNodeInline(nId);
			if (!pNode->CanPass(m_Query.m_dwFlags)) continue;

			DHAITargets* pTargets = m_Query.m_pTargets;
			if (pTargets)
			{
				int nTargets = pTargets->m_nCount;
				for (int k = 0; k < nTargets; k++)
				{
					if (pTargets->m_anNodes[k] == pNode->m_nId) goto next;
				}
			}

			if (!pNode)
			{
				m_dwResult |= 0x400;
				return LTFALSE;
			}

			{
				DHAISearchNode* pNext = &m_aNodes[pNode->m_nId];
				if (pVolume->m_bPaths && m_bUseCosts)
				{
					path.m_fLength = pVolume->m_pCosts[nRow + j].m_fCost;
					path.m_n36e8 = 0;
					path.m_n36d8 = pVolume->m_pCosts[nRow + j].m_bOk;
				}
				else
				{
					path.FromNodes(pCur, pNode, pVolume, LTFALSE);
				}

				if (!path.m_n36d8)
				{
					if (path.m_n36e8)
					{
						m_dwResult |= 0x40;
					}
					m_dwResult |= 0x80;
					return LTFALSE;
				}

				LTFLOAT fCost = path.m_fLength + pEntry->m_fCost;
				if (fCost < pNext->m_fCost)
				{
					pNext->m_fCost = fCost;
					if (pNode->m_dwFlags & 2)
					{
						pNext->m_fCost += DH_DistSqrToPlayer(&pNode->m_vPos);
					}

					pNext->m_nParent = pEntry->m_nNode;
					int nNext = (pEntry->m_nVolume == pNode->m_anVolumes[0]) ? pNode->m_anVolumes[1] : pNode->m_anVolumes[0];
					pNext->m_nVolume = nNext;
					if (!g_pDHAINodeMgr->GetVolumeInline(nNext))
					{
						m_dwResult |= 0x200;
						return LTFALSE;
					}

					if (!pNext->m_bOpen)
					{
						pNext->m_bOpen = LTTRUE;
						Push(pNext->m_nNode);
					}
				}
			}
next:		;
		}
	}

	return LTFALSE;
}

// Runs the search and keeps its best path, last node first.
LTBOOL DHAIRoute::Find(DHAIPathQuery* pQuery)
{
	m_dwResult = 0;
	m_bValid = LTFALSE;

	if (!g_DHAISearch.Start(pQuery))
	{
		m_nFromVolume = g_DHAISearch.m_nFromVolume;
		m_nToVolume = g_DHAISearch.m_nToVolume;
		m_dwResult |= g_DHAISearch.m_dwResult;
		return m_nToVolume == m_nFromVolume;
	}

	while (!g_DHAISearch.Step())
		;

	m_dwResult |= g_DHAISearch.m_dwResult;
	if (!g_DHAISearch.m_bDone) return LTFALSE;

	m_nFromVolume = g_DHAISearch.m_nFromVolume;
	m_nToVolume = g_DHAISearch.m_nToVolume;

	int n = 0;
	DHAISearchNode* pNode = &g_DHAISearch.m_aNodes[g_DHAISearch.m_nBest];
	m_aSteps[n].m_nNode = pNode->m_nNode;
	m_aSteps[n].m_nVolume = pNode->m_nVolume;
	m_aSteps[n].m_nPrev = -1;

	while (pNode->m_nParent != -1)
	{
		pNode = &g_DHAISearch.m_aNodes[pNode->m_nParent];
		int nPrev = n++;
		m_aSteps[n].m_nNode = pNode->m_nNode;
		m_aSteps[n].m_nVolume = pNode->m_nVolume;
		m_aSteps[n].m_nPrev = nPrev;
	}

	m_nSteps = n + 1;
	m_nLast = n;
	m_fCost = g_DHAISearch.m_fBest;
	return m_bValid = LTTRUE;
}

// ----------------------------------------------------------------------- //
// The query.

DHAIPathQuery::DHAIPathQuery()
{
	m_dwFlags = 0;
	m_pTargets = LTNULL;
}

DHAIPathQuery::DHAIPathQuery(LTVector* pvFrom, LTVector* pvTo, uint32 dwFlags, DHAITargets* pTargets)
{
	m_vFrom = *pvFrom;
	m_vTo = *pvTo;
	m_dwFlags = dwFlags;
	m_pTargets = pTargets;
}

// ----------------------------------------------------------------------- //
// The nodes an AI keeps out of its paths.

void DHAITargets::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteWord((uint16)m_nCount);
	if (m_nCount)
	{
		hWrite->WriteRaw(this, m_nCount << 2);
	}
}

void DHAITargets::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	uint16 wCount;
	hRead->ReadWordFL(wCount);
	if (m_nCount = wCount)
	{
		hRead->ReadRawFL(this, m_nCount << 2);
	}
}

DHAITargets::DHAITargets()
{
	m_nCount = 0;
}

void DHAITargets::Remove(int nNode)
{
	for (int i = 0; i < m_nCount; i++)
	{
		if (m_anNodes[i] == nNode)
		{
			// As retail, every pass copies the same pair
			for (int j = i; j < m_nCount - 1; j++)
			{
				m_anNodes[i] = m_anNodes[i + 1];
			}
			m_nCount--;
			return;
		}
	}
}

void DHAITargets::Add(int nNode)
{
	for (int i = 0; i < m_nCount; i++)
	{
		if (m_anNodes[i] == nNode) return;
	}

	if (m_nCount < 100)
	{
		m_anNodes[m_nCount] = nNode;
		m_nCount++;
	}
}

// ----------------------------------------------------------------------- //
// The node manager's node path and door helpers.

void DHAINodeMgr::SetNodePoints(HOBJECT hObj, HMODELNODE hNode, LTVector* pPoints, int nPoints)
{
	m_NodePath.m_dw0 = 0;
	m_NodePath.m_hObj = hObj;
	m_NodePath.m_hNode = hNode;
	m_NodePath.m_Clamp.m_nPoints = m_NodePath.m_List.m_nPoints = nPoints;

	for (int i = 0; i < nPoints; i++)
	{
		m_NodePath.m_Clamp.m_pPoints[i] = m_NodePath.m_List.m_pPoints[i] = pPoints[i];
	}

	m_NodePath.m_Clamp.CalcBounds();
	m_NodePath.m_Clamp.CalcCenter();
	m_NodePath.m_List.CalcBounds();
	m_NodePath.m_List.CalcCenter();
}

void DHAINodeMgr::DH_SetNodePath(HOBJECT hObj, HMODELNODE hNode, DHAIList* pList)
{
	m_NodePath.m_hObj = hObj;
	m_NodePath.m_dw0 = 0;
	m_NodePath.m_hNode = hNode;
	m_NodePath.m_Clamp.m_nPoints = m_NodePath.m_List.m_nPoints = pList->m_nPoints;

	if (hObj)
	{
		for (int i = 0; i < pList->m_nPoints; i++)
		{
			m_NodePath.m_Clamp.m_pPoints[i] = m_NodePath.m_List.m_pPoints[i] = pList->m_pPoints[i];
		}

		m_NodePath.m_Clamp.CalcBounds();
		m_NodePath.m_Clamp.CalcCenter();
		m_NodePath.m_List.CalcBounds();
		m_NodePath.m_List.CalcCenter();
	}
}

DHAINodePath::DHAINodePath()
{
	m_dw0 = 0;
	m_hObj = LTNULL;
	m_List.m_pPoints = (LTVector*)malloc(0xf0);
	m_Clamp.m_pPoints = (LTVector*)malloc(0xf0);
}


DHAINode* DHAINodeMgr::FindDoorIn(int nVolume, LTVector* pvPos)
{
	if (nVolume < 0 || nVolume >= m_nVolumes) return LTNULL;

	DHAIVolume* pVolume = &m_pVolumes[nVolume];
	DHAINode* pBest = LTNULL;
	LTFLOAT fBest = 1e11f;

	for (int i = 0; i < pVolume->m_nNodes; i++)
	{
		DHAINode* pNode = g_pDHAINodeMgr->GetNodeInline(pVolume->m_pnNodes[i]);
		if (pNode->IsDoor())
		{
			LTFLOAT fDist = pNode->m_vPos.DistSqr(*pvPos);
			if (fDist < fBest)
			{
				fBest = fDist;
				pBest = pNode;
			}
		}
	}

	if (pBest && fBest < 40000.0f) return pBest;
	return LTNULL;
}

DHAIRegion* DHAINodeMgr::FindRegion(int nVolume, LTVector* pvPos)
{
	DHAINode* pNode = FindDoorIn(nVolume, pvPos);
	if (pNode) return pNode->m_pRegion;
	return LTNULL;
}

// Clips a move against the volume its start is in (or nearest to).
LTBOOL DHAINodeMgr::ClipMove(LTVector* pvFrom, LTVector* pvTo, LTVector* pvOut)
{
	LTBOOL bResult = LTTRUE;
	*pvOut = *pvFrom;
	LTVector vFrom = *pvFrom;
	LTVector vOut;
	LTVector vTo = *pvTo;

	int nVolume = FindNearestNode(&vFrom);
	if (nVolume == -1)
	{
		ClampToWorld(&vFrom);
		nVolume = FindNearestNode(&vFrom);
	}

	if (nVolume != -1)
	{
		bResult = GetVolumeInline(nVolume)->Clip(&vFrom, &vTo, &vOut, -2);
		if (bResult)
		{
			*pvOut = vOut;
		}
	}

	return bResult;
}

LTBOOL DHAINodeMgr::ClampToNodePath(LTVector* pvPos, int nUnused)
{
	if (m_bActive && m_NodePath.m_hObj && m_NodePath.m_Clamp.Contains(pvPos))
	{
		LTVector vPos = *pvPos;
		m_NodePath.m_Clamp.Clamp(&vPos, pvPos, 1.0f);
		return LTTRUE;
	}

	return LTFALSE;
}

// Moves a position in a doorway to where the AI stands on the near side.
LTBOOL DH_SnapToDoor(LTVector* pvPos, int* pnVolume)
{
	DHAINode* pNode = g_pDHAINodeMgr->FindNearestNodeTo(pvPos);
	if (!pNode) return LTFALSE;

	LTVector vA = pNode->m_vDoorA;
	LTVector vB = pNode->m_vDoorB;
	DHAISegment seg;
	seg.Init(&vA, &vB);

	LTVector vDir = vB - vA;
	LTVector vAlong = vDir;
	vAlong.y = 0.0f;
	LTVector vAcross = seg.m_vNormal;
	vAcross.y = 0.0f;
	vAlong.Normalize();
	vAcross.Normalize();

	vDir.x = pvPos->x - pNode->m_vPos.x;
	vDir.z = pvPos->z - pNode->m_vPos.z;
	LTFLOAT fAZ = vAlong.z;
	LTFLOAT fAlong = fAZ * vDir.z;
	LTFLOAT fDX = vDir.x;
	fAlong += fDX * vAlong.x;
	LTFLOAT fCZ = vAcross.z;
	LTFLOAT fAcross = fCZ * vDir.z;
	LTFLOAT fDX2 = vDir.x;
	fAcross += fDX2 * vAcross.x;

	if (fAlong > -pNode->m_f74 - 50.0f && fAlong < pNode->m_f74 + 50.0f &&
		fAcross > -50.0f && fAcross < 50.0f)
	{
		if (pNode->m_avSide[0].DistSqr(*pvPos) < pNode->m_avSide[1].DistSqr(*pvPos))
		{
			*pvPos = pNode->m_avEntry[0];
			*pnVolume = pNode->m_anVolumes[0];
		}
		else
		{
			*pvPos = pNode->m_avEntry[1];
			*pnVolume = pNode->m_anVolumes[1];
		}

		return LTTRUE;
	}

	return LTFALSE;
}

