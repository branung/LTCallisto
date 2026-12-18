//----------------------------------------------------------
//
// MODULE  : KeyState.h
//
// PURPOSE : "Is this virtual key held down" off Windows.
//
//----------------------------------------------------------

#ifndef __KEYSTATE_H__
#define __KEYSTATE_H__

#ifndef _WIN32

#include "ltbasedefs.h"

// IsKeyDown off Windows: answers whether the key with this Windows virtual key code is down now
LTBOOL ClientKeyDown(int nVKCode);

#endif // !_WIN32

#endif // __KEYSTATE_H__
