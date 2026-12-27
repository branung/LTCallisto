/*!
    lt2_serverobj.h: LithTech 2.x property and object flags that Jupiter encoded differently.

    LT2 gives each property group its own bit, (1<<6) through (1<<11). Jupiter uses the same six bits
    as a group index, so LT2's values would file PF_GROUP3 to PF_GROUP6 under groups 4, 8, 16 and 32.
    They map to the group number instead. Jupiter cannot put a property in two groups, which LT2 could.
*/

#ifndef __LT2_SERVEROBJ_H__
#define __LT2_SERVEROBJ_H__

#ifndef __LTSERVEROBJ_H__
#include "ltserverobj.h"
#endif

#ifndef PF_GROUP1
#define PF_GROUP1   PF_GROUP(1)
#define PF_GROUP2   PF_GROUP(2)
#define PF_GROUP3   PF_GROUP(3)
#define PF_GROUP4   PF_GROUP(4)
#define PF_GROUP5   PF_GROUP(5)
#define PF_GROUP6   PF_GROUP(6)
#endif


/* ========================================================================== *
    FLAG_ENVIRONMENTMAP

    LT2's name for bit 5. Jupiter kept only FLAG_ENVIRONMENTMAPONLY at the same bit, and no engine code reads it.
 * ========================================================================== */

#ifndef FLAG_ENVIRONMENTMAP
#define FLAG_ENVIRONMENTMAP     FLAG_ENVIRONMENTMAPONLY
#endif


/* ========================================================================== *
    ADD_CHROMAKEY_FLAG

    One of LT2's ADD_*_FLAG property macros that Jupiter dropped, defined as LT2 defines it.
 * ========================================================================== */

#ifndef ADD_CHROMAKEY_FLAG
#define ADD_CHROMAKEY_FLAG(defVal, flags)     ADD_PROP_FLAG(Chromakey, PT_BOOL, defVal, 0, flags)
#endif


/* ========================================================================== *
    FLAG_PORTALVISIBLE

    Zero, because LT2's bit 10 is Jupiter's FLAG_PAUSED and would pause the object.
 * ========================================================================== */

#ifndef FLAG_PORTALVISIBLE
#define FLAG_PORTALVISIBLE      0
#endif


/* ========================================================================== *
    FLAG_ANIMTRANSITION and FLAG2_CHROMAKEY

    LT2's FLAG_ANIMTRANSITION (1<<7) is Jupiter's FLAG_FOGDISABLE, and FLAG2_CHROMAKEY (1<<1) is FLAG2_ADDITIVE.
    ltbasedefs.h defines FLAG_ANIMTRANSITION on a free bit, so the zero fallback is not taken.
 * ========================================================================== */

#ifndef FLAG_ANIMTRANSITION
#define FLAG_ANIMTRANSITION     0
#endif

// Names the same bit as lt2_flags.h, so the two never disagree
#ifndef FLAG2_CHROMAKEY
#define FLAG2_CHROMAKEY         FLAG2_LT2CHROMAKEY
#endif


/* ========================================================================== *
    FLAG_DETAILTEXTURE

    Zero, because LT2's bit 3 is Jupiter's FLAG_CASTSHADOWS.
    Jupiter drives detail texturing from the texture and console variables.
    The flag word was renumbered between the eras, so look up every LT2 flag.
 * ========================================================================== */

#ifndef FLAG_DETAILTEXTURE
#define FLAG_DETAILTEXTURE      0
#endif

/* ========================================================================== *
    FLAG_MODELTINT and FLAG_SOLIDLIGHT

    Zero, because LT2's bit 2 is Jupiter's FLAG_SPRITEBIAS and bit 4 is FLAG_WASDRAWN.
    Jupiter has neither feature. The MID_ message IDs did not drift, unlike the flags.
 * ========================================================================== */

#ifndef FLAG_MODELTINT
#define FLAG_MODELTINT          0
#endif

#ifndef FLAG_SOLIDLIGHT
#define FLAG_SOLIDLIGHT         0
#endif


/*!
    MID_GETFORCEUPDATEOBJECTS, at LT2's value, which Jupiter left unused.
    LT2 asked which other objects to send with this one. Jupiter never sends it, so the handler is dead code.
*/
#ifndef MID_GETFORCEUPDATEOBJECTS
#define MID_GETFORCEUPDATEOBJECTS   11
#endif


/*!
    SAVEOBJECTS_SAVEPORTALS

    LT2's "save the portal states" bit, defined here as zero.
*/
#ifndef SAVEOBJECTS_SAVEPORTALS
#define SAVEOBJECTS_SAVEPORTALS     0
#endif


/*!
    CIF_AUTOACTIVATEOBJECTS, LT2's bit 5.
    The engine records it and reads it only under LT2AutoDeactivate, where it gates the end of frame wakeup.
*/
#ifndef CIF_AUTOACTIVATEOBJECTS
#define CIF_AUTOACTIVATEOBJECTS     (1<<5)
#endif

#endif // __LT2_SERVEROBJ_H__
