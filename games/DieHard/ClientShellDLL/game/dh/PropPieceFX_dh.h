// Die Hard's prop piece effect and its create struct, which SFXMgr_dh.cpp fills from the server's message

#ifndef __PROPPIECEFX_DH_H__
#define __PROPPIECEFX_DH_H__

#include "SpecialFX.h"
#include "client_physics.h"

struct DHPROPPIECECREATESTRUCT : public SFXCREATESTRUCT
{
	DHPROPPIECECREATESTRUCT();

	HOBJECT		hProp;							// the prop the piece breaks from
	int			nPiece;							// its index in the prop type's pieces
	LTVector	vPos;							// the manager reads a position into it; the effect does not read it
	LTVector	vImpulse;
};

class CDHPropPieceFX : public CSpecialFX
{
	public :

		CDHPropPieceFX();
		~CDHPropPieceFX();

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();
        virtual LTBOOL CreateObject(ILTClient* pClientDE);

	protected :

		LTBOOL		UpdateMovingObject(LTFLOAT fTimeStep, LTVector* pNewPos);
		LTBOOL		BounceMovingObject(LTVector* pNewPos);
		void		RemoveModel();
		HOBJECT		CreateModel(LTVector* pPos, LTRotation* pRot, LTVector* pScale, char* szFile, char* szSkin);

		DHPROPPIECECREATESTRUCT	m_cs;
		LTFLOAT		m_fStartTime;
		LTBOOL		m_bFirstUpdate;
		HOBJECT		m_hModel;
		MovingObject	m_mo;
		LTVector	m_vStartPos;
		LTVector	m_vScale;
		LTRotation	m_rRot;
		LTFLOAT		m_fPitch;
		LTFLOAT		m_fYaw;
		LTFLOAT		m_fRoll;
		LTFLOAT		m_fPitchVel;
		LTFLOAT		m_fYawVel;
		LTFLOAT		m_fRollVel;
		uint32		m_dwDHe0;
		LTFLOAT		m_fRestPitch;
		LTFLOAT		m_fRestTime;
		char		m_eState;
};

#endif // __PROPPIECEFX_DH_H__
