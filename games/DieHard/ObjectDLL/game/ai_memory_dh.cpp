// AI memory: what an AI has seen, up to 100 entries, the current one,
// and the look around every 0.1 s that adds the enemies in sight.

#include "characterai_dh.h"

LTBOOL IsPlayer(HOBJECT hObject);
LTBOOL IsAI(HOBJECT hObject);
void DH_GetPlayerViewPos(LTVector* pvPos);
int DH_GetTeam(HOBJECT hObj);
LTBOOL DH_CanHear(HOBJECT hSelf, HOBJECT hOther);

// The memory's globals: on, the time of this update, and the nearest enemy any AI saw in it
int g_bDHMemoryOn = 1;
LTFLOAT g_fDHMemoryNearest;
LTFLOAT g_fDHMemoryTime;

// How far the eye is above an object's position
#define DH_EYE_HEIGHT	40.0f

LTBOOL DHAIMemory::AlertAll()
{
	return g_pDHAIMgr->AlertEnemies(this, 1500.0f);
}

void DHAIMemory::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	// Sized by its members, because the offsets move on x64
	hWrite->WriteRaw(&m_b18 + 1, (uint8*)(m_Pad2) - (uint8*)(&m_b18 + 1));
	hWrite->WriteObject(m_hOwner);
	hWrite->WriteObject(m_hTarget);
	hWrite->WriteObject(m_hLastTarget);
	hWrite->WriteObject(m_dw10);
	hWrite->WriteObject(m_dw14);

	for (int i = 0; i < m_dwCa0; i++)
	{
		hWrite->WriteObject(m_aEntries[i].m_hObj);
	}
}

void DHAIMemory::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	// Sized by its members, because the offsets move on x64
	hRead->ReadRawFL(&m_b18 + 1, (uint8*)(m_Pad2) - (uint8*)(&m_b18 + 1));
	hRead->ReadObjectFL(m_hOwner);
	hRead->ReadObjectFL(m_hTarget);
	hRead->ReadObjectFL(m_hLastTarget);
	hRead->ReadObjectFL(m_dw10);
	hRead->ReadObjectFL(m_dw14);

	for (int i = 0; i < m_dwCa0; i++)
	{
		hRead->ReadObjectFL(m_aEntries[i].m_hObj);
	}
}

HOBJECT DHAIMemory::GetTarget()
{
	if (!g_bDHMemoryOn) return LTNULL;
	if (!m_dwCa0) return LTNULL;
	return m_aEntries[m_n1c].m_hObj;
}

// As GetTarget.
LTFLOAT DHAIMemory::GetTargetTime()
{
	if (!g_bDHMemoryOn) return 0.0f;
	if (!m_dwCa0) return 0.0f;
	return m_aEntries[m_n1c].m_fSeen;
}

void DHAIMemory::Seen(HOBJECT hObj, LTFLOAT fTime)
{
	if (hObj == m_aEntries[m_n1c].m_hObj)
	{
		m_aEntries[m_n1c].m_fSeen = fTime;
	}
}

// As GetTarget.
int DHAIMemory::GetTargetSource()
{
	if (!g_bDHMemoryOn) return -1;
	if (!m_dwCa0) return -1;
	return m_aEntries[m_n1c].m_nSource;
}

LTBOOL DHAIMemory::GetTargetPos(LTVector* pvPos)
{
	if (m_n1c == -1) return LTFALSE;

	*pvPos = m_aEntries[m_n1c].m_vPos;
	return LTTRUE;
}

LTBOOL DHAIMemory::GetTargetSourcePos(LTVector* pvPos)
{
	if (m_n1c == -1) return LTFALSE;

	g_pDHAIMgr->GetSourcePos(m_aEntries[m_n1c].m_nSource, pvPos);
	return LTTRUE;
}

void DHAIMemory::Forget(HOBJECT hObj)
{
	if (m_dw14 == hObj)
	{
		g_pDHAIMgr->DH_Nothing2(m_hOwner, hObj);
		m_dw14 = LTNULL;
	}
}

HOBJECT DHAIMemory::GetLastTarget()
{
	return m_dw14;
}

void DHAIMemory::Remove(HOBJECT hObj)
{
	int nGuard = 0;
	for (int i = 0; i < m_dwCa0; i++)
	{
		if (nGuard++ > 1000) return;

		if (m_aEntries[i].m_hObj == hObj)
		{
			RemoveAt(i);
			return;
		}
	}
}

// An empty inline assembly block gives the function a frame pointer, as retail's has
void DHAIMemory::RemoveAt(int nEntry)
{
	int i = nEntry;
	if (i == -1) i = m_n1c;

	g_pDHAIMgr->OnMemoryRemove(m_hOwner, m_aEntries[i].m_hObj, i == m_n1c);

	if (i == m_n1c)
	{
		HOBJECT hObj = m_dw10;
		m_dw10 = LTNULL;
		m_n1c = -1;
		m_dw14 = hObj;
	}

	m_dwCa0--;

	int nGuard = 0;
	for (; i < m_dwCa0; i++)
	{
		if (nGuard++ > 1000) break;
		m_aEntries[i] = m_aEntries[i + 1];
	}
}

// Looks for the enemies in sight, every m_fCb0 (0.1 s); thinks over what it
// knows every m_fCb4.
LTBOOL DHAIMemory::Update()
{
	g_fDHMemoryTime = g_pLTServer->GetTime();

	if (m_fCac <= g_fDHMemoryTime)
	{
		int nSources = g_pDHAIMgr->GetNumSources();
		DHAISoundSource* pSource = g_pDHAIMgr->GetSource(0);
		int nTeam = DH_GetTeam(m_hOwner);
		g_fDHMemoryNearest = 1.0e11f;

		int nGuard = 0;
		for (int i = 0; i < nSources; i++, pSource++)
		{
			if (nGuard++ > 1000) break;

			if (pSource->m_hObj && nTeam != DH_GetTeam(pSource->m_hObj))
			{
				Consider(pSource);
			}
		}

		m_fCac = g_fDHMemoryTime + m_fCb0;
		m_fCb0 = 0.1f;
	}

	if (m_fCa8 <= g_fDHMemoryTime)
	{
		m_fCa8 = g_fDHMemoryTime + m_fCb4;
		Think();
	}

	return LTTRUE;
}

// Looks again at everything it remembers: each entry's flags become 1 in
// view, 2 blocked and 0x20 seen within 15 s; the nearest entry gets 4 (and
// 0x10 within 200), the nearest one in view 0x80. Entries marked 0x40 are
// dropped. Then the current entry moves to the nearest one unless it was seen
// within 2 s, is marked 8, or is the only one.
void DHAIMemory::Think()
{
	if (!m_dwCa0) return;

	LTVector vEye;
	g_pLTServer->GetObjectPos(m_hOwner, &vEye);
	vEye.y += DH_EYE_HEIGHT;

	LTFLOAT fTime = g_pLTServer->GetTime();
	int nNearest = -1;
	int nNearestSeen = -1;
	LTFLOAT fNearest = 1.0e11f;
	LTFLOAT fNearestSeen = 1.0e11f;

	int nGuard = 0;
	int i;
	for (i = 0; i < m_dwCa0; i++)
	{
		if (nGuard++ > 1000) break;

		Entry* pEntry = &m_aEntries[i];
		HOBJECT hObj = pEntry->m_hObj;

		LTVector vPos;
		if (IsPlayer(hObj))
		{
			DH_GetPlayerViewPos(&vPos);
		}
		else
		{
			g_pLTServer->GetObjectPos(hObj, &vPos);
		}
		vPos.y += DH_EYE_HEIGHT;

		CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(m_hOwner);
		uint32 dwFlags = pAI->IsBlockedBy(&vEye, &vPos, hObj) ? 2 : 0;
		dwFlags |= (dwFlags & 2) ? 0 : (pAI->InFOV(hObj, LTNULL, LTNULL) != 0);

		if (dwFlags & 1)
		{
			pEntry->m_fSeen = fTime;
			pEntry->m_vPos = vPos;
		}

		if (fTime - pEntry->m_fSeen < 15.0f)
		{
			dwFlags |= 0x20;
		}

		pEntry->m_dwFlags = dwFlags;
		vPos = pEntry->m_vPos;

		LTFLOAT fDist = vPos.Dist(vEye);
		if (fDist < fNearest)
		{
			fNearest = fDist;
			nNearest = i;
		}

		if ((dwFlags & 1) && fDist < fNearestSeen)
		{
			fNearestSeen = fDist;
			nNearestSeen = i;
		}
	}

	if (nNearest == -1) return;

	m_aEntries[nNearest].m_dwFlags |= 4;

	if (nNearestSeen != -1)
	{
		m_aEntries[nNearestSeen].m_dwFlags |= 0x80;
	}

	m_fCa4 = fNearest;
	if (fNearest < 200.0f)
	{
		m_aEntries[nNearest].m_dwFlags |= 0x10;
		m_aEntries[nNearest].m_fTime = fTime;
	}

	nGuard = 0;
	for (i = 0; i < m_dwCa0; i++)
	{
		if (nGuard++ > 1000) break;

		if (m_aEntries[i].m_dwFlags & 0x40)
		{
			RemoveAt(i);
			i--;
		}
		// Retail tests and marks the nearest entry here, not entry i.
		else if (m_aEntries[nNearest].m_vPos.Dist(vEye) < 500.0f)
		{
			m_aEntries[nNearest].m_dwFlags |= 8;
		}
	}

	// With no current entry retail reads entry -1, which is the header.
	// The header is laid out differently here, so neither is read.
	int nCur = m_n1c;
	LTBOOL bRecent = (nCur != -1 && fTime - m_aEntries[nCur].m_fSeen < 2.0f);
	uint32 dwClose = (nCur != -1) ? (m_aEntries[nCur].m_dwFlags & 8) : 0;
	LTBOOL bOnly = (nCur == -1 && m_dwCa0 < 2);
	LTBOOL bKeep = (bRecent || dwClose || bOnly);

	// The OR is inside the test, so retail branches on its result, which is never zero
	if (nCur != nNearest && (m_aEntries[nNearest].m_dwFlags |= 0x10))
	{
		SetCurrent(nNearest);
	}
	else if (!bKeep)
	{
		if (nNearestSeen != -1 && nNearestSeen != m_n1c && (m_aEntries[nNearestSeen].m_dwFlags & 8))
		{
			SetCurrent(nNearestSeen);
		}
		else if (nNearest != m_n1c && (m_aEntries[nNearest].m_dwFlags & 8))
		{
			SetCurrent(nNearest);
		}
		else if (nNearestSeen != -1 && nNearestSeen != m_n1c)
		{
			SetCurrent(nNearestSeen);
		}
		else if (nNearest != m_n1c)
		{
			SetCurrent(nNearest);
		}
	}

	m_fCb4 = 0.1f;
}

// Remembers pSource's object when it is an enemy in range, in view and not
// blocked.
void DHAIMemory::Consider(DHAISoundSource* pSource)
{
	if (IsIgnored(pSource->m_nType)) return;
	if (!DH_CanHear(m_hOwner, pSource->m_hObj)) return;

	LTVector vEye;
	g_pLTServer->GetObjectPos(m_hOwner, &vEye);
	vEye.y += DH_EYE_HEIGHT;

	LTVector vPos;
	if (!IsPlayer(pSource->m_hObj))
	{
		g_pLTServer->GetObjectPos(pSource->m_hObj, &vPos);
	}
	else
	{
		DH_GetPlayerViewPos(&vPos);
	}
	vPos.y += DH_EYE_HEIGHT;

	LTFLOAT fDist = vPos.Dist(vEye);
	if (fDist > m_pAttrib->afValues[AIP_SEEDIST]) return;

	if (fDist < g_fDHMemoryNearest)
	{
		g_fDHMemoryNearest = fDist;
	}

	CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(m_hOwner);
	if (!pAI->InFOV(pSource->m_hObj, LTNULL, LTNULL)) return;
	if (pAI->IsBlockedBy(&vEye, &vPos, pSource->m_hObj)) return;

	SetTarget(pSource->m_hObj, LTFALSE);
}

// Is the source already remembered (or the current entry's number)?
LTBOOL DHAIMemory::IsIgnored(int nType)
{
	if (m_n1c == nType) return LTTRUE;

	int nGuard = 0;
	for (int i = 0; i < m_dwCa0; i++)
	{
		if (nGuard++ > 1000) break;
		if (m_aEntries[i].m_nSource == nType) return LTTRUE;
	}

	return LTFALSE;
}

// The AI manager's source id for an object: 0 the player, -1 none.
int DH_GetSourceId(HOBJECT hObj)
{
	if (IsPlayer(hObj)) return 0;
	if (!IsAI(hObj)) return -1;

	return ((CharacterAI*)g_pLTServer->HandleToObject(hObj))->m_n3c08;
}

void DHAIMemory::SetTarget(HOBJECT hObj, LTBOOL bAlert)
{
	m_fCa8 = g_fDHMemoryTime;
	m_fCac = g_fDHMemoryTime;
	if (m_dwCa0 >= 99) return;

	int nSource = DH_GetSourceId(hObj);
	if (nSource == -1) return;
	if (IsIgnored(nSource)) return;

	if (bAlert)
	{
		if (m_n1c != -1 && m_aEntries[m_n1c].m_fTime > 1.0f)
		{
			m_dw14 = m_dw10;
			m_dw10 = LTNULL;
		}
		m_aEntries[m_dwCa0].m_fTime = g_pLTServer->GetTime();
	}
	else
	{
		m_aEntries[m_dwCa0].m_fTime = -1.0e11f;
	}

	if (!m_dw10)
	{
		m_dw10 = hObj;
		m_n1c = m_dwCa0;
	}

	g_pDHAIMgr->DH_Nothing2(m_hOwner, hObj);
	m_aEntries[m_dwCa0].m_hObj = hObj;
	m_aEntries[m_dwCa0].m_dwFlags = 0x21;
	m_aEntries[m_dwCa0].m_nSource = nSource;
	m_aEntries[m_dwCa0].m_fSeen = g_pLTServer->GetTime();
	g_pLTServer->GetObjectPos(hObj, &m_aEntries[m_dwCa0].m_vPos);
	m_dwCa0++;
}

void DHAIMemory::SetCurrent(int nEntry)
{
	m_n1c = nEntry;
	m_dw14 = m_dw10;
	if (nEntry == -1)
	{
		m_dw10 = LTNULL;
	}
	else
	{
		m_dw10 = m_aEntries[nEntry].m_hObj;
	}
}

