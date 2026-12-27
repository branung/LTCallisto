// SfxMsgIds.h on Linux: ClientLightFX.cpp's spelling of NOLF's SFXMsgIds.h, which Windows matches whatever
// the case. macOS ignores case too, so there the search goes on past this directory.
#ifdef __APPLE__
#include_next "SFXMsgIds.h"
#else
#include "SFXMsgIds.h"
#endif
