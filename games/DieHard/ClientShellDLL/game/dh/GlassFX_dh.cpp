// Die Hard's shattering pane. It breaks a pane into up to 50 models of the debris record "Glass29", each
// falling and bouncing on its own copy of the prop piece's physics, then resting, then fading out.
// The whole effect goes after 50 seconds, or when every piece has faded.

#include "dhfx.h"
#include "stdafx.h"
#include "client_physics.h"
#include "VarTrack.h"

extern LTFLOAT		g_fDieHardFrameTime;
extern PhysicsState	g_normalPhysicsState;

LTBOOL DieHard_HaveClientShell();
HLTSOUND DieHard_PlaySoundFromPos(LTVector* pPos, char* pName, float fRadius, int nPriority,
								uint32 dwFlags, int nVolume, float fPitch);

// ----------------------------------------------------------------------- //

#include "GlassFX_dh.h"

DHGLASSCREATESTRUCT::DHGLASSCREATESTRUCT()
{
	memset(this, 0, sizeof(DHGLASSCREATESTRUCT));
}

CDHGlassFX::CDHGlassFX() : CSpecialFX()
{
	m_bFirstUpdate	= LTTRUE;
	memset(m_hModels, 0, sizeof(m_hModels));
	m_nPieces		= 0;
	memset(m_mo, 0, sizeof(m_mo));
	m_nDone			= 0;
}

CDHGlassFX::~CDHGlassFX()
{
	RemoveModels();
}

LTBOOL CDHGlassFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead)
{
	m_fUpdateDelta = 0.03f;
	return LTTRUE;
}

LTBOOL CDHGlassFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
	m_cs = *((DHGLASSCREATESTRUCT*)psfxCreateStruct);
	m_fUpdateDelta = 0.03f;
	return LTTRUE;
}

LTBOOL CDHGlassFX::UpdateMovingObject(LTFLOAT fTimeStep, LTFLOAT fTimeStepIntegral, int i, LTVector* pNewPos)
{
	MovingObject* pObject = &m_mo[i];
    if (!pObject || !pNewPos) return LTFALSE;

	if (pObject->m_dwPhysicsFlags & MO_RESTING) return LTFALSE;
	if (pObject->m_dwPhysicsFlags & 0x10) return LTFALSE;

	PhysicsState* pState = &g_normalPhysicsState;

    LTVector vTemp, velocityDelta, posDelta;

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

LTBOOL CDHGlassFX::BounceMovingObject(int i, LTVector* pNewPos)
{
	if (!pNewPos) return LTFALSE;

	IntersectQuery query;
	LTVector vDir;
	IntersectInfo info;
	LTVector vSlide;

	MovingObject* pObject = &m_mo[i];
	if (pObject->m_dwPhysicsFlags & 0x10) return LTFALSE;

	vDir = *pNewPos - pObject->m_vPos;

	query.m_From	= pObject->m_vPos;
	query.m_To		= pObject->m_vPos + vDir * 2.0f;
	query.m_Flags	= INTERSECT_HPOLY;

    if (g_pLTClient->IntersectSegment(&query, &info))
	{
		VEC_ADDSCALED(*pNewPos, info.m_Point, info.m_Plane.m_Normal, 2.0f);

		LTFLOAT fDot = VEC_DOT(pObject->m_vVelocity, info.m_Plane.m_Normal);
		LTFLOAT fReflect = fDot * -2.0f;

		VEC_ADDSCALED(vSlide, pObject->m_vVelocity, info.m_Plane.m_Normal, -fDot);

		pObject->m_vVelocity.x += fReflect*info.m_Plane.m_Normal.x + vSlide.x*0.3f;
		pObject->m_vVelocity.y += fReflect*info.m_Plane.m_Normal.y + vSlide.y*0.3f;
		pObject->m_vVelocity.z += fReflect*info.m_Plane.m_Normal.z + vSlide.z*0.3f;

		vSlide.Mag();

		LTFLOAT & fPitchVel = m_fPitchVel[i];
		fPitchVel += GetRandom(-5.0f, 5.0f);
		if (fPitchVel < -5.0f) fPitchVel = -5.0f;
		if (fPitchVel > 5.0f) fPitchVel = 5.0f;

		VEC_MULSCALAR(pObject->m_vVelocity, pObject->m_vVelocity, 0.4f);

		const float c_fMinPixels = 15.0f;

	    LTFLOAT fDelta = LTMAX(g_fDieHardFrameTime, m_fUpdateDelta);
		if (fDelta > 0.5f)
		{
			fDelta = 0.1f;
		}
		else if (fDelta < 0.001f)
		{
			fDelta = 0.001f;
		}

		LTFLOAT fLimit = (c_fMinPixels*c_fMinPixels)/fDelta;
		LTFLOAT fMagSqr = VEC_MAGSQR(pObject->m_vVelocity);

		if ((info.m_Plane.m_Normal.y > 0.7f) && (fMagSqr < fLimit))
		{
			pObject->m_dwPhysicsFlags |= 0x10;

			while (m_fPitch[i] < 0.0f) m_fPitch[i] += MATH_CIRCLE;
			while (m_fPitch[i] > MATH_CIRCLE) m_fPitch[i] -= MATH_CIRCLE;

			LTFLOAT fPitch = m_fPitch[i];
			LTFLOAT fRest = fPitch < MATH_PI ? MATH_HALFPI : 4.712389f;
			LTFLOAT fRatio = fMagSqr / fLimit;
			if (fRatio < 0.0f) fRatio = 0.0f;

			m_fPitchVel[i]	= (fRest - fPitch) * (fRatio * 5.0f);
			m_fRestPitch[i]	= fRest;
			m_fYawVel[i]	= 0.0f;
			m_fRollVel[i]	= 0.0f;
		}

	    return LTTRUE;
	}

    return LTFALSE;
}

LTBOOL CDHGlassFX::Update()
{
	LTFLOAT fTime = g_pLTClient->GetTime();
	if (m_bFirstUpdate)
	{
		m_fStartTime	= fTime;
		m_bFirstUpdate	= LTFALSE;
	}

	IntersectInfo info;
	LTRotation rRot;
	LTVector vNewPos;

	LTFLOAT fTimeStep = m_fUpdateDelta;
	LTFLOAT fTimeStepIntegral;
	if (fTimeStep < g_fDieHardFrameTime)
	{
		fTimeStepIntegral = g_normalPhysicsState.m_fTimeStepIntegral;
		fTimeStep = g_normalPhysicsState.m_fTimeStep;
	}
	else
	{
		fTimeStepIntegral = fTimeStep*fTimeStep*0.5f;
	}

	for (int i = 0; i < m_nPieces; i++)
	{
		if (m_eState[i] == 4)
		{
		}
		else if (m_eState[i] == 3)
		{
			LTFLOAT r, g, b, a;
			m_pClientDE->GetObjectColor(m_hModels[i], &r, &g, &b, &a);
			a -= fTimeStep;
			m_pClientDE->SetObjectColor(m_hModels[i], r, g, b, a);

			if (a < 0.01f)
			{
				uint32 dwFlags = g_pLTClient->GetObjectFlags(m_hModels[i]);
				g_pLTClient->SetObjectFlags(m_hModels[i], dwFlags & ~FLAG_VISIBLE);
				m_nDone++;
				m_eState[i] = 4;
			}
		}
		else if (m_eState[i] == 2)
		{
			if (m_fRestTime[i] > 0.0f)
			{
				m_fRestTime[i] -= fTimeStep;
			}
			else
			{
				m_eState[i] = 3;
			}
		}
		else if (m_eState[i] == 1)
		{
			m_fPitch[i] += fTimeStep * m_fPitchVel[i];

			rRot = m_rRot;
			g_pLTClient->RotateAroundAxis(&rRot, &m_vRight, m_fPitch[i]);
			g_pLTClient->SetObjectRotation(m_hModels[i], &rRot);

			if ((LTFLOAT)fabs(m_fRestPitch[i]) - (LTFLOAT)fabs(m_fPitch[i]) < 0.1f)
			{
				m_mo[i].m_dwPhysicsFlags |= MO_RESTING;
				m_fRestTime[i] = GetRandom(5.0f, 15.0f);
				m_eState[i] = 2;
			}
		}
		else
		{
			UpdateMovingObject(fTimeStep, fTimeStepIntegral, i, &vNewPos);
			BounceMovingObject(i, &vNewPos);

			m_mo[i].m_vLastPos = m_mo[i].m_vPos;
			m_mo[i].m_vPos = vNewPos;

			m_fPitch[i]	+= fTimeStep * m_fPitchVel[i];
			m_fYaw[i]	+= fTimeStep * m_fYawVel[i];
			m_fRoll[i]	+= fTimeStep * m_fRollVel[i];

			rRot = m_rRot;
			g_pLTClient->RotateAroundAxis(&rRot, &m_vRight, m_fPitch[i]);
			g_pLTClient->RotateAroundAxis(&rRot, &m_vUp, m_fYaw[i]);
			g_pLTClient->RotateAroundAxis(&rRot, &m_vForward, m_fRoll[i]);

			g_pLTClient->SetObjectPos(m_hModels[i], &vNewPos);
			g_pLTClient->SetObjectRotation(m_hModels[i], &rRot);

			if (fTime - m_fStartTime > 0.3)
			{
				m_mo[i].m_fGravityScale = 1.0f;
			}

			if (m_mo[i].m_dwPhysicsFlags & 0x10)
			{
				m_eState[i] = 1;
			}
		}
	}

	if (fTime - m_fStartTime > 50.0 || m_nDone == m_nPieces)
	{
		RemoveModels();
		return LTFALSE;
	}

	return LTTRUE;
}

void CDHGlassFX::RemoveModels()
{
	if (m_nPieces)
	{
		for (int i = 0; i < m_nPieces; i++)
		{
			m_pClientDE->RemoveObject(m_hModels[i]);
			m_hModels[i] = LTNULL;
		}

		m_nPieces = 0;
	}
}

HOBJECT CDHGlassFX::CreateModel(LTVector* pPos, LTRotation* pRot, LTVector* pScale, char* szFile, char* szSkin, LTFLOAT fAlpha)
{
	ObjectCreateStruct createStruct;
	LTFLOAT r, g, b, a;
	INIT_OBJECTCREATESTRUCT(createStruct);

	createStruct.m_ObjectType = OT_MODEL;
	SAFE_STRCPY(createStruct.m_Filename, szFile);
	SAFE_STRCPY(createStruct.m_SkinName, szSkin);
	createStruct.m_Flags = FLAG_VISIBLE;
	createStruct.m_Pos = *pPos;

	HOBJECT hObj = g_pLTClient->CreateObject(&createStruct);
	if (!hObj) return LTNULL;

	g_pLTClient->SetObjectScale(hObj, pScale);
	g_pLTClient->SetObjectRotation(hObj, pRot);

	m_pClientDE->GetObjectColor(hObj, &r, &g, &b, &a);
	m_pClientDE->SetObjectColor(hObj, r, g, b, fAlpha);

	return hObj;
}

// The pane's size across and up (its long horizontal diagonal, and twice its
// half height), and a rotation that faces its plane.
void CDHGlassFX::GetPaneSize(LTVector* pSize, LTRotation* pRot)
{
	LTVector vDims = m_cs.vDims;
	LTVector vPos = m_cs.vPos;

	LTVector aCorners[4];
	aCorners[0] = vPos;
	aCorners[0].x += vDims.x;
	aCorners[0].z += vDims.z;
	aCorners[1] = vPos;
	aCorners[1].x += vDims.x;
	aCorners[1].z -= vDims.z;
	aCorners[2] = vPos;
	aCorners[2].x -= vDims.x;
	aCorners[2].z -= vDims.z;
	aCorners[3] = vPos;
	aCorners[3].x -= vDims.x;
	aCorners[3].z += vDims.z;

	LTPlane* pPlane = &m_cs.plane;

	LTFLOAT fDist[4];
	for (int i = 0; i < 4; i++)
	{
		fDist[i] = (LTFLOAT)fabs(VEC_DOT(pPlane->m_Normal, aCorners[i]) - pPlane->m_Dist);
	}

	if (fDist[0] + fDist[2] < fDist[1] + fDist[3])
	{
		pSize->x = aCorners[0].Dist(aCorners[2]);
	}
	else
	{
		pSize->x = aCorners[1].Dist(aCorners[3]);
	}
	pSize->y = vDims.y * 2.0f;
	pSize->z = 1.0f;

	vPos.Init(0.0f, 1.0f, 0.0f);
	g_pLTClient->AlignRotation(pRot, &pPlane->m_Normal, &vPos);
}

LTBOOL CDHGlassFX::CreateObject(ILTClient* pClientDE)
{
	if (!CSpecialFX::CreateObject(pClientDE) || !DieHard_HaveClientShell()) return LTFALSE;

	DEBRIS* pDebris = g_pDebrisMgr->GetDebris("Glass29");
	if (pDebris && pDebris->nNumModels >= 1 && pDebris->szModel[0][0] && pDebris->szSkin[0])
	{
		GetPaneSize(&m_vSize, &m_rRot);
		g_pLTClient->GetRotationVectors(&m_rRot, &m_vUp, &m_vRight, &m_vForward);

		m_nPieces = pDebris->nNumModels;

		int i;
		for (i = 0; i < m_nPieces; i++)
		{
			m_vPos = m_cs.vPos;
			// The draws in retail's order, last argument first, because Clang evaluates arguments left to right
			const LTFLOAT fDHArg5_z = (LTFLOAT)(GetRandom(0.0f, 0.0f));
			const LTFLOAT fDHArg5_y = (LTFLOAT)(GetRandom(0.0f, 0.0f));
			const LTFLOAT fDHArg5_x = (LTFLOAT)(GetRandom(0.0f, 0.0f));
			m_vPos += LTVector(fDHArg5_x, fDHArg5_y, fDHArg5_z);

			m_hModels[i] = CreateModel(&m_vPos, &m_rRot, &m_vSize, pDebris->szModel[i], pDebris->szSkin, pDebris->fAlpha);

			LTVector vVel(0.0f, 0.0f, 0.0f);
			vVel += m_vUp * GetRandom(-1.0f, 1.0f);
			vVel += m_vRight * GetRandom(-20.0f, 20.0f);
			vVel += m_vForward * GetRandom(-150.0f, 50.0f);

			InitMovingObject(&m_mo[i], &m_vPos, &vVel);
			m_mo[i].m_fGravityScale = GetRandom(0.0f, 1.0f);
		}

		m_bRotate = pDebris->bRotate;
		if (m_bRotate)
		{
			for (i = 0; i < m_nPieces; i++)
			{
				m_fPitchVel[i]	= GetRandom(0.0f, 0.0f);
				m_fYawVel[i]	= GetRandom(0.0f, 0.0f);
				m_fRollVel[i]	= GetRandom(0.0f, 0.0f);
				m_fPitch[i]		= 0.0f;
				m_fYaw[i]		= 0.0f;
				m_fRoll[i]		= 0.0f;
			}
		}

		if (pDebris->nNumExplodeSnds)
		{
			char* pSound = pDebris->szExplodeSnd[GetRandom(0, pDebris->nNumExplodeSnds - 1)];
			if (pSound)
			{
				DieHard_PlaySoundFromPos(&m_vPos, pSound, 1000.0f, 0, 0, 100, 1.0f);
			}
		}

		memset(m_eState, 0, sizeof(m_eState));

		return LTTRUE;
	}

	return LTFALSE;
}

