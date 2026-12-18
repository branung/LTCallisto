// The player's stamina sound, the class StaminaSound_dh.cpp implements

#ifndef __STAMINASOUND_DH_H__
#define __STAMINASOUND_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmessage.h"
extern ILTClient* g_pLTClient;

class CDHStaminaSound
{
public:
	CDHStaminaSound(char* szFile, float fRadius, float fVolume, float fSpeed, float fScale);
	~CDHStaminaSound();

	void	SetVolume(float fVolume, bool bNow);
	void	SetLevel(uint32 nLevel, bool bNow);
	void	Term();
	void	Init(char* szFile, float fRadius, float fVolume, float fSpeed, float fScale);
	void	Play();
	void	ApplyVolume();
	void	Update();
	void	Save(ILTMessage* pMsg);
	void	Load(ILTMessage* pMsg);

	void	Stop()
	{
		if (m_hSound)
		{
			g_pLTClient->KillSound(m_hSound);
		}
		m_hSound = LTNULL;
	}

	float		m_fRadius;					// the sound's inner and outer radius
	HSTRING		m_hstrFile;
	float		m_fVolume;					// now, 0 to the scale
	float		m_fRate;					// per second, signed; 0 when at the target
	float		m_fTarget;
	float		m_fSpeed;					// the rate's size
	float		m_fScale;					// full volume
	HLTSOUND	m_hSound;
};

#endif // __STAMINASOUND_DH_H__
