// CBouncyChunkFX, the "BouncyChunk" effect: a model chunk thrown along ChunkDir that falls under its own
// gravity and bounces off the world, with an optional impact sound. It keeps its parsed properties itself.

#ifndef __BOUNCYCHUNKFX_H__
#define __BOUNCYCHUNKFX_H__

#include "basefx.h"

class CBouncyChunkFX : public CBaseFX
{
	public :

		// Constructor

										CBouncyChunkFX();

		// Destructor

										~CBouncyChunkFX();

		// Member Functions

		bool							Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		bool							Update(float tmCur);
		void							Term();

	protected :

		// Member Variables

		HOBJECT							m_hBouncyChunk;			// the model
		char							m_sModelName[128];
		char							m_sSkinName[128];
		bool							m_bPlayImpactSound;		// set when ChunkSound names a file
		char							m_sImpactSound[128];
		HLTSOUND						m_hImpactSound;
		LTVector						m_vChunkDir;
		float							m_fChunkSpeed;
		float							m_fChunkSpread;
		LTVector						m_vChunkVel;			// CBaseFX has its own m_vVel
		float							m_fUnusedElasticity;	// set to 0.9f and never read, because a bounce keeps 0.7 of the speed
		LTVector						m_vGravity;				// the normalized direction, times Amount at the end of Init
		float							m_fGravityAmount;
};

void fxGetBouncyChunkProps(CFastList<FX_PROP> *pList);

#endif // __BOUNCYCHUNKFX_H__
