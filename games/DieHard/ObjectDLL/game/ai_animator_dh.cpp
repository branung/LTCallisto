// The AI animator, which drives the model's main tracker and one added tracker through two channels

#include "characterai_dh.h"
#include "ltanimtracker.h"
#include "iltmodel.h"
#include "iltphysics.h"
#include <string.h>
#include <math.h>

// The AI's accessors, defined with CharacterAI
HOBJECT DH_AIGetObject(CharacterAI* pAI);
CAIAnimButes* DH_AIGetModel(CharacterAI* pAI);
LTFLOAT* DH_AIGetDimsY(CharacterAI* pAI);
void DH_AIGetPos(CharacterAI* pAI, LTVector* pvPos);
void DH_AISetPos(CharacterAI* pAI, LTVector* pvPos);
// Empty in retail
void DH_AIAnimMissing(HOBJECT hObj, char* szAnim);

// Set while a savegame restores
extern LTBOOL g_bDHAIRestoring;
// The "aitime" tweak (playerobj_dh.cpp).
extern LTFLOAT g_fDHAITime;


// Die Hard's FLAG_ANIMTRANSITION is bit 7, where Jupiter's header has bit 22.
// The engine reads bit 7 under LT2AnimTransitionBit7.
#define DH_FLAG_ANIMTRANSITION	0x80

DHAIAnimator::DHAIAnimator()
{
	memset(m_aChan, 0, sizeof(m_aChan));
	m_dw94 = 1;
}

char* DHAIAnimator::GetAnim()
{
	return m_aChan[0].m_pszAnim;
}

// The channels keep how far through its animation each one is, and the rest is one raw block
void DHAIAnimator::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	DHAIAnimChannel* pChan = m_aChan;
	for (int i = 2; i != 0; i--)
	{
		if (pChan->m_pszAnim)
		{
			uint32 dwTime, dwLength;
			m_pModelLT->GetCurAnimTime(pChan->m_pTracker, dwTime);
			m_pModelLT->GetCurAnimLength(pChan->m_pTracker, dwLength);
			pChan->m_fPercent = (LTFLOAT)dwTime / (dwLength + 1);
		}
		pChan++;
	}

	// Sized by its members, because the offsets move on x64
	hWrite->WriteRaw(&m_b8c + 1, (uint8*)(&m_dw1e0) - (uint8*)(&m_b8c + 1));
}

void DHAIAnimator::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	// Sized by its members, because the offsets move on x64
	hRead->ReadRawFL(&m_b8c + 1, (uint8*)(&m_dw1e0) - (uint8*)(&m_b8c + 1));

	DHAIAnimChannel* pChan = &m_aChan[1];
	pChan->m_pTracker = &m_aTrackers[0];
	m_pModelLT->GetMainTracker(m_hObject, m_aChan[0].m_pTracker);

	for (int i = 0; i < 2; i++)
	{
		if (m_aChan[i].m_pszAnim)
		{
			m_aChan[i].m_dwDirty = 0x74;
			m_aChan[i].m_pszAnim = m_aChan[i].m_szAnim;
		}
		else
		{
			m_aChan[i].m_dwDirty = 0x68;
		}
	}
}

void DHAIAnimator::Init(CharacterAI* pAI)
{
	m_bInited	= 0;
	m_dw90		= 1;
	m_pAI		= pAI;
	m_hObject	= DH_AIGetObject(pAI);
	m_pModelLT	= g_pLTServer->GetModelLT();

	HMODELWEIGHTSET hSet;
	m_pModelLT->FindWeightSet(m_hObject, "null", hSet);
	m_ahWeightSets[0] = hSet;
	m_pModelLT->FindWeightSet(m_hObject, "upper2", hSet);
	m_ahWeightSets[1] = hSet;
	m_pModelLT->FindWeightSet(m_hObject, "upper1", hSet);
	m_ahWeightSets[2] = hSet;
	m_pModelLT->FindWeightSet(m_hObject, "upper2", hSet);
	m_ahWeightSets[3] = hSet;
	m_pModelLT->FindWeightSet(m_hObject, "lower", hSet);
	m_ahWeightSets[4] = hSet;
	m_pModelLT->FindWeightSet(m_hObject, "full", hSet);
	m_ahWeightSets[5] = hSet;

	DHAIAnimChannel* pChan = &m_aChan[1];
	pChan->m_pTracker			= &m_aTrackers[0];
	DHAIAnimChannel* pMain = &m_aChan[1];
	pMain->m_bMain				= LTFALSE;
	m_aChan[1].m_hWeightSet		= m_ahWeightSets[0];
	DHAIAnimChannel* pBlend = &m_aChan[1];
	pBlend->m_bBlend			= LTTRUE;
	DH_TRACKER_FLAGS(pChan->m_pTracker) = 4;
	DHAIAnimChannel* pRate = &m_aChan[1];
	pRate->m_fRate				= 1.0f;
	m_pModelLT->AddTracker(m_hObject, &m_aTrackers[0]);
	m_pModelLT->SetWeightSet(&m_aTrackers[0], m_ahWeightSets[0]);

	m_pModelLT->GetMainTracker(m_hObject, m_aChan[0].m_pTracker);
	DH_TRACKER_FLAGS(m_aChan[0].m_pTracker) = 4;
	m_aChan[0].m_fRate			= 1.0f;
	m_aChan[0].m_bBlend			= LTFALSE;
	m_dw1d8						= 0;
	m_aChan[0].m_bMain			= LTTRUE;
	m_fRate						= 1.0f;

	m_pfDimsY = DH_AIGetDimsY(m_pAI);
	m_bInited = 1;

	if (g_bDHAIRestoring) return;

	m_nHideCount = 0;
	m_pModel = DH_AIGetModel(m_pAI);

	if (m_dw94)
	{
		DHAIAnimChannel* pChan0 = &m_aChan[0];
		pChan0->Set(m_pModel->m_szBase, LTTRUE, LTFALSE, LTNULL);
		pChan0->m_fRate = m_fRate;
	}
	if (m_dw94)
	{
		m_aChan[1].Set(m_pModel->m_szBase, LTTRUE, LTFALSE, LTNULL);
		m_aChan[1].m_fRate = m_fRate;
	}

	SetWeightSet(1, 0);
	SetTime(0.0f, 0.0f);
}

int DHAIAnimator::GetNumTrackers()
{
	return 1;
}

void DHAIAnimator::SetWeightSet(int nChan, int nSet)
{
	if (!m_dw94) return;

	HMODELWEIGHTSET hSet = m_ahWeightSets[nSet];
	if (hSet != m_aChan[nChan].m_hWeightSet)
	{
		m_aChan[nChan].m_hWeightSet = hSet;
		m_aChan[nChan].m_dwDirty |= 0x40;
	}
}

// Has the channel's animation (or szAnim, when given) finished?
LTBOOL DHAIAnimator::IsDone(int nChan, DH_ANIMARG nAnimName)
{
	if (nAnimName)
	{
		HMODELANIM hAnim;
		m_pModelLT->GetCurAnim(m_aChan[nChan].m_pTracker, hAnim);
		if (hAnim != g_pLTServer->GetAnimIndex(m_hObject, (char*)nAnimName)) return LTTRUE;
	}

	// The state goes where the name was.
	m_pModelLT->GetPlaybackState(m_aChan[nChan].m_pTracker, (uint32&)nAnimName);
	return nAnimName & 1;
}

// Applies what the channel's dirty bits ask for, one bit a pass.
void DHAIAnimator::UpdateChannel(DHAIAnimChannel* pChan)
{
	LTAnimTracker* pTracker = pChan->m_pTracker;
	int nPasses = 0;

	while (pChan->m_dwDirty)
	{
		if (nPasses++ > 1000) break;

		uint32 dwDirty = pChan->m_dwDirty;
		if (dwDirty & 4)
		{
			pChan->m_dwDirty = dwDirty & ~0x24;

			if (m_nHideCount)
			{
				if (--m_nHideCount == 0)
				{
					g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) | DH_FLAG_ANIMTRANSITION);
				}
			}

			HMODELANIM hAnim = g_pLTServer->GetAnimIndex(m_hObject, pChan->m_pszAnim);
			if (hAnim == (HMODELANIM)-1) return;

			if (pChan->m_bMain)
			{
				LTVector vDims;
				if (g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, hAnim) != LT_OK) return;

				if (m_dw90)
				{
					LTVector vPos;
					DH_AIGetPos(m_pAI, &vPos);
					g_pLTServer->Physics()->SetObjectDims(m_hObject, &vDims, 0);
					*m_pfDimsY = vDims.y;
					DH_AISetPos(m_pAI, &vPos);
				}
			}

			if (pChan->m_dwDirty & 0x40)
			{
				pChan->m_dwDirty &= ~0x40;
				m_pModelLT->SetWeightSet(pTracker, pChan->m_hWeightSet);
			}

			m_pModelLT->SetCurAnim(pTracker, hAnim);
			m_pModelLT->SetLooping(pTracker, pChan->m_bLooping);
			m_pModelLT->SetAnimRate(pTracker, g_fDHAITime * pChan->m_fRate);
			m_pModelLT->SetPlaying(pTracker, pChan->m_bPlaying);
			DH_TRACKER_FLAGS(pChan->m_pTracker) = 4;
		}
		else if (dwDirty & 8)
		{
			pChan->m_dwDirty = dwDirty & ~0x68;
			m_pModelLT->SetWeightSet(pTracker, m_ahWeightSets[0]);
			pChan->m_hWeightSet = m_ahWeightSets[0];
			m_pModelLT->SetPlaying(pTracker, LTFALSE);
			DH_TRACKER_FLAGS(pChan->m_pTracker) = 4;
		}
		else if (dwDirty & 0x10)
		{
			pChan->m_dwDirty = dwDirty & ~0x10;
			uint32 dwLength;
			m_pModelLT->GetCurAnimLength(pTracker, dwLength);
			m_pModelLT->SetCurAnimTime(pTracker, (uint32)(dwLength * pChan->m_fPercent + 0.4999f));
			DH_TRACKER_FLAGS(pChan->m_pTracker) = 4;
		}
		else if (dwDirty & 0x20)
		{
			pChan->m_dwDirty = dwDirty & ~0x20;
			m_pModelLT->SetPlaying(pTracker, pChan->m_bPlaying);
			DH_TRACKER_FLAGS(pChan->m_pTracker) = 4;
		}
		else if (dwDirty & 0x40)
		{
			pChan->m_dwDirty = dwDirty & ~0x40;
			m_pModelLT->SetWeightSet(pTracker, pChan->m_hWeightSet);
			DH_TRACKER_FLAGS(pChan->m_pTracker) = 4;
		}
	}

	if (m_dw1d8 && !pChan->m_bBlend)
	{
		DH_TRACKER_FLAGS(pChan->m_pTracker) |= 8;
	}
}

void DHAIAnimator::SetTime(LTFLOAT fTime, LTFLOAT fOffset)
{
	if (!m_bInited) return;

	m_dw1d8 = 0;
	for (int i = 0; i < 2; i++)
	{
		if (m_aChan[i].m_dwDirty)
		{
			UpdateChannel(&m_aChan[i]);
		}
	}
	m_dw1d8 = 0;
}

void DHAIAnimator::HideFor2()
{
	m_nHideCount = 2;
}

LTBOOL DHAIAnimator::SetAnim(char* szAnim, int nTracker)
{
	if (!m_dw94) return LTFALSE;

	m_aChan[0].m_fRate = m_fRate;
	return m_aChan[0].Set(szAnim, nTracker, LTFALSE, m_hObject);
}

LTBOOL DHAIAnimChannel::Set(char* szAnim, LTBOOL bLoop, LTBOOL bForce, HOBJECT hObj)
{
	if (!bForce)
	{
		if (!m_pszAnim && !szAnim) return LTFALSE;
		if (m_pszAnim && szAnim && strcmp(m_pszAnim, szAnim) == 0 && bLoop && m_bLooping) return LTFALSE;
	}

	if (szAnim)
	{
		if (hObj)
		{
			if (g_pLTServer->GetAnimIndex(hObj, szAnim) == (HMODELANIM)-1)
			{
				DH_AIAnimMissing(hObj, szAnim);
				return LTFALSE;
			}
		}

		m_pszAnim = m_szAnim;
		strcpy(m_szAnim, szAnim);
		m_bLooping	= bLoop;
		m_dw84		= 1;
		m_dwDirty	= (m_dwDirty & ~8) | 4;
		m_bPlaying	= LTTRUE;
		if (m_fPercent != 0.0f)
		{
			m_fPercent = 0.0f;
			m_dwDirty |= 0x10;
		}

		return LTTRUE;
	}

	m_pszAnim = LTNULL;
	m_dwDirty = (m_dwDirty & ~4) | 8;
	return LTFALSE;
}

void DHAIAnimator::SetChanAnim(int nChan, char* szAnim, LTBOOL bLoop)
{
	if (!m_dw94) return;

	m_aChan[nChan].Set(szAnim, bLoop, LTFALSE, LTNULL);
	m_aChan[nChan].m_fRate = m_fRate;
}

void DHAIAnimator::SetSkeleton(char* szSkeleton, int a, int b)
{
	if (!m_dw94) return;

	m_aChan[0].Set(szSkeleton, a, b, LTNULL);
	m_aChan[0].m_fRate = m_fRate;
}

void DHAIAnimator::SetAnimTime(int nTracker, LTFLOAT fPercent)
{
	if (!m_dw94) return;

	LTFLOAT fDiff = (LTFLOAT)fabs(fPercent - m_aChan[nTracker].m_fPercent);
	if (fDiff > 0.001f)
	{
		m_aChan[nTracker].m_dwDirty |= 0x10;
		m_aChan[nTracker].m_fPercent = fPercent;
	}
}

void DHAIAnimator::SetPlaying(int nChan, LTBOOL bPlaying)
{
	if (!m_dw94) return;

	if (m_aChan[nChan].m_bPlaying != bPlaying)
	{
		m_aChan[nChan].m_bPlaying = bPlaying;
		m_aChan[nChan].m_dwDirty |= 0x20;
	}
}

void DHAIAnimator::SetLooping(int nTracker, LTBOOL bLoop)
{
	if (!m_dw94) return;

	if (m_aChan[nTracker].m_bLooping != bLoop)
	{
		m_aChan[nTracker].m_bLooping = bLoop;
		m_aChan[nTracker].m_dwDirty |= 0x24;
		m_aChan[nTracker].m_dw84 = 1;
	}
}

// Seconds left in the channel's animation.
LTFLOAT DHAIAnimator::GetTimeLeft(int nChan)
{
	uint32 dwTime, dwLength;
	m_pModelLT->GetCurAnimTime(m_aChan[nChan].m_pTracker, dwTime);
	m_pModelLT->GetCurAnimLength(m_aChan[nChan].m_pTracker, dwLength);
	return (LTFLOAT)(dwLength - dwTime) * 0.001f;
}

DHAIAnimator::~DHAIAnimator()
{
}

void DH_AIAnimMissing(HOBJECT hObj, char* szAnim)
{
}
