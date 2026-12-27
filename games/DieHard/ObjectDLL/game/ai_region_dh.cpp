// AI door regions: a door the AI opens and closes, found by name, with five areas on each side
// that must be clear of other AIs, and a user that holds it.

#include "characterai_dh.h"
#include "dh/RotatingDoor.h"

// The server interface CreateServerShell stores
extern ILTServer* g_pDHServerDE;

// The AI's global helpers, defined with CharacterAI
LTBOOL IsKindOf(HOBJECT hObj, const char* szClass);
HOBJECT DH_AIGetObject(CharacterAI* pAI);
// Whether the region's door is locked (door_dh.cpp)
bool DH_DoorLocked(HOBJECT hDoor);

bool DHAIRegion::Touch()
{
	return DH_DoorLocked(m_hDoor);
}

void DHAIRegion::Read(ILTStream* pStream)
{
	pStream->Read(m_szName, sizeof(m_szName));
}

void DHAIRegion::Save(HMESSAGEWRITE hWrite)
{
	hWrite->WriteByte((uint8)m_eState);
	hWrite->WriteByte((uint8)m_eDir);
	hWrite->WriteRaw(m_afTime, 0x14);
	hWrite->WriteObject(DH_AIGetObject(m_pUser));
}

void DHAIRegion::Load(HMESSAGEREAD hRead)
{
	m_eState = hRead->ReadByte();
	m_eDir = hRead->ReadByte();
	hRead->ReadRawFL(m_afTime, 0x14);

	HOBJECT hUser = hRead->ReadObject();
	m_pUser = hUser ? (CharacterAI*)g_pLTServer->HandleToObject(hUser) : LTNULL;
}

DHAIRegion::DHAIRegion()
{
	m_szName[0]	= '\0';
	m_nId		= -1;
	m_hDoor		= LTNULL;
	m_pDoor		= LTNULL;
	m_pUser		= LTNULL;
	m_eDir		= 0;

	for (int i = 0; i < 5; i++)
	{
		m_aLists[i].Reset();
		m_aLists[i].Init(4);
		m_aLists2[i].Reset();
		m_aLists2[i].Init(4);
	}
}

DHAIRegion::~DHAIRegion()
{
	for (int i = 0; i < 5; i++)
	{
		m_aLists[i].Term();
		m_aLists2[i].Term();
	}
}

void DHAIRegion::Release(CharacterAI* pAI)
{
	if (pAI == m_pUser)
	{
		m_pUser = LTNULL;
	}
}

bool DHAIRegion::FindDoor()
{
	ObjArray<HOBJECT, 1> objArray;
	g_pDHServerDE->FindNamedObjects(m_szName, objArray, LTNULL);
	if (!objArray.NumObjects())
	{
		m_hDoor = LTNULL;
		return false;
	}

	HOBJECT hDoor = objArray.GetObject(0);
	m_pUser = LTNULL;
	m_hDoor = hDoor;
	m_pDoor = (CDoor*)g_pLTServer->HandleToObject(m_hDoor);
	m_pDoor->SetController((CDoorController*)this);

	for (int i = 0; i < 5; i++)
	{
		m_afTime[i] = -1.0e11f;
	}

	return Parse() ? true : false;
}

// May the door take the command now? Not while it is already doing it.
bool DHAIRegion::CanUse(int eCmd)
{
	if (!m_pDoor) return false;

	switch (eCmd)
	{
		case 1:
			if (m_eState == 3 || m_eState == 6) return true;
			return false;

		case 3:
			if (m_eState == 3 || m_eState == 4 || m_eState == 2) return false;
			return true;

		case 6:
			if (m_eState == 6 || m_eState == 7 || m_eState == 5) return false;
			return true;
	}

	return false;
}

bool DHAIRegion::CannotUse(int eCmd)
{
	return !CanUse(eCmd);
}


// Is pAI standing in the area on the side of the door it is working? If so it is blocked,
// and *pvDest is where to wait instead: its own position, or a point out from the area's second longest side.
void DHAIRegion::Check(CharacterAI* pAI, int nNode, bool* pbBlocked, LTVector* pvDest)
{
	g_pDHAINodeMgr->GetNode(nNode);

	LTVector vPos;
	g_pLTServer->GetObjectPos(pAI->m_hObject, &vPos);

	int nSide;
	if (m_eState == 1)
	{
		LTFLOAT fDist = m_aLists[1].m_vCenter.Dist(vPos);
		nSide = m_aLists[3].m_vCenter.Dist(vPos) < fDist ? 1 : 3;
	}
	else if (m_eState == 2 || m_eState == 3)
	{
		nSide = 1;
	}
	else
	{
		nSide = 3;
	}

	DHAIList* pList = &m_aLists[nSide];
	if (!pList->Contains(&vPos)) return;

	*pbBlocked = true;
	*pvDest = vPos;

	int nEdge;
	{
		const LTVector* pPivot = &m_vPivot;
		LTFLOAT afDist[4];
		int i;
		for (i = 0; i < 4; i++)
		{
			LTVector vA = *pList->GetPoint(pList->Wrap(i));
			LTVector vB = *pList->GetPoint(pList->Wrap(i + 1));
			LTVector vMid; vMid = (vA + vB) * 0.5f;
			afDist[i] = pPivot->DistSqr(vMid);
		}

		nEdge = -1;
		LTFLOAT fMax = 0.0f;
		for (i = 0; i < 4; i++)
		{
			if (afDist[i] > fMax)
			{
				fMax = afDist[i];
				nEdge = i;
			}
		}

		afDist[nEdge] = 0.0f;
		fMax = 0.0f;
		for (i = 0; i < 4; i++)
		{
			if (afDist[i] > fMax)
			{
				fMax = afDist[i];
				nEdge = i;
			}
		}
	}

	if (nEdge == -1) return;

	{
		LTVector vA = *pList->GetPoint(pList->Wrap(nEdge));
		LTVector vB = *pList->GetPoint(pList->Wrap(nEdge + 1));
		LTVector vMid = (vA + vB) * 0.5f;
		LTVector vDir = vMid - m_vPivot;
		vDir.Normalize();
		LTVector vTarget(vDir.x + vMid.x, vDir.y + vMid.y, vDir.z + vMid.z);
		LTVector vProbe = vDir * 20.0f + m_vPivot;
		if (g_pDHAINodeMgr->IsClear(&vProbe, &vTarget))
		{
			*pvDest = vTarget;
			return;
		}
	}

	{
		LTVector vA = *pList->GetPoint(pList->Wrap(nEdge));
		LTVector vB = *pList->GetPoint(pList->Wrap(nEdge + 1));
		LTVector vMid = (vA + vB) * 0.5f;
		LTVector vDir = vMid - m_vPivot;
		vDir.Normalize();
		LTVector vTarget = vDir + vMid;
		LTVector vProbe = vDir * 20.0f + m_vPivot;
		if (g_pDHAINodeMgr->IsClear(&vProbe, &vTarget))
		{
			*pvDest = vTarget;
			return;
		}
	}
}

bool DHAIRegion::Request(CharacterAI* pAI, int nNode, bool* pbBlocked, LTVector* pvDest)
{
	int nCmd = g_pDHAINodeMgr->GetNode(nNode)->m_nDoorCmd;
	*pbBlocked = false;
	if (!m_pDoor) return false;
	if (m_pUser && pAI != m_pUser) return false;

	Check(pAI, nNode, pbBlocked, pvDest);
	if (*pbBlocked) return false;

	m_pUser = pAI;
	if (!IsClear(pAI->m_hObject, 2)) return false;

	if (nCmd == 1)
	{
		m_pDoor->HandleCommand(1, m_pUser->m_hObject);
	}
	else if (nCmd == 3 || nCmd == 6)
	{
		m_pDoor->HandleCommand(2, m_pUser->m_hObject);
	}

	return true;
}

void DHAIRegion::Leave(LTVector* pvPos)
{
	for (int i = 0; i < 5; i++)
	{
		if (m_aLists[i].Contains(pvPos))
		{
			m_afTime[i] = g_pLTServer->GetTime() + 2.0f;
		}
	}
}

// Is the side hObj stands on clear: its wait over, and no AI in either of its areas that objects?
bool DHAIRegion::IsClear(HOBJECT hObj, int nType)
{
	LTVector vPos;
	g_pLTServer->GetObjectPos(hObj, &vPos);

	int nSide;
	if (m_eState == 1)
	{
		LTFLOAT fDist = m_aLists[1].m_vCenter.Dist(vPos);
		nSide = m_aLists[3].m_vCenter.Dist(vPos) < fDist ? 1 : 3;
	}
	else if (m_eState == 2 || m_eState == 3)
	{
		nSide = 1;
	}
	else
	{
		nSide = 3;
	}

	if (g_pLTServer->GetTime() < m_afTime[nSide])
	{
		return false;
	}
	else
	{
		DHAISense sense;
		sense.m_fRadius	= (LTFLOAT)nType;
		sense.m_pData	= (DHAISenseData*)this;
		sense.m_eType	= 10;
		sense.m_n2c		= nSide;
		if (g_pDHAIMgr->BroadcastIn(hObj, &m_aLists[nSide], &sense)) return false;

		sense.m_eType	= 12;
		bool bClear = !g_pDHAIMgr->BroadcastIn(hObj, &m_aLists2[nSide], &sense);
		return bClear;
	}
}

bool DHAIRegion::GetCenter(LTVector* pvPos, int nList)
{
	*pvPos = m_aLists[nList].m_vCenter;
	return true;
}

bool CDoorController::RequestOpen(int nSource, HOBJECT hActivateObj)
{
	DHAIRegion* pRegion = (DHAIRegion*)this;
	if (!pRegion->m_pDoor) return false;
	if (!pRegion->IsClear(hActivateObj, nSource)) return false;
	if (pRegion->m_pUser) return false;
	pRegion->m_pDoor->HandleCommand(1, hActivateObj);
	return true;
}

// As RequestOpen.
bool CDoorController::RequestClose(int nSource, HOBJECT hActivateObj)
{
	DHAIRegion* pRegion = (DHAIRegion*)this;
	if (!pRegion->m_pDoor) return false;
	if (pRegion->m_pUser) return false;
	if (!pRegion->IsClear(hActivateObj, nSource)) return false;
	pRegion->m_pDoor->HandleCommand(2, hActivateObj);
	return true;
}

// Which list a door state uses.
inline int DH_DoorDir(int eState)
{
	switch (eState)
	{
		case 1:	return 0;
		case 2:	return 1;
		case 3:	return 2;
		case 4:	return 1;
		case 5:	return 3;
		case 6:	return 4;
		case 7:	return 3;
	}

	return 0;
}

// The door's new state; a state reached by the AI's own command (bFlag)
// keeps its number, any other but 1 counts three on.
void CDoorController::SetDoorState(uint32 dwState, bool bFlag)
{
	DHAIRegion* pRegion = (DHAIRegion*)this;
	pRegion->m_eState = dwState;
	if (!bFlag && dwState != 1)
	{
		pRegion->m_eState = dwState + 3;
	}

	pRegion->m_eDir = DH_DoorDir(pRegion->m_eState);
}


// The door's hinge, read through a derived view
struct DHAIRegionDoor : public CRotatingDoor
{
	void GetRotationPoint(LTVector& v) { v = m_vRotationPoint; }
	void GetRotationAngles(LTVector& v) { v = m_vRotationAngles; }
};


// A vector times a scalar, through operator*
inline LTVector DH_Scaled(const LTVector& v, LTFLOAT f) { return v * f; }

// (0, 1, 0), characterai_dh.cpp's
extern LTVector g_vDHAIUp;

// Lay the region's ten areas out about a hinged door: a grid of twelve points along the door and its normal,
// then five areas from them, and five more 40 wider. A door that is not hinged has none (TRUE).
bool DHAIRegion::Parse()
{
	if (!IsKindOf(m_hDoor, "CHingedDoor")) return true;

	CDoor* pDoor = m_pDoor;
	if (!pDoor) return false;

	((DHAIRegionDoor*)pDoor)->GetRotationPoint(m_vPivot);
	LTVector vAngles;
	((DHAIRegionDoor*)pDoor)->GetRotationAngles(vAngles);
	LTVector av[12];
	LTVector vPt;

	DHAINode* pNode = g_pDHAINodeMgr->GetNode(m_nId);
	m_vPivot.y = pNode->m_vPos.y;

	LTVector vA, vB;
	vA = pNode->m_vDoorA;
	vB = pNode->m_vDoorB;
	if (m_vPivot.DistSqr(vB) < m_vPivot.DistSqr(vA))
	{
		vA = pNode->m_vDoorB;
		vB = pNode->m_vDoorA;
	}

	vA.x = m_vPivot.x;
	vA.z = m_vPivot.z;
	LTVector vDir;
	VEC_SUB(vDir, vB, vA);
	LTFLOAT fLen = (LTFLOAT)sqrt(vDir.Dot(vDir)) + 10.0f;
	vDir.Normalize();

	LTVector vN;
	vN = pNode->m_avSide[1];
	vN -= pNode->m_avSide[0];
	vN.Normalize();

	LTVector vMid = vA + vDir * (fLen * 0.5f);

	LTRotation rRot;
	g_pLTServer->GetMathLT()->SetupEuler(rRot, vAngles.x, vAngles.y, vAngles.z);
	LTVector vOpen = vMid - m_vPivot;
	vPt = vOpen;
	LTMatrix mat;
	g_pLTServer->GetMathLT()->SetupRotationMatrix(mat, rRot);
	{
		LTVector vOut;
		MatVMul_H(&vOut, &mat, &vPt);
		vOpen = vOut - vPt;
	}
	vOpen = vMid + vOpen;

	g_pDHAINodeMgr->GetVolume(pNode->m_anVolumes[0]);
	if ((vOpen - pNode->m_vPos).Dot(vN) < 0.0f)
	{
		vN = DH_Scaled(vN, -1.0f);
	}

	int i, j;

	LTFLOAT fFar;
	av[0] = vDir * (fLen + 20.0f) + vN * (fLen + 20.0f);
	av[1] = vDir * 20.0f + vN * (fLen + 20.0f);
	av[2] = vDir * -20.0f + vN * (fLen + 20.0f);
	av[3] = vDir * (fLen + 20.0f) + vN * 20.0f;
	av[4] = vDir * 20.0f + vN * 20.0f;
	av[5] = vDir * -20.0f + vN * 20.0f;
	av[6] = vDir * (fLen + 20.0f) + vN * -20.0f;
	av[7] = vDir * 20.0f + vN * -20.0f;
	av[8] = vDir * -20.0f + vN * -20.0f;
	LTFLOAT fNear;
	av[9] = vDir * (fLen + 20.0f) + vN * (-fLen - 20.0f);
	av[10] = vDir * 20.0f + vN * (-fLen - 20.0f);
	av[11] = vDir * -20.0f + vN * (-fLen - 20.0f);

	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 3; j++)
		{
			av[i * 3 + j] += g_vDHAIUp * 3.0f + vA;
		}
	}

	m_aLists[0].Clear();
	vPt = av[3]; m_aLists[0].AddPoint(&vPt);
	vPt = av[6]; m_aLists[0].AddPoint(&vPt);
	vPt = av[8]; m_aLists[0].AddPoint(&vPt);
	vPt = av[5]; m_aLists[0].AddPoint(&vPt);
	m_aLists[0].Update();

	m_aLists[2].Clear();
	vPt = av[8]; m_aLists[2].AddPoint(&vPt);
	vPt = av[2]; m_aLists[2].AddPoint(&vPt);
	vPt = av[1]; m_aLists[2].AddPoint(&vPt);
	vPt = av[7]; m_aLists[2].AddPoint(&vPt);
	m_aLists[2].Update();

	m_aLists[1].Clear();
	vPt = av[8]; m_aLists[1].AddPoint(&vPt);
	vPt = av[2]; m_aLists[1].AddPoint(&vPt);
	vPt = av[0]; m_aLists[1].AddPoint(&vPt);
	vPt = av[6]; m_aLists[1].AddPoint(&vPt);
	m_aLists[1].Update();

	vN = -vN;

	m_aLists[4].Clear();
	vPt = av[4]; m_aLists[4].AddPoint(&vPt);
	vPt = av[10]; m_aLists[4].AddPoint(&vPt);
	vPt = av[11]; m_aLists[4].AddPoint(&vPt);
	vPt = av[5]; m_aLists[4].AddPoint(&vPt);
	m_aLists[4].Update();

	m_aLists[3].Clear();
	vPt = av[9]; m_aLists[3].AddPoint(&vPt);
	vPt = av[11]; m_aLists[3].AddPoint(&vPt);
	vPt = av[5]; m_aLists[3].AddPoint(&vPt);
	vPt = av[3]; m_aLists[3].AddPoint(&vPt);
	m_aLists[3].Update();

	vN = -vN;
	fLen += 40.0f;

	av[0] = vDir * (fLen + 20.0f) + vN * (fLen + 20.0f);
	av[1] = vDir * 20.0f + vN * (fLen + 20.0f);
	av[2] = vDir * -20.0f + vN * (fLen + 20.0f);
	av[3] = vDir * (fLen + 20.0f) + vN * 20.0f;
	av[4] = vDir * 20.0f + vN * 20.0f;
	av[5] = vDir * -20.0f + vN * 20.0f;
	av[6] = vDir * (fLen + 20.0f) + vN * -20.0f;
	av[7] = vDir * 20.0f + vN * -20.0f;
	av[8] = vDir * -20.0f + vN * -20.0f;
	av[9] = vDir * (fLen + 20.0f) + vN * (-fLen - 20.0f);
	av[10] = vDir * 20.0f + vN * (-fLen - 20.0f);
	av[11] = vDir * -20.0f + vN * (-fLen - 20.0f);

	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 3; j++)
		{
			av[i * 3 + j] += g_vDHAIUp * 3.0f + vA;
		}
	}

	m_aLists2[0].Clear();
	vPt = av[3]; m_aLists2[0].AddPoint(&vPt);
	vPt = av[6]; m_aLists2[0].AddPoint(&vPt);
	vPt = av[8]; m_aLists2[0].AddPoint(&vPt);
	vPt = av[5]; m_aLists2[0].AddPoint(&vPt);
	m_aLists2[0].Update();

	m_aLists2[2].Clear();
	vPt = av[8]; m_aLists2[2].AddPoint(&vPt);
	vPt = av[2]; m_aLists2[2].AddPoint(&vPt);
	vPt = av[1]; m_aLists2[2].AddPoint(&vPt);
	vPt = av[7]; m_aLists2[2].AddPoint(&vPt);
	m_aLists2[2].Update();

	m_aLists2[1].Clear();
	vPt = av[8]; m_aLists2[1].AddPoint(&vPt);
	vPt = av[2]; m_aLists2[1].AddPoint(&vPt);
	vPt = av[0]; m_aLists2[1].AddPoint(&vPt);
	vPt = av[6]; m_aLists2[1].AddPoint(&vPt);
	m_aLists2[1].Update();

	vN = -vN;

	m_aLists2[4].Clear();
	vPt = av[4]; m_aLists2[4].AddPoint(&vPt);
	vPt = av[10]; m_aLists2[4].AddPoint(&vPt);
	vPt = av[11]; m_aLists2[4].AddPoint(&vPt);
	vPt = av[5]; m_aLists2[4].AddPoint(&vPt);
	m_aLists2[4].Update();

	m_aLists2[3].Clear();
	vPt = av[9]; m_aLists2[3].AddPoint(&vPt);
	vPt = av[11]; m_aLists2[3].AddPoint(&vPt);
	vPt = av[5]; m_aLists2[3].AddPoint(&vPt);
	vPt = av[3]; m_aLists2[3].AddPoint(&vPt);
	m_aLists2[3].Update();

	return true;
}


void DHAIRegion::GetPoint(LTVector* pvPos, int eCmd)
{
	if (eCmd == 1)
	{
		*pvPos = m_aLists[0].m_vCenter;
	}
	else if (eCmd == 3)
	{
		*pvPos = m_aLists[2].m_vCenter;
	}
	else if (eCmd == 6)
	{
		*pvPos = m_aLists[4].m_vCenter;
	}
}

DHAIList* DHAIRegion::GetCurList()
{
	return &m_aLists[m_eDir];
}

