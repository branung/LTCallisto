// globals.h on Linux: dhfx.h spells NOLF's Globals.h so, and Windows matches it whatever the case.
// macOS ignores case too, so there the search goes on past this directory.
#ifdef __APPLE__
#include_next "Globals.h"
#else
#include "Globals.h"
#endif
