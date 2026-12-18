// Die Hard's copy of NOLF's ShellCasingFX.h, with its changes marked DIEHARD
//----------------------------------------------------------
//
// MODULE  : SHELLCASINGFX.H
//
// PURPOSE : defines classes for ejected shells
//
// CREATED : 5/1/98
//
//----------------------------------------------------------

#ifndef __SHELLCASING_FX_H__
#define __SHELLCASING_FX_H__

#include "SpecialFX.h"
#include "ltlink.h"
#include "client_physics.h"


struct SHELLCREATESTRUCT : public SFXCREATESTRUCT
{
    SHELLCREATESTRUCT();

    LTRotation   rRot;
    LTVector     vStartPos;
    LTVector     vStartVel;
    uint8       nWeaponId;
    uint8       nAmmoId;
    uint32      dwFlags;
    LTBOOL       b3rdPerson;
};

inline SHELLCREATESTRUCT::SHELLCREATESTRUCT()
{
    rRot.Init();
	vStartPos.Init();
	vStartVel.Init();
	nWeaponId	= 0;
	nAmmoId		= 0;
	dwFlags		= 0;
    b3rdPerson  = LTFALSE;
}

class CShellCasingFX : public CSpecialFX
{
	public :

		CShellCasingFX();

        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();
        virtual LTBOOL CreateObject(ILTClient* pClientDE);

		// DIEHARD: no GetSFXID, because Die Hard's CSpecialFX has no such virtual

	private:

		// DIEHARD: when CreateObject made the shell. The eject sound waits 0.7 s from it.
        LTFLOAT      m_fStartTime;
        LTFLOAT      m_fExpireTime;
        LTVector     m_vLastPos;
        LTVector     m_vStartVel;

        LTFLOAT      m_fPitchVel;
        LTFLOAT      m_fYawVel;
        LTFLOAT      m_fPitch;
        LTFLOAT      m_fYaw;

        LTBOOL       m_bInVisible;
        int         m_nVisibleUpdate;
		int			m_nBounceCount;

        LTRotation   m_rRot;
        LTVector     m_vStartPos;
        uint8       m_nWeaponId;
        uint8       m_nAmmoId;
		// DIEHARD: set when the eject sound has played
        LTBOOL       m_bPlayedSound;
        LTBOOL       m_bResting;
        uint32      m_dwFlags;
        LTBOOL       m_b3rdPerson;

        LTFLOAT      m_fDieTime;
        LTVector     m_vScale;

		MovingObject m_movingObj;
};


#endif  // __SHELLCASING_FX_H__