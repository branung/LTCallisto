// MsgIds.h on Linux: the client spells it so, and Windows matches MsgIDs.h whatever the case.
// macOS ignores case too, so there the search goes on past this directory.
#ifdef __APPLE__
#include_next "MsgIDs.h"
#else
#include "MsgIDs.h"
#endif
