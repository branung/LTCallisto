// CWinUtil::GetTime, NOLF's GetTickCount() / 1000, which every CBaseScaleFX times its life with.
// Off Windows it is the NOLF port's.

#include "WinUtil.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

float CWinUtil::GetTime()
{
#ifdef _WIN32
	return (float)GetTickCount() / 1000.0f;
#else
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (float)ts.tv_sec + (float)ts.tv_nsec / 1e9f;
#endif
}
