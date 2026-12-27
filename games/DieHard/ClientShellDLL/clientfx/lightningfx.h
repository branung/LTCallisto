// CLightningFX, the "Lightning" effect. CLIENTFX.FXF uses none, so none is created.

#ifndef __LIGHTNINGFX_H__
#define __LIGHTNINGFX_H__

#include "basefx.h"


class CLightningFX : public CBaseFX
{
	public :

		CLightningFX();
		~CLightningFX();

		bool				Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		virtual void		Term();
		bool				Update(float tmCur);
		void				OnRendererShutdown();

	protected :


};

void fxGetLightningProps(CFastList<FX_PROP> *pList);

#endif // __LIGHTNINGFX_H__
