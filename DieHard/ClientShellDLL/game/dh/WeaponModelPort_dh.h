// What OverlayModel_dh.h and WeaponModelClass_dh.h need when the client shell's header includes them instead of WeaponModel_dh.h

#ifndef __DH_WEAPONMODELPORT_DH_H__
#define __DH_WEAPONMODELPORT_DH_H__

#include "DHPortOwners_dh.h"	// Die Hard's managers first, as an FX unit has them
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHWeapon.h"			// the records, and WeaponMgr_dh.h's WeaponState
// Die Hard's copies of the five effect headers NOLF's PVFXMgr.h and MuzzleFlashFX.h reach, with NOLF's guards.
// From a NOLF header a quoted include finds NOLF's directory first, so a unit without dhfx.h would compile NOLF's CSpecialFX and particle base.
#include "SpecialFX.h"
#include "BaseParticleSystemFX.h"
#include "BaseScaleFX.h"
#include "DynamicLightFX.h"
#include "SoundFX.h"
#include "PVFXMgr.h"
#include "MuzzleFlashFX.h"
#include "SurfaceDefs.h"

// NOLF's FireType (ClientShellDLL/WeaponModel.h), which Die Hard keeps. NOLF's
// header defines another CWeaponModel, so its guard is taken here.
#ifndef __WEAPON_MODEL_H__
#define __WEAPON_MODEL_H__
enum FireType
{
	FT_NORMAL_FIRE=0,
	FT_ALT_FIRE,
};
#endif

// WeaponModel_dh.h's, which the classes' inline functions use
#ifndef INVALID_ANI
#define INVALID_ANI				((HMODELANIM)-1)
#define DEFAULT_ANI				((HMODELANIM)0)
#endif

#endif // __DH_WEAPONMODELPORT_DH_H__
