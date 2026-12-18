// The one Die Hard object module source compiled without the dh_port.h prefix, because
// SETUP_SERVERSHELL() declares the engine's g_pLTServer, which the prefix renames for game code
#include "iservershell.h"

SETUP_SERVERSHELL()
