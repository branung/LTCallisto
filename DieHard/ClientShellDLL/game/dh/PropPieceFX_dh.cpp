// Die Hard's flying prop piece, which NOLF does not have.
// It throws one piece of a prop's model with a random spin, lets it bounce on its own physics until it rests, and removes it after ten seconds.

#include "dhfx.h"
#include "stdafx.h"
#include "client_physics.h"
#include "ltquatbase.h"

extern LTFLOAT		g_fDieHardFrameTime;
extern PhysicsState	g_normalPhysicsState;

LTBOOL DieHard_HaveClientShell();				// in ShellGlue.cpp

// The prop type manager and its records
#include "PropTypeMgr_dh.h"
extern CPropTypeMgr* g_pPropTypeMgr;

// ----------------------------------------------------------------------- //

#include "PropPieceFX_dh.h"


// The axes the piece spins about (pitch, yaw, roll), shared with other units.
LTVector g_vDieHardUp(0.0f, 1.0f, 0.0f);
LTVector g_vDieHardRight(1.0f, 0.0f, 0.0f);
LTVector g_vDieHardForward(0.0f, 0.0f, 1.0f);

DHPROPPIECECREATESTRUCT::DHPROPPIECECREATESTRUCT()
{
	memset(this, 0, sizeof(DHPROPPIECECREATESTRUCT));
}

CDHPropPieceFX::CDHPropPieceFX() : CSpecialFX()
{
	m_bFirstUpdate	= LTTRUE;
	m_hModel		= LTNULL;
	memset(&m_mo, 0, sizeof(m_mo));
}

CDHPropPieceFX::~CDHPropPieceFX()
{
	RemoveModel();
}

LTBOOL CDHPropPieceFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead)
{
	m_fUpdateDelta = 0.03f;
	return LTTRUE;
}

LTBOOL CDHPropPieceFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
	m_cs = *((DHPROPPIECECREATESTRUCT*)psfxCreateStruct);
	m_fUpdateDelta = 0.03f;
	return LTTRUE;
}

// client_physics.cpp's UpdateMovingObject, on the member and the normal
// physics state; a null position moves the object itself.
LTBOOL CDHPropPieceFX::UpdateMovingObject(LTFLOAT fTimeStep, LTVector* pNewPos)
{
	if (m_mo.m_dwPhysicsFlags & MO_RESTING) return LTFALSE;

	PhysicsState* pState = &g_normalPhysicsState;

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

	if (VEC_MAGSQR(m_mo.m_vAcceleration) < 0.01f)
	{
		m_mo.m_vAcceleration.Init();
	}

	if (VEC_MAGSQR(m_mo.m_vVelocity) < 0.01f)
	{
		m_mo.m_vVelocity.Init();
	}

	vTemp.Init();
	if (!(m_mo.m_dwPhysicsFlags & MO_NOGRAVITY))
	{
        LTFLOAT fScale = 0.5f * m_mo.m_fGravityScale;
		VEC_MULSCALAR(vTemp, pState->m_vGravityAccel, fScale);
	}

	VEC_ADD(vTemp, vTemp, m_mo.m_vAcceleration);
	VEC_MULSCALAR(velocityDelta, vTemp, fTimeStep);

	VEC_MULSCALAR(posDelta, m_mo.m_vAcceleration, fTimeStepIntegral);
	VEC_ADDSCALED(posDelta, posDelta, m_mo.m_vVelocity, fTimeStep);

	VEC_ADD(m_mo.m_vVelocity, m_mo.m_vVelocity, velocityDelta);

	if (!pNewPos) pNewPos = &m_mo.m_vPos;
	VEC_ADD(*pNewPos, m_mo.m_vPos, posDelta);

	m_mo.m_vAcceleration.Init();

    return LTTRUE;
}

LTBOOL CDHPropPieceFX::BounceMovingObject(LTVector* pNewPos)
{
	if (!pNewPos) return LTFALSE;

	IntersectQuery query;
	LTVector vDir;
	IntersectInfo info;
	LTVector vSlide;

	if (m_mo.m_dwPhysicsFlags & 0x10) return LTFALSE;

	vDir = *pNewPos - m_mo.m_vPos;

	query.m_From	= m_mo.m_vPos;
	query.m_To		= m_mo.m_vPos + vDir * 2.0f;
	query.m_Flags	= INTERSECT_HPOLY;

    if (g_pLTClient->IntersectSegment(&query, &info))
	{

		VEC_ADDSCALED(*pNewPos, info.m_Point, info.m_Plane.m_Normal, 2.0f);

		LTFLOAT fDot = VEC_DOT(m_mo.m_vVelocity, info.m_Plane.m_Normal);
		LTFLOAT fReflect = fDot * -2.0f;

		VEC_ADDSCALED(vSlide, m_mo.m_vVelocity, info.m_Plane.m_Normal, -fDot);

		m_mo.m_vVelocity.x += fReflect*info.m_Plane.m_Normal.x + vSlide.x*0.3f;
		m_mo.m_vVelocity.y += fReflect*info.m_Plane.m_Normal.y + vSlide.y*0.3f;
		m_mo.m_vVelocity.z += fReflect*info.m_Plane.m_Normal.z + vSlide.z*0.3f;

		vSlide.Mag();

		m_fPitchVel += GetRandom(-5.0f, 5.0f);
		if (m_fPitchVel < -5.0f) m_fPitchVel = -5.0f;
		if (m_fPitchVel > 5.0f) m_fPitchVel = 5.0f;

		VEC_MULSCALAR(m_mo.m_vVelocity, m_mo.m_vVelocity, 0.4f);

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
		LTFLOAT fMagSqr = VEC_MAGSQR(m_mo.m_vVelocity);

		if ((info.m_Plane.m_Normal.y > 0.7f) && (fMagSqr < fLimit))
		{
			m_mo.m_dwPhysicsFlags |= 0x10;

			while (m_fPitch < 0.0f) m_fPitch += MATH_CIRCLE;
			while (m_fPitch > MATH_CIRCLE) m_fPitch -= MATH_CIRCLE;

			LTFLOAT fPitch = m_fPitch;
			LTFLOAT fRest = fPitch < MATH_PI ? MATH_HALFPI : 4.712389f;
			LTFLOAT fRatio = fMagSqr / fLimit;
			if (fRatio < 0.0f) fRatio = 0.0f;

			m_fPitchVel		= (fRest - fPitch) * (fRatio * 5.0f);
			m_fRestPitch	= fRest;
			m_fYawVel		= 0.0f;
			m_fRollVel		= 0.0f;
		}

	    return LTTRUE;
	}

    return LTFALSE;
}

LTBOOL CDHPropPieceFX::Update()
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

    LTFLOAT fDelta = LTMAX(g_fDieHardFrameTime, m_fUpdateDelta);

	switch (m_eState)
	{
		case 0 :
		{
			UpdateMovingObject(fDelta, &vNewPos);
			BounceMovingObject(&vNewPos);

			m_mo.m_vLastPos = m_mo.m_vPos;
			m_mo.m_vPos = vNewPos;

			m_fPitch	+= fDelta * m_fPitchVel;
			m_fYaw		+= fDelta * m_fYawVel;
			m_fRoll		+= fDelta * m_fRollVel;

			rRot = m_rRot;
			g_pLTClient->RotateAroundAxis(&rRot, &g_vDieHardRight, m_fPitch);
			g_pLTClient->RotateAroundAxis(&rRot, &g_vDieHardUp, m_fYaw);
			g_pLTClient->RotateAroundAxis(&rRot, &g_vDieHardForward, m_fRoll);

			g_pLTClient->SetObjectPos(m_hModel, &vNewPos);
			g_pLTClient->SetObjectRotation(m_hModel, &rRot);

			if (m_mo.m_dwPhysicsFlags & 0x10)
			{
				m_eState = 1;
			}
		}
		break;

		case 1 :
		{
			m_fPitch += fDelta * m_fPitchVel;

			rRot = m_rRot;
			g_pLTClient->RotateAroundAxis(&rRot, &g_vDieHardRight, m_fPitch);
			g_pLTClient->RotateAroundAxis(&rRot, &g_vDieHardUp, m_fYaw);
			g_pLTClient->RotateAroundAxis(&rRot, &g_vDieHardForward, m_fRoll);

			g_pLTClient->SetObjectRotation(m_hModel, &rRot);

			if ((LTFLOAT)fabs(m_fRestPitch) - (LTFLOAT)fabs(m_fPitch) < 0.1f)
			{
				m_mo.m_dwPhysicsFlags |= MO_RESTING;
				m_fRestTime = GetRandom(5.0f, 10.0f);
				m_eState = 2;
			}
		}
		break;

		case 2 :
		{
			if (m_fRestTime > 0.0f)
			{
				m_fRestTime -= fDelta;
			}
			else
			{
				m_eState = 3;
			}
		}
		break;
	}

	if (fTime - m_fStartTime > 10.0f || m_eState == 4)
	{
		RemoveModel();
		return LTFALSE;
	}

	return LTTRUE;
}

void CDHPropPieceFX::RemoveModel()
{
	if (m_hModel)
	{
		m_pClientDE->RemoveObject(m_hModel);
		m_hModel = LTNULL;
	}
}

HOBJECT CDHPropPieceFX::CreateModel(LTVector* pPos, LTRotation* pRot, LTVector* pScale, char* szFile, char* szSkin)
{
	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

	createStruct.m_ObjectType = OT_MODEL;
	SAFE_STRCPY(createStruct.m_Filename, szFile);
	SAFE_STRCPY(createStruct.m_SkinName, szSkin);
	createStruct.m_Flags = FLAG_VISIBLE;
	createStruct.m_Pos = *pPos;

	HOBJECT hObj = g_pLTClient->CreateObject(&createStruct);
	g_pLTClient->SetObjectScale(hObj, pScale);
	g_pLTClient->SetObjectRotation(hObj, pRot);

	return hObj;
}

LTBOOL CDHPropPieceFX::CreateObject(ILTClient* pClientDE)
{
	if (!CSpecialFX::CreateObject(pClientDE)) return LTFALSE;
	if (!DieHard_HaveClientShell()) return LTFALSE;

	uint32 dwUserFlags;
	g_pLTClient->GetObjectUserFlags(m_cs.hProp, &dwUserFlags);
	if ((dwUserFlags & 0xff00) != 0x100) return LTFALSE;

	uint32 nId = dwUserFlags >> 24;
	if (!nId) return LTFALSE;

	PROPTYPE* pType = g_pPropTypeMgr->GetPropType(nId);
	if (!pType) return LTFALSE;

	PROPPIECES* pPieces = pType->pPieces;
	if (!pPieces) return LTFALSE;

	if (m_cs.nPiece < 0 || m_cs.nPiece >= pPieces->nNumPieces) return LTFALSE;

	PROPPIECE* pPiece = &pPieces->pPieces[m_cs.nPiece];

	LTVector vPos;
	g_pLTClient->GetObjectPos(m_cs.hProp, &vPos);
	g_pLTClient->GetObjectRotation(m_cs.hProp, &m_rRot);
	g_pLTClient->GetObjectScale(m_cs.hProp, &m_vScale);

	LTMatrix mat;
	quat_ConvertToMatrix((float*)&m_rRot, mat.m);
	mat.Scale(m_vScale.x, m_vScale.y, m_vScale.z);
	mat.m[0][3] = vPos.x;
	mat.m[1][3] = vPos.y;
	mat.m[2][3] = vPos.z;

	LTVector vOffset = pPiece->vOffset;
	mat.Apply(vOffset, m_vStartPos);

	m_hModel = CreateModel(&m_vStartPos, &m_rRot, &m_vScale, pPiece->szFile, pType->szSkins[0]);

	LTFLOAT fMass = 30.0f / (LTFLOAT)pPiece->nMass;
	LTFLOAT fImpulse = GetRandom(1.0f, 3.0f) * fMass * 100.0f;

	// Drawn last argument first, as retail does, because Clang evaluates arguments left to right
	const LTFLOAT fDHArg8_z = (LTFLOAT)(GetRandom(fMass*pPiece->vSpawnOffsetHor.x, fMass*pPiece->vSpawnOffsetHor.y) + fImpulse*m_cs.vImpulse.z);
	const LTFLOAT fDHArg8_y = (LTFLOAT)(GetRandom(fMass*pPiece->vSpawnOffsetVer.x, fMass*pPiece->vSpawnOffsetVer.y) + fImpulse*m_cs.vImpulse.y);
	const LTFLOAT fDHArg8_x = (LTFLOAT)(GetRandom(fMass*pPiece->vSpawnOffsetHor.x, fMass*pPiece->vSpawnOffsetHor.y) + fImpulse*m_cs.vImpulse.x);
	LTVector vVel(fDHArg8_x, fDHArg8_y, fDHArg8_z);

	InitMovingObject(&m_mo, &m_vStartPos, &vVel);
	m_mo.m_fGravityScale = 1.0f;

	LTFLOAT fMaxSpin = fMass * 6.0f;
	m_fPitchVel	= GetRandom(fMass, fMaxSpin);
	m_fYawVel	= GetRandom(fMass, fMaxSpin);
	m_fRollVel	= GetRandom(0.0f, 0.0f);

	m_eState	= 0;
	m_fPitch	= 0.0f;
	m_fYaw		= 0.0f;
	m_fRoll		= 0.0f;

	return LTTRUE;
}
