
#include "bdefs.h"
#include "de_objects.h"
#include "de_world.h"
#include "motion.h"
#include "era_vars.h"
#include "era/era.h"

// Reimplementation of LT1's CalcMotion for a standing object
// It differs from Jupiter's in three ways:
// 1) An object moving away from its plane still gets only the force's normal part on a shallow plane, not the whole force
// 2) The velocity clip and zeroing change only a copy used for this step's movement. The object's own velocity keeps them only when friction applies,
// where LT1 keeps them either way. LT1MotionStep, the era set's whole step, does what LT1 does
// 3) LT1's thresholds decide when no force is applied: almost no speed, too little speed along the plane, or little speed left after the clip
static void LT1StandingMotion(MotionInfo *pInfo, LTObject *pObj, const LTVector &vForce,
	LTVector &dr, LTVector &v, LTVector &a, float dt, float velocityMagSqr, float accelMagSqr)
{
	const LTVector *pPlaneNormal;
	LTVector objectNormal;
	if (pObj->m_pNodeStandingOn)
		pPlaneNormal = &pObj->m_pNodeStandingOn->GetPlane()->m_Normal;
	else
	{
		// Standing on another object, so the plane is taken as opposite to gravity
		objectNormal = -pInfo->m_UnitForce;
		pPlaneNormal = &objectNormal;
	}

	// The acceleration turned into the plane, keeping its size
	if (accelMagSqr > 0.001f)
	{
		LTVector vSide = a.Cross(*pPlaneNormal);
		const float fSideMagSqr = vSide.MagSqr();
		if (fSideMagSqr > 0.1f)
		{
			vSide *= 1.0f / sqrtf(fSideMagSqr);
			a = pPlaneNormal->Cross(vSide) * sqrtf(accelMagSqr);
		}
	}

	LTVector vStepVel = v; // The velocity this step integrates
	LTVector vAppliedForce(0.0f, 0.0f, 0.0f);
	LTBOOL bFriction = LTFALSE;
	if (velocityMagSqr > 0.001f)
	{
		LTVector vAlongPlane(0.0f, 0.0f, 0.0f); // The velocity's direction along the plane
		LTVector vSide = vStepVel.Cross(*pPlaneNormal);
		const float fSideMagSqr = vSide.MagSqr();
		if (fSideMagSqr > 0.001f)
		{
			vSide *= 1.0f / sqrtf(fSideMagSqr);
			vAlongPlane = pPlaneNormal->Cross(vSide);
		}
		float fNormalSpeed = pPlaneNormal->Dot(vStepVel); // Negative when moving into the plane
		LTBOOL bConsiderForce = LTTRUE;
		if (fNormalSpeed < 0.001f)
		{
			bConsiderForce = LTFALSE;
			if (vAlongPlane.MagSqr() >= 0.001f)
			{
				// Speed into the plane beyond 10 is clipped
				if (fNormalSpeed <= -10.0f)
				{
					vStepVel -= *pPlaneNormal * (fNormalSpeed + 10.0f);
					velocityMagSqr = vStepVel.MagSqr();
				}
				const float fPlaneSpeed = vStepVel.Dot(vAlongPlane);
				if ((vAlongPlane * fPlaneSpeed).MagSqr() > 1.0f)
				{
					bFriction = LTTRUE;
					bConsiderForce = LTTRUE;
				}
			}
			if (!bConsiderForce)
				vStepVel.Init();
		}
		// A steep enough plane takes the whole force, a shallow one only its normal part
		if (bConsiderForce && velocityMagSqr >= 0.1f && pInfo->m_ForceMag > 0.001f)
		{
			const float fForceAlongNormal = pPlaneNormal->Dot(vForce);
			if (pInfo->m_SlideRatio * pInfo->m_ForceMag <= fForceAlongNormal)
				vAppliedForce = vForce;
			else
				vAppliedForce = *pPlaneNormal * fForceAlongNormal;
		}
	}
	a += vAppliedForce;

	// LT2_5CalcMotionInPlace: Die Hard's v is the object's own velocity, so the clip and zeroing stay in it,
	// and the friction branch computes the move from the velocity it has just stored
	const bool bInPlace = g_bLT2_5CalcMotionInPlace && &v == &pObj->m_Velocity;

	if (bFriction && pObj->m_FrictionCoefficient > 0.0f)
	{
		const float fFriction = pObj->m_FrictionCoefficient;
		const float fDecay = (float)exp(-fFriction * dt);
		const LTVector vTerminalVel = a / fFriction; // The velocity friction settles at
		if (bInPlace)
		{
			pObj->m_Velocity = (vStepVel - vTerminalVel) * fDecay + vTerminalVel;
			dr = vTerminalVel * dt + (pObj->m_Velocity * fFriction - a) * ((1.0f - fDecay) / fFriction / fFriction);
		}
		else
		{
			dr = vTerminalVel * dt + (vStepVel * fFriction - a) * ((1.0f - fDecay) / fFriction / fFriction);
			pObj->m_Velocity = (vStepVel - vTerminalVel) * fDecay + vTerminalVel;
		}
		v = pObj->m_Velocity;
	}
	else if (bInPlace)
	{
		dr = vStepVel * dt + a * (dt * dt * 0.5f * 0.5f);
		pObj->m_Velocity = vStepVel + a * dt;
		v = pObj->m_Velocity;
	}
	else
	{
		dr = vStepVel * dt + a * (dt * dt * 0.5f * 0.5f);
		// LT1 clips the velocity in place, so where that's the object's own (the client's movement object)
		// the object keeps the clip, and this copy doesn't. The era set's step (LT1MotionStep) is LT1's,
		// and LT1StandVelStore, which stood in for it here, is retired
		pObj->m_Velocity += a * dt;
		v = pObj->m_Velocity;
	}
}

//*
// ----------------------------------------------------------------------- //
// Returns the vector that the physics would have the object move by.
// ----------------------------------------------------------------------- //
void CalcMotion
(
    MotionInfo* pInfo,
    LTObject*   pObj,           //the object
    LTVector&   dr,             //displacement
    LTVector&   v,              //velocity
    LTVector&   a,              //acceleration
    const bool  bApplyGravity,
    const float dt              //time step
)
{
	LTVector velocityDelta, accelDelta;
	LTVector q, slopeVel, slopeAccel, vel;
	const LTVector *n;
	LTVector objectNormal, vTemp, vTemp2;

	float fExp;
	float timeIntegral;
	float velocityMagSqr, accelMagSqr;
	LTBOOL bFriction;

	// The era set's step when EngineEra selects one and it takes the step. Jupiter falls through, untouched
	if (EraCalcMotionFn pEraStep = era_Get().m_pCalcMotion)
	{
		if (pEraStep(pInfo, pObj, dr, v, a, bApplyGravity, dt))
			return;
	}

	// LT2MotionStep: LT1's step, with no era set to select it
	if (g_bLT2MotionStep && era_lt1_CalcMotion(pInfo, pObj, dr, v, a, bApplyGravity, dt))
		return;

	bFriction = LTFALSE;
	timeIntegral = dt * dt * 0.5f;	
	velocityMagSqr = v.MagSqr();
	accelMagSqr = a.MagSqr();

	// [KLS - 3/12/02] - Added support for per-object force override...

	LTVector vForce = pObj->GetGlobalForceOverride();
	
	// If the global force override is zero, use the MotionInfo force...

	if (LTVector(0.0, 0.0, 0.0) == vForce)
	{
		vForce = pInfo->m_Force;
	}

	/* 
	// Debug variables
	LTVector vOldAccel, vOldVel, vOldPos;
	vOldAccel = a;
	vOldVel = v;
	vOldPos = pObj->GetPos();
	//*/

	// Stop objects that are moving very slowly...
	if(velocityMagSqr < 0.1f )
	{
		v.Init();
		velocityMagSqr = 0;
	}

	if( accelMagSqr < 0.1f )
	{
		a.Init();
		accelMagSqr = 0;
	}

	// Zero out the displacement to start with.
	dr.Init();

	// Update objects affected by gravity...
	if(bApplyGravity)
	{
		// Add friction to objects standing on something...
		if(pObj->m_pStandingOn)
		{
			// Try to disable their physics.
			if( velocityMagSqr < 0.1f && accelMagSqr < 0.1f )
			{
				pObj->m_Velocity.Init();
				pObj->m_Acceleration.Init();
				pObj->m_InternalFlags &= ~IFLAG_APPLYPHYSICS;
				return;
			}
			else if (g_bLT1CalcMotion)
			{
				LT1StandingMotion(pInfo, pObj, vForce, dr, v, a, dt, velocityMagSqr, accelMagSqr);
				return;
			}
			else
			{
				// Check if object on world geometry...
				if( pObj->m_pNodeStandingOn )
				{
					// Calculate vector parallel to plane...
					n = &pObj->m_pNodeStandingOn->GetPlane()->m_Normal;
				}
				else
				{
					// Object standing on another object, so assume opposite to gravity...
					n = &objectNormal;
					objectNormal = -pInfo->m_UnitForce;
				}

				// LT1StandClip: LT1 takes the velocity into the plane beyond 10 out of a standing object each frame,
				// which turns a walk up a ramp along the slope
				if (g_bLT1StandClip)
				{
					const float d = v.Dot(*n);
					if (d <= -10.0f)
					{
						const LTVector vClip = *n * (d + 10.0f);
						v -= vClip;
						if (&v != &pObj->m_Velocity)
							pObj->m_Velocity -= vClip;
					}
				}

				// Calculate the acceleration including the force
				LTVector vAccelWithForce = a + vForce;

				// If we're on a slope that's at enough of an angle, allow it to slide
				LTVector vForceDir = vForce;
				vForceDir.Norm();
				if (vForceDir.Dot(*n) > pInfo->m_SlideRatio)
				{
					float fAccelMag = vAccelWithForce.Mag();
					a = vAccelWithForce - *n * n->Dot(vAccelWithForce);

					// Don't allow it to accelerate up the slope..
					float fAccelDotForce = a.Dot(vForceDir);
					if (fAccelDotForce < 0.0f)
					{
						a -= vForceDir * fAccelDotForce;
					}
					
					a.Norm(fAccelMag);

					// dsi_ConsolePrint("Steep");
				}				
				else
				{
					// Figure out what our new velocity would be if only the force was used (i.e. are they jumping?)
					LTVector vNewVel = v + vForce * dt;
					// If we're going to be moving away from the plane, use the full force
					if (vNewVel.Dot(*n) > 0.01f)
					{
						a = vAccelWithForce;
						// dsi_ConsolePrint("Jump");
					}
					// If the acceleration without the force isn't moving into the surface, project it there
					else if (a.Dot(*n) > 0.01f)
					{
						float fAccelMag = a.Mag();
						a -= *n * (n->Dot(a) + 1.0f);
						a.Norm(fAccelMag);

						bFriction = LTTRUE;

						// LT1 adds the force here too, see below
						if (g_bLT1StandGravity)
							a += *n * n->Dot(vForce);

						// dsi_ConsolePrint("Downhill");
					}
					else
					{
						bFriction = LTTRUE;

						// LT1 keeps gravity's into-plane part on a standing object, and Jupiter drops it.
						// Without it the move never reaches the floor and the object flickers on and off the ground
						if (g_bLT1StandGravity)
							a += *n * n->Dot(vForce);

						// dsi_ConsolePrint("Walk");
					}
				}
			}
		}
		// Otherwise just apply gravity
		else
		{
			a += vForce;
			// dsi_ConsolePrint("Fall");
		}
	}
	// If there's no gravity and they aren't moving, then disable their physics
	else if( velocityMagSqr < 0.1f && accelMagSqr < 0.1f )
	{
		pObj->m_Velocity.Init();
		pObj->m_Acceleration.Init();
		pObj->m_InternalFlags &= ~IFLAG_APPLYPHYSICS;
		return;
	}

	// If friction
	// new velocity is given by:		v = ( a / k ) + ( v_0 - a / k ) * exp( -k * t )
	// new position is given by:		x = x_0 + ( a / k ) * t + ( k * v_0 - a ) * ( 1 - exp( -k * t )) / k^2
	if( bFriction && pObj->m_FrictionCoefficient > 0.0f )
	{
		// Velocity...
		fExp = ( float )exp( -pObj->m_FrictionCoefficient * dt );
		vTemp = a / pObj->m_FrictionCoefficient;
		vTemp2 = v - vTemp;
		vTemp2 *= fExp;
		vel = vTemp2 + vTemp;

		// Position delta...
		dr = vTemp * dt;
		vTemp = v * pObj->m_FrictionCoefficient;
		vTemp -= a;
		vTemp *= (( 1.0f - fExp ) / pObj->m_FrictionCoefficient / pObj->m_FrictionCoefficient);
		dr += vTemp;
		pObj->m_Velocity = vel;
		v = pObj->m_Velocity;
	}
	// If no friction
	// new velocity is given by:	v = v_0 + a * t
	// new position is given by:	x = x_0 + v_0 * t + .5 * a * t^2
	else
	{
		// Find the change in velocity...
		velocityDelta = a * dt;

		// Position delta...
		dr = v * dt;

		vTemp = a * (timeIntegral * 0.5f);
		dr += vTemp;

		// Add the final velocity to the new velocity.
		pObj->m_Velocity += velocityDelta;
		v = pObj->m_Velocity;
	}

	/*
	// Show debug information, filtering out the server-side player object
	if(bApplyGravity)
	{
		dsi_ConsolePrint("Old - A:<%7.1f,%7.1f,%7.1f> V:<%7.1f,%7.1f,%7.1f> P:<%7.1f,%7.1f,%7.1f>",
			VEC_EXPAND(vOldAccel), VEC_EXPAND(vOldVel), VEC_EXPAND(vOldPos));

		LTVector vNewAccel, vNewVel, vNewPos;
		vNewAccel = a;
		vNewVel = v;
		vNewPos = vOldPos + dr;

		dsi_ConsolePrint("New   - A:<%7.1f,%7.1f,%7.1f> V:<%7.1f,%7.1f,%7.1f> P:<%7.1f,%7.1f,%7.1f>",
			VEC_EXPAND(vNewAccel), VEC_EXPAND(vNewVel), VEC_EXPAND(vNewPos));
	}
	//*/

	return;
}

// ----------------------------------------------------------------------- //
// Die Hard's client CalcMotion in its own order of operations, reached through the LT2.5 era set under LT2_5CalcMotionX87.
// Die Hard's FPU runs at 24 bits, so each operation rounds to a float as this file's float arithmetic does,
// and what has to match is the order: the dot products, the cross products' squared lengths and the multiplies by 1/k
// ----------------------------------------------------------------------- //
namespace
{
	// A.Cross(B) in Die Hard's order
	inline LTVector DHX87Cross(const LTVector &A, const LTVector &B)
	{
		return LTVector(B.y * A.z - B.z * A.y, B.z * A.x - A.z * B.x, B.x * A.y - B.y * A.x);
	}

	// x*x + y*y + z*z
	inline float DHX87SumXYZ(const LTVector &p) { return (p.x * p.x + p.y * p.y) + p.z * p.z; }

	// A cross product's squared length, summed x, z, y
	inline float DHX87SqrXZY(const LTVector &c) { return (c.x * c.x + c.z * c.z) + c.y * c.y; }

	// p.x*n.x + n.z*p.z + n.y*p.y, the order every dot product here takes
	inline float DHX87DotXZY(const LTVector &p, const LTVector &n) { return (p.x * n.x + n.z * p.z) + n.y * p.y; }

	// Norm(1.0f), as a multiply by 1/|p|
	inline void DHX87Norm1(LTVector &p)
	{
		const float m = sqrtf(DHX87SumXYZ(p));
		if (m != 0.0f)
		{
			const float inv = 1.0f / m;
			p.x = inv * p.x; p.y = inv * p.y; p.z = inv * p.z;
		}
	}

	inline LTVector DHX87Scale(const LTVector &p, float s) { return LTVector(s * p.x, s * p.y, s * p.z); }
}

void CalcMotionLT2_5X87
(
	MotionInfo* pInfo,
	LTObject*   pObj,
	LTVector&   dr,
	LTVector&   v,
	LTVector&   a,
	const bool  bApplyGravity,
	const float dt
)
{
	const float fEps = 0.1f, fSmall = 0.001f;
	LTVector force(0.0f, 0.0f, 0.0f);
	bool bFriction = false;

	float velMagSqr = DHX87SumXYZ(v);
	float accMagSqr = DHX87SumXYZ(a);
	if (!(velMagSqr >= fEps)) { v.Init(); velMagSqr = 0.0f; }
	if (!(accMagSqr >= fEps)) { a.Init(); accMagSqr = 0.0f; }
	dr.Init();

	if (!bApplyGravity)
	{
		if (!(velMagSqr >= fEps) && !(accMagSqr >= fEps))
		{
			pObj->m_Velocity.Init();
			pObj->m_Acceleration.Init();
			pObj->m_InternalFlags &= ~IFLAG_APPLYPHYSICS;
			return;
		}
	}
	else if (!pObj->m_pStandingOn)
	{
		force = pInfo->m_Force;
	}
	else
	{
		if (!(velMagSqr >= fEps) && !(accMagSqr >= fEps))
		{
			pObj->m_Velocity.Init();
			pObj->m_Acceleration.Init();
			pObj->m_InternalFlags &= ~IFLAG_APPLYPHYSICS;
			return;
		}

		LTVector objectNormal;
		const LTVector *n;
		if (pObj->m_pNodeStandingOn)
			n = &pObj->m_pNodeStandingOn->GetPlane()->m_Normal;
		else
		{
			objectNormal = LTVector(-pInfo->m_UnitForce.x, -pInfo->m_UnitForce.y, -pInfo->m_UnitForce.z);
			n = &objectNormal;
		}

		// Slide the acceleration along the plane, keeping its size
		if (accMagSqr > fSmall)
		{
			LTVector c = DHX87Cross(*n, a);
			if (DHX87SqrXZY(c) > fEps)
			{
				DHX87Norm1(c);
				a = DHX87Scale(DHX87Cross(c, *n), sqrtf(accMagSqr));
			}
		}

		if (velMagSqr > fSmall)
		{
			LTVector t(0.0f, 0.0f, 0.0f);
			LTVector c = DHX87Cross(*n, v);
			if (DHX87SqrXZY(c) > fSmall)
			{
				DHX87Norm1(c);
				t = DHX87Cross(c, *n);
			}

			const float d = DHX87DotXZY(v, *n);
			bool bSkipForce = false;
			if (d < fSmall)
			{
				if ((double)DHX87SqrXZY(t) < 0.001)	// a double constant
				{
					v.Init();					// velMagSqr is left as it was
					bSkipForce = true;
				}
				else
				{
					if (d <= -10.0f)			// keep 10 units/s of it
					{
						const LTVector tmp = DHX87Scale(*n, d + 10.0f);
						v.x = v.x - tmp.x; v.y = v.y - tmp.y; v.z = v.z - tmp.z;
						velMagSqr = (v.z * v.z + v.y * v.y) + v.x * v.x;
					}

					// The speed in the plane
					const float tf = (t.x * v.x + t.z * v.z) + t.y * v.y;
					const LTVector p = DHX87Scale(t, tf);
					if ((p.z * p.z + p.y * p.y) + p.x * p.x > 1.0f)
						bFriction = true;
					else
					{
						v.Init();
						velMagSqr = 0.0f;
					}
				}
			}

			// The force: the whole of it on a steep plane, its normal component on a shallow one
			if (!bSkipForce && !(velMagSqr < fEps) && pInfo->m_ForceMag > fSmall)
			{
				const float fd = DHX87DotXZY(pInfo->m_Force, *n);
				if (fd >= pInfo->m_SlideRatio * pInfo->m_ForceMag)
					force = pInfo->m_Force;
				else
					force = DHX87Scale(*n, fd);
			}
		}
	}

	a.x = force.x + a.x; a.y = force.y + a.y; a.z = force.z + a.z;

	const float k = pObj->m_FrictionCoefficient;
	if (bFriction && k > 0.0f)
	{
		const float fExp = (float)exp(-(k * dt));
		const float inv = 1.0f / k;
		const LTVector ak = DHX87Scale(a, inv);
		const LTVector t2 = DHX87Scale(LTVector(v.x - ak.x, v.y - ak.y, v.z - ak.z), fExp);
		pObj->m_Velocity = LTVector(t2.x + ak.x, t2.y + ak.y, t2.z + ak.z);

		// dr from *v, which is the new velocity when v is the object's own
		const float kk = k * k;
		const float om = 1.0f - fExp;
		const LTVector t3 = DHX87Scale(v, k);
		const LTVector t5 = DHX87Scale(LTVector(t3.x - a.x, t3.y - a.y, t3.z - a.z), om);
		const LTVector t6 = DHX87Scale(t5, 1.0f / kk);
		const LTVector t8 = DHX87Scale(ak, dt);
		dr = LTVector(t6.x + t8.x, t6.y + t8.y, t6.z + t8.z);
	}
	else
	{
		const float s = dt * dt * 0.25f;
		const LTVector t1 = DHX87Scale(a, s), t2 = DHX87Scale(v, dt);
		dr = LTVector(t1.x + t2.x, t1.y + t2.y, t1.z + t2.z);
		const LTVector t3 = DHX87Scale(a, dt);
		pObj->m_Velocity = LTVector(t3.x + pObj->m_Velocity.x, t3.y + pObj->m_Velocity.y, t3.z + pObj->m_Velocity.z);
		v = pObj->m_Velocity;
	}
}

