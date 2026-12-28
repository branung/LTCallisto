#ifndef __PICTUREMOUSE_H__
#define __PICTUREMOUSE_H__

#ifdef _WIN32
#include <windows.h>

// A mouse message's lParam with its place on the game's picture, which the engine can scale to the window.
// Other messages keep theirs
template <class Client>
LPARAM MouseToPicture(Client *pClient, UINT uMsg, LPARAM lParam)
{
	void (*pConvert)(int *pX, int *pY) = NULL;
	if (uMsg < WM_MOUSEMOVE || uMsg > WM_MBUTTONDBLCLK || !pClient
		|| pClient->GetEngineHook((char*)"window_to_picture", (void**)&pConvert) != 0)
		return lParam;

	int x = (short)LOWORD(lParam), y = (short)HIWORD(lParam);
	pConvert(&x, &y);
	return MAKELPARAM(x, y);
}
#endif

#endif
