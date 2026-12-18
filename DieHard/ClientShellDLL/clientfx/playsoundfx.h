// CPlaySoundFX, the "PlaySound" effect. CLIENTFX.FXF uses none, so none is created.

#ifndef __PLAYSOUNDFX_H__
#define __PLAYSOUNDFX_H__

#include "basefx.h"

class CPlaySoundFX : public CBaseFX
{
	public :

		CPlaySoundFX();
		~CPlaySoundFX();

		// Member Functions

		bool				Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		bool				Update(float tmCur);
		void				Term();

	protected :

		// Member Variables

		char				m_sSoundName[128];		// "Sound", the part after the '|'
		char				m_sMultiPlaySound[128];	// "MultiPlaySound"; "..." reads as none
		HLTSOUND			m_hSound;
		int					m_nPriority;			// "Priority"
		float				m_fOuterRadius;			// "OuterRadius"
		float				m_fInnerRadius;			// "InnerRadius"
		bool				m_bLoop;				// "Loop"
		bool				m_bPlayLocal;			// "PlayLocal"
		int					m_nVolume;				// "Volume" (100)
		float				m_fPitchShift;			// "PitchShift" (1.0)
		bool				m_bUseMarkers;			// "UseMarkers"; Init also sets it for a loop
};

void fxGetPlaySoundProps(CFastList<FX_PROP> *pList);

// Every live CPlaySoundFX, which nothing in the module reads
extern CLinkList<CPlaySoundFX*> g_collPlaySounds;

#endif // __PLAYSOUNDFX_H__
