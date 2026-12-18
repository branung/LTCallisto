// butemgr.h on Linux: NOLF's FXStructs.h spelling of Die Hard's ButeMgr.h, which Windows matches whatever the
// case. macOS ignores case too, so there the search goes on past this directory.
#ifdef __APPLE__
#include_next "ButeMgr.h"
#else
#include "ButeMgr.h"
#endif
