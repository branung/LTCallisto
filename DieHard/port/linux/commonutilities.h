// commonutilities.h on Linux: KeyFramer.h's spelling of NOLF's header, which Windows matches whatever the case.
// macOS ignores case too, so there the search goes on past this directory.
#ifdef __APPLE__
#include_next "CommonUtilities.h"
#else
#include "CommonUtilities.h"
#endif
