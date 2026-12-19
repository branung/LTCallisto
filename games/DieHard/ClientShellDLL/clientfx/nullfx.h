// CNullFX, the "Null" effect. CLIENTFX.FXF uses none, so none is created.

#ifndef __NULLFX_H__
#define __NULLFX_H__

#include "basefx.h"

class CNullFX : public CBaseFX
{
	public :

		CNullFX();
		~CNullFX();

		// Member Functions

		bool				Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		bool				Update(float tmCur);
		void				Term();

		// No members of its own
};

void fxGetNullProps(CFastList<FX_PROP> *pList);

#endif // __NULLFX_H__
