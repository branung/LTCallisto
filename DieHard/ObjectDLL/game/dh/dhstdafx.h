// stdafx.h's preamble, then Die Hard's GameBase.h, so that a Die Hard copy that includes this ahead of stdafx.h
// gets Die Hard's GameBase.
#define WIN32_LEAN_AND_MEAN
#include <stdio.h>
#include <windows.h>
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
#include "Factory.h"
#include "GameButeMgr.h"
#include "GameBase.h"
#include "Destructible.h"
