// Plasma.h on Linux: the client spells it so, and Windows matches plasma.h whatever the case.
// macOS ignores case too, so there the search goes on past this directory.
#ifdef __APPLE__
#include_next "plasma.h"
#else
#include "plasma.h"
#endif
