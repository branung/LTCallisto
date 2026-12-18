// Die Hard's copy of NOLF's ProjectileFX.h, with its changes marked DIEHARD
// ----------------------------------------------------------------------- //
//
// MODULE  : ProjectileFX.h
//
// PURPOSE : Projectile special fx class - Definition
//
// CREATED : 7/6/98
//
// ----------------------------------------------------------------------- //

#ifndef __PROJECTILE_FX_H__
#define __PROJECTILE_FX_H__

#include "SpecialFX.h"
#include "WeaponMgr.h"
#include "PolyLineFX.h"
#include "ParticleTrailFX.h"

struct PROJECTILECREATESTRUCT : public SFXCREATESTRUCT
{
    PROJECTILECREATESTRUCT();

    uint8   nWeaponId;
    uint8   nAmmoId;
    uint8   nShooterId;
    LTBOOL   bLocal;
    LTBOOL   bAltFire;
};

// DIEHARD: WeaponModel_dh.cpp defines DH_PROJECTILECS_OUT_OF_LINE and an out of line body, which every unit calls on MSVC.
// link.exe refuses an inline copy beside it as a duplicate.
#if !defined(DH_PROJECTILECS_OUT_OF_LINE) && !defined(_MSC_VER)
inline PROJECTILECREATESTRUCT::PROJECTILECREATESTRUCT()
{
	nShooterId	= -1;
	nWeaponId	= WMGR_INVALID_ID;
	nAmmoId		= WMGR_INVALID_ID;
    bLocal      = LTFALSE;
    bAltFire    = LTFALSE;
}
#endif



class CProjectileFX : public CSpecialFX
{
	public :

		// DIEHARD: both out of line in ProjectileFX_dh.cpp
		CProjectileFX();
		~CProjectileFX();

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL CreateObject(ILTClient* pClientDE);
        virtual LTBOOL Update();

		void HandleTouch(CollisionInfo *pInfo, float forceMag);

		// DIEHARD: no GetSFXID, because Die Hard's CSpecialFX has no such virtual

	protected :

        void CreateFlare(LTVector & vPos, LTRotation & rRot);
        void CreateLight(LTVector & vPos, LTRotation & rRot);
        void CreateProjectile(LTVector & vPos, LTRotation & rRot);
        void CreateFlyingSound(LTVector & vPos, LTRotation & rRot);
        void CreateSmokeTrail(LTVector & vPos, LTRotation & rRot);

		void RemoveFX();

        LTBOOL MoveServerObj();
		void  Detonate(CollisionInfo* pInfo);

		static CBankedList<CParticleTrailFX> *GetParticleTrailBank();

		CSpecialFX*		m_pSmokeTrail;		// Smoke trail fx
		PROJECTILEFX*	m_pProjectileFX;
		HOBJECT			m_hFlare;			// Flare fx
		HOBJECT			m_hLight;			// Light fx
        HLTSOUND        m_hFlyingSound;     // Sound of the projectile

        uint8           m_nWeaponId;        // Id of weapon fired
        uint8           m_nAmmoId;          // Type of ammo fired
        uint8           m_nFX;              // FX associated with projectile
        uint8           m_nShooterId;       // Client Id of shooter
        LTBOOL           m_bLocal;           // Did local client create this fx
        LTBOOL           m_bAltFire;         // Alt-fire?
        LTBOOL           m_bDetonated;

        LTFLOAT          m_fStartTime;

        LTVector         m_vFirePos;
        LTVector         m_vPath;

};

#endif // __PROJECTILE_FX_H__