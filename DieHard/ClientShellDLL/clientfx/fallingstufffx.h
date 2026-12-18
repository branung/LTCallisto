// CFallingStuffFX, the "FallingStuff" effect. CLIENTFX.FXF uses none, so none is created.

#ifndef __FALLINGSTUFFFX_H__
#define __FALLINGSTUFFFX_H__

#include "basefx.h"


class CFallingStuffFX : public CBaseFX
{
	public :

		CFallingStuffFX();
		~CFallingStuffFX();

		bool				Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		virtual void		Term();
		bool				Update(float tmCur);
		bool				IsFinished();
		void				Unfreeze(float tmUnfreeze);

	protected :

};

void fxGetFallingStuffProps(CFastList<FX_PROP> *pList);

#endif // __FALLINGSTUFFFX_H__
