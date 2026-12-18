// The LT2.5 set's CalcMotion: Die Hard's physics step, which motion.cpp's CalcMotion reaches through the set EngineEra 4 selects.
// On the server it is Die Hard's server step, LT1's integrator in Jupiter's signature, off unless LT2_5MotionStep.
// On the client it hands the step to CalcMotionLT2_5X87, off unless LT2_5CalcMotionX87.
// Its friction branch multiplies by 1/k and divides by k*k, as Die Hard does

#include "bdefs.h"

#include "de_world.h"
#include "de_objects.h"
#include "motion.h"
#include "era/era.h"

extern int32 g_bLT2_5CalcMotionX87;
extern int32 g_bLT2_5MotionStep;


bool era_lt2_5_CalcMotion(MotionInfo *pInfo, LTObject *pObj, LTVector &dr, LTVector &v, LTVector &a,
	bool bApplyGravity, float dt)
{
#ifdef DE_CLIENT_COMPILE
	if (!g_bLT2_5CalcMotionX87)
		return false;
	CalcMotionLT2_5X87(pInfo, pObj, dr, v, a, bApplyGravity, dt);
	return true;
#else
	if (!g_bLT2_5MotionStep)
		return false;
#endif

	LTVector force(0.0f, 0.0f, 0.0f);
	LTVector q, tangent, slopeAccel, vel, objectNormal;
	const LTVector *n;
	float d, fClip, fTemp, fForceDot;
	float fExp, fK, fInvK;
	float velocityMagSqr, accelMagSqr;
	bool bFriction;

	bFriction = false;
	velocityMagSqr = v.MagSqr();
	accelMagSqr = a.MagSqr();

	// Stop objects that are moving very slowly.
	if (velocityMagSqr < 0.1f)
	{
		v.Init();
		velocityMagSqr = 0.0f;
	}

	if (accelMagSqr < 0.1f)
	{
		a.Init();
		accelMagSqr = 0.0f;
	}

	dr.Init();

	if (bApplyGravity)
	{
		if (pObj->m_pStandingOn)
		{
			// Try to disable their physics.
			if (velocityMagSqr < 0.1f && accelMagSqr < 0.1f)
			{
				pObj->m_Velocity.Init();
				pObj->m_Acceleration.Init();
				pObj->m_InternalFlags &= ~IFLAG_APPLYPHYSICS;
				return true;
			}

			if (pObj->m_pNodeStandingOn)
			{
				n = &pObj->m_pNodeStandingOn->GetPlane()->m_Normal;
			}
			else
			{
				n = &objectNormal;
				objectNormal = -pInfo->m_UnitForce;
			}

			// Slide the acceleration along the plane.
			if (accelMagSqr > 0.001f)
			{
				q = n->Cross(a);
				if (q.MagSqr() > 0.1f)
				{
					q.Norm();
					slopeAccel = q.Cross(*n);
					a = slopeAccel * (float)sqrt(accelMagSqr);
				}
			}

			if (velocityMagSqr > 0.001f)
			{
				q = n->Cross(v);
				if (q.MagSqr() > 0.001f)
				{
					q.Norm();
					tangent = q.Cross(*n);
				}
				else
				{
					tangent.Init();
				}

				d = v.Dot(*n);
				if (d < 0.001f)
				{
					if (tangent.MagSqr() < 0.001)
					{
						v.Init();
						velocityMagSqr = 0.0f;
					}
					else
					{
						if (d <= -10.0f)
						{
							fClip = d + 10.0f;
							LTVector vTemp = *n * fClip;
							v -= vTemp;
							velocityMagSqr = v.MagSqr();
						}

						fTemp = tangent.Dot(v);
						vel = tangent * fTemp;
						fTemp = vel.MagSqr();
						if (fTemp > 1.0f)
						{
							bFriction = true;
						}
						else
						{
							v.Init();
							velocityMagSqr = 0.0f;
						}
					}
				}

				if (velocityMagSqr >= 0.1f && pInfo->m_ForceMag > 0.001f)
				{
					fForceDot = pInfo->m_Force.Dot(*n);
					if (fForceDot < pInfo->m_SlideRatio * pInfo->m_ForceMag)
					{
						LTVector vTemp = *n * fForceDot;
						force += vTemp;
					}
					else
					{
						force += pInfo->m_Force;
					}
				}
			}
		}
		else
		{
			force = pInfo->m_Force;
		}
	}
	else if (velocityMagSqr < 0.1f && accelMagSqr < 0.1f)
	{
		pObj->m_Velocity.Init();
		pObj->m_Acceleration.Init();
		pObj->m_InternalFlags &= ~IFLAG_APPLYPHYSICS;
		return true;
	}

	a += force;

	fK = pObj->m_FrictionCoefficient;
	if (bFriction && fK > 0.0f)
	{
		// When v is the object's own velocity, as it usually is on the server, the store below changes it before dr reads it
		fExp = (float)exp(-(fK * dt));
		fInvK = 1.0f / fK;
		pObj->m_Velocity = a * fInvK + (v - a * fInvK) * fExp;
		LTVector vTemp = v * fK;
		dr = a * fInvK * dt + (vTemp - a) * (1.0f - fExp) / (fK * fK);
	}
	else
	{
		dr = v * dt + a * (dt * dt * 0.25f);
		pObj->m_Velocity += a * dt;
		v = pObj->m_Velocity;
	}
	return true;
}
