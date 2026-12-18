// The AI driven music (ai_music_dh.cpp)

#ifndef __AI_MUSIC_DH_H__
#define __AI_MUSIC_DH_H__

#include "ltbasedefs.h"

class DHAIMusic
{
public:
	DHAIMusic();
	~DHAIMusic() {}
	void SetMusic(int nLevel, bool bForce);
	void SetBase(int nBase);
	void SetTrack(int nTrack);
	void SetEnabled(LTBOOL bEnabled);
	void Reset();
	void Update();
	void StampTime();
	void AddCombat();
	void Release();

	LTBOOL		m_bEnabled;
	LTBOOL		m_bActive;
	LTBOOL		m_bStart;
	LTFLOAT		m_fNextTime;
	LTFLOAT		m_fInterval;
	int			m_nLevel;
	LTFLOAT		m_fTime;
	int			m_nTrack;
	LTFLOAT		m_fStamp;
	int			m_nCombat;
	LTFLOAT		m_fCombatTime;
	int			m_nThreat;
	int			m_nWant;
	uint32		m_dwFlags;	// 1 in combat, 2 forcing
	int			m_nBase;
};

extern DHAIMusic g_DHAIMusic;

#endif // __AI_MUSIC_DH_H__
