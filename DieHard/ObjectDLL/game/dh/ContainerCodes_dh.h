// Die Hard's copy of NOLF's ContainerCodes.h. DIEHARD: GetContainerCode and IsLiquid are out of line,
// in ContainerCodes_dh.cpp, and GetContainerCode tests Die Hard's visible user flag, 0x10000.
// It has NOLF's include guard, so a unit that wants Die Hard's includes it ahead of stdafx.h.
// ----------------------------------------------------------------------- //
//
// MODULE  : ContainerCodes.h
//
// PURPOSE : Container code definitions
//
// CREATED : 1/29/98
//
// ----------------------------------------------------------------------- //

#ifndef __CONTAINER_CODES_H__
#define __CONTAINER_CODES_H__

#include "ClientServerShared.h"

#define DEFAULT_BUBBLE_TEXTURE		"SFX\\Particle\\GreySphere_1.dtx"

#define MAX_CONTAINER_VISCOSITY 5000.0f

enum ContainerCode {
	CC_NO_CONTAINER=0,
	CC_WATER,
	CC_CORROSIVE_FLUID,
	CC_ICE,
	CC_FREEZING_WATER,
	CC_POISON_GAS,
	CC_ELECTRICITY,
	CC_ENDLESS_FALL,
	CC_WIND,
	CC_COLDAIR,
	CC_LADDER,
	CC_WEATHER,
	CC_VOLUME,
	CC_FILTER,
	CC_SAFTEY_NET,
	CC_MAX_CONTAINER_CODES
};

// Following are flags used by the Weather container...

#define WFLAG_LIGHT_RAIN	(1<<0)
#define WFLAG_NORMAL_RAIN	(1<<1)
#define WFLAG_HEAVY_RAIN	(1<<2)
#define	WFLAG_LIGHT_SNOW	(1<<3)
#define	WFLAG_NORMAL_SNOW	(1<<4)
#define	WFLAG_HEAVY_SNOW	(1<<5)

#define	WFLAG_RAIN			(WFLAG_LIGHT_RAIN | WFLAG_NORMAL_RAIN | WFLAG_HEAVY_RAIN)
#define	WFLAG_SNOW			(WFLAG_LIGHT_SNOW | WFLAG_NORMAL_SNOW | WFLAG_HEAVY_SNOW)


// DIEHARD: out of line
ContainerCode GetContainerCode(ILTCSBase *pInterface, LTVector vPos);

// DIEHARD: out of line
LTBOOL IsLiquid(ContainerCode code);

inline LTBOOL GetLiquidColorRange(ContainerCode code, LTVector* pvC1, LTVector* pvC2)
{
    if (!IsLiquid(code) || !pvC1 || !pvC2) return LTFALSE;

	switch (code)
	{
		case CC_WATER:
			VEC_SET(*pvC1, 235.0f, 235.0f, 235.0f);
			VEC_SET(*pvC2, 235.0f, 235.0f, 255.0f);
		break;

		case CC_CORROSIVE_FLUID:
			VEC_SET(*pvC2, 200.0f, 200.0f, 0.0f);
			VEC_SET(*pvC2, 255.0f, 255.0f, 0.0f);
		break;

		case CC_FREEZING_WATER:
			VEC_SET(*pvC2, 200.0f, 200.0f, 255.0f);
			VEC_SET(*pvC2, 200.0f, 200.0f, 255.0f);
		break;

		default : break;
	}

    return LTTRUE;
}

inline LTBOOL IsFreeMovement(ContainerCode code)
{
	return(IsLiquid(code) || (code == CC_LADDER));
}

#endif // __CONTAINER_CODES_H__