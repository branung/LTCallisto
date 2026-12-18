// The x87 precision Die Hard had: 53 bits from a world's load until its first rendered frame, and D3D's 24
// bits after it. The engine says which through the LT2_5Fpu53 console variable, under LT2_5LoadPrecision.
#ifndef __PORT_FPU_DH_H__
#define __PORT_FPU_DH_H__


#include <math.h>

inline bool DH_PortFpu53()
{
	// The engine creates the variable at the first world load and keeps it.
	static HCONVAR s_hVar = LTNULL;
	if (!s_hVar)
		s_hVar = g_pLTServer->GetGameConVar("LT2_5Fpu53");
	return s_hVar && g_pLTServer->GetVarValueFloat(s_hVar) != 0.0f;
}

// The static CRT's acos keeps the caller's precision and computes fpatan(sqrt((1 + x) * (1 - x)), x).
// In play each step rounds to 24 bits, so a correctly rounded acos cast to a float differs now and then.
inline double DH_PortAcos(double x, bool b53)
{
	if (b53)
		return atan2(sqrt((1.0 + x) * (1.0 - x)), x);
	const float fx = (float)x;
	const float fRoot = sqrtf((1.0f + fx) * (1.0f - fx));
	return atan2((double)fRoot, (double)fx);
}

// (x * MATH_PI) / 180.0f as Die Hard computes it, a multiply by the float 1/180 at the current precision.
// A plain float division gives some spawn angles a different last bit.
inline LTFLOAT DH_PortDegToRad(LTFLOAT x)
{
	const LTFLOAT fInv180 = 1.0f / 180.0f;
	if (DH_PortFpu53())
		return (LTFLOAT)(((double)x * (double)MATH_PI) * (double)fInv180);
	return (x * MATH_PI) * fInv180;
}


#endif // __PORT_FPU_DH_H__
