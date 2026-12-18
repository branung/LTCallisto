// The AI squad list: up to 100 (source, target, flag) entries that the AI manager adds to and removes from

#include "terroristai_dh.h"

struct DHAISquad
{
	int			m_nSource;
	HOBJECT		m_hTarget;
	LTBOOL		m_bKeep;
};

class DHAISquads
{
public:
	~DHAISquads() {}

	DHAISquad	m_aSquads[100];
	int			m_nSquads;
};

DHAISquads g_DHAISquads;

// What clears TerroristAI's m_Squad (terroristai_dh.h)

void DHAISquadTimer::Clear()
{
	m_nCount = 0;
	m_fTime = 0.0f;
}

LTBOOL DHAIMgr::AddSquad(int nSource, HOBJECT hTarget, LTBOOL bKeep)
{
	int nSquads = g_DHAISquads.m_nSquads;
	if (nSquads >= 100) return LTFALSE;

	g_DHAISquads.m_aSquads[nSquads].m_nSource = nSource;
	g_DHAISquads.m_aSquads[nSquads].m_hTarget = hTarget;
	g_DHAISquads.m_aSquads[nSquads].m_bKeep = bKeep;
	if (bKeep)
	{
		g_DHAISquads.m_nSquads = nSquads + 1;
	}

	return LTTRUE;
}

LTBOOL DHAIMgr::DH_GroupRemove(int nSource)
{
	int nGuard = 0;
	for (int i = 0; i < g_DHAISquads.m_nSquads; i++)
	{
		if (nGuard++ > 1000) break;

		if (g_DHAISquads.m_aSquads[i].m_nSource == nSource)
		{
			int nGuard2 = 0;
			int nSquads = g_DHAISquads.m_nSquads - 1;
			for (int j = i; j < nSquads; j++)
			{
				if (nGuard2++ > 1000) break;
				g_DHAISquads.m_aSquads[j] = g_DHAISquads.m_aSquads[j + 1];
			}

			g_DHAISquads.m_nSquads = nSquads;
			return LTTRUE;
		}
	}

	return LTFALSE;
}

// The squad's crouch order, each TerroristAI update: carry out the order in m_Squad.m_nCount, then in a firing state
// join the squad list on the target. AddSquad's third argument is only ever tested, so it takes whether the owner is set.
#define DH_SQUAD_KEEP(p)	((p) != LTNULL)
void TerroristAI::DH_UpdateCrouch()
{
	int nOrder = m_Squad.m_nCount;
	m_dwState3c00 &= ~0x2000000;

	if (nOrder)
	{
		LTFLOAT fTime = m_fTime;
		bool bReady = true;
		if (fTime < m_Squad.m_fTime)
		{
			bReady = false;
		}
		else
		{
			m_Squad.m_fTime = m_fTime + 1.0f;
			fTime = m_fTime;
		}

		if (nOrder == 1)
		{
			if (m_n3dec != 4)
			{
				DH_SetCrouch(nOrder);
				if (m_eState != 0x20 && bReady) SetNextState(0x1a, 6);
			}
		}
		else if (nOrder == 2)
		{
			if (m_n3dec == 4)
			{
				DH_SetCrouch(0);
				if (m_eState != 0x20 && bReady) SetNextState(0x1a, 6);
			}
		}
		else if (nOrder == 3)
		{
			m_Dodge.SetHit(fTime);
		}
	}

	if (DH_InGunAttackState())
	{
		if (g_pDHAIMgr->AddSquad(m_n3c08, m_pMemory->GetTarget(), DH_SQUAD_KEEP(&m_Squad)))
		{
			m_dwState3c00 |= 0x2000000;
		}
	}
}
