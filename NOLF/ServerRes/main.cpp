// NOLF's server resource DLL, sres.dll. NOLF shipped none, but the engine loads one before any world.
// It holds no resources, because NOLF's server code uses no string resource.

#ifdef _WIN32
#include <windows.h>

extern "C"
BOOL WINAPI DllMain( HINSTANCE hInstance, DWORD dwReason, LPVOID )
{
    return 1;
}
#else
#include "dynres.h"

void __attribute__((constructor)) InitializeResourceSystem() {
    setup_string_tables();
    setup_cursors();
    return;
}

#endif
