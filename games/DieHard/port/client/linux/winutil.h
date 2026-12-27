// winutil.h on Linux: the client spells it so, and Windows matches WinUtil.h whatever the case.
// macOS ignores case too, so there the search goes on past this directory.
#ifdef __APPLE__
#include_next "WinUtil.h"
#else
#include "WinUtil.h"
#endif
