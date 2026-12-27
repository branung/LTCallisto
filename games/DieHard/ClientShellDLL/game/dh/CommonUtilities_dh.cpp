// Die Hard's CommonUtilities for the client, after NOLF's CommonUtilities.cpp, whose functions it keeps
// where Die Hard's are NOLF's. IsMainWorld has an out of line copy, WaveFn_SlowOff and WaveFn_SlowOn
// carry WaveFn_Linear's body, a reader of "custom.cfg" is new, and IsLiquid is out of line here.

#include "ltbasedefs.h"
#include "iltcommon.h"
#include "iltmodel.h"
#include "iltphysics.h"
#include "ilttransform.h"
#include "iltmath.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "iltclient.h"
extern ILTClient* g_pLTClient;
#include "ContainerCodes.h"

typedef float (*WaveFn)(float val);

inline float WaveFn_Linear(float val);
float WaveFn_Sine(float val);
float WaveFn_SlowOff(float val);
float WaveFn_SlowOn(float val);

ILTMath*		g_pMathLT = LTNULL;
ILTModel*		g_pModelLT = LTNULL;
ILTTransform*	g_pTransLT = LTNULL;
ILTPhysics*		g_pPhysicsLT = LTNULL;

LTBOOL IsMainWorld(HOBJECT hObj)	// Other units call it
{
	if (!g_pPhysicsLT) return LTFALSE;

	return (LT_YES == g_pPhysicsLT->IsWorldObject(hObj));
}

int GetRandom(int lo, int hi)
{
	if ((hi - lo + 1) == 0)		// check for divide-by-zero case
	{
		if (rand() & 1) return(lo);
		else return(hi);
	}

	return((rand() % (hi - lo + 1)) + lo);
}

float GetRandom(float min, float max)
{
	float randNum = (float)rand() / RAND_MAX;
	float num = min + (max - min) * randNum;
	return num;
}

inline float WaveFn_Linear(float val)
{
	return val;
}

float WaveFn_Sine(float val)
{
	// sin's result is not rounded: the x87 runs at 24 bits here, which rounds
	// val*PI + PI/2 and 1 - sin to floats, but fsin's result is exact, so
	// WaveFn_Sine(0) is about 5e-16 and not 0. A head bob ramped from it
	// never resets its phase.
	const float d = val * MATH_PI + MATH_HALFPI;
	return (float)(1.0 - sin((double)d)) * 0.5f;
}

float WaveFn_SlowOff(float val)
{
	if(val < 0.5f)
		return WaveFn_Linear(val);
	else
		return WaveFn_Sine(val);
}

float WaveFn_SlowOn(float val)
{
	if(val < 0.5f)
		return WaveFn_Sine(val);
	else
		return WaveFn_Linear(val);
}

void Color255WordToVector( uint16 wVal, LTVector *pVal )
{
	// For red, divide by 11 bits then multiply by 8 bits and divide by 5 bits = divide by 8 bits...
    pVal->x = ( LTFLOAT )(( wVal & 0xF800 ) >> 8 );

	// For green, divide by 5 bits, multiply by 8 bits, divide by 6 bits = divide by 3 bits.
    pVal->y = ( LTFLOAT )(( wVal & 0x07E0 ) >> 3 );

	// For blue, divide by 5 bits, multiply by 8 bits = multiply by 3 bits
    pVal->z = ( LTFLOAT )(( wVal & 0x001F ) << 3 );
}

// The text after the first space of the first line of custom.cfg that contains szKey,
// trailing line breaks and leading spaces removed; LTNULL if there is none
char* DH_GetCustomCfgValue(const char* szKey)
{
	// Retail returns a pointer into its stack buffer, which GCC turns into a null return, so static
	static char szLine[100];

	FILE* fp = fopen("custom.cfg", "r");
	if (!fp) return LTNULL;

	while (fgets(szLine, 100, fp))
	{
		if (strstr(szLine, szKey))
		{
			fclose(fp);

			char* pValue = strchr(szLine, ' ');
			if (!pValue) return LTNULL;

			int nLen = strlen(szLine);
			while (szLine[nLen - 1] == '\n' || szLine[nLen - 1] == '\r')
			{
				szLine[--nLen] = '\0';
				if (!nLen) break;
			}

			while (*pValue && isspace(*pValue))
			{
				pValue++;
			}

			return pValue;
		}
	}

	fclose(fp);
	return LTNULL;
}

// DIEHARD: out of line in Die Hard; NOLF's body
LTBOOL IsLiquid(ContainerCode code)
{
	return DieHard_IsLiquidInline(code);
}
