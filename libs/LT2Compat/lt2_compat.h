/*!
    lt2_compat.h: the LT2Compat server layer in one include.

    LT2Compat lets LithTech 2.x game code, No One Lives Forever (2.2) and Aliens versus Predator 2 (2.5),
    compile and run against Jupiter unconverted. It is DECompat's design one engine generation later, and much
    thinner, because LT2 already has Jupiter's interface family (ILTCSBase, ILTServer, ILTClient, BaseClass) and
    type vocabulary. It puts back what Jupiter deleted from interfaces that otherwise match.

        lt2_types.h          HMESSAGEREAD/WRITE, naggle flags
        lt2_message.h        the pending send table and ResetRead
        lt2_csbase.h         the ILTCSBase message methods
        lt2_serverobj.h      the PF_GROUP* property flags
        lt2_lightanim.h      ILTLightAnim and a null object
        lt2_prelight.h       ILTPreLight, declarations only
        lt2_model.h          CLTModel, the tracker API
        lt2_server.h         CLTServer, on top of ILTServer
        lt2_engineobjects.h  LT2BaseClass, LT2Aggregate
        lt2_servershell.h    LT2ServerShell, the shell bridge
        lt2_client.h         CLTClient, on top of ILTClient
        lt2_customdraw.h     ILTCustomDraw on ILTDrawPrim

    The client headers aren't included here, because a server module must not see ILTClient or link a holder for it.

    Nothing in this layer changes a data representation: every mapping is a rename onto a Jupiter primitive.
    A value packed differently would desynchronize the game's two halves and look like corrupt data.

    LT2 keeps LT1's automatic rewind at the end of a message, with its gate inverted.
    It rewinds only when the packet's status bit 0 is set, which every StartMessage* sets.
    So it is live on the object message path and off on the shell paths, and this layer reproduces that.
    lt2_message.h has the detail.
*/

#ifndef __LT2_COMPAT_H__
#define __LT2_COMPAT_H__

#include "lt2_flags.h"
#include "lt2_types.h"
#include "lt2_message.h"
#include "lt2_csbase.h"
#include "lt2_serverobj.h"
#include "lt2_lightanim.h"
#include "lt2_prelight.h"
#include "lt2_model.h"
#include "lt2_server.h"
#include "lt2_engineobjects.h"
#include "lt2_servershell.h"

#endif // __LT2_COMPAT_H__
