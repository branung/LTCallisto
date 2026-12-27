// Die Hard's copy of NOLF's WeaponMgr.h, with changes marked DIEHARD:.
// Same include guard as NOLF's, so a unit that includes this first gets Die Hard's layouts.
// ----------------------------------------------------------------------- //
//
// MODULE  : WeaponMgr.h
//
// PURPOSE : WeaponMgr definition - Controls attributes of all weapons
//
// CREATED : 12/02/98
//
// (c) 1998-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __WEAPON_MGR_H__
#define __WEAPON_MGR_H__

#include "GameButeMgr.h"
#include "ltbasetypes.h"
#include "DamageTypes.h"
#include "CommandIDs.h"
#include "TemplateList.h"
#include "FXButeMgr.h"

class CWeaponMgr;
extern CWeaponMgr* g_pWeaponMgr;

#define WEAPON_MIN_IDLE_TIME		5.0f
#define WEAPON_MAX_IDLE_TIME		15.0f
#define WEAPON_SOUND_RADIUS			2000.0f
#define WEAPON_KEY_FIRE				"FIRE_KEY"
#define WEAPON_KEY_SOUND			"SOUND_KEY"
#define WEAPON_KEY_FX				"FX_KEY"
#define WEAPON_KEY_FIREFX			"FIREFX_KEY"
#define WEAPON_DEFAULT_FILE			"Attributes\\Weapons.txt"

#define WMGR_INVALID_ID				255

#define WMGR_MAX_NAME_LENGTH		32
#define WMGR_MAX_FILE_PATH			64
#define WMGR_MAX_AMMO_TYPES			10
#define WMGR_MAX_MOD_TYPES			6
#define WMGR_MAX_RELOAD_SNDS		3
#define WMGR_MAX_PVFX_TYPES			5
#define WMGR_MAX_WEAPONANI_IDLE		3
#define WMGR_MAX_WEAPONANI_FIRE		3

enum WeaponState
{
	W_IDLE,
	W_BEGIN_FIRING,
	W_FIRING,
	W_FIRED,
	W_END_FIRING,
	W_RELOADING,
	W_FIRING_NOAMMO,
	W_SELECT,
	W_DESELECT
};

enum AmmoType
{
	// NOTE:  These values 0, 1, 3 are important.  The Weapons.txt file
	// refers to these numbers, DO NOT change them!
	VECTOR=0,
	PROJECTILE=1,
	GADGET=3,
	UNKNOWN_AMMO_TYPE=4
};

enum ModType
{
	SILENCER=0,
	LASER,
	SCOPE,
	UNKNOWN_MOD_TYPE
};


// DIEHARD: Die Hard's bute structs hold the bute manager's string pointers, where NOLF copies into fixed arrays.
// Most of NOLF's interface fields are gone.

struct MOD
{
	MOD();

    LTBOOL  Init(CButeMgr & buteMgr, char* aTagName);
	void	Cache(CWeaponMgr* pWeaponMgr);

	int		GetWeaponId(); // CWeaponMgr::GetWeaponIdFromModId(int nModId)

	int		nId;

	ModType	eType;

	char*	szSocket;
	char*	szName;
	char*	szIcon;
	char*	szZoomInSound;
	char*	szZoomOutSound;
	char*	szAttachModel;
	char*	szAttachSkin;

    LTVector vAttachScale;

	int		nDescriptionId;
	int		nZoomLevel;

    LTBOOL   bNightVision;
    LTBOOL   bIntegrated;
};

typedef CTList<MOD*> ModList;


struct GEAR
{
	GEAR();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);
	void	Cache(CWeaponMgr* pWeaponMgr);

	int			nId;

	int			nNameId;
	int			nDescriptionId;

	char*		szName;
	char*		szIcon;
	char*		szModel;
	char*		szSkin;

	DamageType	eProtectionType;
    LTFLOAT     fProtection;		// clamped to 0..1
    LTFLOAT     fArmor;
    LTFLOAT     fStealth;			// clamped to 0..1
    LTBOOL      bSelectable;
    LTBOOL      bExclusive;
    LTVector    vScreenTintColor;
    LTFLOAT     fScreenTintTime;
};

typedef CTList<GEAR*> GearList;

// This struct is used to contain all the animation overrides for a particular
// ammo type...

struct WEAPONANIS
{
	WEAPONANIS();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int		nId;
	char*	szName;

	char*	szSelectAni;
	char*	szDeselectAni;
	char*	szReloadAni;

	int		nNumIdleAnis;
	char*	szIdleAnis[WMGR_MAX_WEAPONANI_IDLE];

	int		nNumFireAnis;
	char*	szFireAnis[WMGR_MAX_WEAPONANI_FIRE];
};

typedef CTList<WEAPONANIS*> WeaponAnisList;

struct AMMO
{
	AMMO();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);
	void	Cache(CWeaponMgr* pWeaponMgr);

	// DIEHARD: no fPriority and no nSelectionAmount, and "AmountPerSlot" is new
	int			nId;

	int			nNameId;
	int			nDescId;
	AmmoType	eType;

	char*		szIcon;
	char*		szSmallIcon;
	char*		szName;

	int			GetMaxAmount(HOBJECT hCharacter);
	int			nSpawnedAmount;
	int			nAmountPerSlot;

	int			nInstDamage;
	DamageType	eInstDamageType;

	int			nAreaDamage;
	int			nAreaDamageRadius;
	DamageType	eAreaDamageType;

	float		fFireRecoilMult;

    LTFLOAT      fProgDamage;
    LTFLOAT      fProgDamageDuration;
    LTFLOAT      fProgDamageRadius;
    LTFLOAT      fProgDamageLifetime;
	DamageType	eProgDamageType;

	PROJECTILEFX*	pProjectileFX;
	IMPACTFX*		pImpactFX;
	IMPACTFX*		pUWImpactFX;
	FIREFX*			pFireFX;
	WEAPONANIS*		pAniOverrides;
	TRACERFX*		pTracerFX;

private:
	int			nMaxAmount;
};

typedef CTList<AMMO*> AmmoList;


struct WEAPON
{
	WEAPON();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);
	void	Cache(CWeaponMgr* pWeaponMgr);

	void	Save(CButeMgr & buteMgr);

	// DIEHARD: no gadget flag, small icon, interface model, AI fire radius, "looks dangerous",
	// "can be default or mapped", "hide when empty", ammo multiplier or fire delay.
	// "PVSkin2", "SwingSnd" and the clip sizes per difficulty are new.
	int		nId;

	int		nNameId;
	int		nDescriptionId;
	int		nAniType;

	char*	szName;
	char*	szIcon;
	char*	szPhoto;

    LTVector vPos;
    LTVector vMuzzlePos;

	char*	szPVModel;
	char*	szPVSkin;
	char*	szPVSkin2;
	char*	szHHModel;
	char*	szHHSkin;

    LTVector vHHScale;
    LTFLOAT  fHHBreachOffset;

	char*	szSilencedFireSound;
	char*	szAltFireSound;
	char*	szFireSound;
	char*	szSwingSound;
	char*	szDryFireSound;
	char*	szReloadSounds[WMGR_MAX_RELOAD_SNDS];
	char*	szSelectSound;
	char*	szDeselectSound;

	int		nFireSoundRadius;

    LTBOOL  bEnvironmentMap;
    LTBOOL  bInfiniteAmmo;

	int		nShotsPerClip;
	int		nEasyShotsPerClip;
	int		nMediumShotsPerClip;
	int		nHardShotsPerClip;

	int		nNumAmmoTypes;
	int		aAmmoTypes[WMGR_MAX_AMMO_TYPES];

	int		nDefaultAmmoType;

	int		nNumModTypes;
	int		aModTypes[WMGR_MAX_MOD_TYPES];

	int		nNumPVFXTypes;
	int		aPVFXTypes[WMGR_MAX_PVFX_TYPES];

	int		nMinPerturb;
	int		nMaxPerturb;

	int		nRange;
    LTVector vRecoil;
	int		nVectorsPerRound;

	float	fAIMinBurstInterval;
	float	fAIMaxBurstInterval;
	int		nAIMinBurstShots;
	int		nAIMaxBurstShots;

	float	fFireRecoilPitch;
	float	fFireRecoilDecay;

	CMuzzleFX*	pPVMuzzleFX;
	CMuzzleFX*	pHHMuzzleFX;
};

typedef CTList<WEAPON*> WeaponList;


struct WeaponPath
{
	WeaponPath()
	{
		vPath.Init();
		vR.Init();
		vU.Init();
		nWeaponId = WMGR_INVALID_ID;
		fPerturbU = 1.0f;	// 0.0 - 1.0
		fPerturbR = 1.0f;	// 0.0 - 1.0
	}

    LTVector vPath;
    LTVector vU;
    LTVector vR;
    uint8   nWeaponId;
    LTFLOAT  fPerturbU;
    LTFLOAT  fPerturbR;
};


class CWeaponMgr : public CGameButeMgr
{
	public :

		CWeaponMgr();
		~CWeaponMgr();

#ifndef _CLIENTBUILD
        LTBOOL      ReadWeaponProp(char* pPropName, uint8 & m_nWeaponId, uint8 & m_nAmmoId);
        void        ReadWeapon(char* szString, uint8 & nWeaponId, uint8 & nAmmoId);
#endif // _CLIENTBUILD

		// DIEHARD: the file name only, on Die Hard's own CGameButeMgr
        LTBOOL      Init(const char* szAttributeFile=WEAPON_DEFAULT_FILE);
		void		Term();

		void		CacheAll();
		void		CacheWeapon(int nWeaponId);

		// DIEHARD: three arguments. The second divides the min and max perturb by 3,
		// and the third takes the perturb from the path's own fPerturbU and fPerturbR.
		void		CalculateWeaponPath(WeaponPath & wp, LTBOOL bReducedPerturb, LTBOOL bUsePathPerturb);

        LTBOOL      WriteFile(ILTCSBase *pInterface);
        void        Reload(ILTCSBase *pInterface);

		int			GetNumWeapons()		const { return m_WeaponList.GetLength(); }
		int			GetNumAmmoTypes()	const { return m_AmmoList.GetLength();; }
		int			GetNumModTypes()	const { return m_ModList.GetLength();; }
		int			GetNumGearTypes()	const { return m_GearList.GetLength();; }

        LTBOOL      IsValidWeapon(int nWeaponId);
        LTBOOL      IsValidAmmoType(int nAmmoId);
        LTBOOL      IsValidModType(int nModId);
        LTBOOL      IsValidGearType(int nGearId);

		LTBOOL		IsPlayerWeapon(int nWeaponId);

		int			GetWeaponId(int nCommandId);
		int			GetCommandId(int nWeaponId);
		int			GetFirstWeaponCommandId();
		int			GetLastWeaponCommandId();

		WEAPON*		GetWeapon(int nWeaponId);
		WEAPON*		GetWeapon(char* pWeaponName);

		AMMO*		GetAmmo(int nAmmoId);
		AMMO*		GetAmmo(char* pAmmoName);

		MOD*		GetMod(int nModId);
		MOD*		GetMod(char* pModName);

		GEAR*		GetGear(int nGearId);
		GEAR*		GetGear(char* pGearName);

		WEAPONANIS*	GetWeaponAnis(char* pAnisName);

		// Left in for backwards compatibility...

        CScaleFX*    GetScaleFX(int nScaleFXId)      { return g_pFXButeMgr->GetScaleFX(nScaleFXId); }
        PEXPLFX*     GetPExplFX(int nPExplFXId)      { return g_pFXButeMgr->GetPExplFX(nPExplFXId); }
        DLIGHTFX*    GetDLightFX(int nDLightFXId)    { return g_pFXButeMgr->GetDLightFX(nDLightFXId); }

        IMPACTFX*        GetImpactFX(int nImpactFXId)    { return g_pFXButeMgr->GetImpactFX(nImpactFXId); }
        PROJECTILEFX*    GetProjectileFX(int nProjFXId)  { return g_pFXButeMgr->GetProjectileFX(nProjFXId); }
        FIREFX*          GetFireFX(int nFireFXId)        { return g_pFXButeMgr->GetFireFX(nFireFXId); }


	protected :

		WeaponList			m_WeaponList;		// All weapon types
		AmmoList			m_AmmoList;			// All ammo types
		ModList				m_ModList;			// All mod types
		GearList			m_GearList;			// All gear types
		WeaponAnisList		m_WeaponAnisList;	// Weapon Ani overrides

		int*				m_pWeaponOrder;			// Order of weapon selection
		int					m_nFirstPlayerWeapon;	// First weapon player can use
		int					m_nLastPlayerWeapon;	// Last weapon player can use

		// DIEHARD: no m_nFileCRC
};


// DIEHARD: the command id helpers and the IsValid tests are out of line, in the WeaponMgr unit

inline LTBOOL FiredWeapon(WeaponState eState)
{
	return (eState == W_FIRED);
}


////////////////////////////////////////////////////////////////////////////
//
// CWeaponMgrPlugin is used to help facilitate populating the DEdit object
// properties that use WeaponMgr
//
////////////////////////////////////////////////////////////////////////////
#ifndef _CLIENTBUILD

#include "iobjectplugin.h"

class CWeaponMgrPlugin : public IObjectPlugin
{
	public:

        virtual LTRESULT PreHook_EditStringList(
			const char* szRezPath,
			const char* szPropName,
			char** aszStrings,
            uint32* pcStrings,
            const uint32 cMaxStrings,
            const uint32 cMaxStringLength);

        void PopulateStringList(char** aszStrings, uint32* pcStrings,
            const uint32 cMaxStrings, const uint32 cMaxStringLength);

	protected :

		CFXButeMgrPlugin	m_FXButeMgrPlugin;

        static LTBOOL            sm_bInitted;
		static CWeaponMgr		sm_ButeMgr;
};

#endif // _CLIENTBUILD


#endif // __WEAPON_MGR_H__