/*!
    Class registration for LT2BaseClass.

    Every game object's END_CLASS_DEFAULT names LT2BaseClass as its parent, so it must be a registered class,
    as BaseClass is in sdk/inc/ltengineobjects.cpp. Linux links without it, but MSVC refuses the module.
    CF_HIDDEN keeps it out of DEdit's object list, because it is only derived from.
*/

#include "lt2_compat.h"
#include "lt2_engineobjects.h"

BEGIN_CLASS(LT2BaseClass)
END_CLASS_DEFAULT_FLAGS(LT2BaseClass, BaseClass, NULL, NULL, CF_HIDDEN)
