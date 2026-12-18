// Die Hard's CWeapon and WFireInfo, a copy of NOLF's Weapon.h with changes marked DIEHARD:.
// Same include guard as NOLF's, so include it through dhweapon.h before anything that includes NOLF's Weapon.h.
// Die Hard's CWeapon adds an animation state machine that plays the weapon's own animations on its hand held model.

#ifndef __WEAPON_H__
#define __WEAPON_H__

#include "ltbasedefs.h"
#include "WeaponMgr_dh.h"
#include "ltserverobj.h"
#include "DamageTypes.h"
// DIEHARD: not ServerUtilities.h, which reaches NOLF's Weapons.h before CWeapon exists
#include "missiondata_dh.h"	// CModData

class ILTServer;
class CPVWeaponModel;
class CWeapons;

#define W_SOUND_RADIUS	2000.0f
#define W_MAX_MODS		4

// DIEHARD: a new vector ahead of vPath, where Fire saves the unperturbed path.
// No fire timestamp, and three new members at the end.
struct WFireInfo
{
	WFireInfo()
	{
        hFiredFrom = LTNULL;
        hTestObj = LTNULL;
		vOriginalPath.Init();
		vPath.Init();
		vFirePos.Init();
		vFlashPos.Init();
		nSeed = 0;
        bAltFire = LTFALSE;
		fPerturbU = 1.0f;	// 0.0 - 1.0
		fPerturbR = 1.0f;	// 0.0 - 1.0
		bOverrideVelocity = LTFALSE;
		fOverrideVelocity = 0.0f;
		fDH50 = 0.0f;
		bDH54 = LTFALSE;
		dwDH58 = 0;
	}

	HOBJECT		hFiredFrom;
	HOBJECT		hTestObj;
    LTVector	vOriginalPath;		// DIEHARD: Fire copies vPath here
    LTVector	vPath;
    LTVector	vFirePos;
    LTVector	vFlashPos;
    uint8		nSeed;
    LTBOOL		bAltFire;
    LTFLOAT		fPerturbU;
    LTFLOAT		fPerturbR;
	LTBOOL		bOverrideVelocity;
	LTFLOAT		fOverrideVelocity;
	LTFLOAT		fDH50;				// DIEHARD: scales the velocity when bDH54
	LTBOOL		bDH54;
	uint32		dwDH58;
};

class CWeapon
{
	public :

		CWeapon();
		virtual ~CWeapon();

        LTBOOL Init(CWeapons* pParent, HOBJECT hObj, int nWeaponId, int nAmmoId);

		CWeapons* GetParent() const { return m_pParent; }
		void SetParent(CWeapons* pParent) { m_pParent = pParent; }

        void Aquire()   { m_bHave = LTTRUE; }
        void Drop()     { m_bHave = LTFALSE; }
        LTBOOL Have()    const { return m_bHave; }

        void ReloadClip(LTBOOL bPlayReload=LTTRUE, int nNewAmmo=-1);
		// DIEHARD: ReloadClip without taking the ammo from the parent
        void FillClip(LTBOOL bPlayReload=LTTRUE, int nNewAmmo=-1);

		int		GetId()					const { return m_nWeaponId; }
		int		GetAmmoId()				const { return m_nAmmoId; }
		int		GetAmmoInClip()			const { return m_nAmmoInClip; }
		// The shell's drop message clears it
		void	DHPort_SetAmmoInClip(int n)		{ m_nAmmoInClip = n; }
		WEAPON*	GetWeaponData()			const { return m_pWeaponData; }
		AMMO*	GetAmmoData()			const { return m_pAmmoData; }

        LTFLOAT  GetInstDamage() const;
        LTFLOAT  GetProgDamage() const;
        inline LTFLOAT GetLifeTime();

		void    SetDamageFactor(LTFLOAT fVal)    { m_fDamageFactor = fVal; }
        void    SetLifetime(LTFLOAT fLife)       { m_fLifeTime = fLife; }
		void	SetAmmoId(int nId)				{ m_nAmmoId = nId; m_pAmmoData = g_pWeaponMgr->GetAmmo(nId); }

		HOBJECT GetModelObject() { return m_hModelObject; }
		void	SetModelObject(HOBJECT hObj);

		// DIEHARD: the virtuals, in slot order
		virtual void InitAnimations();
        virtual WeaponState UpdateWeapon(WFireInfo & fireInfo, LTBOOL bFire);
		virtual WeaponState Fire(WFireInfo & info);
		virtual LTBOOL QueueFire() { return (m_bFireQueued = LTTRUE); }
		virtual void Deselect();
		virtual void Select();
		virtual LTBOOL PlaySelectAni();
		virtual LTBOOL PlayDeselectAni();
		virtual LTBOOL PlayStartFireAni();
		virtual LTBOOL PlayFireAni();
		virtual LTBOOL PlayReloadAni();
		virtual LTBOOL PlayEndFireAni();
		virtual LTBOOL PlayIdleAni();
		virtual void UpdateFiring();
		virtual void UpdateNotFiring();

		WeaponState GetState()	const { return m_eState; }
		HOBJECT GetObject()		const { return m_hObject; }

		void CacheFiles();
        LTBOOL AddMod(CModData* pMod);

		inline MOD*	GetSilencer()   { return GetModOfType(SILENCER); }
		inline MOD*	GetLaser()	    { return GetModOfType(LASER); }
		inline MOD*	GetModOfType(ModType eType);
		inline LTBOOL HaveMod(uint8 nModId);

	protected :

        virtual LTBOOL CreateProjectile(LTRotation & rRot,WFireInfo & info);

		LTBOOL		m_bFireAniPlaying;	// PlayFireAni sets, PlayIdleAni clears
		uint32		m_dwDH08;			// weapon 6 only
		LTFLOAT		m_fDH0c;			// weapon 6 only

		HOBJECT		m_hObject;			// Who owns us
		HOBJECT		m_hModelObject;		// Weapon Model

		HMODELANIM	m_nSelectAni;
		HMODELANIM	m_nDeselectAni;
		HMODELANIM	m_nStartFireAni;
		HMODELANIM	m_nFireAni;
		HMODELANIM	m_nEndFireAni;
		HMODELANIM	m_nIdle1Ani;
		HMODELANIM	m_nIdle2Ani;
		HMODELANIM	m_nReloadAni;

		LTFLOAT		m_fLastIdleTime;
		LTFLOAT		m_fIdleDelay;		// GetRandom(WEAPON_MIN_IDLE_TIME, WEAPON_MAX_IDLE_TIME)
		LTFLOAT		m_fDH40;
		LTFLOAT		m_fDH44;
		LTFLOAT		m_fDH48;
		LTFLOAT		m_fDH4c;
	// HHWeaponModel.cpp writes these four
	public:
		void DHPort_SetModelTimings(LTFLOAT f0, LTFLOAT f1, LTFLOAT f2, LTFLOAT f3)
			{ m_fDH40 = f0; m_fDH44 = f1; m_fDH48 = f2; m_fDH4c = f3; }
	protected:
		LTBOOL		m_bFireQueued;		// QueueFire sets, Fire clears

		WeaponState m_eState;			// What are we currently doing

        LTVector	m_vLastFirePath;    // Last direction fired

        LTBOOL		m_bHave;            // Do we have this weapon
		int			m_nAmmoInClip;		// How much ammo is in our clip

        LTFLOAT		m_fDamageFactor;    // How much damage is adjusted
        LTFLOAT		m_fRangeAdjust;     // How much the range is adjusted

        LTFLOAT		m_fLifeTime;        // New LifeTime of projectile.

		int			m_nAmmoId;			// What kind of ammo do we use
		int			m_nWeaponId;		// What kind of weapon are we

		CWeapons* m_pParent;			// Parent container...

		CModData m_Mods[W_MAX_MODS];	// Available mods

		WEAPON*	m_pWeaponData;			// Static weapon data
		AMMO*	m_pAmmoData;			// Static ammo data;

		int		m_nCurTracer;			// Current tracer count
};

// DIEHARD: out of line
inline LTFLOAT CWeapon::GetLifeTime()
{
	if (!g_pWeaponMgr) return 0.0f;

	AMMO* pAmmo = g_pWeaponMgr->GetAmmo(m_nAmmoId);
	if (!pAmmo || !pAmmo->pProjectileFX) return 0.0f;


	return m_fLifeTime < 0.0f ? pAmmo->pProjectileFX->fLifeTime : m_fLifeTime;
}

// DIEHARD: out of line
inline MOD* CWeapon::GetModOfType(ModType eType)
{
    MOD* pMod = LTNULL;
	for (int i=0; i < W_MAX_MODS; i++)
	{
		if (m_Mods[i].m_nID != WMGR_INVALID_ID)
		{
			pMod = g_pWeaponMgr->GetMod(m_Mods[i].m_nID);
			if (pMod && pMod->eType == eType)
			{
				return pMod;
			}
		}
	}

    return LTNULL;
}

inline LTBOOL CWeapon::HaveMod(uint8 nModId)
{
	for (int i=0; i < W_MAX_MODS; i++)
	{
		if (m_Mods[i].m_nID != WMGR_INVALID_ID)
		{
			if (m_Mods[i].m_nID == nModId)
			{
				return LTTRUE;
			}
		}
	}

    return LTFALSE;
}

#endif
