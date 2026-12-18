// Die Hard's copy of NOLF's ClientSFX.cpp, with Die Hard's edits marked DIEHARD:
#pragma auto_inline(off)

// ----------------------------------------------------------------------- //
//
// MODULE  : CClientSFX.cpp
//
// PURPOSE : CClientSFX - Base class for client-side sfx objects - Implementation
//
// CREATED : 10/21/97
//
// ----------------------------------------------------------------------- //

#include "stdafx.h"
#include "ClientSFX.h"

BEGIN_CLASS(CClientSFX)
END_CLASS_DEFAULT_FLAGS(CClientSFX, BaseClass, NULL, NULL, CF_HIDDEN)

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CClientSFX::CClientSFX
//
//	PURPOSE:	Initialize id data member
//
// ----------------------------------------------------------------------- //

#pragma auto_inline(on)
CClientSFX::CClientSFX(uint8 nType) : BaseClass(nType)
{
}
#pragma auto_inline(off)
