// CCamJitterFX, the "CamJitter" effect. CLIENTFX.FXF uses none, so none is created.

#ifndef __CAMJITTERFX_H__
#define __CAMJITTERFX_H__

#include "basefx.h"

class CCamJitterFX : public CBaseFX
{
	public :

		CCamJitterFX();
		~CCamJitterFX();

		// Member Functions

		bool				Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		bool				PreUpdate(float tmCur);	// Update is CBaseFX's
		void				Term();

		// No members of its own
};

void fxGetCamJitterProps(CFastList<FX_PROP> *pList);

#endif // __CAMJITTERFX_H__
