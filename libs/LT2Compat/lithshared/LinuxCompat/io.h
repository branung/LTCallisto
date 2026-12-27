// Linux replacement for MSVC's <io.h>, for AVP2's game code. On the include path only on Linux.
// The _findfirst family is RezMgr's, because AVP2 also needs its _splitpath and _finddata_t can't be defined twice.
// It matches the file name without case, as MSVC does, but opens the directory as written, so its case must match.
#ifndef AVP2_LINUXCOMPAT_IO_H
#define AVP2_LINUXCOMPAT_IO_H
#include "../../../rezmgr/rezcompat.h"
#endif
