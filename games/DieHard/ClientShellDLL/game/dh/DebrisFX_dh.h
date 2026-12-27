// Die Hard's CDHDebrisFX, its create struct and its debris record, from NOLF's DebrisFX.h,
// in a header so that CPolygonDebrisFX (PolyDebrisFX_dh.cpp) can derive from it

#ifndef __DH_DEBRIS_FX_DH_H__
#define __DH_DEBRIS_FX_DH_H__

#include "SpecialFX.h"
#include "client_physics.h"

#define DH_MAX_DEBRIS 5		// DIEHARD: NOLF's MAX_DEBRIS is 20

// Die Hard's debris record
#include "DebrisMgr_dh.h"
typedef DEBRIS DHDEBRIS;


struct DHDEBRISCREATESTRUCT : public SFXCREATESTRUCT
{
    DHDEBRISCREATESTRUCT();

    LTRotation  rRot;
    LTVector    vPos;
    LTVector    vMinVel;
    LTVector    vMaxVel;
    LTVector    vMinDOffset;
    LTVector    vMaxDOffset;
    LTFLOAT     fMinLifeTime;
    LTFLOAT     fMaxLifeTime;
    LTFLOAT     fFadeTime;
	uint8		nNumDebris;
    LTBOOL      bRotate;
    uint8       nDebrisId;
    uint8       nMinBounce;
    uint8       nMaxBounce;
    LTFLOAT     fMinScale;
    LTFLOAT     fMaxScale;
    LTFLOAT     fGravityScale;
    LTFLOAT     fAlpha;
    LTBOOL      bPlayBounceSound;
    LTBOOL      bPlayExplodeSound;
    LTBOOL      bForceRemove;
    LTBOOL      bDirOffsetOnly;	// Not initialized
};

class CDHDebrisFX : public CSpecialFX
{
	public :

		CDHDebrisFX();
		~CDHDebrisFX();

        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL CreateObject(ILTClient* pClientDE);
        virtual LTBOOL Update();

	protected :

		DHDEBRISCREATESTRUCT	m_ds;

        LTFLOAT			m_fStartTime;
        LTFLOAT			m_fLastTime;
        LTBOOL			m_bFirstUpdate;

		MovingObject	m_Emitters[DH_MAX_DEBRIS];
        LTBOOL			m_ActiveEmitters[DH_MAX_DEBRIS];
        uint8			m_BounceCount[DH_MAX_DEBRIS];
		HOBJECT			m_hDebris[DH_MAX_DEBRIS];
        LTFLOAT			m_fDebrisLife[DH_MAX_DEBRIS];

        LTFLOAT			m_fPitch[DH_MAX_DEBRIS];
        LTFLOAT			m_fYaw[DH_MAX_DEBRIS];
        LTFLOAT			m_fRoll[DH_MAX_DEBRIS];
        LTFLOAT			m_fPitchVel[DH_MAX_DEBRIS];
        LTFLOAT			m_fYawVel[DH_MAX_DEBRIS];
        LTFLOAT			m_fRollVel[DH_MAX_DEBRIS];

        virtual LTBOOL		UpdateEmitter(MovingObject* pObject, LTBOOL & bRemove);

		LTFLOAT	GetDebrisLife(int i) { return m_fDebrisLife[i]; }

        virtual LTBOOL      IsValidDebris(int i);
        virtual void        CreateDebris(int i, LTVector vPos);
        virtual LTBOOL      OkToRemoveDebris(int i);
		virtual void		RemoveDebris(int i);
		virtual void		RotateDebrisToRest(int i);
        virtual void        SetDebrisPos(int i, LTVector vPos);
        virtual LTBOOL      GetDebrisPos(int i, LTVector & vPos);
        virtual void        SetDebrisRot(int i, LTRotation rRot);
};

#endif // __DH_DEBRIS_FX_DH_H__
