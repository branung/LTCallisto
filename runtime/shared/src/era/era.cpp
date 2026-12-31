// The era sets, and the lookup EngineEra drives (era/era.h)

#include "bdefs.h"

#include "era/era.h"

extern int32 g_nEngineEra;   // engine_vars.cpp

// Indexed by EngineEraId. A null entry is Jupiter's routine
static const EraImplSet s_aEraSets[ENGINE_ERA_COUNT] =
{
	{ "Jupiter", LTNULL, LTNULL, LTNULL, LTNULL, LTNULL },
	// Retail Shogo's world walk, off unless LT1CollideWithWorld. LT1's physics step, off unless LT1MotionStep.
	// LT1 25.1's object mover, off unless LT1ObjectPass.
	{ "LT1",     era_lt1_CollideWithWorld, era_lt1_CalcMotion,
	             era_lt1_MoveObject, era_lt1_ChangeObjectDimensions, era_lt1_RotateWorldModel },
	// KISS's world walk, off unless LT1_5CollideWithWorld. LT1's physics step, off unless LT1MotionStep
	{ "LT1.5",   era_lt1_5_CollideWithWorld, era_lt1_CalcMotion, LTNULL, LTNULL, LTNULL },
	// LT 2.2's world walk, off unless LT2CollideWithWorld
	{ "LT2",     era_lt2_CollideWithWorld, LTNULL, LTNULL, LTNULL, LTNULL },
	// Die Hard's physics step: the server's off unless LT2_5MotionStep, the client's off unless LT2_5CalcMotionX87.
	// Its walk and object pass are Jupiter's, under the LT2_5 knobs
	{ "LT2.5",   LTNULL, era_lt2_5_CalcMotion, LTNULL, LTNULL, LTNULL },
};

const EraImplSet &era_Get()
{
	const int32 nEra = g_nEngineEra;
	if (nEra >= 0 && nEra < ENGINE_ERA_COUNT)
		return s_aEraSets[nEra];

	// A value no build knows uses Jupiter's routines, with one line saying so rather than an index past the table
	static int32 s_nWarned = 0;
	if (s_nWarned != nEra)
	{
		s_nWarned = nEra;
		dsi_ConsolePrint("EngineEra %d is not an era this build knows; using Jupiter's routines", nEra);
	}
	return s_aEraSets[ENGINE_ERA_JUPITER];
}
