// What Die Hard's server code needs to build on Jupiter, included ahead of every unit. It builds against
// Jupiter's sdk/inc and LT2Compat, which bridges NOLF's LT2.2 game code, Die Hard's ancestor. The preamble is
// NOLF's Stdafx.h without its game headers, because Die Hard's own copies of those must win.

#ifndef __DH_PORT_H__
#define __DH_PORT_H__

#define DH_PORT 1

// Die Hard's DistSqr sums (dz*dz + dx*dx) + dy*dy, and Jupiter's sums x first.
// DHAIMgr::Spread tests a moved point against 2500 closely enough for the order to matter.
#define LTVECTOR_DISTSQR_ZXY 1

// Every unit sees Die Hard's own bute managers, so one class never has two layouts.
// Defined empty, as dhbute.h defines it, so that the two never differ.
#define DH_BUTEMGR

// Read attributes out of the mounted archives, as NOLF does
#ifndef _REZFILE
#define _REZFILE 1
#endif

// LT2.5's message methods as members of Jupiter's, before anything reaches iltmessage.h
#include "dh_ltmessage.h"

#define WIN32_LEAN_AND_MEAN
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <limits.h>
#include "lt2_rand.h"
#ifdef _WIN32
#include <windows.h>
// wingdi.h too, which WIN32_LEAN_AND_MEAN leaves out and a later full <windows.h> would bring in. Its
// GetObject macro must be gone before the SDK headers declare ObjArray::GetObject, or the member is GetObjectA.
#include <wingdi.h>
#include <mbstring.h>
#undef GetObject
#else
// GCC: the Win32 names the units use, the CRT names the SDK supplies on Linux, which mfcstub.h needs first,
// and the two NOLF's Stdafx.h supplies the same way
#include <windows.h>
#include "ltbasedefs.h"
#include <assert.h>
#ifdef _DEBUG
#define _ASSERT(expr)   assert(expr)
#else
#define _ASSERT(expr)   ((void)0)
#endif
typedef int (*_CRT_REPORT_HOOK)(int, char *, int *);
// MSVC CRT names the units call, with the CRT's meaning
#define _snprintf snprintf
inline char *_ltoa(long nVal, char *pBuf, int nRadix) { (void)nRadix; sprintf(pBuf, "%ld", nVal); return pBuf; }
inline char *_ultoa(unsigned long nVal, char *pBuf, int nRadix) { (void)nRadix; sprintf(pBuf, "%lu", nVal); return pBuf; }
#endif

#include "mfcstub.h"
#include "DebugNew.h"

#include "iltserver.h"
#include "iltmessage.h"
#include "Globals.h"
#include "iltmodel.h"
#include "ilttransform.h"
#include "iltphysics.h"
#include "iltmath.h"
#include "ltobjectcreate.h"
#include "ltanimtracker.h"
#include "Factory.h"

#include "lt2_compat.h"

// Die Hard's game objects are LT2 objects, whose ObjectMessageFn takes three arguments and ends by calling
// BaseClass's. LT2Compat's LT2BaseClass is that class on Jupiter. Every SDK header is in by now, so only game
// code sees the mapping.
#define BaseClass LT2BaseClass

#include "dh_ltiface.h"

// Whether a client holds a command, as LT2's server could ask directly. On Jupiter command state reaches the
// server in the client's own messages, so a table filled by its message handler answers.
LTBOOL DHPort_IsCommandOn(HCLIENT hClient, int nCommand);
// Filled from the command message, dh_portmsg.h
void DHPort_SetCommand(HCLIENT hClient, int nCommand, bool bOn);
void DHPort_ClearCommands(HCLIENT hClient);

// The server interface Die Hard's code sees: LT2Compat's, plus the LT2.5 calls it makes that NOLF did not
class CDHLTServer : public CLTServer
{
public:
	// Through the base pointer, because CLTServer::Physics() names ILTCSBase's pure virtual, which a qualified
	// call reaches without dispatch, and GCC then links to nothing
	CDHLTPhysics *Physics() { return static_cast<CDHLTPhysics *>(static_cast<ILTCSBase *>(this)->Physics()); }
	CDHLTModel *GetModelLT() { return static_cast<CDHLTModel *>(CLTServer::GetModelLT()); }
	LTBOOL IsCommandOn(HCLIENT hClient, int nCommand) { return DHPort_IsCommandOn(hClient, nCommand); }
	// LT2's ILTServer::GetModelCommandString is Jupiter's ILTModel::GetCommandString
	LTRESULT GetModelCommandString(HOBJECT hObj, char *pStr, uint32 maxLen)
		{ return CLTServer::GetModelLT()->GetCommandString(hObj, pStr, maxLen); }
};

// Die Hard holds the server as `ILTServer *pServerDE = g_pLTServer;` and calls LT2's methods on it.
// g_pLTServer is LT2Compat's macro over the real variable, so it is spelled again here to reach CDHLTServer.
#define ILTServer CDHLTServer
#undef g_pLTServer
#define g_pLTServer (static_cast<CDHLTServer *>(LT2COMPAT_SERVER_PTR))
// LT2BaseClass::GetServerDE answers CLTServer*
#define GetServerDE() g_pLTServer

// Die Hard's own OnLinkBroken, CFire's, is a plain member, and Jupiter's ILTBaseClass has a virtual of that
// name, so it is moved aside
#define OnLinkBroken DH_OnLinkBroken

#define ILTModel CDHLTModel

// The game server shell is an LT2 shell, and LT2Compat's bridge supplies what Jupiter's IServerShell adds.
// Die Hard's shell is made by its own CreateServerShell, so a registered host, dh_shellhost.cpp, calls it once the
// engine is up and forwards to it. This base only answers the database's name query, so the class is concrete.
class DHPortServerShell : public LT2ServerShell
{
public:
	virtual const char *_InterfaceImplementation() { return "CGameServerShell"; }
};
#define IServerShell DHPortServerShell


// A saved message, CPlayerObj's client save data, is a read message here
typedef ILTMessage_Read ILTMessage;


// LT2's GetStringData returned char*, which Die Hard assigns to char*, and Jupiter's returns const char*.
// LT2Compat's GetStringData_LT2 keeps the old type.
#define GetStringData(h) GetStringData_LT2(h)

// LT2 had the message calls on ILTCSBase, and Jupiter's are on LT2Compat's CLTCSBase, which adds no data.
// TemplateList.h's Save and Load go through this.

// A temporary as an lvalue, for code that binds a cast's copy to a non const reference.
// It lives to the end of the full expression, as it did in Die Hard's compiler.
template <class T> inline T& DHPort_LValue(T&& t) { return t; }

#define DH_CSBASE(p) ((CLTCSBase *)(ILTCSBase *)(p))



#endif // __DH_PORT_H__
