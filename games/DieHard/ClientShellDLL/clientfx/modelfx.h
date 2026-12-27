// CModelFX, the "Model" effect. CLIENTFX.FXF uses none, so none is created.

#ifndef __MODELFX_H__
#define __MODELFX_H__

#include "basefx.h"

class CModelFX : public CBaseFX
{
	public :

		CModelFX();
		~CModelFX();

		// Member Functions

		bool				Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		bool				Update(float tmCur);
		void				Term();

	protected :

		// Member Variables

		char				m_sModelName[128];		// "Model", the part after the '|'
		char				m_sSkinName[128];		// "Skin", the part after the '|'
		LTVector			m_vNormal;				// "Facing", the direction the model faces (0,1,0)
		bool				m_bDone;				// Set when the object goes at shut down, and never read
		bool				m_bUnused28d;			// Cleared by the constructor and never read
		bool				m_bEnvironmentMap;		// "EnvironmentMap"
		bool				m_bNoBackfaceCulling;	// "NoBackfaceCulling", never read
		uint32				m_dwUnused290[2];		// Never accessed
		bool				m_bSmoothFade;			// "SmoothFade": fade out over FadeTime at shut down
		bool				m_bFadeStarted;
		float				m_fFadeTime;			// "FadeTime" (0.5; 0 reads as 0.5)
		float				m_tmFadeStart;
		bool				m_bShadow;				// "Shadow": FLAG_SHADOW
};

void fxGetModelProps(CFastList<FX_PROP> *pList);

#endif // __MODELFX_H__
