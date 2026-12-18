// Die Hard's head bob manager, the class HeadBobMgr_dh.cpp implements

#ifndef __HEADBOBMGR_DH_H__
#define __HEADBOBMGR_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "Footsteps_dh.h"

class CHeadBobMgr;
extern CHeadBobMgr* g_pHeadBobMgr;

class CHeadBobMgr
{
	public:

		CHeadBobMgr();

        LTBOOL   Init(ILTClient* pClient);
		void	Update();

        void AdjustCameraPos(LTVector &vPos, LTVector &vRot);
		// Inline, because the camera's destructor expands it
		~CHeadBobMgr() { if (m_pFootsteps) m_pFootsteps->CDHFootsteps::~CDHFootsteps(); }
		CDHFootsteps*	DH_GetFootsteps() { return m_pFootsteps; }
		friend class CDHShellCamera;	// the camera's constructor clears m_pFootsteps

	private :

		CDHFootsteps*	m_pFootsteps;
        LTFLOAT  m_fBobHeight;
        LTFLOAT  m_fBobAmp;
        LTFLOAT  m_fBobPhase;
        LTFLOAT  m_fSwayPhase;
		LTFLOAT	 m_fRoll;				// NOLF's SetRoll
		int		 m_nSurface;			// the surface the player last set
		LTBOOL	 m_bLanded;
		ILTClient*	m_pClient;

		void	UpdateHeadBob();
		LTFLOAT	GetPaceScale();
};

#endif // __HEADBOBMGR_DH_H__
