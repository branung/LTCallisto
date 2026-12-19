// Die Hard's client weapon utilities: NOLF's ClientWeaponUtils.cpp without its liquid filter,
// and an AddLocalImpactFX that takes two more arguments

#include <windows.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "SharedBaseFXStructs.h"
#include "SurfaceDefs.h"

extern ILTClient* g_pLTClient;

#include "WeaponFXCreate_dh.h"	// WCREATESTRUCT, the weapon effect's

// The shell's special FX manager, CSFXMgr, with the member's own signature
class CSpecialFX;
#include "SFXMgr_dh.h"

void*	DieHard_GetSFXMgr();	// ShellGlue.cpp's type, because MSVC's names carry it
#define DieHard_GetSFXMgr() ((CSFXMgr*)DieHard_GetSFXMgr())
LTBOOL DieHard_HaveClientShell();
LTBOOL CanMarkObject(HOBJECT hObj);

#define SFX_WEAPON_ID	6

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	AddLocalImpactFX
//
//	PURPOSE:	Add a weapon impact special fx
//
// DIEHARD: the object whose user flags the impact reads and a flag go into the create struct;
// an unmarkable object ignores 0x201, not NOLF's WFX_MARK alone; CreateSFX takes two more (zero) arguments.
// ----------------------------------------------------------------------- //

void DieHard_AddLocalImpactFX(HLOCALOBJ hObj, LTVector & vFirePos, LTVector & vImpactPoint,
	LTVector & vNormal, SurfaceType eType, LTVector & vPath, uint8 nWeaponId, uint8 nAmmoId,
	uint16 wIgnoreFX, HOBJECT hUserFlagsObj, LTBOOL bDieHard)
{
    if (!g_pLTClient || !DieHard_HaveClientShell()) return;

	CSFXMgr* psfxMgr = DieHard_GetSFXMgr();
	if (!psfxMgr) return;

    LTVector vPos, vTemp;
	VEC_COPY(vPos, vImpactPoint);
	VEC_MULSCALAR(vTemp, vPath, -1.0f);
	VEC_ADD(vPos, vPos, vTemp);

    uint32 dwId;
    g_pLTClient->GetLocalClientID(&dwId);

    uint16 wIgnFX = wIgnoreFX;

	if (!CanMarkObject(hObj))
	{
		wIgnFX |= 0x201;
	}

	WCREATESTRUCT w;

	w.nWeaponId		= nWeaponId;
	w.nAmmoId		= nAmmoId;
	w.nSurfaceType	= eType;
	w.wIgnoreFX 	= wIgnFX;
    w.nShooterId    = (uint8)dwId;
    w.bLocal        = LTTRUE;

	w.vFirePos		 = vFirePos;
	w.vPos			 = vPos;
	w.vSurfaceNormal = vNormal;

	w.hUserFlagsObj	= hUserFlagsObj;
	if (bDieHard)
	{
		w.bDieHard44 = LTTRUE;
	}

	psfxMgr->CreateSFX(SFX_WEAPON_ID, &w, 0, 0);
}
