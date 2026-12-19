// CWonkyFX, the "WonkyFX" camera wobble. CLIENTFX.FXF uses none, so none is created.

#ifndef __WONKYFX_H__
#define __WONKYFX_H__

#include "basefx.h"

class CWonkyFX : public CBaseFX
{
	public :

		CWonkyFX();
		~CWonkyFX();

		// Member Functions

		bool				Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		bool				PreUpdate(float tmCur);	// Update is CBaseFX's
		void				Term();

	protected :

		// Member Variables

		float				m_fReps;				// "Reps", wobbles over the effect's life (1.0)
		uint32				m_dwUnused184;			// Never accessed
		float				m_fFovX;				// the camera's FOV when the effect started,
		float				m_fFovY;				// restored by the destructor and Term
		float				m_fXMultiplier;			// "xMultiplier" (0.05)
		float				m_fYMultiplier;			// "yMultiplier" (0.05)
		float				m_tmWobbleStart;		// GetTime() at Init
};

void fxGetWonkyProps(CFastList<FX_PROP> *pList);

#endif // __WONKYFX_H__
