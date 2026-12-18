// Die Hard's spotlight effect, which SFXMgr_dh.cpp makes for SFX_DH_SPOTLIGHT_ID

#ifndef __SPOTLIGHTFX_DH_H__
#define __SPOTLIGHTFX_DH_H__

#include "SpecialFX.h"

enum DHSpotMode
{
	SPOT_IDLE = 0,
	SPOT_TRACK,
	SPOT_PAN_LEFT_RIGHT,
	SPOT_PAN_UP_DOWN,
	SPOT_PAN_RANDOM,
	SPOT_TRACK_FAST,
};

class CDHSpotLightFX : public CSpecialFX
{
	public :

		CDHSpotLightFX();
		~CDHSpotLightFX();

		virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage);
		virtual LTBOOL Update();
		virtual LTBOOL CreateObject(ILTClient* pClientDE);
		virtual LTBOOL OnServerMessage(HMESSAGEREAD hMessage);

		static void NodeControlFn(HOBJECT hObj, HMODELNODE hNode, LTMatrix *pGlobalMat, void *pUserData);

	protected :

		LTBOOL	CastLight(LTVector vPos, LTVector vDir, LTFLOAT fFrameTime, LTBOOL bUnused);
		void	NodeControl(HMODELNODE hNode, LTMatrix *pGlobalMat);
		void	SetOn(LTBOOL bOn);

		LTFLOAT		m_fSpin;
		HMODELNODE	m_hBone08;
		HMODELNODE	m_hBone02;
		HMODELNODE	m_hBone04;
		LTMatrix	m_mBone08;			// aim (yaw, pitch)
		LTMatrix	m_mBone02;			// spin about y
		LTMatrix	m_mBone04;			// spin about z
		LTBOOL		m_bOn;
		HOBJECT		m_hLight;
		HOBJECT		m_hTarget;
		LTVector	m_vColor;
		LTVector	m_vLightPos;
		LTFLOAT		m_fDieHard128;		// never touched here
		LTFLOAT		m_fRadius;
		int			m_nMode;
		LTFLOAT		m_fModeTime;
		LTFLOAT		m_fLastAimTime;
		LTFLOAT		m_fYaw;
		LTFLOAT		m_fYawRate;
		LTFLOAT		m_fYawTarget;
		LTFLOAT		m_fPitch;
		LTFLOAT		m_fPitchRate;
		LTFLOAT		m_fPitchTarget;
		LTFLOAT		m_fDieHard154;		// 300 on SetOn, never read
		LTFLOAT		m_fDieHard158;		// 0 on SetOn, never read
		uint32		m_dwDieHard15c;
};


#endif // __SPOTLIGHTFX_DH_H__
