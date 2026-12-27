// A looping sound whose volume follows a target at a set rate: the player's breathing, which the client shell drives from the player's stamina and saves with the game

#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmessage.h"

extern ILTClient* g_pLTClient;

#include "ClientSoundMgr_dh.h"
extern CClientSoundMgr* g_pClientSoundMgr;

// ILTClient's SetSoundInstanceVolume: a playing sound's volume, in percent
typedef void (*DHSetSoundVolumeFn)(HLTSOUND hSound, int nVolume);

#include "StaminaSound_dh.h"

// Fades toward fVolume, a fraction of the scale, or jumps there
void CDHStaminaSound::SetVolume(float fVolume, bool bNow)
{
	float fTarget = fVolume * m_fScale;
	if (!bNow)
	{
		if (fTarget == m_fVolume) return;

		m_fTarget = fTarget;
		if (fTarget > m_fVolume)
		{
			m_fRate = m_fSpeed;
		}
		else
		{
			m_fRate = -m_fSpeed;
		}
	}
	else
	{
		m_fRate = 0.0f;
		m_fTarget = fTarget;
		m_fVolume = fTarget;
		ApplyVolume();
	}
}

// The volume for a level of 0 to 75 (more counts as 75): full at 0, silent at 75.
void CDHStaminaSound::SetLevel(uint32 nLevel, bool bNow)
{
	if (nLevel > 75) nLevel = 75;
	float fVolume = 1.0f - (float)nLevel * (1.0f / 75.0f);
	SetVolume(fVolume, bNow);
}

CDHStaminaSound::CDHStaminaSound(char* szFile, float fRadius, float fVolume, float fSpeed, float fScale)
{
	m_hstrFile = LTNULL;
	m_hSound = LTNULL;
	Init(szFile, fRadius, fVolume, fSpeed, fScale);
}

CDHStaminaSound::~CDHStaminaSound()
{
	Term();
}

void CDHStaminaSound::Term()
{
	Stop();
	if (m_hstrFile)
	{
		g_pLTClient->FreeString(m_hstrFile);
	}
	m_hstrFile = LTNULL;
	m_fVolume = 0.0f;
	m_fTarget = 0.0f;
	m_fRate = 0.0f;
	m_fSpeed = 0.0f;
}

void CDHStaminaSound::Init(char* szFile, float fRadius, float fVolume, float fSpeed, float fScale)
{
	Stop();
	if (m_hstrFile)
	{
		g_pLTClient->FreeString(m_hstrFile);
	}
	m_hstrFile = g_pLTClient->CreateString(szFile);
	m_hSound = LTNULL;
	m_fRadius = fRadius;
	m_fScale = fScale;
	m_fVolume = fVolume * fScale;
	m_fTarget = m_fVolume;
	m_fSpeed = fSpeed;
	m_fRate = 0.0f;
}

// Starts the loop at the current volume.
void CDHStaminaSound::Play()
{
	Stop();

	PlaySoundInfo psi;
	PLAYSOUNDINFO_INIT(psi);
	psi.m_dwFlags = 0x54;
	strcpy(psi.m_szSoundName, g_pLTClient->GetStringData(m_hstrFile));
	psi.m_nPriority = 0;
	psi.m_fOuterRadius = m_fRadius;
	psi.m_fInnerRadius = m_fRadius;
	psi.m_nVolume = (uint8)(m_fVolume * 100.0f + 0.5f);
	psi.m_hObject = LTNULL;

	m_hSound = g_pClientSoundMgr->PlaySound(&psi);
}

void CDHStaminaSound::ApplyVolume()
{
	if (m_hSound)
	{
		((DHSetSoundVolumeFn)g_pLTClient->SetSoundInstanceVolume)(m_hSound, (int)(m_fVolume * 100.0f + 0.5f));
	}
}

// Moves the volume toward the target, starts the loop when it rises from silence and stops it when it falls to silence
void CDHStaminaSound::Update()
{
	float fOld = m_fVolume;

	if (m_fRate != 0.0f)
	{
		m_fVolume += g_pLTClient->GetFrameTime() * m_fRate;
		if ((m_fRate > 0.0f && m_fVolume >= m_fTarget) ||
			(m_fRate < 0.0f && m_fVolume <= m_fTarget))
		{
			m_fVolume = m_fTarget;
			m_fRate = 0.0f;
		}
	}

	if (fOld == 0.0f && m_fVolume != 0.0f)
	{
		Play();
	}
	else if (fOld != 0.0f && m_fVolume == 0.0f)
	{
		Stop();
	}
	else if (fOld != m_fVolume)
	{
		ApplyVolume();
	}
}

void CDHStaminaSound::Save(ILTMessage* pMsg)
{
	pMsg->WriteFloat(m_fRadius);
	pMsg->WriteFloat(m_fVolume);
	pMsg->WriteFloat(m_fRate);
	pMsg->WriteFloat(m_fTarget);
	pMsg->WriteFloat(m_fSpeed);
	pMsg->WriteHString(m_hstrFile);
}

void CDHStaminaSound::Load(ILTMessage* pMsg)
{
	pMsg->ReadFloatFL(m_fRadius);
	pMsg->ReadFloatFL(m_fVolume);
	pMsg->ReadFloatFL(m_fRate);
	pMsg->ReadFloatFL(m_fTarget);
	pMsg->ReadFloatFL(m_fSpeed);
	m_hstrFile = pMsg->ReadHString();
}
