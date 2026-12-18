// Die Hard's copy of NOLF's MuzzleFlashFX.h, with Die Hard's edits marked DIEHARD
// ----------------------------------------------------------------------- //
//
// MODULE  : MuzzleFlashFX.h
//
// PURPOSE : MuzzleFlash special fx class - Definition
//
// CREATED : 12/17/99
//
// (c) 1999-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __MUZZLE_FLASH_FX_H__
#define __MUZZLE_FLASH_FX_H__

#include "SpecialFX.h"
#include "WeaponMgr.h"

// A uint32 in retail that carries a pointer, so pointer sized here
#ifndef uintptr_t
#include <stdint.h>
#endif
		// The 1.003 header, because Jupiter's NOLF copy takes a CLTClient* and so does not override CreateObject
#include "../../../nolf/ClientShellDLL/MuzzleFlashParticleFX.h"
#include "DynamicLightFX.h"
#include "BaseScaleFX.h"

struct MUZZLEFLASHCREATESTRUCT : public SFXCREATESTRUCT
{
    MUZZLEFLASHCREATESTRUCT();

	WEAPON*		pWeapon;		// Weapon data
	HOBJECT		hParent;		// Character or Player model if bPlayerView = TRUE
	uintptr_t	nDieHard10;	// DIEHARD: one more field, between hParent and vPos
    LTVector     vPos;           // Initial pos
    LTRotation   rRot;           // Initial rotation
    LTBOOL       bPlayerView;    // Is this fx tied to the client-side player view
};

// DIEHARD: the constructor is out of line in MuzzleFlashFX.cpp

class CMuzzleFlashFX : public CSpecialFX
{
	public :

		// DIEHARD: out of line in MuzzleFlashFX.cpp
		CMuzzleFlashFX();

		// DIEHARD: NOLF's body without the GOTY fx
		void Term()
		{
			m_pClientDE = LTNULL;
			m_Particle.Term();
			m_Scale.Term();
			m_Light.Term();
		}

        LTBOOL Setup(MUZZLEFLASHCREATESTRUCT & cs);

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL CreateObject(ILTClient* pClientDE);
        virtual LTBOOL Update();

		void Hide();
		void Show();
        void SetPos(LTVector vWorldPos, LTVector vCamRelPos);
        void SetRot(LTRotation rRot);
		void DieHard_NewRoll();	// DIEHARD

		// DIEHARD: no GetSFXID, which Die Hard's CSpecialFX does not have
	private :

		// DIEHARD: inline, and tests g_pLTClient, not m_pClientDE
        LTBOOL   Reset(MUZZLEFLASHCREATESTRUCT & cs)
		{
			if (!g_pLTClient) return LTFALSE;
			m_cs = cs;
			ReallyHide();
			return ResetFX();
		}
        LTBOOL   ResetFX();
		void	 ReallyHide();


		MUZZLEFLASHCREATESTRUCT		m_cs;		// Our data

		CMuzzleFlashParticleFX		m_Particle; // Particle system
		CBaseScaleFX				m_Scale;	// Model/Sprite
		CDynamicLightFX				m_Light;	// Dynamic light

        LTBOOL                       m_bUsingParticles;
        LTBOOL                       m_bUsingScale;
        LTBOOL                       m_bUsingLight;
        LTBOOL                       m_bHidden;

		// DIEHARD: no GOTY m_pMuzzleFX; the scale fx's roll about its forward axis
		LTFLOAT						m_fRoll;
};

#endif // __MUZZLE_FLASH_FX_H__