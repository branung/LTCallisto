// Die Hard's copy of NOLF's WeaponMgr.cpp on its own bute manager and weapon layouts, with changes marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : WeaponMgr.cpp
//
// PURPOSE : WeaponMgr implementation - Controls attributes of all weapons
//
// CREATED : 12/02/98
//
// (c) 1998-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhbute.h"	// DIEHARD: Die Hard's CButeMgr and CGameButeMgr (not stdafx.h)
#include "WeaponMgr_dh.h"

// DIEHARD: CommonUtilities.h's, which reaches every NOLF manager header
int GetRandom(int lo, int hi);
float GetRandom(float min, float max);

#define WMGR_WEAPONORDER_TAG			"WeaponOrder"
#define WMGR_WEAPONORDER_WEAPON			"Weapon"
#define WMGR_WEAPONORDER_FIRSTPLAYER	"FirstPlayerWeapon"
#define WMGR_WEAPONORDER_LASTPLAYER		"LastPlayerWeapon"

#define WMGR_WEAPON_TAG					"Weapon"

#define WMGR_WEAPON_NAME				"Name"
#define WMGR_WEAPON_NAMEID				"NameId"
#define WMGR_WEAPON_DESCRIPTIONID		"DescriptionId"
#define WMGR_WEAPON_ANITYPE				"AniType"
#define WMGR_WEAPON_ICON				"Icon"
#define WMGR_WEAPON_PHOTO				"Photo"
#define WMGR_WEAPON_POS					"Pos"
#define WMGR_WEAPON_MUZZLEPOS			"MuzzlePos"
#define WMGR_WEAPON_MINPERTURB			"MinPerturb"
#define WMGR_WEAPON_MAXPERTURB			"MaxPerturb"
#define WMGR_WEAPON_RANGE				"Range"
#define WMGR_WEAPON_RECOIL				"Recoil"
#define WMGR_WEAPON_VECTORSPERROUND		"VectorsPerRound"
#define WMGR_WEAPON_PVMODEL				"PVModel"
#define WMGR_WEAPON_PVSKIN				"PVSkin"
#define WMGR_WEAPON_PVSKIN2				"PVSkin2"
#define WMGR_WEAPON_PVMUZZLEFXNAME		"PVMuzzleFXName"
#define WMGR_WEAPON_HHMODEL				"HHModel"
#define WMGR_WEAPON_HHSKIN				"HHSkin"
#define WMGR_WEAPON_HHSCALE				"HHModelScale"
#define WMGR_WEAPON_HHBREACH			"HHBreachOffset"
#define WMGR_WEAPON_HHMUZZLEFXNAME		"HHMuzzleFXName"
#define WMGR_WEAPON_SILENCEDFIRESND		"SilencedFireSnd"
#define WMGR_WEAPON_ALTFIRESND			"AltFireSnd"
#define WMGR_WEAPON_FIRESND				"FireSnd"
#define WMGR_WEAPON_SWINGSND			"SwingSnd"
#define WMGR_WEAPON_DRYFIRESND			"DryFireSnd"
#define WMGR_WEAPON_RELOADSND			"ReloadSnd"
#define WMGR_WEAPON_SELECTSND			"SelectSnd"
#define WMGR_WEAPON_DESELECTSND			"DeselectSnd"
#define WMGR_WEAPON_FIRESNDRADIUS		"FireSndRadius"
#define WMGR_WEAPON_ENVMAP				"EnvironmentMap"
#define WMGR_WEAPON_INFINITEAMMO		"InfiniteAmmo"
#define WMGR_WEAPON_SHOTSPERCLIP		"ShotsPerClip"
#define WMGR_WEAPON_EASYSHOTSPERCLIP	"EasyShotsPerClip"
#define WMGR_WEAPON_MEDIUMSHOTSPERCLIP	"MediumShotsPerClip"
#define WMGR_WEAPON_HARDSHOTSPERCLIP	"HardShotsPerClip"
#define WMGR_WEAPON_AMMONAME			"AmmoName"
#define WMGR_WEAPON_MODNAME				"ModName"
#define WMGR_WEAPON_PVFXNAME			"PVFXName"
#define WMGR_WEAPON_AIMINBURSTSHOTS		"AIMinBurstShots"
#define WMGR_WEAPON_AIMAXBURSTSHOTS		"AIMaxBurstShots"
#define WMGR_WEAPON_AIMINBURSTINTERVAL	"AIMinBurstInterval"
#define WMGR_WEAPON_AIMAXBURSTINTERVAL	"AIMaxBurstInterval"
#define WMGR_WEAPON_FIRERECOILPITCH		"FireRecoilPitch"
#define WMGR_WEAPON_FIRERECOILDECAY		"FireRecoilDecay"

#define WMGR_AMMO_TAG				"Ammo"

#define WMGR_AMMO_NAME				"Name"
#define WMGR_AMMO_NAMEID			"NameId"
#define WMGR_AMMO_DESCID			"DescId"
#define WMGR_AMMO_TYPE				"Type"
#define WMGR_AMMO_ICON				"Icon"
#define WMGR_AMMO_SM_ICON			"SmallIcon"
#define WMGR_AMMO_MAXAMOUNT			"MaxAmount"
#define WMGR_AMMO_SPAWNEDAMOUNT		"SpawnedAmount"
#define WMGR_AMMO_AMOUNTPERSLOT		"AmountPerSlot"
#define WMGR_AMMO_INSTDAMAGE		"InstDamage"
#define WMGR_AMMO_INSTDAMAGETYPE	"InstDamageType"
#define WMGR_AMMO_AREADAMAGE		"AreaDamage"
#define WMGR_AMMO_AREADAMAGETYPE	"AreaDamageType"
#define WMGR_AMMO_AREADAMAGERADIUS	"AreaDamageRadius"
#define WMGR_AMMO_PROGDAMAGE		"ProgDamage"
#define WMGR_AMMO_PROGDAMAGETYPE	"ProgDamageType"
#define WMGR_AMMO_PROGDAMAGEDUR		"ProgDamageDuration"
#define WMGR_AMMO_PROGDAMAGERADIUS	"ProgDamageRadius"
#define WMGR_AMMO_PROGDAMAGELIFE	"ProgDamageLifetime"
#define WMGR_AMMO_FIRERECOILMULT	"FireRecoilMult"
#define WMGR_AMMO_IMPACTFX			"ImpactFXName"
#define WMGR_AMMO_UWIMPACTFX		"UWImpactFXName"
#define WMGR_AMMO_FIREFX			"FireFXName"
#define WMGR_AMMO_TRACERFX			"TracerFXName"
#define WMGR_AMMO_PROJECTILEFX		"ProjectileFXName"
#define WMGR_AMMO_ANIOVERRIDE		"WeaponAniOverride"

#define WMGR_MOD_TAG				"Mod"

#define WMGR_MOD_DESCRIPTIONID		"DescriptionId"
#define WMGR_MOD_NAME				"Name"
#define WMGR_MOD_SOCKET				"Socket"
#define WMGR_MOD_ICON				"Icon"
#define WMGR_MOD_TYPE				"Type"
#define WMGR_MOD_ATTACHMODEL		"AttachModel"
#define WMGR_MOD_ATTACHSKIN			"AttachSkin"
#define WMGR_MOD_ATTACHSCALE		"AttachScale"
#define WMGR_MOD_ZOOMLEVEL			"ZoomLevel"
#define WMGR_MOD_ZOOMINSND			"ZoomInSound"
#define WMGR_MOD_ZOOMOUTSND			"ZoomOutSound"
#define WMGR_MOD_INTEGRATED			"Integrated"
#define WMGR_MOD_NIGHTVISION		"NightVision"

#define WMGR_GEAR_TAG				"Gear"

#define WMGR_GEAR_NAME				"Name"
#define WMGR_GEAR_NAMEID			"NameId"
#define WMGR_GEAR_DESCRIPTIONID		"DescriptionId"
#define WMGR_GEAR_MODEL				"Model"
#define WMGR_GEAR_SKIN				"Skin"
#define WMGR_GEAR_ICON				"Icon"
#define WMGR_GEAR_PROTECTTYPE		"ProtectionType"
#define WMGR_GEAR_PROTECTION		"Protection"
#define WMGR_GEAR_ARMOR				"Armor"
#define WMGR_GEAR_STEALTH			"Stealth"
#define WMGR_GEAR_SELECTABLE		"Selectable"
#define WMGR_GEAR_EXCLUSIVE			"Exclusive"
#define WMGR_GEAR_TINT_COLOR		"TintColor"
#define WMGR_GEAR_TINT_TIME			"TintTime"

#define WMGR_WEAPONANI_TAG			"WeaponAnis"

#define WMGR_WEAPONANI_NAME			"Name"
#define WMGR_WEAPONANI_SELECT		"Select"
#define WMGR_WEAPONANI_DESELECT		"Deselect"
#define WMGR_WEAPONANI_RELOAD		"Reload"
#define WMGR_WEAPONANI_IDLE			"Idle"
#define WMGR_WEAPONANI_FIRE			"Fire"

// DIEHARD: no s_FileBuffer
static char s_aTagName[30];
static char s_aAttName[100];

CWeaponMgr* g_pWeaponMgr = LTNULL;

#ifndef _CLIENTBUILD

// Plugin statics

LTBOOL CWeaponMgrPlugin::sm_bInitted = LTFALSE;

CWeaponMgr CWeaponMgrPlugin::sm_ButeMgr;

#endif // _CLIENTBUILD


// ----------------------------------------------------------------------- //
//
//	DIEHARD: out of line here, not inline in the header, because other units call them
//
// ----------------------------------------------------------------------- //

int CWeaponMgr::GetCommandId(int nWeaponId)
{
	int nListLength = m_WeaponList.GetLength();

	if (!m_pWeaponOrder || nWeaponId < 0 || nWeaponId >= nListLength)
	{
		return WMGR_INVALID_ID;
	}

	for (int i=0; i < nListLength; i++)
	{
		if (m_pWeaponOrder[i] == nWeaponId)
		{
			return COMMAND_ID_WEAPON_BASE + i;
		}
	}

	return WMGR_INVALID_ID;
}

LTBOOL CWeaponMgr::IsValidWeapon(int nWeaponId)
{
    return (LTBOOL) (GetWeapon(nWeaponId) != LTNULL);
}

LTBOOL CWeaponMgr::IsValidAmmoType(int nAmmoId)
{
    return (LTBOOL) (GetAmmo(nAmmoId) != LTNULL);
}

LTBOOL CWeaponMgr::IsValidModType(int nModId)
{
    return (LTBOOL) (GetMod(nModId) != LTNULL);
}

LTBOOL CWeaponMgr::IsValidGearType(int nGearId)
{
    return (LTBOOL) (GetGear(nGearId) != LTNULL);
}

int CWeaponMgr::GetWeaponId(int nCommandId)
{
	int nId = nCommandId - COMMAND_ID_WEAPON_BASE;
	if (!m_pWeaponOrder || nId < 0 || nId >= m_WeaponList.GetLength())
	{
		return WMGR_INVALID_ID;
	}

	return m_pWeaponOrder[nId];
}

int CWeaponMgr::GetFirstWeaponCommandId()
{
	return COMMAND_ID_WEAPON_BASE + m_nFirstPlayerWeapon;
}

int CWeaponMgr::GetLastWeaponCommandId()
{
	return COMMAND_ID_WEAPON_BASE + m_nFirstPlayerWeapon + m_nLastPlayerWeapon;
}

LTBOOL CWeaponMgr::IsPlayerWeapon(int nWeaponId)
{
	int nCommandId = GetCommandId(nWeaponId);
	return (nCommandId >= GetFirstWeaponCommandId() && nCommandId <= GetLastWeaponCommandId());
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponMgr::CWeaponMgr()
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CWeaponMgr::CWeaponMgr()
{
    m_WeaponList.Init(LTTRUE);
    m_AmmoList.Init(LTTRUE);
    m_ModList.Init(LTTRUE);
    m_GearList.Init(LTTRUE);

    m_pWeaponOrder = LTNULL;
	m_nFirstPlayerWeapon = 0;
	m_nLastPlayerWeapon = 0;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponMgr::~CWeaponMgr()
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CWeaponMgr::~CWeaponMgr()
{
	Term();
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponMgr::Init()
//
//	PURPOSE:	Init mgr
//
// ----------------------------------------------------------------------- //

// DIEHARD: the file name only, g_pWeaponMgr set before the parse, and no CRC
LTBOOL CWeaponMgr::Init(const char* szAttributeFile)
{
    if (g_pWeaponMgr || !szAttributeFile) return LTFALSE;

	// Set up global pointer...

	g_pWeaponMgr = this;

    if (!Parse(szAttributeFile)) return LTFALSE;


	// Read in the properties for each mod type...

	int nNum = 0;
	sprintf(s_aTagName, "%s%d", WMGR_MOD_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		MOD* pMod = new MOD;

		if (pMod && pMod->Init(m_buteMgr, s_aTagName))
		{
			pMod->nId = nNum;
			m_ModList.AddTail(pMod);
		}
		else
		{
			delete pMod;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", WMGR_MOD_TAG, nNum);
	}


	// Read in the properties for each gear type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", WMGR_GEAR_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		GEAR* pGear = new GEAR;

		if (pGear && pGear->Init(m_buteMgr, s_aTagName))
		{
			pGear->nId = nNum;
			m_GearList.AddTail(pGear);
		}
		else
		{
			delete pGear;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", WMGR_GEAR_TAG, nNum);
	}


	// Read in the properties for each weapon anis type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", WMGR_WEAPONANI_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		WEAPONANIS* pWeaponAni = new WEAPONANIS;

		if (pWeaponAni && pWeaponAni->Init(m_buteMgr, s_aTagName))
		{
			pWeaponAni->nId = nNum;
			m_WeaponAnisList.AddTail(pWeaponAni);
		}
		else
		{
			delete pWeaponAni;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", WMGR_WEAPONANI_TAG, nNum);
	}


	// Read in the properties for each ammo type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", WMGR_AMMO_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		AMMO* pAmmo = new AMMO;

		if (pAmmo && pAmmo->Init(m_buteMgr, s_aTagName))
		{
			pAmmo->nId = nNum;
			m_AmmoList.AddTail(pAmmo);
		}
		else
		{
			delete pAmmo;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", WMGR_AMMO_TAG, nNum);
	}


	// Read in the properties for each weapon...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", WMGR_WEAPON_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		WEAPON* pWeapon = new WEAPON;

		if (pWeapon && pWeapon->Init(m_buteMgr, s_aTagName))
		{
			pWeapon->nId = nNum;
			m_WeaponList.AddTail(pWeapon);
		}
		else
		{
			delete pWeapon;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", WMGR_WEAPON_TAG, nNum);
	}


	// Read in the order of the weapons...

	if (m_pWeaponOrder)
	{
		delete [] m_pWeaponOrder;
	}

	m_pWeaponOrder = new int[m_WeaponList.GetLength()];
    if (!m_pWeaponOrder) return LTFALSE;

	nNum = 0;
	sprintf(s_aAttName, "%s%d", WMGR_WEAPONORDER_WEAPON, nNum);

	// DIEHARD: the name is copied into a local buffer
	char szWeaponName[100];

	while (m_buteMgr.Exist(WMGR_WEAPONORDER_TAG, s_aAttName) && nNum < m_WeaponList.GetLength())
	{
		strcpy(szWeaponName, m_buteMgr.GetString(WMGR_WEAPONORDER_TAG, s_aAttName));

		if (!strlen(szWeaponName))
		{
            return LTFALSE;
		}

		WEAPON* pWeapon = GetWeapon(szWeaponName);
		if (!pWeapon)
		{
            return LTFALSE;
		}

		m_pWeaponOrder[nNum] = pWeapon->nId;

		nNum++;
		sprintf(s_aAttName, "%s%d", WMGR_WEAPONORDER_WEAPON, nNum);
	}

	m_nFirstPlayerWeapon = m_buteMgr.GetInt(WMGR_WEAPONORDER_TAG, WMGR_WEAPONORDER_FIRSTPLAYER);
	m_nLastPlayerWeapon  = m_buteMgr.GetInt(WMGR_WEAPONORDER_TAG, WMGR_WEAPONORDER_LASTPLAYER);

	// Free up the bute mgr's memory...

	m_buteMgr.Term();


    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponMgr::Term()
//
//	PURPOSE:	Clean up.
//
// ----------------------------------------------------------------------- //

void CWeaponMgr::Term()
{
    g_pWeaponMgr = LTNULL;

	m_WeaponList.Clear();
	m_AmmoList.Clear();
	m_ModList.Clear();
	m_GearList.Clear();
	m_WeaponAnisList.Clear();

	if (m_pWeaponOrder)
	{
		delete [] m_pWeaponOrder;
        m_pWeaponOrder = LTNULL;
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponMgr::CalculateWeaponPath()
//
//	PURPOSE:	Utility function used to calculate a path based on the
//				perturb of the weapon
//
// ----------------------------------------------------------------------- //

// DIEHARD: two more arguments. bUsePathPerturb takes the perturb from the path itself,
// and bReducedPerturb divides the weapon's by three. The perturb is clamped to the maximum.
void CWeaponMgr::CalculateWeaponPath(WeaponPath & wp, LTBOOL bReducedPerturb, LTBOOL bUsePathPerturb)
{
	WEAPON* pWeapon = GetWeapon(wp.nWeaponId);
	if (!pWeapon) return;

	// Make sure the path has been normalized...

	wp.vPath.Norm();

	if (bUsePathPerturb)
	{
        LTFLOAT fRPerturb = GetRandom(-wp.fPerturbR, wp.fPerturbR) * 0.001f;
        LTFLOAT fUPerturb = GetRandom(-wp.fPerturbU, wp.fPerturbU) * 0.001f;

		wp.vPath += (wp.vR * fRPerturb);
		wp.vPath += (wp.vU * fUPerturb);

		wp.vPath.Norm();
		return;
	}

	int nMinPerturb = pWeapon->nMinPerturb;
	int nMaxPerturb = pWeapon->nMaxPerturb;

	if (bReducedPerturb)
	{
		nMinPerturb /= 3;
		nMaxPerturb /= 3;
	}

	if ((nMinPerturb <= nMaxPerturb) && nMaxPerturb > 0)
	{
		float fPerturbRange = float(nMaxPerturb - nMinPerturb);

		int nPerturb = nMinPerturb + (int) (fPerturbRange * wp.fPerturbR);
		if (nPerturb > nMaxPerturb) nPerturb = nMaxPerturb;
        LTFLOAT fRPerturb = ((LTFLOAT)GetRandom(-nPerturb, nPerturb)) * 0.001f;

		nPerturb = nMinPerturb + (int) (fPerturbRange * wp.fPerturbU);
		if (nPerturb > nMaxPerturb) nPerturb = nMaxPerturb;
        LTFLOAT fUPerturb = ((LTFLOAT)GetRandom(-nPerturb, nPerturb)) * 0.001f;

		wp.vPath += (wp.vR * fRPerturb);
		wp.vPath += (wp.vU * fUPerturb);
	}

	wp.vPath.Norm();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponMgr::GetWeapon
//
//	PURPOSE:	Get the specified weapon struct
//
// ----------------------------------------------------------------------- //

WEAPON* CWeaponMgr::GetWeapon(int nWeaponId)
{
    WEAPON** pCur  = LTNULL;

	pCur = m_WeaponList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nWeaponId)
		{
			return *pCur;
		}

		pCur = m_WeaponList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

WEAPON* CWeaponMgr::GetWeapon(char* pWeaponName)
{
    if (!pWeaponName) return LTNULL;

    WEAPON** pCur  = LTNULL;

	pCur = m_WeaponList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pWeaponName) == 0))
		{
			return *pCur;
		}

		pCur = m_WeaponList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

AMMO* CWeaponMgr::GetAmmo(int nAmmoId)
{
    AMMO** pCur  = LTNULL;

	pCur = m_AmmoList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nAmmoId)
		{
			return *pCur;
		}

		pCur = m_AmmoList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

AMMO* CWeaponMgr::GetAmmo(char* pAmmoName)
{
    if (!pAmmoName) return LTNULL;

    AMMO** pCur  = LTNULL;

	pCur = m_AmmoList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pAmmoName) == 0))
		{
			return *pCur;
		}

		pCur = m_AmmoList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

MOD* CWeaponMgr::GetMod(int nModId)
{
    MOD** pCur  = LTNULL;

	pCur = m_ModList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nModId)
		{
			return *pCur;
		}

		pCur = m_ModList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

MOD* CWeaponMgr::GetMod(char* pModName)
{
    if (!pModName) return LTNULL;

    MOD** pCur  = LTNULL;

	pCur = m_ModList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pModName) == 0))
		{
			return *pCur;
		}

		pCur = m_ModList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

GEAR* CWeaponMgr::GetGear(int nGearId)
{
    GEAR** pCur  = LTNULL;

	pCur = m_GearList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nGearId)
		{
			return *pCur;
		}

		pCur = m_GearList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

GEAR* CWeaponMgr::GetGear(char* pGearName)
{
    if (!pGearName) return LTNULL;

    GEAR** pCur  = LTNULL;

	pCur = m_GearList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pGearName) == 0))
		{
			return *pCur;
		}

		pCur = m_GearList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

WEAPONANIS* CWeaponMgr::GetWeaponAnis(char* pAnisName)
{
    if (!pAnisName) return LTNULL;

    WEAPONANIS** pCur  = LTNULL;

	pCur = m_WeaponAnisList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pAnisName) == 0))
		{
			return *pCur;
		}

		pCur = m_WeaponAnisList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

/////////////////////////////////////////////////////////////////////////////
//
//	W E A P O N  Related functions...
//
/////////////////////////////////////////////////////////////////////////////

// DIEHARD: text fields are the bute manager's pooled strings, and the clip sizes per difficulty are left unset
WEAPON::WEAPON()
{
	nId				= WMGR_INVALID_ID;

	nNameId			= 0;
	nDescriptionId	= 0;
	nAniType		= 0;

	szName			= LTNULL;
	szIcon			= LTNULL;
	szPhoto			= LTNULL;

	vPos.Init();
	vMuzzlePos.Init();

	szPVModel		= LTNULL;
	szPVSkin		= LTNULL;
	szPVSkin2		= LTNULL;
	szHHModel		= LTNULL;
	szHHSkin		= LTNULL;

	vHHScale.Init();
	fHHBreachOffset	= 0.0f;

	szSilencedFireSound	= LTNULL;
	szAltFireSound		= LTNULL;
	szFireSound			= LTNULL;
	szSwingSound		= LTNULL;
	szDryFireSound		= LTNULL;

    int i;
    for (i=0; i < WMGR_MAX_RELOAD_SNDS; i++)
	{
		szReloadSounds[i] = LTNULL;
	}

	szSelectSound	= LTNULL;
	szDeselectSound	= LTNULL;

	nFireSoundRadius	= 0;

    bEnvironmentMap     = LTFALSE;
    bInfiniteAmmo       = LTFALSE;

	nShotsPerClip		= 0;

	nNumAmmoTypes		= 0;
	for (i=0; i < WMGR_MAX_AMMO_TYPES; i++)
	{
		aAmmoTypes[i] = WMGR_INVALID_ID;
	}

	nDefaultAmmoType	= 0;

	nNumModTypes		= 0;
	for (i=0; i < WMGR_MAX_MOD_TYPES; i++)
	{
		aModTypes[i] = WMGR_INVALID_ID;
	}

	nNumPVFXTypes		= 0;
	for (i=0; i < WMGR_MAX_PVFX_TYPES; i++)
	{
		aPVFXTypes[i] = WMGR_INVALID_ID;
	}

	vRecoil.Init();

	nMinPerturb			= 0;
	nMaxPerturb			= 0;

	nRange				= 0;
	nVectorsPerRound	= 0;

	nAIMinBurstShots	= 0;
	nAIMaxBurstShots	= 0;
	fAIMinBurstInterval	= 1.0f;
	fAIMaxBurstInterval	= 1.0f;

	fFireRecoilPitch	= 0.0f;
	fFireRecoilDecay	= 0.0f;

    pPVMuzzleFX         = LTNULL;
    pHHMuzzleFX         = LTNULL;
}

// DIEHARD: strings stored as GetString returns them. PVSkin2, SwingSnd and the clip sizes per difficulty are new.
// The perturb and AI values are read under s_aTagName as in NOLF.
LTBOOL WEAPON::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	nNameId					= buteMgr.GetInt(aTagName, WMGR_WEAPON_NAMEID);
	nDescriptionId			= buteMgr.GetInt(aTagName, WMGR_WEAPON_DESCRIPTIONID);
	nAniType				= buteMgr.GetInt(aTagName, WMGR_WEAPON_ANITYPE);

	vPos					= buteMgr.GetVector(aTagName, WMGR_WEAPON_POS);
	vMuzzlePos				= buteMgr.GetVector(aTagName, WMGR_WEAPON_MUZZLEPOS);
	vHHScale				= buteMgr.GetVector(aTagName, WMGR_WEAPON_HHSCALE);
	vRecoil					= buteMgr.GetVector(aTagName, WMGR_WEAPON_RECOIL);

	szName					= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_NAME);
	szIcon					= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_ICON);
	szPhoto					= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_PHOTO);
	szPVModel				= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_PVMODEL);
	szPVSkin				= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_PVSKIN);
	szPVSkin2				= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_PVSKIN2);
	szHHModel				= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_HHMODEL);
	szHHSkin				= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_HHSKIN);
	szAltFireSound			= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_ALTFIRESND);
	szSilencedFireSound		= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_SILENCEDFIRESND);
	szFireSound				= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_FIRESND);
	szDryFireSound			= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_DRYFIRESND);
	szSwingSound			= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_SWINGSND);

	for (int i=0; i < WMGR_MAX_RELOAD_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", WMGR_WEAPON_RELOADSND, i+1);

		szReloadSounds[i] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	szSelectSound			= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_SELECTSND);
	szDeselectSound			= (char*)buteMgr.GetString(aTagName, WMGR_WEAPON_DESELECTSND);

    fHHBreachOffset     = buteMgr.GetFloat(aTagName, WMGR_WEAPON_HHBREACH);

	nFireSoundRadius	= buteMgr.GetInt(aTagName, WMGR_WEAPON_FIRESNDRADIUS);
    bEnvironmentMap     = (LTBOOL) buteMgr.GetInt(aTagName, WMGR_WEAPON_ENVMAP);
    bInfiniteAmmo       = (LTBOOL) buteMgr.GetInt(aTagName, WMGR_WEAPON_INFINITEAMMO);

    nShotsPerClip       = buteMgr.GetInt(aTagName, WMGR_WEAPON_SHOTSPERCLIP);
    nEasyShotsPerClip   = buteMgr.GetInt(aTagName, WMGR_WEAPON_EASYSHOTSPERCLIP);
    nMediumShotsPerClip = buteMgr.GetInt(aTagName, WMGR_WEAPON_MEDIUMSHOTSPERCLIP);
    nHardShotsPerClip   = buteMgr.GetInt(aTagName, WMGR_WEAPON_HARDSHOTSPERCLIP);

	// Build our ammo types id array...

	const char* pStr;

	nNumAmmoTypes = 0;
	sprintf(s_aAttName, "%s%d", WMGR_WEAPON_AMMONAME, nNumAmmoTypes);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumAmmoTypes < WMGR_MAX_AMMO_TYPES)
	{
		pStr = buteMgr.GetString(aTagName, s_aAttName);
		if (pStr && strlen(pStr))
		{
			AMMO* pAmmo = g_pWeaponMgr->GetAmmo((char*)pStr);
			if (pAmmo)
			{
				aAmmoTypes[nNumAmmoTypes] = pAmmo->nId;
			}
		}

		nNumAmmoTypes++;
		sprintf(s_aAttName, "%s%d", WMGR_WEAPON_AMMONAME, nNumAmmoTypes);
	}

	nDefaultAmmoType = aAmmoTypes[0];


	// Build our mod types id array...

	nNumModTypes = 0;
	sprintf(s_aAttName, "%s%d", WMGR_WEAPON_MODNAME, nNumModTypes);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumModTypes < WMGR_MAX_MOD_TYPES)
	{
		pStr = buteMgr.GetString(aTagName, s_aAttName);
		if (pStr && strlen(pStr))
		{
			MOD* pMOD = g_pWeaponMgr->GetMod((char*)pStr);
			if (pMOD)
			{
				aModTypes[nNumModTypes] = pMOD->nId;
			}
		}

		nNumModTypes++;
		sprintf(s_aAttName, "%s%d", WMGR_WEAPON_MODNAME, nNumModTypes);
	}


	// Build our pv fx id array...

	nNumPVFXTypes = 0;
	sprintf(s_aAttName, "%s%d", WMGR_WEAPON_PVFXNAME, nNumPVFXTypes);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumPVFXTypes < WMGR_MAX_PVFX_TYPES)
	{
		pStr = buteMgr.GetString(aTagName, s_aAttName);
		if (pStr && strlen(pStr))
		{
			PVFX* pPVFX = g_pFXButeMgr->GetPVFX((char*)pStr);
			if (pPVFX)
			{
				aPVFXTypes[nNumPVFXTypes] = pPVFX->nId;
			}
		}

		nNumPVFXTypes++;
		sprintf(s_aAttName, "%s%d", WMGR_WEAPON_PVFXNAME, nNumPVFXTypes);
	}


	nMinPerturb			= buteMgr.GetInt(s_aTagName, WMGR_WEAPON_MINPERTURB);
	nMaxPerturb			= buteMgr.GetInt(s_aTagName, WMGR_WEAPON_MAXPERTURB);
	nRange				= buteMgr.GetInt(s_aTagName, WMGR_WEAPON_RANGE);
	nVectorsPerRound	= buteMgr.GetInt(s_aTagName, WMGR_WEAPON_VECTORSPERROUND);

	nAIMinBurstShots	= buteMgr.GetInt(s_aTagName, WMGR_WEAPON_AIMINBURSTSHOTS);
	nAIMaxBurstShots	= buteMgr.GetInt(s_aTagName, WMGR_WEAPON_AIMAXBURSTSHOTS);
    fAIMinBurstInterval = buteMgr.GetFloat(s_aTagName, WMGR_WEAPON_AIMINBURSTINTERVAL);
    fAIMaxBurstInterval = buteMgr.GetFloat(s_aTagName, WMGR_WEAPON_AIMAXBURSTINTERVAL);

    fFireRecoilPitch    = buteMgr.GetFloat(s_aTagName, WMGR_WEAPON_FIRERECOILPITCH);
    fFireRecoilDecay    = buteMgr.GetFloat(s_aTagName, WMGR_WEAPON_FIRERECOILDECAY);

	pStr = buteMgr.GetString(aTagName, WMGR_WEAPON_HHMUZZLEFXNAME);
	if (pStr && strlen(pStr))
	{
		pHHMuzzleFX = g_pFXButeMgr->GetMuzzleFX((char*)pStr);
	}

	pStr = buteMgr.GetString(aTagName, WMGR_WEAPON_PVMUZZLEFXNAME);
	if (pStr && strlen(pStr))
	{
		pPVMuzzleFX = g_pFXButeMgr->GetMuzzleFX((char*)pStr);
	}

    return LTTRUE;
}

// DIEHARD: tests the string pointers, not their first characters, and caches PVSkin2 and SwingSnd
void WEAPON::Cache(CWeaponMgr* pWeaponMgr)
{
#ifndef _CLIENTBUILD

	if (!pWeaponMgr) return;

	if (szPVModel)
	{
        g_pLTServer->CacheFile(FT_MODEL, szPVModel);
	}

	if (szPVSkin)
	{
        g_pLTServer->CacheFile(FT_TEXTURE, szPVSkin);
	}

	if (szPVSkin2)
	{
        g_pLTServer->CacheFile(FT_TEXTURE, szPVSkin2);
	}

	if (szHHModel)
	{
        g_pLTServer->CacheFile(FT_MODEL, szHHModel);
	}

	if (szHHSkin)
	{
        g_pLTServer->CacheFile(FT_TEXTURE, szHHSkin);
	}

	// Cache sounds...

	if (szFireSound)
	{
        g_pLTServer->CacheFile(FT_SOUND, szFireSound);
	}

	if (szSwingSound)
	{
        g_pLTServer->CacheFile(FT_SOUND, szSwingSound);
	}

	if (szDryFireSound)
	{
        g_pLTServer->CacheFile(FT_SOUND, szDryFireSound);
	}

    int i;
    for (i=0; i < WMGR_MAX_RELOAD_SNDS; i++)
	{
		if (szReloadSounds[i])
		{
            g_pLTServer->CacheFile(FT_SOUND, szReloadSounds[i]);
		}
	}

	if (szSelectSound)
	{
        g_pLTServer->CacheFile(FT_SOUND, szSelectSound);
	}

	if (szDeselectSound)
	{
        g_pLTServer->CacheFile(FT_SOUND, szDeselectSound);
	}

	// Load all the ammo related resources...

	for (i=0; i < nNumAmmoTypes; i++)
	{
		AMMO* pAmmo = pWeaponMgr->GetAmmo(aAmmoTypes[i]);
		if (pAmmo)
		{
			pAmmo->Cache(pWeaponMgr);
		}
	}

	// Load all the mod related resources...

	for (i=0; i < nNumModTypes; i++)
	{
		MOD* pMod = pWeaponMgr->GetMod(aModTypes[i]);
		if (pMod)
		{
			pMod->Cache(pWeaponMgr);
		}
	}

	// Load all the pv fx related resources...

	for (i=0; i < nNumPVFXTypes; i++)
	{
		PVFX* pPVFX = g_pFXButeMgr->GetPVFX(aPVFXTypes[i]);
		if (pPVFX)
		{
			pPVFX->Cache(g_pFXButeMgr);
		}
	}

	// Load the player-view muzzle fx...

	if (pPVMuzzleFX)
	{
		pPVMuzzleFX->Cache(g_pFXButeMgr);
	}

	// Load the hand-held muzzle fx...

	if (pHHMuzzleFX)
	{
		pHHMuzzleFX->Cache(g_pFXButeMgr);
	}

#endif
}


/////////////////////////////////////////////////////////////////////////////
//
//	W E A P O N  A N I S  Related functions...
//
/////////////////////////////////////////////////////////////////////////////

// DIEHARD: NOLF's array clears are kept on pointer fields, so each writes through a pointer nothing has set yet
WEAPONANIS::WEAPONANIS()
{
	nId	= WMGR_INVALID_ID;

	szName[0]			= '\0';
	szSelectAni[0]		= '\0';
	szDeselectAni[0]	= '\0';
	szReloadAni[0]		= '\0';

	nNumIdleAnis = 0;

    int i;
    for (i=0; i < WMGR_MAX_WEAPONANI_IDLE; i++)
	{
		szIdleAnis[i][0] = '\0';
	}

	nNumFireAnis = 0;

	for (i=0; i < WMGR_MAX_WEAPONANI_FIRE; i++)
	{
		szFireAnis[i][0] = '\0';
	}
}

LTBOOL WEAPONANIS::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	szName			= (char*)buteMgr.GetString(aTagName, WMGR_WEAPONANI_NAME);
	szSelectAni		= (char*)buteMgr.GetString(aTagName, WMGR_WEAPONANI_SELECT);
	szDeselectAni	= (char*)buteMgr.GetString(aTagName, WMGR_WEAPONANI_DESELECT);
	szReloadAni		= (char*)buteMgr.GetString(aTagName, WMGR_WEAPONANI_RELOAD);

	nNumIdleAnis = 0;
	sprintf(s_aAttName, "%s%d", WMGR_WEAPONANI_IDLE, nNumIdleAnis);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumIdleAnis < WMGR_MAX_WEAPONANI_IDLE)
	{
		szIdleAnis[nNumIdleAnis] = (char*)buteMgr.GetString(aTagName, s_aAttName);

		nNumIdleAnis++;
		sprintf(s_aAttName, "%s%d", WMGR_WEAPONANI_IDLE, nNumIdleAnis);
	}

	nNumFireAnis = 0;
	sprintf(s_aAttName, "%s%d", WMGR_WEAPONANI_FIRE, nNumFireAnis);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumFireAnis < WMGR_MAX_WEAPONANI_FIRE)
	{
		szFireAnis[nNumFireAnis] = (char*)buteMgr.GetString(aTagName, s_aAttName);

		nNumFireAnis++;
		sprintf(s_aAttName, "%s%d", WMGR_WEAPONANI_FIRE, nNumFireAnis);
	}

    return LTTRUE;
}


/////////////////////////////////////////////////////////////////////////////
//
//	A M M O  Related functions...
//
/////////////////////////////////////////////////////////////////////////////

// DIEHARD: no priority or selection amount, and nAmountPerSlot is new
AMMO::AMMO()
{
	nId				= WMGR_INVALID_ID;

	nNameId			= 0;
	nDescId			= 0;
	eType			= UNKNOWN_AMMO_TYPE;

	szIcon			= LTNULL;
	szSmallIcon		= LTNULL;
	szName			= LTNULL;

	nMaxAmount		= 0;
	nSpawnedAmount	= 0;
	nAmountPerSlot	= 0;

	nInstDamage		= 0;
	eInstDamageType	= DT_INVALID;

	nAreaDamage		= 0;
	nAreaDamageRadius = 0;
	eAreaDamageType	= DT_INVALID;

	fFireRecoilMult	= 1.0f;

	fProgDamage			= 0.0f;
	fProgDamageDuration	= 0.0f;
	fProgDamageRadius	= 0.0f;
	fProgDamageLifetime	= 0.0f;
	eProgDamageType		= DT_INVALID;

	pProjectileFX	= LTNULL;
	pImpactFX		= LTNULL;
	pUWImpactFX		= LTNULL;
	pFireFX			= LTNULL;
	pAniOverrides	= LTNULL;
	pTracerFX		= LTNULL;
}

LTBOOL AMMO::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	nNameId				= buteMgr.GetInt(aTagName, WMGR_AMMO_NAMEID);
	nDescId				= buteMgr.GetInt(aTagName, WMGR_AMMO_DESCID);
	eType				= (AmmoType) buteMgr.GetInt(aTagName, WMGR_AMMO_TYPE);
	nMaxAmount			= buteMgr.GetInt(aTagName, WMGR_AMMO_MAXAMOUNT);
	nSpawnedAmount		= buteMgr.GetInt(aTagName, WMGR_AMMO_SPAWNEDAMOUNT);
	nAmountPerSlot		= buteMgr.GetInt(aTagName, WMGR_AMMO_AMOUNTPERSLOT);
	nInstDamage			= buteMgr.GetInt(aTagName, WMGR_AMMO_INSTDAMAGE);
	eInstDamageType		= (DamageType) buteMgr.GetInt(aTagName, WMGR_AMMO_INSTDAMAGETYPE);
	nAreaDamage			= buteMgr.GetInt(aTagName, WMGR_AMMO_AREADAMAGE);
	eAreaDamageType		= (DamageType) buteMgr.GetInt(aTagName, WMGR_AMMO_AREADAMAGETYPE);
	nAreaDamageRadius	= buteMgr.GetInt(aTagName, WMGR_AMMO_AREADAMAGERADIUS);
	fFireRecoilMult		= buteMgr.GetFloat(aTagName, WMGR_AMMO_FIRERECOILMULT);
	fProgDamage			= buteMgr.GetFloat(aTagName, WMGR_AMMO_PROGDAMAGE);
	eProgDamageType		= (DamageType) buteMgr.GetInt(aTagName, WMGR_AMMO_PROGDAMAGETYPE);
	fProgDamageDuration	= buteMgr.GetFloat(aTagName, WMGR_AMMO_PROGDAMAGEDUR);
	fProgDamageRadius	= buteMgr.GetFloat(aTagName, WMGR_AMMO_PROGDAMAGERADIUS);
	fProgDamageLifetime	= buteMgr.GetFloat(aTagName, WMGR_AMMO_PROGDAMAGELIFE);

	szName				= (char*)buteMgr.GetString(aTagName, WMGR_AMMO_NAME);
	szIcon				= (char*)buteMgr.GetString(aTagName, WMGR_AMMO_ICON);
	szSmallIcon			= (char*)buteMgr.GetString(aTagName, WMGR_AMMO_SM_ICON);

	const char* pStr;

	if (buteMgr.Exist(aTagName, WMGR_AMMO_IMPACTFX))
	{
		pStr = buteMgr.GetString(aTagName, WMGR_AMMO_IMPACTFX);
		if (pStr && strlen(pStr))
		{
			pImpactFX = g_pFXButeMgr->GetImpactFX((char*)pStr);
		}
	}

	if (buteMgr.Exist(aTagName, WMGR_AMMO_UWIMPACTFX))
	{
		pStr = buteMgr.GetString(aTagName, WMGR_AMMO_UWIMPACTFX);
		if (pStr && strlen(pStr))
		{
			pUWImpactFX = g_pFXButeMgr->GetImpactFX((char*)pStr);
		}
	}

	if (buteMgr.Exist(aTagName, WMGR_AMMO_PROJECTILEFX))
	{
		pStr = buteMgr.GetString(aTagName, WMGR_AMMO_PROJECTILEFX);
		if (pStr && strlen(pStr))
		{
			pProjectileFX = g_pFXButeMgr->GetProjectileFX((char*)pStr);
		}
	}

	if (buteMgr.Exist(aTagName, WMGR_AMMO_FIREFX))
	{
		pStr = buteMgr.GetString(aTagName, WMGR_AMMO_FIREFX);
		if (pStr && strlen(pStr))
		{
			pFireFX = g_pFXButeMgr->GetFireFX((char*)pStr);
		}
	}

	if (buteMgr.Exist(aTagName, WMGR_AMMO_ANIOVERRIDE))
	{
		pStr = buteMgr.GetString(aTagName, WMGR_AMMO_ANIOVERRIDE);
		if (pStr && strlen(pStr))
		{
			pAniOverrides = g_pWeaponMgr->GetWeaponAnis((char*)pStr);
		}
	}

	if (buteMgr.Exist(aTagName, WMGR_AMMO_TRACERFX))
	{
		pStr = buteMgr.GetString(aTagName, WMGR_AMMO_TRACERFX);
		if (pStr && strlen(pStr))
		{
			pTracerFX = g_pFXButeMgr->GetTracerFX((char*)pStr);
		}
	}

    return LTTRUE;
}

void AMMO::Cache(CWeaponMgr* pWeaponMgr)
{
	if (!pWeaponMgr) return;

	if (pImpactFX)
	{
		pImpactFX->Cache(g_pFXButeMgr);
	}

	if (pUWImpactFX)
	{
		pUWImpactFX->Cache(g_pFXButeMgr);
	}

	if (pProjectileFX)
	{
		pProjectileFX->Cache(g_pFXButeMgr);
	}

	if (pFireFX)
	{
		pFireFX->Cache(g_pFXButeMgr);
	}
}

// DIEHARD: no rank multiplier
int AMMO::GetMaxAmount(HOBJECT hCharacter)
{
	return nMaxAmount;
}


/////////////////////////////////////////////////////////////////////////////
//
//	M O D  Related functions...
//
/////////////////////////////////////////////////////////////////////////////

MOD::MOD()
{
	nId				= WMGR_INVALID_ID;

	eType			= UNKNOWN_MOD_TYPE;

	szSocket[0]		= '\0';
	szName[0]		= '\0';
	szIcon[0]		= '\0';
	szZoomInSound[0]	= '\0';
	szZoomOutSound[0]	= '\0';
	szAttachModel[0]	= '\0';
	szAttachSkin[0]		= '\0';

	vAttachScale.Init(1.0f, 1.0f, 1.0f);

	nDescriptionId	= 0;
	nZoomLevel		= 0;

    bNightVision    = LTFALSE;
    bIntegrated     = LTFALSE;
}

LTBOOL MOD::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	nDescriptionId		= buteMgr.GetInt(aTagName, WMGR_MOD_DESCRIPTIONID);
	eType				= (ModType) buteMgr.GetInt(aTagName, WMGR_MOD_TYPE);
	nZoomLevel			= buteMgr.GetInt(aTagName, WMGR_MOD_ZOOMLEVEL);
    bNightVision        = (LTBOOL) buteMgr.GetInt(aTagName, WMGR_MOD_NIGHTVISION);
    bIntegrated         = (LTBOOL) buteMgr.GetInt(aTagName, WMGR_MOD_INTEGRATED);

	szName				= (char*)buteMgr.GetString(aTagName, WMGR_MOD_NAME);
	szSocket			= (char*)buteMgr.GetString(aTagName, WMGR_MOD_SOCKET);
	szIcon				= (char*)buteMgr.GetString(aTagName, WMGR_MOD_ICON);
	szAttachModel		= (char*)buteMgr.GetString(aTagName, WMGR_MOD_ATTACHMODEL);
	szAttachSkin		= (char*)buteMgr.GetString(aTagName, WMGR_MOD_ATTACHSKIN);
	szZoomInSound		= (char*)buteMgr.GetString(aTagName, WMGR_MOD_ZOOMINSND);
	szZoomOutSound		= (char*)buteMgr.GetString(aTagName, WMGR_MOD_ZOOMOUTSND);

	vAttachScale		= buteMgr.GetVector(aTagName, WMGR_MOD_ATTACHSCALE);

    return LTTRUE;
}

void MOD::Cache(CWeaponMgr* pWeaponMgr)
{
#ifndef _CLIENTBUILD

	if (!pWeaponMgr) return;

	if (szZoomInSound[0])
	{
        g_pLTServer->CacheFile(FT_SOUND, szZoomInSound);
	}

	if (szZoomOutSound[0])
	{
        g_pLTServer->CacheFile(FT_SOUND, szZoomOutSound);
	}

	if (szAttachModel[0])
	{
        g_pLTServer->CacheFile(FT_MODEL, szAttachModel);
	}

	if (szAttachSkin[0])
	{
        g_pLTServer->CacheFile(FT_TEXTURE, szAttachSkin);
	}

#endif
}


/////////////////////////////////////////////////////////////////////////////
//
//	G E A R  Related functions...
//
/////////////////////////////////////////////////////////////////////////////

GEAR::GEAR()
{
	nId				= WMGR_INVALID_ID;

	nNameId			= 0;
	nDescriptionId	= 0;

	szName[0]		= '\0';
	szIcon[0]		= '\0';
	szModel[0]		= '\0';
	szSkin[0]		= '\0';

	eProtectionType	= DT_INVALID;
	fProtection		= 0.0f;
	fArmor			= 0.0f;
	fStealth		= 0.0f;
	bSelectable		= LTFALSE;
	bExclusive		= LTFALSE;

	fScreenTintTime = 0.0f;
	vScreenTintColor.Init();
}

LTBOOL GEAR::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	nNameId				= buteMgr.GetInt(aTagName, WMGR_GEAR_NAMEID);
	nDescriptionId		= buteMgr.GetInt(aTagName, WMGR_GEAR_DESCRIPTIONID);
	eProtectionType		= (DamageType) buteMgr.GetInt(aTagName, WMGR_GEAR_PROTECTTYPE);
	bSelectable			= (LTBOOL) buteMgr.GetInt(aTagName, WMGR_GEAR_SELECTABLE);
	bExclusive			= (LTBOOL) buteMgr.GetInt(aTagName, WMGR_GEAR_EXCLUSIVE);
	fProtection			= buteMgr.GetFloat(aTagName, WMGR_GEAR_PROTECTION);
	fArmor				= buteMgr.GetFloat(aTagName, WMGR_GEAR_ARMOR);
	fStealth			= buteMgr.GetFloat(aTagName, WMGR_GEAR_STEALTH);
	fScreenTintTime		= buteMgr.GetFloat(aTagName, WMGR_GEAR_TINT_TIME);

	fProtection = fProtection < 0.0f ? 0.0f : (fProtection > 1.0f ? 1.0f : fProtection);
	fStealth = fStealth < 0.0f ? 0.0f : (fStealth > 1.0f ? 1.0f : fStealth);

	vScreenTintColor	= buteMgr.GetVector(aTagName, WMGR_GEAR_TINT_COLOR);

	szName				= (char*)buteMgr.GetString(aTagName, WMGR_GEAR_NAME);
	szIcon				= (char*)buteMgr.GetString(aTagName, WMGR_GEAR_ICON);
	szModel				= (char*)buteMgr.GetString(aTagName, WMGR_GEAR_MODEL);
	szSkin				= (char*)buteMgr.GetString(aTagName, WMGR_GEAR_SKIN);

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponMgr::ReadWeapon
//
//	PURPOSE:	Read in the weapon properties
//
// ----------------------------------------------------------------------- //

void CWeaponMgr::ReadWeapon(char* szString, uint8 & nWeaponId, uint8 & nAmmoId)
{
	// Get the weapon name...

	WEAPON* pWeapon = GetWeapon(strtok(szString,","));
	if (pWeapon)
	{
		nWeaponId = pWeapon->nId;
	}

	AMMO* pAmmo = GetAmmo(strtok(NULL,""));
	if (pAmmo)
	{
		nAmmoId = pAmmo->nId;
	}
	else
	{
		// Use the default ammo type for the weapon...

		if (pWeapon)
		{
			nAmmoId = pWeapon->nDefaultAmmoType;
		}
	}
}

#ifndef _CLIENTBUILD

////////////////////////////////////////////////////////////////////////////
//
// CWeaponMgrPlugin is used to help facilitate populating the DEdit object
// properties that use WeaponMgr
//
////////////////////////////////////////////////////////////////////////////

LTRESULT CWeaponMgrPlugin::PreHook_EditStringList(
	const char* szRezPath,
	const char* szPropName,
	char** aszStrings,
    uint32* pcStrings,
    const uint32 cMaxStrings,
    const uint32 cMaxStringLength)
{
	if (!sm_bInitted)
	{
		// Make sure fx mgr is initialized...
		m_FXButeMgrPlugin.PreHook_EditStringList(szRezPath, szPropName,
			aszStrings,	pcStrings, cMaxStrings, cMaxStringLength);

		char szFile[256];
		sprintf(szFile, "%s\\%s", szRezPath, WEAPON_DEFAULT_FILE);
        sm_ButeMgr.SetInRezFile(LTFALSE);
        sm_ButeMgr.Init(szFile);
        sm_bInitted = LTTRUE;
	}

	return LT_UNSUPPORTED;
}

void CWeaponMgrPlugin::PopulateStringList(char** aszStrings, uint32* pcStrings,
    const uint32 cMaxStrings, const uint32 cMaxStringLength)
{
	if (!aszStrings || !pcStrings) return;

	// Add an entry for each weapon/ammo combination...

    uint32 dwNumWeapons = sm_ButeMgr.GetNumWeapons();

    WEAPON* pWeapon = LTNULL;

    for (uint32 i=0; i < dwNumWeapons; i++)
	{
		pWeapon = sm_ButeMgr.GetWeapon(i);
        uint32 dwWeaponNameLen = strlen(pWeapon->szName);

		if (pWeapon && pWeapon->szName[0] &&
			dwWeaponNameLen < cMaxStringLength &&
			(*pcStrings) + 1 < cMaxStrings)
		{
			// Account for the ';' character

			dwWeaponNameLen++;

			// Append the ammo types to the string if there is more
			// than one ammo type...

			if (pWeapon->nNumAmmoTypes > 1)
			{
				for (int j=0; j < pWeapon->nNumAmmoTypes; j++)
				{
					AMMO* pAmmo = g_pWeaponMgr->GetAmmo(pWeapon->aAmmoTypes[j]);
					if (pAmmo && (*pcStrings) + 1 < cMaxStrings)
					{
						if (dwWeaponNameLen + strlen(pAmmo->szName) < cMaxStringLength)
						{
							sprintf(aszStrings[(*pcStrings)++],"%s,%s", pWeapon->szName, pAmmo->szName);
						}
						else
						{
							// Just use the weapon name, the default ammo will be used...

							strcpy(aszStrings[(*pcStrings)++], pWeapon->szName);
						}
					}
				}
			}
			else
			{
				// Just use the weapon name, the default ammo will be used...

				strcpy(aszStrings[(*pcStrings)++], pWeapon->szName);
			}
		}
	}
}

#endif // _CLIENTBUILD
