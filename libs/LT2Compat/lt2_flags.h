/*!
    lt2_flags.h: object flags LT2 had and Jupiter doesn't.

    A bit that means the wrong thing is worse than one that means nothing: LT2's FLAG2_CHROMAKEY is Jupiter's
    FLAG2_ADDITIVE. A flag Jupiter kept gets Jupiter's value. A dropped flag whose bit Jupiter reused gets 0 or a new
    bit. A dropped flag whose bit is still free keeps LT2's value, so it survives Get/SetObjectFlags.
*/

#ifndef __LT2_FLAGS_H__
#define __LT2_FLAGS_H__

#ifndef __LTBASEDEFS_H__
#include "ltbasedefs.h"
#endif

#ifndef __LTCODES_H__
#include "ltcodes.h"
#endif


/* -------------------------------------------------------------------------- *
    Kept by Jupiter under another name
 * -------------------------------------------------------------------------- */

//! LT2 gives FLAG_ENVIRONMENTMAP and FLAG_ENVIRONMENTMAPONLY the same bit; Jupiter kept the second name
#ifndef FLAG_ENVIRONMENTMAP
#define FLAG_ENVIRONMENTMAP     FLAG_ENVIRONMENTMAPONLY
#endif


/* -------------------------------------------------------------------------- *
    Dropped by Jupiter, bit left free: LT2's value is safe
 * -------------------------------------------------------------------------- */

//! CF_INSIDERADIUS: LT2 (1<<3), a node control hint.
//! Jupiter's client flags skip bit 3, so it is inert and survives a flags round trip.
#ifndef CF_INSIDERADIUS
#define CF_INSIDERADIUS         (1<<3)
#endif


/* -------------------------------------------------------------------------- *
    Dropped by Jupiter, bit reused: zero, or a new bit of Jupiter's
 * -------------------------------------------------------------------------- */

//! FLAG2_CHROMAKEY: LT2 (1<<1), which is Jupiter's FLAG2_ADDITIVE.
//! It names FLAG2_LT2CHROMAKEY, a bit nothing else reads; the renderer honors it only under LT2ModelChromaKey.
#define FLAG2_CHROMAKEY         FLAG2_LT2CHROMAKEY

//! FLAG2_PORTALINVISIBLE: LT2 (1<<0). Jupiter's bit 0 is FLAG2_FORCEDYNAMICLIGHTWORLD.
#define FLAG2_PORTALINVISIBLE   0

//! FLAG_PORTALVISIBLE: LT2 (1<<10). Jupiter's bit 10 is FLAG_PAUSED.
#define FLAG_PORTALVISIBLE      0

//! FLAG_NOGLOBALLIGHTSCALE: LT2 (1<<14). Jupiter's bit 14 is FLAG_BOXPHYSICS.
#define FLAG_NOGLOBALLIGHTSCALE 0

//! FLAG_MODELWIREFRAME: LT2 (1<<4), a debug draw mode.
//! Jupiter's bit 4 is FLAG_WASDRAWN, which the engine writes.
#define FLAG_MODELWIREFRAME     0

//! FLIPSCREEN_CANDRAWCONSOLE: LT2 (1<<0). Jupiter draws the console from End3D, so
//! CLTClient::End3D passes END3D_CANDRAWCONSOLE instead.
#define FLIPSCREEN_CANDRAWCONSOLE 0

#endif // __LT2_FLAGS_H__
