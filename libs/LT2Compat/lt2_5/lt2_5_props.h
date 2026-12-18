// lt2_5_props.h: LT 2.5's ADD_*PROP_FLAG_HELP macros; the help text was a DEdit tool tip Jupiter has no field for, so it is dropped

#ifndef __LT2_5_PROPS_H__
#define __LT2_5_PROPS_H__

#include "ltserverobj.h"

#define ADD_PROP_FLAG_HELP(name, type, valFloat, valString, flags, help)        ADD_PROP_FLAG(name, type, valFloat, valString, flags)
#define ADD_REALPROP_FLAG_HELP(name, val, flags, help)                          ADD_REALPROP_FLAG(name, val, flags)
#define ADD_STRINGPROP_FLAG_HELP(name, val, flags, help)                        ADD_STRINGPROP_FLAG(name, val, flags)
#define ADD_VECTORPROP_FLAG_HELP(name, flags, help)                             ADD_VECTORPROP_FLAG(name, flags)
#define ADD_VECTORPROP_VAL_FLAG_HELP(name, defX, defY, defZ, flags, help)       ADD_VECTORPROP_VAL_FLAG(name, defX, defY, defZ, flags)
#define ADD_LONGINTPROP_FLAG_HELP(name, val, flags, help)                       ADD_LONGINTPROP_FLAG(name, val, flags)
#define ADD_ROTATIONPROP_FLAG_HELP(name, flags, help)                           ADD_ROTATIONPROP_FLAG(name, flags)
#define ADD_BOOLPROP_FLAG_HELP(name, val, flags, help)                          ADD_BOOLPROP_FLAG(name, val, flags)
#define ADD_COLORPROP_FLAG_HELP(name, valR, valG, valB, flags, help)            ADD_COLORPROP_FLAG(name, valR, valG, valB, flags)
#define ADD_OBJECTPROP_FLAG_HELP(name, val, flags, help)                        ADD_OBJECTPROP_FLAG(name, val, flags)

#endif // __LT2_5_PROPS_H__
