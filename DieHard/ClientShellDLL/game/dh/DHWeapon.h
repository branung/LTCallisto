// Die Hard's WEAPON and AMMO records for client units, as DHWEAPON and DHAMMO so they can sit beside
// NOLF's WEAPON and AMMO, which the client's other headers still declare. Text fields are pointers
// into the bute manager's string pool, where NOLF has arrays.

#ifndef __DH_DHWEAPON_H__
#define __DH_DHWEAPON_H__

#include "WeaponMgr_dh.h"
typedef WEAPON	DHWEAPON;
typedef AMMO	DHAMMO;
#endif // __DH_DHWEAPON_H__
