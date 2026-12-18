// Die Hard's copy of NOLF's SoundFX.h, with its changes marked DIEHARD
// ----------------------------------------------------------------------- //
//
// MODULE  : SoundFX.h
//
// PURPOSE : Sound fx - Definition
//
// CREATED : 6/20/2000
//
// (c) 2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __SOUND_FX_H__
#define __SOUND_FX_H__

#include "SpecialFX.h"
#include "SoundMgr.h"

struct SNDCREATESTRUCT : public SFXCREATESTRUCT
{
    SNDCREATESTRUCT();

    LTVector		vPos;
	LTBOOL			bLocal;
	LTBOOL			bLoop;
	LTFLOAT			fRadius;
	LTFLOAT			fPitchShift;
	char*			pSndName;
	uint8			nVolume;
	SoundPriority	ePriority;
};

// DIEHARD: SNDCREATESTRUCT's and CSoundFX's constructors are out of line, in SoundFX.cpp


class CSoundFX : public CSpecialFX
{
	public :

		CSoundFX();	// DIEHARD: out of line

		void Term()
		{
			CSpecialFX::Term();
			Stop();
		}

		// DIEHARD: Stop is out of line, but the destructor still has its body inline
		~CSoundFX()
		{
			if (m_hSnd)
			{
				g_pLTClient->KillSoundLoop(m_hSnd);
				m_hSnd = LTNULL;
			}
		}

		void Play();

        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL CreateObject(ILTClient* pClientDE);
        virtual LTBOOL Update();

		void	Stop();	// DIEHARD: out of line

	private :

		SNDCREATESTRUCT	m_cs;
		HLTSOUND		m_hSnd;
};

#endif // __SOUND_FX_H__