// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//

#ifndef __STDAFX_H__
#define __STDAFX_H__

#define WIN32_LEAN_AND_MEAN

#include <stdio.h>
// rand, srand and RAND_MAX as retail had them, one MSVC generator state per module and thread.
// It comes first so every later header sees it.
#include "lt2_rand.h"
// windows.h on Windows only. Elsewhere the module needs only the definitions below.
#ifdef _WIN32
#include <windows.h>
#else
// _ASSERT as MSVC's crtdbg.h defines it, keyed on _DEBUG
#include <assert.h>
#ifdef _DEBUG
#define _ASSERT(expr)   assert(expr)
#else
#define _ASSERT(expr)   ((void)0)
#endif
// BOOL as windows.h defines it, an int. MFCStub's mfcs_rect.h supplies RECT.
typedef int BOOL;
// MSVC's report hook type, which only a _DEBUG build calls
typedef int (*_CRT_REPORT_HOOK)(int, char *, int *);
#ifndef TRUE
#define TRUE  1
#endif
#ifndef FALSE
#define FALSE 0
#endif

// The Win32 handle types the client shell's input callbacks use, as NOLF2 defines them.
// HWND is the engine's SDL window.
#include <SDL.h>
typedef void*       HINSTANCE;
typedef SDL_Window* HWND;
typedef void*       HRSRC;
typedef void*       HGLOBAL;
#define UINT        uintptr_t
#define WINAPI

#ifndef MAX_PATH
#define MAX_PATH 4096
#endif

// GetTickCount and Sleep through their SDL equivalents.
// NOLF only subtracts tick counts, so SDL's different epoch does not matter.
inline Uint32 GetTickCount()        { return SDL_GetTicks(); }
inline void   Sleep(Uint32 nMilli)  { SDL_Delay(nMilli); }

// The virtual key constants windows.h gives client files on Windows, from VKDefs.h.
// The server module has no use for them.
#ifdef _CLIENTBUILD
#include "VKDefs.h"
#endif
#endif
#include <limits.h>

#include "mfcstub.h"

#include "DebugNew.h"

#include "iltclient.h"
#include "iltserver.h"
#include "iltmessage.h"
#include "Globals.h"

#include "iltmodel.h"
#include "ilttransform.h"
#include "iltphysics.h"
#include "iltmath.h"

// ObjectCreateStruct, which Jupiter declares in its own header.
// NOLF declares it as a local, so a forward declaration is not enough.
#include "ltobjectcreate.h"

// The _mbs* functions NOLF uses for double byte text, which nothing else includes
#ifdef _WIN32
#include <mbstring.h>
#else
// Off Windows, ltbasedefs.h supplies the _mbs* functions NOLF uses
#endif
// LTAnimTracker, which LT2's include chain reached and Jupiter's does not
#include "ltanimtracker.h"

#include "Factory.h"

// ---------------------------------------------------------------------------
// LT2Compat, the LithTech 2.x compatibility layer, after the interface headers its macros need.
// _CLIENTBUILD selects the client half. The two halves must never both be visible.
#ifdef _CLIENTBUILD
// The window caption. GAME_NAME is the save game INI section, so it cannot be the caption.
#define LT2_WINDOW_TITLE "No One Lives Forever"
#include "lt2_client.h"

// CLTGUIFont, which LT2's LTGUIMgr.h pulled in and Jupiter's does not
#include "LTGUIFont.h"

// ILTCustomDraw, which BasePolyDrawFX.h names without including
#include "iltcustomdraw.h"
#else
#include "lt2_compat.h"
#endif
// ---------------------------------------------------------------------------

#include "CommonUtilities.h"

#endif // __STDAFX_H__