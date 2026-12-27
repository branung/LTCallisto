// Die Hard's managers and records, each taking NOLF's include guard, so that a NOLF header included
// after it finds its copies already present and is empty. The weapon model's headers take it too,
// because the shell holds the weapon model by value and its members' NOLF headers (PVFXMgr.h,
// MuzzleFlashFX.h) would otherwise bring NOLF's managers into units that are not FX units.

#ifndef __DH_DHPORTOWNERS_DH_H__
#define __DH_DHPORTOWNERS_DH_H__

// The FX units are built against Die Hard's managers, the classes the client has, not NOLF's copies.
// Each owner comes first and takes NOLF's include guard with it, so NOLF's header is empty after it.
#include "DHTList.h"
#define __TEMPLATE_LIST_H__
#include "WeaponMgr_dh.h"
#define __WEAPON_MGR_H__
#include "FXButeMgr_dh.h"
#include "FXButeRecords_dh.h"
#include "IFXCS_dh.h"
#define __FX_BUTE_MGR_H__
#include "SoundMgr_dh.h"
#define __SOUND_MGR_H__
#include "ClientSoundMgr_dh.h"
#define __CLIENT_SOUND_MGR_H__
#include "DebrisMgr_dh.h"
#define __DEBRIS_MGR_H__
#include "SurfaceMgr_dh.h"
#define __SURFACE_MGR_H__
#include "SFXMgr_dh.h"
#define __SFX_MGR_H__
// Die Hard's CPolyLineFX and its base: NOLF's, under the same names, is 8 bytes smaller on x64
// and has another Draw, and CTracerFX, CLaserTriggerFX and CLightningFX hold one by value.
#include "PolyLineFX_dh.h"
#define __BASE_POLY_DRAW_FX_H__

#endif // __DH_DHPORTOWNERS_DH_H__
