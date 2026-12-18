// Die Hard's weapon effect create struct: NOLF's fields, then the object whose user flags are read and AddImpact's flag.
// It has a header of its own because WeaponFX.h brings NOLF's managers, which ClientWeaponUtils_dh.cpp cannot see beside Die Hard's.

#ifndef __WEAPONFXCREATE_DH_H__
#define __WEAPONFXCREATE_DH_H__

#include "ltbasedefs.h"
#include "SharedBaseFXStructs.h"

struct WCREATESTRUCT : public SFXCREATESTRUCT
{
    WCREATESTRUCT();

	HOBJECT		hFiredFrom;
    uint8       nWeaponId;
    uint8       nAmmoId;
    uint8       nSurfaceType;
    uint16      wIgnoreFX;
    LTVector    vFirePos;
    LTVector    vPos;
    LTVector    vSurfaceNormal;
    uint8       nShooterId;
    LTBOOL      bLocal;
	HOBJECT		hUserFlagsObj;				// DIEHARD
	LTBOOL		bDieHard44;					// DIEHARD
	uint32		dwDieHard48;				// DIEHARD
	HOBJECT		hDieHard4c;					// DIEHARD
};

#endif // __WEAPONFXCREATE_DH_H__
