// Die Hard's weapon effect, NOLF's WeaponFX.h with Die Hard's fields
// ----------------------------------------------------------------------- //
//
// MODULE  : WeaponFX.h
//
// PURPOSE : Weapon special fx class - Definition
//
// CREATED : 2/22/98
//
// (c) 1997-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __WEAPON_FX_H__
#define __WEAPON_FX_H__

#include "SpecialFX.h"
#include "SurfaceMgr.h"
#include "WeaponMgr.h"
#include "TracerFX.h"
#include "SmokeFX.h"
#include "ContainerCodes.h"
#include "GameSettings.h"

#include "WeaponFXCreate_dh.h"	// WCREATESTRUCT

class CWeaponFX : public CSpecialFX
{
	public :

		CWeaponFX();	// DIEHARD: out of line

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL CreateObject(ILTClient* pClientDE);
        virtual LTBOOL Update() { return LTFALSE; }

	protected :

		HOBJECT			m_hFiredFrom;
		HOBJECT			m_hUserFlagsObj;	// DIEHARD
		int				m_nWeaponId;
		int				m_nAmmoId;
		SurfaceType		m_eSurfaceType;
		SurfaceType		m_eExitSurface;
        uint16          m_wFireFX;
        uint16          m_wImpactFX;
        uint16          m_wIgnoreFX;
        LTFLOAT         m_fInstDamage;
        LTFLOAT         m_fAreaDamage;
        LTVector        m_vFirePos;
        LTVector        m_vPos;
        LTVector        m_vExitPos;
        LTVector        m_vExitNormal;
		LTBOOL			m_bDieHard8c;		// DIEHARD

        uint8           m_nDetailLevel;

		ContainerCode	m_eCode;
		ContainerCode	m_eFirePosCode;
		ContainerCode	m_eExitCode;

        LTFLOAT         m_fFireDistance;
        LTVector        m_vDir;
        LTVector        m_vSurfaceNormal;
        LTRotation      m_rSurfaceRot;
        LTRotation      m_rDirRot;

        uint8           m_nShooterId;
        uint8           m_nLocalId;
        LTBOOL          m_bLocal;

        LTVector        m_vLightColor;

		DHWEAPON*		m_pWeapon;			// DIEHARD: Die Hard's records
		DHAMMO*			m_pAmmo;
		uint32			m_dwDieHardf8;		// DIEHARD
		HOBJECT			m_hDieHardfc;		// DIEHARD

		void	SetupExitInfo();
		void	CreateExitDebris();
		void	CreateSurfaceSpecificFX();
		void	CreateExitMark();
		void	CreateMuzzleLight();
		void	CreateDieHardMark(LTVector vPos, LTVector vNorm, LTRotation rRot, uintptr_t dwDieHard);
		void	CreateTracer();
        void    CreateBulletTrail(LTVector* pvStartPos);
		void	PlayFireSound();
		void	CreateWeaponSpecificFX();
		void	PlayBulletFlyBySound();
		void	CreateMuzzleFX();
		void	PlayImpactSound();
		void	CreateShell();
        void    CreateMark(LTVector vPos, LTVector vNorm, LTRotation rRot, SurfaceType eType, intptr_t nDieHard);

        LTVector CalcFirePos(LTVector vFirePos);
};

#endif // __WEAPON_FX_H__