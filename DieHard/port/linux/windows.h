// windows.h for Die Hard's units on Linux, with GCC only: names with Win32's 32 bit widths, and nothing MFCStub
// already defines, POINT and RECT, or that would rewrite the standard library, min and max
#ifndef DH_LINUX_WINDOWS_H
#define DH_LINUX_WINDOWS_H
#include <time.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

typedef uint32_t DWORD;
typedef uint16_t WORD;
typedef uint8_t BYTE;
// lithtypes.h typedefs DWORD and WORD as unsigned long unless they are macros, which is 64 bits here.
// These keep Win32's widths.
#define DWORD DWORD
#define WORD WORD
typedef int BOOL;
typedef int32_t LONG;
typedef uint32_t ULONG;
typedef int16_t SHORT;
typedef uint16_t USHORT;
typedef unsigned int UINT;
typedef char CHAR;
typedef unsigned char UCHAR;
typedef void *HANDLE;
typedef HANDLE HWND, HINSTANCE, HMODULE, HDC, HKEY, HGLOBAL, HRSRC;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef char *LPTSTR;
typedef const char *LPCTSTR;
typedef void *LPVOID;
typedef DWORD *LPDWORD;
typedef DWORD COLORREF;

#define WINAPI
#define CALLBACK
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#define LOWORD(l) ((WORD)((uintptr_t)(l) & 0xffff))
#define HIWORD(l) ((WORD)(((uintptr_t)(l) >> 16) & 0xffff))
// door_dh.cpp deletes a log file at static initialization
inline BOOL DeleteFileA(const char *pName) { return remove(pName) == 0 ? TRUE : FALSE; }
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
// ai_nodemgr_dh.cpp times the .aiw load, and the readings are not used
typedef union { struct { DWORD LowPart; int32_t HighPart; } u; int64_t QuadPart; } LARGE_INTEGER;
inline BOOL QueryPerformanceFrequency(LARGE_INTEGER *p) { p->QuadPart = 1000000000LL; return TRUE; }
inline BOOL QueryPerformanceCounter(LARGE_INTEGER *p)
{
	struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
	p->QuadPart = (int64_t)ts.tv_sec * 1000000000LL + ts.tv_nsec; return TRUE;
}
#endif
