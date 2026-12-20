// Linux: MSVC accepted "StdIo.h" for <stdio.h>
// macOS ignores case, so this file is <stdio.h> there and continues to the system's
#ifdef __APPLE__
#include_next <stdio.h>
#else
#include <stdio.h>
#endif
