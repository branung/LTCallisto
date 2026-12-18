// Die Hard's copy of NOLF's ClientWeaponSFX.h, with Die Hard's edits marked DIEHARD:.
// It keeps NOLF's include guard, so a unit that includes it never also reaches NOLF's.

// ----------------------------------------------------------------------- //
//
// MODULE  : CClientWeaponSFX.h
//
// PURPOSE : CClientWeaponSFX - Definition
//
// CREATED : 2/22/98
//
// ----------------------------------------------------------------------- //

#ifndef __CLIENT_WEAPON_SFX_H__
#define __CLIENT_WEAPON_SFX_H__

#include "iltserver.h"
#include <memory.h>  // for memset

// DIEHARD: three new members follow vSurfaceNormal and go to the client after it
struct CLIENTWEAPONFX
{
    CLIENTWEAPONFX();

	HOBJECT		hFiredFrom;
	HOBJECT		hObj;
    uint8       nWeaponId;
    uint8       nAmmoId;
    uint8       nSurfaceType;
    uint16      wIgnoreFX;
    uint8       nShooterId;
    LTVector     vFirePos;
    LTVector     vPos;
    LTVector     vSurfaceNormal;
	uint32		dwDH34;				// DIEHARD: when set, a moveable object gets a blood mark
	uint32		dwDH38;				// DIEHARD: from the fire info, sent as a dword
	HOBJECT		hDH3c;				// DIEHARD: the shooter's weapon target, sent as an object
};

inline CLIENTWEAPONFX::CLIENTWEAPONFX()
{
	memset(this, 0, sizeof(CLIENTWEAPONFX));
	nShooterId = -1;
}

// DIEHARD: a second argument, the shot's fire info.
// Alternate fire makes no server marks and is flagged 0x8000.
struct WFireInfo;
void CreateClientWeaponFX(CLIENTWEAPONFX & theStruct, WFireInfo* pInfo);


#endif // __CLIENT_WEAPON_SFX_H__
