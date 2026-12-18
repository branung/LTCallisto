// The declarations WeaponModel_dh.cpp and WeaponModel2_dh.cpp share: Die Hard's CWeaponModel and CDHOverlayModel and the globals they use

#ifndef __DH_WEAPONMODEL_DH_H__
#define __DH_WEAPONMODEL_DH_H__

#define DH_PROJECTILECS_OUT_OF_LINE		// ProjectileFX.h explains it
#include "dhfx.h"

#include "stdafx.h"
// Die Hard's shell, whose members the macros below stand for
#include "GameClientShell_dh.h"
#include "DHWeapon.h"
#include "PVFXMgr.h"
#include "MuzzleFlashFX.h"
#include "MsgIds.h"
#include "ClientServerShared.h"
#include "WeaponFXTypes.h"
#include "SurfaceFunctions.h"
#include "VarTrack.h"

extern ILTModel*		g_pModelLT;
extern ILTTransform*	g_pTransLT;

LTVector DieHard_CameraToWorld(LTVector v);	// in ClientUtilities.cpp

extern LTBOOL g_bInfiniteAmmo;

// UpdateWeaponModel updates the flash and the PVFX only while this is set
extern LTBOOL g_bDieHardWeaponFX;


// Die Hard's CalculateWeaponPath takes two more arguments
#define DH_WEAPONMGR()	g_pWeaponMgr


// Out of ammo in the clip reloads at once when set

// Set while a weapon change goes through the holster, cleared when it comes back out
extern LTBOOL g_bDieHardHolstering;

// An object whose answer is asked before changing to or from weapon 13
#include "Radio_dh.h"
extern CDHRadio g_DieHardRadio;

int DieHard_IsCameraHeld();				// in ShellGlue.cpp

// Die Hard's AddLocalImpactFX, two arguments longer
void DieHard_AddLocalImpactFX(HLOCALOBJ hObj, LTVector & vFirePos, LTVector & vImpactPoint,
	LTVector & vNormal, SurfaceType eType, LTVector & vPath, uint8 nWeaponId, uint8 nAmmoId,
	uint16 wIgnoreFX, HOBJECT hUserFlagsObj, LTBOOL bDieHard);

int DieHard_GetCinematicStart();					// in ShellGlue.cpp


// DIEHARD: Fire copies g_bInfiniteAmmo here and DecrementAmmo reads the copy, defined in WeaponModel2_dh.cpp
extern LTBOOL g_bDieHardInfiniteAmmo;

#define INFINITE_AMMO_AMOUNT	1000
#define INVALID_ANI				((HMODELANIM)-1)
#define DEFAULT_ANI				((HMODELANIM)0)

// The player's stats. Die Hard keeps a clip count per weapon in the stats, beside the ammo counts.
#define DH_PLAYERSTATS()	(&g_pGameClientShell->m_PlayerStats)

// Die Hard's second player view model: a model of its own made from a weapon record, with two select, two deselect and two idle animations and a CPVFXMgr.
// While it is up, CWeaponModel routes weapon changes through it, and it plays its deselect and then hands the change on.
#include "OverlayModel_dh.h"

// The client shell
#define DH_SHELL()			g_pGameClientShell
#define DH_WEAPONMODEL()	(&g_pGameClientShell->m_WeaponModel)

// NOLF's FiredWeapon, which Die Hard's WeaponMgr_dh.h does not carry
inline LTBOOL FiredWeapon(WeaponState eState)
{
	return (eState == W_FIRED);
}

#include "WeaponModelClass_dh.h"

#endif // __DH_WEAPONMODEL_DH_H__
