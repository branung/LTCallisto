// Angle helpers NOLF does not have: the yaw of a forward vector, its pitch, the yaw of an object,
// an angle wrapped into [0, 2 pi], and the signed difference of two angles

#include <math.h>
#include "ltbasedefs.h"
#include "iltclient.h"


#define DH_MATH_PI		3.1415927f
#define DH_MATH_CIRCLE	6.2831855f

// The axes: right (1,0,0), up (0,1,0), forward (0,0,1)
static LTVector s_vRight(1.0f, 0.0f, 0.0f);
static LTVector s_vUp(0.0f, 1.0f, 0.0f);
static LTVector s_vForward(0.0f, 0.0f, 1.0f);

float DieHard_WrapAngle(float fAngle);

// VEC_DOT, not LTVector::Dot: the macro's products come in retail's z, y, x order
float DieHard_VectorYaw(LTVector* pForward)
{
	float fYaw = (float)acos(VEC_DOT(s_vForward, *pForward));
	if (pForward->x < 0.0f)
	{
		fYaw = -fYaw;
	}

	return DieHard_WrapAngle(fYaw);
}

// VEC_DOT, as DieHard_VectorYaw
float DieHard_VectorPitch(LTVector* pForward)
{
	return (float)asin(VEC_DOT(s_vUp, *pForward));
}

float DieHard_GetObjectYaw(HOBJECT hObj)
{
	LTRotation rRot;
	g_pLTClient->GetObjectRotation(hObj, &rRot);

	LTVector vU, vR, vF;
	g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

	return DieHard_VectorYaw(&vF);
}

// An angle into [0, 2 pi], at most a hundred steps in all; a NaN or anything past
// a thousand radians comes back as 0
float DieHard_WrapAngle(float fAngle)
{
	bool bBad = fabs(fAngle) > 1000.0 ||
		*(uint32*)&fAngle == 0x7fc00000 || *(uint32*)&fAngle == 0xffc00000;
	if (bBad)
	{
		return 0.0f;
	}

	int nCount = 100;

	while (fAngle > DH_MATH_CIRCLE && nCount)
	{
		fAngle -= DH_MATH_CIRCLE;
		nCount--;
	}

	while (1)
	{
		if (!(fAngle < 0.0f) || !nCount)
		{
			return fAngle;
		}

		fAngle += DH_MATH_CIRCLE;
		nCount--;
	}
}

// The signed difference from one angle to another, in (-pi, pi]
float DieHard_AngleDiff(float fFrom, float fTo)
{
	fFrom	= DieHard_WrapAngle(fFrom);
	fTo		= DieHard_WrapAngle(fTo);

	float fDiff = fTo - fFrom;
	if (fDiff > DH_MATH_PI)
	{
		return (fTo - DH_MATH_CIRCLE) - fFrom;
	}
	else if (fDiff < -DH_MATH_PI)
	{
		return (fTo + DH_MATH_CIRCLE) - fFrom;
	}

	return fDiff;
}
