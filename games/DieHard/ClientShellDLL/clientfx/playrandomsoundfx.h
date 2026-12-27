// CPlayRandomSoundFX, the "PlayRandomSound" effect. CLIENTFX.FXF uses none, so none is created.

#ifndef __PLAYRANDOMSOUNDFX_H__
#define __PLAYRANDOMSOUNDFX_H__

#include "basefx.h"

class CPlayRandomSoundFX : public CBaseFX
{
	public :

		CPlayRandomSoundFX();
		~CPlayRandomSoundFX();

		// Member Functions

		bool				Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		bool				Update(float tmCur);
		void				Term();

	protected :

		// Member Variables

		char				m_sSoundName[128];		// "Sound", the part after the '|',
													//         with its last five characters cut
		char				m_sMultiPlaySound[128];	// "MultiPlaySound"; "..." reads as none
		HLTSOUND			m_hSound;
		int					m_nPriority;			// "Priority"
		float				m_fOuterRadius;			// "OuterRadius"
		float				m_fInnerRadius;			// "InnerRadius"
		bool				m_bLoop;				// "Loop"
		bool				m_bPlayLocal;			// "PlayLocal"
		int					m_nVolume;				// "Volume" (100)
		int					m_nNumRand;				// "NumRand", the files to choose from
};

void fxGetPlayRandomSoundProps(CFastList<FX_PROP> *pList);

#endif // __PLAYRANDOMSOUNDFX_H__
