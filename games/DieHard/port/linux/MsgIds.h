// MsgIds.h on Linux: Spawner.cpp's spelling of NOLF's MsgIDs.h, which Windows matches whatever the case.
// macOS ignores case too, so there the search goes on past this directory.
#ifdef __APPLE__
#include_next "MsgIDs.h"
#else
#include "MsgIDs.h"
#endif
