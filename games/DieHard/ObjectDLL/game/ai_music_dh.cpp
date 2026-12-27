// AI driven music: counts the enemies near the player every half second and picks a music intensity
// from that count and from whether any AI is in combat.

#include "characterai_dh.h"
#include <stdio.h>

void DH_GetPlayerViewPos(LTVector* pvPos);
int DH_GetTeam(HOBJECT hObj);
int DH_GetRelation(int nTeam, int nOtherTeam);
int GetRandom(int lo, int hi);
// The AI's global helpers, defined with CharacterAI
void DH_AIGetPosition(HOBJECT hObj, LTVector* pvPos);
void DH_RunServerCommand(char* szCommand);
// The player's view angles (playerobj_dh.cpp)
extern LTFLOAT g_fDHPlayerYaw;
extern LTFLOAT g_fDHPlayerPitch;

#include "ai_music_dh.h"

DHAIMusic g_DHAIMusic;

DHAIMusic::DHAIMusic()
{
	m_nLevel		= -1;
	m_nWant			= -1;
	m_fNextTime		= 0.0f;
	m_fStamp		= -100.0f;
	m_fCombatTime	= -100.0f;
	m_bActive		= LTFALSE;
	m_bEnabled		= LTTRUE;
	m_nCombat		= 0;
	m_fInterval		= 0.5f;
	m_bStart		= LTTRUE;
	m_fTime			= -1.0e11f;
	m_dwFlags		= 0;
	m_nBase			= 1;
}

void DHAIMusic::SetMusic(int nLevel, bool bForce)
{
	m_nWant = nLevel;
	if (!bForce && m_nLevel == nLevel) return;

	LTFLOAT fTime = g_pLTServer->GetTime();

	int bUrgent = 0;
	if (m_dwFlags & 2) bUrgent = 1;
	if (m_nLevel == 6 || m_nWant == 6) bUrgent = 1;

	if (!bUrgent)
	{
		if (!bForce && fTime < m_fTime + 15.0f) return;
	}
	if (bUrgent == 1 && !bForce)
	{
		if (fTime < m_fTime + 5.0f) return;
	}

	if (nLevel)
	{
		m_fTime = g_pLTServer->GetTime();
	}

	m_nLevel = nLevel;
	m_nTrack = m_nBase + nLevel - 1;

	char szCommand[52];
	sprintf(szCommand, "Music i %d", m_nTrack);
	DH_RunServerCommand(szCommand);
}

void DHAIMusic::SetBase(int nBase)
{
	m_nBase = nBase;
	SetMusic(m_nWant, true);
}

void DHAIMusic::SetTrack(int nTrack)
{
	m_nLevel = nTrack;
	m_nTrack = nTrack;

	char szCommand[20];
	sprintf(szCommand, "Music i %d", nTrack);
	DH_RunServerCommand(szCommand);
}

void DHAIMusic::SetEnabled(LTBOOL bEnabled)
{
	m_bEnabled = bEnabled;
}

void DHAIMusic::Reset()
{
	m_nLevel	= -1;
	m_nWant		= -1;
	m_nTrack	= -1;
	m_bActive	= LTTRUE;
	m_fNextTime	= 0.0f;
	m_fTime		= -1.0e11f;
	SetMusic(0, false);
}

void DHAIMusic::Update()
{
	if (!m_bEnabled || !m_bActive) return;

	if (m_bStart)
	{
		m_bStart = LTFALSE;
		SetMusic(0, false);
	}

	LTFLOAT fTime = g_pLTServer->GetTime();
	if (m_fNextTime > fTime) return;
	m_fNextTime = fTime + m_fInterval;

	LTVector vPlayer;
	DH_GetPlayerViewPos(&vPlayer);
	m_nThreat = 0;

	int nSources = g_pDHAIMgr->GetNumSources();

	LTRotation rRot;
	g_pLTServer->SetupEuler(&rRot, g_fDHPlayerPitch, g_fDHPlayerYaw, 0.0f);
	LTVector vRight, vUp, vForward;
	g_pLTServer->GetMathLT()->GetRotationVectors(rRot, vRight, vUp, vForward);

	int nGuard = 0;
	for (int i = 1; i < nSources; i++)
	{
		if (nGuard++ > 1000) break;

		DHAISoundSource* pSource = g_pDHAIMgr->GetSource(i);
		if (!pSource->m_hObj) continue;
		int nTeam = DH_GetTeam(pSource->m_hObj);
		if (!(DH_GetRelation(nTeam, 0) & 2)) continue;

		LTVector vPos;
		DH_AIGetPosition(pSource->m_hObj, &vPos);
		LTFLOAT fDist = vPlayer.DistSqr(vPos);
		if (fDist < 1000000.0f)
		{
			m_nThreat++;
			if (fDist < 160000.0f)
			{
				m_nThreat += 3;
			}

			LTVector vDir = vPos - vPlayer;
			vDir.Normalize();
		}
	}

	if (m_nCombat)
	{
		m_fCombatTime = fTime;
	}

	if (m_dwFlags & 1)
	{
		if (!m_nCombat) m_dwFlags &= ~1;
	}
	else if (m_nCombat)
	{
		m_dwFlags |= 3;
		SetMusic(GetRandom(5, 6), false);
		m_dwFlags &= ~2;
	}

	if (!m_nCombat && m_nThreat > 15) SetMusic(5, false);
	if (!m_nCombat && m_nThreat >= 8 && m_nThreat <= 15) SetMusic(4, false);
	if (!m_nCombat && m_nThreat >= 3 && m_nThreat <= 8) SetMusic(3, false);
	if (!m_nCombat && m_nThreat >= 0 && m_nThreat <= 3) SetMusic(2, false);

	SetMusic(m_nWant, false);
}

void DHAIMusic::StampTime()
{
	m_fStamp = g_pLTServer->GetTime();
}

void DHAIMusic::AddCombat()
{
	m_nCombat++;
}

void DHAIMusic::Release()
{
	m_nCombat--;
}
