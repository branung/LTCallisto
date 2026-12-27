// Die Hard's glass pane effect and its create struct, which SFXMgr_dh.cpp fills from the server's message

#ifndef __GLASSFX_DH_H__
#define __GLASSFX_DH_H__

#include "SpecialFX.h"
#include "client_physics.h"

#define DH_GLASS_MAX_PIECES		50

struct DHGLASSCREATESTRUCT : public SFXCREATESTRUCT
{
	DHGLASSCREATESTRUCT();

	LTVector	vPos;	// the pane's center
	LTVector	vDims;							// its half extents
	LTRotation	rRot;							// the manager reads a rotation into it; the effect does not read it
	LTPlane		plane;							// the pane's plane
};

class CDHGlassFX : public CSpecialFX
{
	public :

		CDHGlassFX();
		~CDHGlassFX();

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();
        virtual LTBOOL CreateObject(ILTClient* pClientDE);

	protected :

		LTBOOL		UpdateMovingObject(LTFLOAT fTimeStep, LTFLOAT fTimeStepIntegral, int i, LTVector* pNewPos);
		LTBOOL		BounceMovingObject(int i, LTVector* pNewPos);
		void		RemoveModels();
		HOBJECT		CreateModel(LTVector* pPos, LTRotation* pRot, LTVector* pScale, char* szFile, char* szSkin, LTFLOAT fAlpha);
		void		GetPaneSize(LTVector* pSize, LTRotation* pRot);

		DHGLASSCREATESTRUCT	m_cs;
		LTFLOAT		m_fStartTime;
		LTBOOL		m_bFirstUpdate;
		HOBJECT		m_hModels[DH_GLASS_MAX_PIECES];
		MovingObject	m_mo[DH_GLASS_MAX_PIECES];
		int			m_nPieces;
		int			m_nDone;
		LTVector	m_vPos;
		LTVector	m_vSize;
		LTRotation	m_rRot;
		LTVector	m_vUp;
		LTVector	m_vRight;
		LTVector	m_vForward;
		LTFLOAT		m_fPitch[DH_GLASS_MAX_PIECES];
		LTFLOAT		m_fYaw[DH_GLASS_MAX_PIECES];
		LTFLOAT		m_fRoll[DH_GLASS_MAX_PIECES];
		LTFLOAT		m_fPitchVel[DH_GLASS_MAX_PIECES];
		LTFLOAT		m_fYawVel[DH_GLASS_MAX_PIECES];
		LTFLOAT		m_fRollVel[DH_GLASS_MAX_PIECES];
		LTBOOL		m_bRotate;
		LTFLOAT		m_fRestPitch[DH_GLASS_MAX_PIECES];
		LTFLOAT		m_fRestTime[DH_GLASS_MAX_PIECES];
		char		m_eState[DH_GLASS_MAX_PIECES];
};

#endif // __GLASSFX_DH_H__
