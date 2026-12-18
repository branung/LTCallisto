// The module's exports, which the shell's LoadFxDll looks up by name

#ifndef __CLIENTFX_H__
#define __CLIENTFX_H__

#include "basefx.h"

#define NUM_FX				13

// Linked into the shell, not exported
#define DH_FXEXPORT

extern "C"
{
	DH_FXEXPORT int		fxGetNum();
	DH_FXEXPORT FX_REF	fxGetRef(int nFx);
	DH_FXEXPORT int		fxGetNumTypes(char *sName);
	DH_FXEXPORT char*		fxGetType(char *sName, int nIndex);
	DH_FXEXPORT void		fxDelete(CBaseFX *pDeleteFX);
	DH_FXEXPORT int		fxGetNumAnims();
	DH_FXEXPORT char*		fxGetAnimName(int nAnim);
	DH_FXEXPORT void		fxSetMultiplay(bool bMultiplay);
	DH_FXEXPORT void		fxSetDetail(float fDetail);
	DH_FXEXPORT void		fxSetPlayer(HOBJECT hPlayer);
	DH_FXEXPORT void		fxSetParams(FX_PARAMS *pParams);
}

void AddBaseProps(CFastList<FX_PROP> *pList);

extern float		g_fDetail;
extern int			g_nDetail;
extern HOBJECT		g_hPlayer;
extern bool			g_bAppFocus;
extern bool			g_bMultiplay;

#endif // __CLIENTFX_H__
