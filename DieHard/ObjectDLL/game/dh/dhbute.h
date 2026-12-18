// The preamble of the units written against Die Hard's own bute managers: stdafx.h's opening includes without stdafx.h,
// which reaches every NOLF manager and so every Init that Die Hard's one argument Init would leave abstract.
#define DH_BUTEMGR
#define WIN32_LEAN_AND_MEAN
#include <stdio.h>
#include <windows.h>
#include <limits.h>
#include "mfcstub.h"
#include "DebugNew.h"
#include "ltbasedefs.h"
#include "iltserver.h"
#include "iltmessage.h"
#include "ButeMgr.h"
#include "GameButeMgr.h"

// LT2Compat makes g_pLTServer a macro, and CommonUtilities.h declares g_pBaseLT
extern ILTCSBase*	g_pBaseLT;
