// NOLF's Shared/CommonUtilities.h for Die Hard's object units, without NOLF's server shell and managers,
// whose layouts of Die Hard's classes would clash. The interface globals carry Die Hard's types.

#ifndef __COMMON_UTILITIES_H__
#define __COMMON_UTILITIES_H__

#include "ltbasetypes.h"
#include "iltcommon.h"
#include "iltmodel.h"
#include "iltphysics.h"
#include "ilttransform.h"

#define ARRAY_LEN(array) (sizeof((array)) / sizeof((array)[0]))

#define WAVESTR_LINEAR	"LINEAR"
#define WAVESTR_SINE	"SINE"
#define WAVESTR_SLOWOFF	"SLOWOFF"
#define WAVESTR_SLOWON	"SLOWON"

#define DEFAULT_STAIRSTEP_HEIGHT	32.0

extern ILTMath*			g_pMathLT;
extern ILTModel*		g_pModelLT;
extern ILTTransform*	g_pTransLT;
extern ILTPhysics*		g_pPhysicsLT;
extern ILTCSBase*		g_pBaseLT;

LTBOOL IsMainWorld(HOBJECT hObj);	// out of line (commonutilities_dh.cpp)

typedef enum
{
	Wave_Linear=0,
	Wave_Sine,
	Wave_SlowOff,
	Wave_SlowOn,
	NUM_WAVETYPES
} WaveType;

typedef float (*WaveFn)(float val);

float WaveFn_Linear(float val);
float WaveFn_Sine(float val);
float WaveFn_SlowOff(float val);
float WaveFn_SlowOn(float val);
WaveFn GetWaveFn(WaveType type);
WaveType ParseWaveType(char *pStr);	// char*, as Die Hard defines it

uint16 Color255VectorToWord( LTVector *pVal );
void Color255WordToVector( uint16 wVal, LTVector *pVal );

int GetRandom();
int GetRandom(int range);
int GetRandom(int lo, int hi);
float GetRandom(float min, float max);

uint8 CompressRotationByte(ILTCommon *pCommon, LTRotation *pRotation);
void UncompressRotationByte(ILTCommon *pCommon, uint8 rot, LTRotation *pRotation);

class CButeMgr;
void ButeToConsoleFloat( CButeMgr &bute, const char *pszButeTag, const char *pszButeAttr, const char *pszConsoleVar );
void ButeToConsoleString( CButeMgr &bute, const char *pszButeTag, const char *pszButeAttr, const char *pszConsoleVar );
void ConsoleToButeFloat( CButeMgr &bute, const char *pszButeTag, const char *pszButeAttr, const char *pszConsoleVar );
void ConsoleToButeString( CButeMgr &bute, const char *pszButeTag, const char *pszButeAttr, const char *pszConsoleVar );

#endif // __COMMON_UTILITIES_H__
