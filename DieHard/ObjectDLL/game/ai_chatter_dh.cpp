// AI chatter: what each tracked AI wants to say, held back while another AI within 300 units has just said it.
// The line is picked at random from the model's sound sets.

#include "characterai_dh.h"
#include <string.h>

int GetRandom(int lo, int hi);
// The AI's global helpers, defined with CharacterAI
LTBOOL DH_AIIsAwake(CharacterAI* pAI);
HLTSOUND DH_AISayString(CharacterAI* pAI, HSTRING hString);


// The line GetSound picked
static char s_szDHChatter[100];

DHAIGroups g_DHAIGroups;

DHAIGroups::DHAIGroups()
{
}

void DHAIGroups::Update()
{
	LTFLOAT fTime = g_pLTServer->GetTime();

	for (int i = 0; i < 200; i++)
	{
		if (i >= g_pDHAIMgr->GetNumSources()) break;

		DHAIGroup* pGroup = &m_aGroups[i];
		LTFLOAT* pfTime = &pGroup->m_fTime;
		if (pGroup->m_eEvent == 0 || pGroup->m_eEvent == 1) continue;

		if (fTime - *pfTime > 10.0f)
		{
			*pfTime = fTime;
		}

		int eLast = pGroup->m_eLast;
		if (pGroup->m_eEvent == eLast) goto Next;

		if (eLast && fTime - *pfTime < 5.0f)
		{
			pGroup->m_eLast = 1;
			goto Next;
		}

		{
			bool bAlert = true;
			for (int j = 0; j < 200; j++)
			{
				DHAIGroup* pOther = &m_aGroups[j];
				if (!pOther->m_eEvent || i == j) continue;

				if (pOther->m_eLast == pGroup->m_eEvent)
				{
					LTFLOAT fDist = pOther->m_vPos.Dist(pGroup->m_vPos);
					LTFLOAT fOther = pOther->m_fTime;
					if (fTime - fOther < 2.0f && fDist < 300.0f)
					{
						pGroup->m_eLast = 1;
						goto Next;
					}
				}

				if (pOther->m_vPos.DistSqr(pGroup->m_vPos) < 90000.0f)
				{
					bAlert = false;
				}
			}

			Say(i, bAlert);
		}
Next:	;
	}
}

// One of the record's 13 sound sets, the names and their count
#define DH_PICK(aszSet, nCount)													\
	{																			\
		char* szPick;															\
		if (pModel->nCount)													\
		{																	\
			strcpy(s_szDHChatter, pModel->aszSet[GetRandom(0, pModel->nCount - 1)]);	\
			szPick = s_szDHChatter;												\
		}																	\
		else szPick = LTNULL;													\
		return szPick;														\
	}

char* DHAIGroups::GetSound(int eEvent, bool bAlert, CAIAnimButes* pModel)
{
	if (!pModel) return LTNULL;

	switch (eEvent)
	{
		case 6: DH_PICK(m_aszPain, m_nPainCount)
		case 7: DH_PICK(m_aszDeath, m_nDeathCount)
		case 8: DH_PICK(m_aszFallDeath, m_nFallDeathCount)
	}

	if (bAlert)
	{
		switch (eEvent)
		{
			case 2: DH_PICK(m_aszFighting, m_nFightingCount)
			case 3: DH_PICK(m_aszSpotted, m_nSpottedCount)
			case 4: return LTNULL;
			case 5: DH_PICK(m_aszSearching, m_nSearchingCount)
			case 9: DH_PICK(m_aszHolding, m_nHoldingCount)
		}
	}
	else
	{
		switch (eEvent)
		{
			case 2: DH_PICK(m_aszManyFighting, m_nManyFightingCount)
			case 3: DH_PICK(m_aszManySpotted, m_nManySpottedCount)
			case 4: return LTNULL;
			case 5: DH_PICK(m_aszManySearching, m_nManySearchingCount)
			case 9: DH_PICK(m_aszManyHolding, m_nManyHoldingCount)
		}
	}

	return LTNULL;
}

void DHAIGroups::Say(int nId, bool bAlert)
{
	if (nId == -1) return;

	if (!g_pDHAIMgr->m_aSources[nId].m_hObj)
	{
		m_aGroups[nId].m_eLast = 0;
		m_aGroups[nId].m_eEvent = 0;
		m_aGroups[nId].m_fTime = 0.0f;
		return;
	}

	m_aGroups[nId].m_eLast = m_aGroups[nId].m_eEvent;
	DHAIGroup* pGroup = &m_aGroups[nId];
	g_pDHAIMgr->GetSourcePos(nId, &pGroup->m_vPos);
	pGroup->m_fTime = g_pLTServer->GetTime();

	CAIAnimButes* pModel = g_pDHAIMgr->GetModel(nId);
	if (!pModel) return;

	char* szSound = GetSound(pGroup->m_eLast, bAlert, pModel);
	if (!szSound) return;

	HSTRING hString = g_pLTServer->CreateString(szSound);
	CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(g_pDHAIMgr->m_aSources[nId].m_hObj);
	if (!pAI)
	{
		Clear(nId);
		return;
	}

	if (DH_AIIsAwake(pAI) || pGroup->m_eLast == 6)
	{
		DH_AISayString(pAI, hString);
	}
}

void DHAIGroups::Spotted(int nId, int nParam)
{
	if (!m_aGroups[nId].m_eEvent)
	{
		g_pDHAIMgr->GetSourcePos(nId, &m_aGroups[nId].m_vPos);
		m_aGroups[nId].m_eEvent = 3;
		m_aGroups[nId].m_nParam = nParam;
	}
	else
	{
		g_pDHAIMgr->GetSourcePos(nId, &m_aGroups[nId].m_vPos);
		m_aGroups[nId].m_eEvent = 2;
		m_aGroups[nId].m_nParam = nParam;
	}
}

void DHAIGroups::Event4(int nId, int nParam)
{
	g_pDHAIMgr->GetSourcePos(nId, &m_aGroups[nId].m_vPos);
	m_aGroups[nId].m_eEvent = 4;
	m_aGroups[nId].m_nParam = nParam;
}

void DHAIGroups::Event9(int nId, int nParam)
{
	g_pDHAIMgr->GetSourcePos(nId, &m_aGroups[nId].m_vPos);
	m_aGroups[nId].m_eEvent = 9;
	m_aGroups[nId].m_nParam = nParam;
}

void DHAIGroups::Event5(int nId, int nParam)
{
	g_pDHAIMgr->GetSourcePos(nId, &m_aGroups[nId].m_vPos);
	m_aGroups[nId].m_eEvent = 5;
	m_aGroups[nId].m_nParam = nParam;
}

void DHAIGroups::Clear(int nId)
{
	g_pDHAIMgr->GetSourcePos(nId, &m_aGroups[nId].m_vPos);
	m_aGroups[nId].m_eEvent = 0;
	m_aGroups[nId].m_fTime = -100.0f;
}

void DHAIGroups::Died(int nGroup, uint32 dw3df8)
{
	g_pDHAIMgr->GetSourcePos(nGroup, &m_aGroups[nGroup].m_vPos);
	m_aGroups[nGroup].m_eEvent = (dw3df8 != 0) + 7;
	Say(nGroup, true);
	m_aGroups[nGroup].m_eEvent = 0;
	m_aGroups[nGroup].m_eLast = 0;
}

void DHAIGroups::Damaged(int nGroup)
{
	g_pDHAIMgr->GetSourcePos(nGroup, &m_aGroups[nGroup].m_vPos);

	if (m_aGroups[nGroup].m_eLast == 6)
	{
		LTFLOAT fTime = g_pLTServer->GetTime();
		if (fTime - m_aGroups[nGroup].m_fTime < 0.5f) return;
	}

	m_aGroups[nGroup].m_eEvent = 6;
	Say(nGroup, true);
}
