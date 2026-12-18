// CDynaLightFX, the "DynaLight" effect. CLIENTFX.FXF uses none, so none is created.

#ifndef __DYNALIGHTFX_H__
#define __DYNALIGHTFX_H__

#include "basefx.h"

class CDynaLightFX : public CBaseFX
{
	public :

		CDynaLightFX();
		~CDynaLightFX();

		// Member Functions

		bool				Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		bool				Update(float tmCur);
		void				Term();

	protected :

		// Member Variables

		bool				m_bFlicker;				// "Flicker", an integer read as a bool
};

void fxGetDynaLightProps(CFastList<FX_PROP> *pList);

#endif // __DYNALIGHTFX_H__
