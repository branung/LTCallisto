// Die Hard: Nakatomi Plaza's client resource DLL, cres.dll.
// Nothing in the client shell asks it for a string yet, but the engine loads it beside cshell.dll and fails the client's start without it.
// That failure comes before the error log opens, so it leaves no message.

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
