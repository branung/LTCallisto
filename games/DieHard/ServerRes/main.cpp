// Die Hard: Nakatomi Plaza's server resource DLL, sres.dll.
// Nothing in the object module asks it for a string, but the engine loads it before any world and fails StartGame without it

#ifdef _WIN32
#include <windows.h>

extern "C"
BOOL WINAPI DllMain( HINSTANCE hInstance, DWORD dwReason, LPVOID )
{
    return 1;
}
#else
// Linux has no DllMain, so a library constructor installs the tables the .rc parser generated
#include "dynres.h"

void __attribute__((constructor)) InitializeResourceSystem() {
    setup_string_tables();
    setup_cursors();
    return;
}

#endif
