// windows.h for the client on Linux: the shared Win32 names, then the window, clipboard, time and memory calls
// only the client makes. The window is SDL's, so each call is marked STUB, no effect, or REAL, by POSIX.

#ifndef DH_CLIENT_WINDOWS_H
#define DH_CLIENT_WINDOWS_H

#include "../../linux/windows.h"
#include <time.h>
#include <sys/types.h>
#ifdef __APPLE__
#include <sys/sysctl.h>	// macOS has no sysinfo
#include <mach-o/dyld.h>	// _NSGetExecutablePath
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#else
#include <sys/sysinfo.h>
#endif
// unistd.h by name would find NOLF/Shared's shim of it, so the one call is declared here
extern "C" ssize_t readlink(const char *, char *, size_t);

typedef intptr_t LONG_PTR;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;
typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);

typedef struct _SYSTEMTIME { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME, *LPSYSTEMTIME;
// POINT and RECT are MFCStub's once _WINDOWS_ is undefined, so the calls that take them below are templates
typedef struct _MEMORYSTATUS { DWORD dwLength, dwMemoryLoad; size_t dwTotalPhys, dwAvailPhys, dwTotalPageFile, dwAvailPageFile, dwTotalVirtual, dwAvailVirtual; } MEMORYSTATUS, *LPMEMORYSTATUS;

typedef struct _GUID { uint32_t Data1; uint16_t Data2, Data3; uint8_t Data4[8]; } GUID;
#ifndef GUID_NULL
static const GUID GUID_NULL = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };
#endif

#define GetRValue(rgb)		((BYTE)(rgb))
#define GetGValue(rgb)		((BYTE)((rgb) >> 8))
#define GetBValue(rgb)		((BYTE)((rgb) >> 16))

#define WM_CLOSE			0x0010
// The window messages the client's window procedure tests, with Win32's values
#define WM_KEYDOWN			0x0100
#define WM_MOUSEMOVE		0x0200
#define WM_LBUTTONDOWN		0x0201
#define WM_LBUTTONUP		0x0202
#define WM_LBUTTONDBLCLK	0x0203
#define WM_RBUTTONDOWN		0x0204
#define WM_RBUTTONUP		0x0205
#define WM_RBUTTONDBLCLK	0x0206
#define GWL_WNDPROC			(-4)
#define GWL_STYLE			(-16)
#define WS_VISIBLE			0x10000000L
#define HWND_TOPMOST		((HWND)(intptr_t)-1)
#define HWND_NOTOPMOST		((HWND)(intptr_t)-2)
#define SWP_NOSIZE			0x0001
#define SWP_NOMOVE			0x0002
#define SWP_NOZORDER		0x0004
#define SWP_FRAMECHANGED	0x0020
#define CF_TEXT				1
#define GMEM_MOVEABLE		0x0002
#define GMEM_DDESHARE		0x2000

// REAL: the local time, as GetLocalTime gives it
inline void GetLocalTime(LPSYSTEMTIME p)
{
	time_t t = time(0); struct tm tm; localtime_r(&t, &tm);
	p->wYear = (WORD)(tm.tm_year + 1900); p->wMonth = (WORD)(tm.tm_mon + 1); p->wDayOfWeek = (WORD)tm.tm_wday;
	p->wDay = (WORD)tm.tm_mday; p->wHour = (WORD)tm.tm_hour; p->wMinute = (WORD)tm.tm_min;
	p->wSecond = (WORD)tm.tm_sec; p->wMilliseconds = 0;
}
// REAL: the running executable's path. The module argument is ignored, because the client asks for its host's.
inline DWORD GetModuleFileNameA(HMODULE, LPSTR pBuf, DWORD nSize)
{
	if (!pBuf || !nSize) return 0;
#ifdef __APPLE__
	// macOS has no /proc, and an empty answer would put the save folder at "/save".
	// realpath resolves the symlink as readlink does.
	char szExe[PATH_MAX], szReal[PATH_MAX];
	uint32_t nExe = sizeof(szExe);
	ssize_t n = 0;
	if (_NSGetExecutablePath(szExe, &nExe) == 0 && realpath(szExe, szReal))
	{
		n = (ssize_t)strlen(szReal);
		if (n > (ssize_t)nSize - 1) n = (ssize_t)nSize - 1;
		memcpy(pBuf, szReal, n);
	}
#else
	ssize_t n = readlink("/proc/self/exe", pBuf, nSize - 1);
	if (n < 0) n = 0;
#endif
	pBuf[n] = 0; return (DWORD)n;
}
#define GetModuleFileName GetModuleFileNameA
// REAL: physical memory, as far as sysconf says
inline void GlobalMemoryStatus(LPMEMORYSTATUS p)
{
	memset(p, 0, sizeof(*p)); p->dwLength = sizeof(*p);
#ifdef __APPLE__
	// Only the total is read, and free memory is not one number on macOS, so it is given as the total
	uint64_t n = 0; size_t len = sizeof(n);
	if (sysctlbyname("hw.memsize", &n, &len, NULL, 0) != 0) return;
	p->dwTotalPhys = (size_t)n; p->dwAvailPhys = (size_t)n;
#else
	struct sysinfo si; if (sysinfo(&si) != 0) return;
	p->dwTotalPhys = (size_t)si.totalram * si.mem_unit; p->dwAvailPhys = (size_t)si.freeram * si.mem_unit;
#endif
	p->dwTotalVirtual = p->dwTotalPhys; p->dwAvailVirtual = p->dwAvailPhys;
}
// REAL: a movable global block is a heap block here
inline HGLOBAL GlobalAlloc(UINT, size_t n) { return malloc(n); }
inline LPVOID GlobalLock(HGLOBAL h) { return h; }
inline BOOL GlobalUnlock(HGLOBAL) { return TRUE; }
inline HGLOBAL GlobalFree(HGLOBAL h) { free(h); return 0; }

// STUB: the window. Jupiter's is SDL's, which these do not reach.
inline BOOL PostMessageA(HWND, UINT, WPARAM, LPARAM) { return TRUE; }
#define PostMessage PostMessageA
inline LONG SetWindowLongA(HWND, int, LONG) { return 0; }
#define SetWindowLong SetWindowLongA
inline LONG GetWindowLongA(HWND, int) { return 0; }
#define GetWindowLong GetWindowLongA
inline BOOL SetWindowPos(HWND, HWND, int, int, int, int, UINT) { return TRUE; }
inline BOOL SetWindowTextA(HWND, LPCSTR) { return TRUE; }
#define SetWindowText SetWindowTextA
template <class T> inline BOOL ScreenToClient(HWND, T *) { return TRUE; }
template <class T> inline BOOL ClientToScreen(HWND, T *) { return TRUE; }
template <class T> inline BOOL ClipCursor(const T *) { return TRUE; }
template <class T> inline BOOL GetWindowRect(HWND, T *p) { p->left = p->top = p->right = p->bottom = 0; return FALSE; }
inline BOOL SetCursorPos(int, int) { return TRUE; }
// STUB: the mouse position and key state. The client takes input from the engine's SDL path.
template <class T> inline BOOL GetCursorPos(T *p) { p->x = 0; p->y = 0; return FALSE; }
inline SHORT GetKeyState(int) { return 0; }
inline LRESULT CallWindowProcA(WNDPROC pProc, HWND h, UINT m, WPARAM w, LPARAM l) { return pProc ? pProc(h, m, w, l) : 0; }
#define CallWindowProc CallWindowProcA
// STUB: a module of the game's own, ClientFX.fxd. No module loads, which the caller treats as no effect module.
inline HMODULE LoadLibraryA(LPCSTR) { return 0; }
#define LoadLibrary LoadLibraryA
typedef intptr_t (*FARPROC)();
inline FARPROC GetProcAddress(HMODULE, LPCSTR) { return 0; }
inline BOOL FreeLibrary(HMODULE) { return TRUE; }
// STUB: the clipboard
inline BOOL OpenClipboard(HWND) { return FALSE; }
inline BOOL CloseClipboard(void) { return TRUE; }
inline BOOL EmptyClipboard(void) { return TRUE; }
inline HANDLE SetClipboardData(UINT, HANDLE h) { return h; }
inline HANDLE GetClipboardData(UINT) { return 0; }

#endif // DH_CLIENT_WINDOWS_H
