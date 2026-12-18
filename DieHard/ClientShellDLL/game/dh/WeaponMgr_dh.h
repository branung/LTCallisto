// The client's weapon manager and its records, the class WeaponMgr_dh.cpp implements

#ifndef __WEAPONMGR_DH_H__
#define __WEAPONMGR_DH_H__

#include "ltbasedefs.h"
#include "DHButeMgr.h"
#include "DHTList.h"
#include "DamageTypes.h"
struct PROJECTILEFX;
struct IMPACTFX;
struct FIREFX;
struct TRACERFX;
struct CMuzzleFX;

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


// DIEHARD: Die Hard's bute structs hold the bute manager's string pointers where NOLF copies into fixed arrays, and drop most of NOLF's interface fields

struct MOD
{
	MOD();

    LTBOOL  Init(CButeMgr & buteMgr, char* aTagName);

	int		GetWeaponId(); // CWeaponMgr::GetWeaponIdFromModId(int nModId)

	int		nId;

	ModType	eType;				// "Type" (3, UNKNOWN_MOD_TYPE)

	char*	szSocket;			// "Socket"
	char*	szName;				// "Name"
	char*	szIcon;				// "Icon"
	char*	szZoomInSound;		// "ZoomInSound"
	char*	szZoomOutSound;		// "ZoomOutSound"
	char*	szAttachModel;		// "AttachModel"
	char*	szAttachSkin;		// "AttachSkin"

    LTVector vAttachScale;		// "AttachScale" (1, 1, 1)

	int		nDescriptionId;		// "DescriptionId" (no NameId)
	int		nZoomLevel;			// "ZoomLevel"

    LTBOOL   bNightVision;		// "NightVision"
    LTBOOL   bIntegrated;		// "Integrated"
};

typedef CTList<MOD*> ModList;


struct GEAR
{
	GEAR();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;

	int			nNameId;			// "NameId"
	int			nDescriptionId;		// "DescriptionId"

	char*		szName;				// "Name"
	char*		szIcon;				// "Icon"
	char*		szModel;			// "Model"
	char*		szSkin;				// "Skin"

	DamageType	eProtectionType;	// "ProtectionType" (-1)
    LTFLOAT     fProtection;		// "Protection", clamped to 0..1
    LTFLOAT     fArmor;				// "Armor"
    LTFLOAT     fStealth;			// "Stealth", clamped to 0..1
    LTBOOL      bSelectable;		// "Selectable"
    LTBOOL      bExclusive;			// "Exclusive"
    LTVector    vScreenTintColor;	// "TintColor"
    LTFLOAT     fScreenTintTime;	// "TintTime"
};

typedef CTList<GEAR*> GearList;

// This struct is used to contain all the animation overrides for a particular
// ammo type...

struct WEAPONANIS
{
	WEAPONANIS();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int		nId;
	char*	szName;				// "Name"

	char*	szSelectAni;		// "Select"
	char*	szDeselectAni;		// "Deselect"
	char*	szReloadAni;		// "Reload"

	int		nNumIdleAnis;
	char*	szIdleAnis[WMGR_MAX_WEAPONANI_IDLE];	// "Idle%d"

	int		nNumFireAnis;
	char*	szFireAnis[WMGR_MAX_WEAPONANI_FIRE];	// "Fire%d"
};

typedef CTList<WEAPONANIS*> WeaponAnisList;

struct AMMO
{
	AMMO();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	// DIEHARD: no fPriority or nSelectionAmount, and AmountPerSlot is new
	int			nId;

	int			nNameId;			// "NameId"
	int			nDescId;			// "DescId"
	AmmoType	eType;				// "Type" (UNKNOWN_AMMO_TYPE)

	char*		szIcon;				// "Icon"
	char*		szSmallIcon;		// "SmallIcon"
	char*		szName;				// "Name"

	int			GetMaxAmount(HOBJECT hCharacter);
	int			nSpawnedAmount;		// "SpawnedAmount"
	int			nAmountPerSlot;		// "AmountPerSlot"

	int			nInstDamage;		// "InstDamage"
	DamageType	eInstDamageType;	// "InstDamageType" (-1)

	int			nAreaDamage;		// "AreaDamage"
	int			nAreaDamageRadius;	// "AreaDamageRadius"
	DamageType	eAreaDamageType;	// "AreaDamageType" (-1)

	float		fFireRecoilMult;	// "FireRecoilMult"

    LTFLOAT      fProgDamage;			// "ProgDamage"
    LTFLOAT      fProgDamageDuration;	// "ProgDamageDuration"
    LTFLOAT      fProgDamageRadius;		// "ProgDamageRadius"
    LTFLOAT      fProgDamageLifetime;	// "ProgDamageLifetime"
	DamageType	eProgDamageType;		// "ProgDamageType" (-1)

	PROJECTILEFX*	pProjectileFX;	// "ProjectileFXName"
	IMPACTFX*		pImpactFX;		// "ImpactFXName"
	IMPACTFX*		pUWImpactFX;	// "UWImpactFXName"
	FIREFX*			pFireFX;		// "FireFXName"
	WEAPONANIS*		pAniOverrides;	// "WeaponAniOverride"
	TRACERFX*		pTracerFX;		// "TracerFXName"

private:
	int			nMaxAmount;			// "MaxAmount"
};

typedef CTList<AMMO*> AmmoList;


struct WEAPON
{
	WEAPON();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	void	Save(CButeMgr & buteMgr);

	// DIEHARD: no gadget flag, small icon, interface model, AI fire radius, "looks dangerous", "can be default/mapped", "hide when empty", ammo multiplier or fire delay.
	// PVSkin2, SwingSnd and the clip sizes for each difficulty are new.
	int		nId;

	int		nNameId;			// "NameId"
	int		nDescriptionId;		// "DescriptionId"
	int		nAniType;			// "AniType"

	char*	szName;				// "Name"
	char*	szIcon;				// "Icon"
	char*	szPhoto;			// "Photo"

    LTVector vPos;				// "Pos"
    LTVector vMuzzlePos;		// "MuzzlePos"

	char*	szPVModel;			// "PVModel"
	char*	szPVSkin;			// "PVSkin"
	char*	szPVSkin2;			// "PVSkin2"
	char*	szHHModel;			// "HHModel"
	char*	szHHSkin;			// "HHSkin"

    LTVector vHHScale;			// "HHModelScale"
    LTFLOAT  fHHBreachOffset;	// "HHBreachOffset"

	char*	szSilencedFireSound;	// "SilencedFireSnd"
	char*	szAltFireSound;			// "AltFireSnd"
	char*	szFireSound;			// "FireSnd"
	char*	szSwingSound;			// "SwingSnd"
	char*	szDryFireSound;			// "DryFireSnd"
	char*	szReloadSounds[WMGR_MAX_RELOAD_SNDS];	// "ReloadSnd%d"
	char*	szSelectSound;			// "SelectSnd"
	char*	szDeselectSound;		// "DeselectSnd"

	int		nFireSoundRadius;	// "FireSndRadius"

    LTBOOL  bEnvironmentMap;	// "EnvironmentMap"
    LTBOOL  bInfiniteAmmo;		// "InfiniteAmmo"

	int		nShotsPerClip;			// "ShotsPerClip"
	int		nEasyShotsPerClip;		// "EasyShotsPerClip"
	int		nMediumShotsPerClip;	// "MediumShotsPerClip"
	int		nHardShotsPerClip;		// "HardShotsPerClip"

	int		nNumAmmoTypes;
	int		aAmmoTypes[WMGR_MAX_AMMO_TYPES];	// "AmmoName%d"

	int		nDefaultAmmoType;	// (aAmmoTypes[0])

	int		nNumModTypes;
	int		aModTypes[WMGR_MAX_MOD_TYPES];		// "ModName%d"

	int		nNumPVFXTypes;
	int		aPVFXTypes[WMGR_MAX_PVFX_TYPES];	// "PVFXName%d"

	int		nMinPerturb;		// "MinPerturb"
	int		nMaxPerturb;		// "MaxPerturb"

	int		nRange;				// "Range"
    LTVector vRecoil;			// "Recoil"
	int		nVectorsPerRound;	// "VectorsPerRound"

	float	fAIMinBurstInterval;	// "AIMinBurstInterval"
	float	fAIMaxBurstInterval;	// "AIMaxBurstInterval"
	int		nAIMinBurstShots;		// "AIMinBurstShots"
	int		nAIMaxBurstShots;		// "AIMaxBurstShots"

	float	fFireRecoilPitch;	// "FireRecoilPitch"
	float	fFireRecoilDecay;	// "FireRecoilDecay"

	CMuzzleFX*	pPVMuzzleFX;	// "PVMuzzleFXName"
	CMuzzleFX*	pHHMuzzleFX;	// "HHMuzzleFXName"
};

typedef CTList<WEAPON*> WeaponList;


// DIEHARD: WeaponPath's constructor is NOLF's, with a one byte id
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


		// DIEHARD: the file only, on Die Hard's own CGameButeMgr.
		// Units still on NOLF's padded manager see NOLF's signature, which nothing there calls.
        LTBOOL      Init(const char* szAttributeFile=WEAPON_DEFAULT_FILE);
		void		Term();


		// DIEHARD: three arguments.
		// The second divides the min and max perturb by 3, and the third takes the perturb from the path's own fPerturbU/R.
		void		CalculateWeaponPath(WeaponPath & wp, LTBOOL bReducedPerturb, LTBOOL bUsePathPerturb);

//        LTBOOL      WriteFile(ILTCSBase *pInterface);
//        void        Reload(ILTCSBase *pInterface);

		int			GetNumWeapons()		const { return m_WeaponList.GetLength(); }
		int			GetNumAmmoTypes()	const { return m_AmmoList.GetLength();; }
		int			GetNumModTypes()	const { return m_ModList.GetLength();; }
		int			GetNumGearTypes()	const { return m_GearList.GetLength();; }
// The counts other units' views read as fields: the lists' lengths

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

#endif // __WEAPONMGR_DH_H__
