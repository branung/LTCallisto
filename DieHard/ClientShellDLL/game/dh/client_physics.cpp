// Die Hard's copy of NOLF's client_physics.cpp, with its changes marked DIEHARD
// ----------------------------------------------------------------------- //
//
// MODULE  : client_physics.cpp
//
// PURPOSE : Client-side, intersect-segment based collision - Implementation
//
// CREATED : 1998
//
// (c) 1998-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhfx.h"	// DIEHARD: this directory's effect headers and Die Hard's USRFLG_VISIBLE
#include "stdafx.h"
#include "clientheaders.h"
#include "client_physics.h"
#include "ClientServerShared.h"
#include "ContainerCodes.h"

extern PhysicsState	  g_normalPhysicsState;
extern PhysicsState	  g_waterPhysicsState;

static LTBOOL CP_NonSolidFilterFn(HOBJECT hTest, void *pUserData)
{
	// Ignore non-solid objects (even if ray-hit is true)...

	uint32 dwFlags = g_pLTClient->GetObjectFlags(hTest);

	if (!(dwFlags & FLAG_SOLID))
	{
		return LTFALSE;
	}

    return LTTRUE;
}

void InitMovingObject(MovingObject *pObject, LTVector *pPos, LTVector *pVelocity)
{
	if (!pObject) return;

	pObject->Init();
	pObject->m_vPos			= *pPos;
	pObject->m_vLastPos		= *pPos;
	pObject->m_vVelocity	= *pVelocity;

	// Determine if we are in any containers (like liquid) that would
	// affect physics...

    uint32 dwUserFlags;
	HLOCALOBJ objList[1];
    uint32 dwNum = g_pLTClient->GetPointContainers(&pObject->m_vPos, objList, 1);

	if (dwNum > 0 && objList[0])
	{
        g_pLTClient->GetObjectUserFlags(objList[0], &dwUserFlags);
	}

	if (dwNum > 0 && (dwUserFlags & USRFLG_VISIBLE))
	{
        uint16 code;
        if (g_pLTClient->GetContainerCode(objList[0], &code))
		{
			ContainerCode eCode = (ContainerCode)code;

			if (IsLiquid(eCode))
			{
				pObject->m_dwPhysicsFlags |= MO_LIQUID;
			}
		}
	}
}


void SetPhysicsStateTimeStep(PhysicsState *pState, float timeStep)
{
	pState->m_fTimeStep = timeStep;
	pState->m_fTimeStepIntegral = timeStep*timeStep*0.5f;
}


// ----------------------------------------------------------------------- //
// DIEHARD: Die Hard's client physics. UpdateMovingObject takes the time step first and floors it by the physics state's.
// BounceMovingObject has no bBounceOnGround out parameter and no segment filter, and reads the frame time from the global.
// ----------------------------------------------------------------------- //

extern LTFLOAT g_fDieHardFrameTime;

inline PhysicsState* DieHard_GetCurPhysicsState(MovingObject *pObject)
{
	PhysicsState* pState = &g_waterPhysicsState;
	if (!(pObject->m_dwPhysicsFlags & MO_LIQUID))
	{
		pState = &g_normalPhysicsState;
	}
	return pState;
}

LTBOOL UpdateMovingObject(LTFLOAT fTimeStep, PhysicsState *pUserState, MovingObject *pObject, LTVector *pNewPos)
{
    if (!pObject || !pNewPos) return LTFALSE;

	PhysicsState* pState = pUserState ? pUserState : DieHard_GetCurPhysicsState(pObject);
    if (!pState) return LTFALSE;

	LTFLOAT fTimeStepIntegral;
	if (fTimeStep < pState->m_fTimeStep)
	{
		fTimeStepIntegral = pState->m_fTimeStepIntegral;
		fTimeStep = pState->m_fTimeStep;
	}
	else
	{
		fTimeStepIntegral = fTimeStep*fTimeStep*0.5f;
	}

    LTVector vTemp, velocityDelta, posDelta;

	if (pObject->m_dwPhysicsFlags & MO_RESTING) return LTFALSE;

	if (VEC_MAGSQR(pObject->m_vAcceleration) < 0.01f)
	{
		pObject->m_vAcceleration.Init();
	}

	if (VEC_MAGSQR(pObject->m_vVelocity) < 0.01f)
	{
		pObject->m_vVelocity.Init();
	}

	vTemp.Init();
	if (!(pObject->m_dwPhysicsFlags & MO_NOGRAVITY))
	{
        LTFLOAT fScale = 0.5f * pObject->m_fGravityScale;
		VEC_MULSCALAR(vTemp, pState->m_vGravityAccel, fScale);
	}

	VEC_ADD(vTemp, vTemp, pObject->m_vAcceleration);
	VEC_MULSCALAR(velocityDelta, vTemp, fTimeStep);

	VEC_MULSCALAR(posDelta, pObject->m_vAcceleration, fTimeStepIntegral);
	VEC_ADDSCALED(posDelta, posDelta, pObject->m_vVelocity, fTimeStep);

	VEC_ADD(pObject->m_vVelocity, pObject->m_vVelocity, velocityDelta);

	VEC_ADD(*pNewPos, pObject->m_vPos, posDelta);

	pObject->m_vAcceleration.Init();

    return LTTRUE;
}

LTBOOL BounceMovingObject(PhysicsState *pUserState, MovingObject *pObject,
                         LTVector *pNewPos, ClientIntersectInfo* pInfo,
                         uint32 dwQueryFlags)
{
    if (!pObject || !pNewPos || !pInfo) return LTFALSE;

	PhysicsState* pState;
	if (pUserState)
	{
		pState = pUserState;
	}
	else
	{
		pState = &g_waterPhysicsState;
		if (!(pObject->m_dwPhysicsFlags & MO_LIQUID))
		{
			pState = &g_normalPhysicsState;
		}
	}
    if (!pState) return LTFALSE;

	IntersectQuery query;
	float dot;

	query.m_From		= pObject->m_vPos;
	query.m_To			= *pNewPos;
	query.m_Flags		= dwQueryFlags;

    if (g_pLTClient->IntersectSegment(&query, pInfo))
	{
		VEC_ADDSCALED(*pNewPos, pInfo->m_Point, pInfo->m_Plane.m_Normal, 0.3f);

		dot = (pObject->m_vVelocity.x * pInfo->m_Plane.m_Normal.x + pObject->m_vVelocity.z * pInfo->m_Plane.m_Normal.z) + pObject->m_vVelocity.y * pInfo->m_Plane.m_Normal.y;
		dot *= -2.0f;

		VEC_ADDSCALED(pObject->m_vVelocity, pObject->m_vVelocity, pInfo->m_Plane.m_Normal, dot);

		VEC_MULSCALAR(pObject->m_vVelocity, pObject->m_vVelocity, pState->m_fVelocityDampen);

		const float c_fMinPixels = 15.0f;

        LTFLOAT fDelta = g_fDieHardFrameTime;
		fDelta = fDelta > 0.5f ? 0.1f : (fDelta < 0.001f ? 0.001f : fDelta);

		// DIEHARD: no bBounceOnGround to report, so the test is made in place
		if ((pInfo->m_Plane.m_Normal.y > 0.6f) &&
			(VEC_MAGSQR(pObject->m_vVelocity) < ((c_fMinPixels*c_fMinPixels)/fDelta)))
		{
			pObject->m_dwPhysicsFlags |= MO_RESTING;
		}

        return LTTRUE;
	}

    return LTFALSE;
}
