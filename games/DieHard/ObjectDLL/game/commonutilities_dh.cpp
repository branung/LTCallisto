// Die Hard's CommonUtilities, after NOLF's, with a ground filter and probe, a random vector
// and a reader of "custom.cfg" added.

#include "ltbasedefs.h"
#include "iltcommon.h"
#include "iltmodel.h"
#include "iltphysics.h"
#include "ilttransform.h"
#include "iltmath.h"
#include "iltserver.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#define WAVESTR_LINEAR	"LINEAR"
#define WAVESTR_SINE	"SINE"
#define WAVESTR_SLOWOFF	"SLOWOFF"
#define WAVESTR_SLOWON	"SLOWON"

typedef enum
{
	Wave_Linear=0,
	Wave_Sine,
	Wave_SlowOff,
	Wave_SlowOn,
	NUM_WAVETYPES
} WaveType;

typedef float (*WaveFn)(float val);

inline float WaveFn_Linear(float val);
float WaveFn_Sine(float val);
float WaveFn_SlowOff(float val);
float WaveFn_SlowOn(float val);

// Set by CreateServerShell from the server interface
ILTMath*		g_pMathLT = LTNULL;
ILTModel*		g_pModelLT = LTNULL;
ILTTransform*	g_pTransLT = LTNULL;
ILTPhysics*		g_pPhysicsLT = LTNULL;
// CreateServerShell stores the server interface here as well as in g_pLTServer
extern ILTServer* g_pDHServerDE;

LTBOOL IsMainWorld(HOBJECT hObj)
{
	if (!g_pPhysicsLT) return LTFALSE;

	return (LT_YES == g_pPhysicsLT->IsWorldObject(hObj));
}

// DIEHARD: an intersect filter's return type, LTBOOL in the retail SDK and bool in Jupiter's

bool ObjListFilterFn(HOBJECT hTest, void *pUserData)
{
	// Filters out objects for a raycast.  pUserData is a list of HOBJECTS terminated
	// with a NULL HOBJECT.
	HOBJECT *hList = (HOBJECT*)pUserData;
	while(hList && *hList)
	{
		if(hTest == *hList)
            return LTFALSE;
		++hList;
	}
    return LTTRUE;
}

// The main world, or any world model.
bool GroundFilterFn(HOBJECT hObj, void *pUserData)
{
	if (!IsMainWorld(hObj))
	{
		g_pDHServerDE->Common()->GetObjectType(hObj, (uint32*)&hObj);
		if ((uint32)(uintptr_t)hObj != OT_WORLDMODEL) return LTFALSE;
	}

	return LTTRUE;
}

// Moves *pvPos to the ground below it, looking fDist along y.
void DH_FindGround(LTVector* pvPos, LTFLOAT fDist)
{
	IntersectQuery IQuery;
	IntersectInfo IInfo;

	IQuery.m_Flags		= IGNORE_NONSOLID | INTERSECT_OBJECTS | INTERSECT_HPOLY;
	IQuery.m_FilterFn	= GroundFilterFn;
	IQuery.m_From		= LTVector(pvPos->x, pvPos->y, pvPos->z);
	IQuery.m_To			= LTVector(pvPos->x, pvPos->y + fDist, pvPos->z);

	if (g_pDHServerDE->IntersectSegment(&IQuery, &IInfo))
	{
		pvPos->y = IInfo.m_Point.y;
	}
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

uint16 Color255VectorToWord( LTVector *pVal )
{
    uint16 wColor;

    wColor = ( uint16 )(((( uint32 )pVal->x & 0xFF ) << 8 ) & 0xF800 );
    wColor |= ( uint16 )(((( uint32 )pVal->y & 0xFF ) << 3 ) & 0x07E0 );
    wColor |= ( uint16 )((( uint32 )pVal->z & 0xFF ) >> 3 );

	return wColor;
}

WaveFn GetWaveFn(WaveType waveType)
{
	if(waveType == Wave_Linear)
		return WaveFn_Linear;
	else if(waveType == Wave_Sine)
		return WaveFn_Sine;
	else if(waveType == Wave_SlowOff)
		return WaveFn_SlowOff;
	else
		return WaveFn_SlowOn;
}

WaveType ParseWaveType(char *pStr)
{
	if(stricmp(pStr, WAVESTR_LINEAR) == 0)
	{
		return Wave_Linear;
	}
	else if(stricmp(pStr, WAVESTR_SINE) == 0)
	{
		return Wave_Sine;
	}
	else if(stricmp(pStr, WAVESTR_SLOWOFF) == 0)
	{
		return Wave_SlowOff;
	}
	else if(stricmp(pStr, WAVESTR_SLOWON) == 0)
	{
		return Wave_SlowOn;
	}
	else
	{
		// Default..
		return Wave_Linear;
	}
}

// Inline in Die Hard, and GetWaveFn takes the address of this out of line copy
inline float WaveFn_Linear(float val)
{
	return val;
}

float WaveFn_Sine(float val)
{
	// sin's result is not rounded, because fsin is exact, so WaveFn_Sine(0) is about 5e-16 and not 0.
	// A head bob ramped from it never resets its phase.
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

// A vector with each axis random in [fMin, fMax], into *pvRet, which it answers
LTVector* DH_GetRandomVector(LTVector* pvRet, LTFLOAT fMin, LTFLOAT fMax)
{
	fMax -= fMin;
	// The draws in retail's order, z first, because Clang evaluates arguments left to right
	const float fZ = ((float)rand() / RAND_MAX) * fMax + fMin;
	const float fY = ((float)rand() / RAND_MAX) * fMax + fMin;
	const float fX = ((float)rand() / RAND_MAX) * fMax + fMin;
	pvRet->Init(fX, fY, fZ);
	return pvRet;
}

// The text after the first space of the first line of custom.cfg that
// contains szKey, trailing line breaks and leading spaces removed; LTNULL if
// there is none.
char* DH_GetCustomCfgValue(const char* szKey)
{
	// Static, because GCC turns a returned stack address into a null return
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

