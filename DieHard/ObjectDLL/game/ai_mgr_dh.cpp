// The AI manager: the 200 objects the AI tracks, entry 0 the player, where each one is and which volume holds it,
// the senses it sends them, the team relation table and its save.

#include "characterai_dh.h"
#include "iltcommon.h"
#include <math.h>

// Elsewhere in the module.
LTBOOL IsPlayer(HOBJECT hObject);
int DH_GetTeam(HOBJECT hObj);
float GetRandom(float min, float max);
LTVector* DH_GetRandomVector(LTVector* pvRet, LTFLOAT fMin, LTFLOAT fMax);
extern LTVector g_vDHInvalidPos;

// The AI's global helpers, defined with CharacterAI
LTBOOL DH_PlayerArmed();
void DH_AIStopSay();
void DH_PlayerStopSay();
void DH_AIStopSaying(HOBJECT hObj);
void DH_AIGetPosOf(HOBJECT hObj, LTVector* pvPos);
LTBOOL DH_AIIsHidden(HOBJECT hObj);
LTBOOL DH_SendSense(HOBJECT hObj, DHAISense* pSense);
void DH_AIRemoved(CharacterAI* pAI);
void DH_AIPushAway(HOBJECT hObj, LTVector* pvPos);
void DH_AIDropped(HOBJECT hObj);
// The empty function a catch all calls
void DH_IgnoreException();

// This unit's, used before their definitions.
LTBOOL DH_CanHear(HOBJECT hSelf, HOBJECT hOther);

// The team relations, 5 by 5, the flag that makes every team an ally of team 0, and the AI manager
int g_nDHRelationsAlly;
int g_aDHRelations[5][5];
DHAIMgr* g_pDHAIMgr;



// ----------------------------------------------------------------------- //

DHAIMgr::DHAIMgr()
{
	m_pList = new DHAIList;
	// DHAIList has no constructor and Init frees m_pPoints, and retail's came from zeroed heap pages
	m_pList->Reset();
	// Nothing else sets the count before a world's AI file
	m_nSources = 0;
	m_pList->Init(4);
}

DHAIMgr::~DHAIMgr()
{
	m_pList->Term();
	delete m_pList;
	m_pList = LTNULL;
}

CAIAnimButes* DHAIMgr::GetModel(int nId)
{
	DHAISoundSource* pSource = &m_aSources[nId];
	if (!pSource->m_hObj) return LTNULL;

	// By name, because x64 puts it elsewhere
	return ((CCharacter*)g_pLTServer->HandleToObject(pSource->m_hObj))->m_pDHModelC4;
}

// Hands the sense to one source, or (-1) to every AI.
void DHAIMgr::Broadcast(int nTo, DHAISense* pSense)
{
	if (nTo == -1)
	{
		int nGuard = 0;
		for (int i = 1; i < m_nSources; i++)
		{
			if (nGuard++ > 1000) break;
			if (m_aSources[i].m_hObj)
			{
				DH_SendSense(m_aSources[i].m_hObj, pSense);
			}
		}
	}
	else
	{
		if (m_aSources[nTo].m_hObj)
		{
			DH_SendSense(m_aSources[nTo].m_hObj, pSense);
		}
	}
}

int DHAIMgr::BroadcastIn(HOBJECT hExcept, DHAIList* pList, DHAISense* pSense)
{
	int nSent = 0;
	int nGuard = 0;
	for (int i = 0; i < m_nSources; i++)
	{
		if (nGuard++ > 1000) break;

		HOBJECT hObj = m_aSources[i].m_hObj;
		if (hObj && hExcept != hObj)
		{
			LTVector vPos;
			g_pLTServer->GetObjectPos(hObj, &vPos);
			if (pList->Contains(&vPos))
			{
				if (DH_SendSense(m_aSources[i].m_hObj, pSense)) nSent++;
			}
		}
	}

	return nSent;
}

LTBOOL DHAISoundSource::GetPosOf(HOBJECT hObj, LTVector* pvPos)
{
	if (m_hObj != hObj)
	{
		g_pLTServer->GetObjectPos(hObj, pvPos);
		return LTTRUE;
	}

	return GetPos(pvPos);
}

void DHAISoundSource::Set2(LTVector* pvPos, LTVector* pvDir)
{
	Set(pvPos, pvDir);
}

LTBOOL DHAIMgr::GetSourcePos(int nId, LTVector* pvPos)
{
	return m_aSources[nId].GetPos(pvPos);
}

int DHAIMgr::GetNumSources()
{
	return m_nSources;
}

DHAISoundSource* DHAIMgr::GetSource(int nId)
{
	return &m_aSources[nId];
}

// Moves *pvPos along pFrom's direction, a step to the side away from it,
// until no tracked object but hExcept stands within 50 units of it.
LTBOOL DHAIMgr::Scatter(HOBJECT hExcept, LTVector* pvPos, int nTries, DHAISoundSource* pFrom)
{
	LTBOOL bFound = LTFALSE;
	LTVector vDir = pFrom->m_vDir;
	vDir -= pFrom->m_vLastPos;
	LTVector vStart = pFrom->m_vLastPos;

	LTVector vSide(vDir.z, 0.0f, -vDir.x);
	vSide.Normalize();

	if (vSide.Dot(*pvPos - vStart) < 0.0f)
	{
		vSide = -vSide;
	}
	vSide = vSide * 25.0f;

	LTVector vPos;
	int nGuard = 0;
	while (nTries > 0 && !bFound)
	{
		if (nGuard++ > 1000) break;

		bFound = LTTRUE;
		int nGuard2 = 0;
		for (int i = 0; i < m_nSources; i++)
		{
			if (nGuard2++ > 1000) break;

			HOBJECT hObj = m_aSources[i].m_hObj;
			if (!hObj || hExcept == hObj) continue;

			if (i == 0)
			{
				g_pLTServer->GetObjectPos(m_aSources[0].m_hObj, &vPos);
			}
			else
			{
				DH_AIGetPosOf(hObj, &vPos);
			}

			if (vPos.DistSqr(*pvPos) < 2500.0f)
			{
				LTFLOAT fRand = GetRandom(0.0f, 1.0f);
				nTries--;
				bFound = LTFALSE;
				*pvPos = vStart + vSide + vDir * fRand;
				if (nTries <= 0) break;
			}
		}
	}

	return bFound;
}

// Moves *pvPos away from whatever tracked object stands within 50 units.
LTBOOL DHAIMgr::Spread(HOBJECT hExcept, LTVector* pvPos, int nTries)
{
	LTBOOL bFound = LTFALSE;
	LTVector vPos;
	int nGuard = 0;
	while (nTries > 0 && !bFound)
	{
		if (nGuard++ > 1000) break;

		bFound = LTTRUE;
		int nGuard2 = 0;
		for (int i = 0; i < m_nSources; i++)
		{
			if (nGuard2++ > 1000) break;

			HOBJECT hObj = m_aSources[i].m_hObj;
			if (!hObj || hExcept == hObj) continue;

			if (i == 0)
			{
				g_pLTServer->GetObjectPos(m_aSources[0].m_hObj, &vPos);
			}
			else
			{
				DH_AIGetPosOf(hObj, &vPos);
			}

			if (vPos.DistSqr(*pvPos) < 2500.0f)
			{
				LTVector vAway = *pvPos - vPos;
				LTVector vRand;
				LTVector vDir; vDir = vAway + *DH_GetRandomVector(&vRand, 0.01f, 0.02f);
				vDir.Normalize();
				nTries--;
				bFound = LTFALSE;
				*pvPos = vPos + vDir * 50.0f;
				if (nTries <= 0) break;
			}
		}
	}

	return bFound;
}

// Every source of another team within fDist that pMemory's owner counts as
// an enemy becomes its target.
LTBOOL DHAIMgr::AlertEnemies(DHAIMemory* pMemory, LTFLOAT fDist)
{
	int nSources = m_nSources;
	DHAISoundSource* pSource = m_aSources;
	int nTeam = DH_GetTeam(pMemory->m_hOwner);
	bool bAlerted = false;
	LTFLOAT fDistSqr = fDist * fDist;
	int nGuard = 0;

	for (int i = 0; i < nSources; i++, pSource++)
	{
		if (nGuard++ > 1000) break;

		if (!pSource->m_hObj) continue;
		if (nTeam == DH_GetTeam(pSource->m_hObj)) continue;
		if (pMemory->IsIgnored(pSource->m_nType)) continue;
		if (!DH_CanHear(pMemory->m_hOwner, pSource->m_hObj)) continue;

		LTVector vPos, vSource;
		g_pLTServer->GetObjectPos(pMemory->m_hOwner, &vPos);
		g_pLTServer->GetObjectPos(pSource->m_hObj, &vSource);
		if (vPos.DistSqr(vSource) > fDistSqr) continue;

		bAlerted = true;
		pMemory->SetTarget(pSource->m_hObj, 0);
	}

	return bAlerted;
}

void DHAISoundSource::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	hRead->ReadRawFL(&m_b4 + 1, 0x43);
	hRead->ReadObjectFL(m_hObj);
}

void DHAISoundSource::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteRaw(&m_b4 + 1, 0x43);
	hWrite->WriteObject(m_hObj);
}

void DHAISoundSource::Init(HOBJECT hObj, int nType, LTVector* pvPos, LTBOOL bTrack)
{
	m_bTrack	= bTrack;
	m_hObj		= hObj;
	m_nType		= nType;
	m_vPos		= *pvPos;
	m_vLastPos	= m_vPos;
	m_vDir.Init();

	m_nVolume = g_pDHAINodeMgr->FindNearestNode(pvPos);
	if (m_nVolume == -1)
	{
		m_nVolume = g_pDHAINodeMgr->FindNearestVolume(pvPos);
	}

	Update();
}

void DHAISoundSource::Check()
{
	if (!m_bTrack) return;

	if (g_pLTServer->GetTime() - m_fTime > 0.05f)
	{
		Update();
	}
}

// Finds the volume the source stands in and the last place in it.
void DHAISoundSource::Update()
{
	if (!g_pDHAINodeMgr->IsActive()) return;

	LTVector vPos = m_vPos;
	DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(m_nVolume);
	if (!pVolume) return;

	int nVolume = m_nVolume;
	m_bNear = LTTRUE;
	if (!pVolume->IsIn(&vPos))
	{
		nVolume = g_pDHAINodeMgr->FindNearestNode(&vPos);
		if (nVolume == -1)
		{
			m_bNear = m_vPos.DistSqr(m_vLastPos) < 10000.0f ? LTTRUE : LTFALSE;
		}
	}

	if (nVolume != -1)
	{
		m_nVolume = nVolume;
		pVolume = g_pDHAINodeMgr->GetVolume(nVolume);
		if (pVolume->IsInside(&vPos))
		{
			m_vLastPos = vPos;
			m_vLastPos.y = m_vPos.y;
			m_fTime = g_pLTServer->GetTime();
		}
		else
		{
			DHAIEdge* pEdge = pVolume->GetEdge(pVolume->FindEdge(&vPos));
			pEdge->m_Poly.Clamp(&vPos, &vPos, 1.0f);
			if (pVolume->IsInside(&vPos))
			{
				m_vLastPos = vPos;
				m_vLastPos.y = m_vPos.y;
				m_fTime = g_pLTServer->GetTime();
			}
			else
			{
				m_bNear = m_vPos.DistSqr(m_vLastPos) < 10000.0f ? LTTRUE : LTFALSE;
			}
		}
	}

	m_bValid = LTTRUE;
}

void DHAISoundSource::Set(LTVector* pvPos, LTVector* pvDir)
{
	m_vPos = *pvPos;
	m_vDir = *pvDir;
	m_bValid = LTFALSE;
}

LTBOOL DHAISoundSource::GetPos(LTVector* pvPos)
{
	if (!m_bValid) Update();

	*pvPos = m_vLastPos;
	return LTTRUE;
}

// ----------------------------------------------------------------------- //
// The team relations: bit 0 ally, 1 enemy, 2 neutral, 3 afraid of the armed,
// 4 an enemy of the armed (the player, while armed).

void DH_InitRelations()
{
	g_aDHRelations[0][0] = 0;
	g_aDHRelations[0][1] = 0;
	g_aDHRelations[0][2] = 0;
	g_aDHRelations[0][3] = 0;
	g_aDHRelations[0][4] = 0;
	g_aDHRelations[1][0] = 0x14;
	g_aDHRelations[1][1] = 1;
	g_aDHRelations[1][2] = 4;
	g_aDHRelations[1][3] = 2;
	g_aDHRelations[1][4] = 4;
	g_aDHRelations[2][0] = 1;
	g_aDHRelations[2][1] = 1;
	g_aDHRelations[2][2] = 1;
	g_aDHRelations[2][3] = 0x14;
	g_aDHRelations[2][4] = 0x20;
	g_aDHRelations[3][0] = 2;
	g_aDHRelations[3][1] = 2;
	g_aDHRelations[3][2] = 4;
	g_aDHRelations[3][3] = 1;
	g_aDHRelations[3][4] = 2;
	g_aDHRelations[4][0] = 2;
	g_aDHRelations[4][1] = 2;
	g_aDHRelations[4][2] = 4;
	g_aDHRelations[4][3] = 2;
	g_aDHRelations[4][4] = 1;

	if (g_nDHRelationsAlly)
	{
		g_aDHRelations[0][0] = 4;
		g_aDHRelations[1][0] = 4;
		g_aDHRelations[2][0] = 4;
		g_aDHRelations[3][0] = 4;
		g_aDHRelations[4][0] = 4;
	}
}

int DH_RelationFromName(char* szName)
{
	if (_stricmp("ALLY", szName) == 0) return 1;
	else if (_stricmp("ENEMY", szName) == 0) return 2;
	else if (_stricmp("NEUTRAL", szName) == 0) return 4;
	else if (_stricmp("FEAR_ARMED", szName) == 0) return 8;
	else return _stricmp("ENEMY_ARMED", szName) ? 0 : 0x10;
}

int DH_ParseRelations(char* szRelations)
{
	ConParse parse;
	parse.Init(szRelations);
	if (g_pLTServer->Common()->Parse(&parse) != LT_OK) return 0;

	int nFlags = 0;
	int nGuard = 0;
	for (int i = 0; i < parse.m_nArgs; i++)
	{
		if (nGuard++ > 1000) break;
		nFlags |= DH_RelationFromName((char*)parse.m_Args[i]);
	}

	return nFlags;
}

LTBOOL DH_SetRelation(int nTeam, int nOtherTeam, char* szRelations)
{
	if (nTeam < 0 || nTeam >= 5 || nOtherTeam < 0 || nOtherTeam >= 5) return LTFALSE;

	g_aDHRelations[nTeam][nOtherTeam] = DH_ParseRelations(szRelations);
	return LTTRUE;
}

LTBOOL DH_SetRelationFlags(int nTeam, int nOtherTeam, int nFlags)
{
	if (nTeam < 0 || nTeam >= 5 || nOtherTeam < 0 || nOtherTeam >= 5) return LTFALSE;

	g_aDHRelations[nTeam][nOtherTeam] = nFlags;
	return LTTRUE;
}

int DH_GetRelation(int nTeam, int nOtherTeam)
{
	if (nTeam < 0 || nTeam >= 5 || nOtherTeam < 0 || nOtherTeam >= 5) return 0;

	return g_aDHRelations[nTeam][nOtherTeam];
}

// Is hOther hSelf's enemy (or, for the 0x10 relation, the armed player)?
LTBOOL DH_CanHear(HOBJECT hSelf, HOBJECT hOther)
{
	if (hSelf == hOther) return LTFALSE;

	CCharacter* pSelf = (CCharacter*)g_pLTServer->HandleToObject(hSelf);
	CCharacter* pOther = (CCharacter*)g_pLTServer->HandleToObject(hOther);
	if (!pSelf || !pOther) return LTFALSE;

	int nTeam = pSelf->m_nTeam;
	int nOtherTeam = pOther->m_nTeam;
	if (nTeam == nOtherTeam) return LTFALSE;

	int nRelation;
	if (nTeam < 0 || nTeam >= 5 || nOtherTeam < 0 || nOtherTeam >= 5)
	{
		nRelation = 0;
	}
	else
	{
		nRelation = g_aDHRelations[nTeam][nOtherTeam];
	}

	if (nRelation & 2) return LTTRUE;
	if ((nRelation & 0x10) && IsPlayer(hOther) && DH_PlayerArmed()) return LTTRUE;

	return LTFALSE;
}

void DH_SaveRelations(HMESSAGEWRITE hWrite)
{
	for (int i = 0; i < 5; i++)
	{
		for (int j = 0; j < 5; j++)
		{
			hWrite->WriteDWord(g_aDHRelations[i][j]);
		}
	}
}

void DH_LoadRelations(HMESSAGEREAD hRead)
{
	for (int i = 0; i < 5; i++)
	{
		for (int j = 0; j < 5; j++)
		{
			uint32 dwVal;
			hRead->ReadDWordFL(dwVal);
			g_aDHRelations[i][j] = dwVal;
		}
	}
}

// ----------------------------------------------------------------------- //

void DHAIMgr::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	{
		uint8 nSources;
		hRead->ReadByteFL(nSources);
		m_nSources = nSources;
	}

	int nGuard = 0;
	for (int i = 0; i < m_nSources; i++)
	{
		if (nGuard++ > 1000) break;
		m_aSources[i].Load(hRead, dwLoadFlags);
	}

	DH_LoadRelations(hRead);
}

void DHAIMgr::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteByte((uint8)m_nSources);

	int nGuard = 0;
	for (int i = 0; i < m_nSources; i++)
	{
		if (nGuard++ > 1000) break;
		m_aSources[i].Save(hWrite, dwSaveFlags);
	}

	DH_SaveRelations(hWrite);
}

// How crowded *pvPos is: *pfFriends by those who are not enemies (as
// retail has it, by *pfFriends' own size), *pfEnemies by enemies near it.
void DHAIMgr::Crowding(DHAICoverQuery* pQuery, LTVector* pvPos, LTFLOAT* pfFriends, LTFLOAT* pfEnemies)
{
	DHAISoundSource* pSelf;
	if (pQuery->m_n0 != -1)
	{
		pSelf = &m_aSources[pQuery->m_n0];
	}
	else
	{
		pSelf = LTNULL;
	}

	int nGuard = 0;
	for (int i = 0; i < m_nSources; i++)
	{
		if (nGuard++ > 1000) break;

		DHAISoundSource* pSource = &m_aSources[i];
		HOBJECT hObj = m_aSources[i].m_hObj;
		if (!hObj || pQuery->m_hTarget == hObj) continue;

		LTVector vPos;
		g_pLTServer->GetObjectPos(hObj, &vPos);
		if (!pSelf) continue;

		if (DH_CanHear(pSelf->m_hObj, pSource->m_hObj))
		{
			LTFLOAT fDist = vPos.DistSqr(*pvPos);
			if (fDist < 500.0f)
			{
				if (fDist < 200.0f) *pfEnemies += 1.0f;
				else *pfEnemies += 0.2f;
			}

			LTVector vSource;
			if (i)
			{
				DH_AIGetPosOf(pSource->m_hObj, &vSource);
			}
			else
			{
				vSource = vPos;
			}

			fDist = vSource.DistSqr(*pvPos);
			if (fDist < 500.0f)
			{
				if (fDist < 200.0f) *pfEnemies += 2.0f;
				else *pfEnemies += 1.0f;
			}
		}
		else
		{
			if (vPos.DistSqr(*pvPos) < 500.0f)
			{
				if (*pfFriends < 200.0f) *pfFriends += 2.0f;
				else *pfFriends += 1.0f;
			}
		}
	}
}

// Asks every AI but nExcept standing within 50 units of *pvPos (and within
// 80 of its height) to make way.
void DHAIMgr::PushAway(int nExcept, LTVector* pvPos)
{
	int nGuard = 0;
	for (int i = 1; i < m_nSources; i++)
	{
		if (nGuard++ > 1000) break;
		if (i == nExcept) continue;

		HOBJECT hObj = m_aSources[i].m_hObj;
		if (!hObj) continue;

		LTVector vPos;
		g_pLTServer->GetObjectPos(hObj, &vPos);
		LTFLOAT fHeight = (LTFLOAT)fabs(vPos.y - pvPos->y);
		if (fHeight > 80.0f) continue;

		vPos.y = pvPos->y;
		if (pvPos->DistSqr(vPos) < 2500.0f)
		{
			DH_AIPushAway(m_aSources[i].m_hObj, pvPos);
		}
	}
}

int DHAIMgr::FindNear(HOBJECT hExcept, LTVector* pvPos)
{
	int nGuard = 0;
	for (int i = 0; i < m_nSources; i++)
	{
		if (nGuard++ > 1000) break;

		HOBJECT hObj = m_aSources[i].m_hObj;
		if (hObj && hExcept != hObj)
		{
			LTVector vPos;
			g_pLTServer->GetObjectPos(hObj, &vPos);
			if (vPos.DistSqr(*pvPos) < 2500.0f) return i;
		}
	}

	return -1;
}

LTBOOL DHAIMgr::InCover(HOBJECT hExcept, LTVector* pvPos)
{
	LTBOOL bFound = LTFALSE;
	int nGuard = 0;
	for (int i = 0; i < m_nSources; i++)
	{
		if (nGuard++ > 1000) break;

		HOBJECT hObj = m_aSources[i].m_hObj;
		if (hObj && hExcept != hObj)
		{
			if (i && DH_AIIsHidden(hObj)) continue;

			LTVector vPos;
			g_pLTServer->GetObjectPos(m_aSources[i].m_hObj, &vPos);
			if (vPos.DistSqr(*pvPos) < 2500.0f)
			{
				bFound = LTTRUE;
				break;
			}
		}
	}

	return bFound;
}

LTBOOL DHAIMgr::Update()
{
	try
	{
		if (m_nSources < 0) m_nSources = 0;
		if (m_nSources >= 200) m_nSources = 199;

		if (!g_pDHAINodeMgr->IsActive())
		{
			m_aSources[0].m_vLastPos = g_vDHInvalidPos;
			m_aSources[0].m_vPos = m_aSources[0].m_vLastPos;
		}
		else if (m_aSources[0].m_hObj)
		{
			m_aSources[0].Check();
		}
	}
	catch (...)
	{
		DH_IgnoreException();
	}

	return LTTRUE;
}

void DHAIMgr::Remove(int nId)
{
	if (nId == -1) return;

	m_aSources[nId].m_hObj = LTNULL;
	if (nId != m_nSources - 1) return;

	int nGuard = 0;
	while (nId > 0)
	{
		if (nGuard++ > 1000) break;
		if (m_aSources[nId].m_hObj) break;
		m_nSources--;
		nId--;
	}
}

void DHAIMgr::AIDied(CharacterAI* pAI, HOBJECT hKiller, bool bDied, bool bSilent)
{
	if (bDied && !bSilent)
	{
		DHAISense sense;
		sense.m_eType	= 3;
		sense.m_hSource	= pAI->m_hObject;
		sense.m_hOther	= hKiller;
		sense.Send(-1);
		DH_AIRemoved(pAI);
		if (IsPlayer(pAI->m_hObject)) return;
	}

	int nId = pAI->m_n3c08;
	if (nId == -1) return;

	if (pAI->m_dwState3c00 & 0x2000000)
	{
		DH_GroupRemove(nId);
	}
	Remove(nId);
}

void DHAIMgr::RemoveAI(CharacterAI* pAI)
{
	DHAISense sense(-1, 0xd, pAI->m_hObject);
	if (IsPlayer(pAI->m_hObject)) return;

	g_pDHAIMgr->Remove(pAI->m_n3c08);
	DH_AIDropped(pAI->m_hObject);
	DH_AIRemoved(pAI);
}

int DHAIMgr::AddSource(CharacterAI* pAI)
{
	m_nSources++;
	return m_nSources - 1;
}

void DHAIMgr::StopAll()
{
	int nSources = m_nSources;
	int nGuard = 0;
	for (int i = 1; i < nSources; i++)
	{
		if (nGuard++ > 1000) break;
		if (m_aSources[i].m_hObj)
		{
			DH_AIStopSaying(m_aSources[i].m_hObj);
		}
	}

	DH_PlayerStopSay();
	DH_AIStopSay();
}

void DHAIMgr::Clear()
{
	m_nSources = 0;
}

void DHAIMgr::Reset()
{
	m_nSources = 1;
}

void DHAIMgr::OnMemoryRemove(HOBJECT hOwner, HOBJECT hObj, bool bCurrent)
{
}

// An empty body, as retail's
void DHAIMgr::DH_Nothing2(HOBJECT hOwner, HOBJECT hObj)
{
}


