// Die Hard's CDHDebrisFX, from NOLF's DebrisFX.cpp, edited where Die Hard differs (DIEHARD marks).
// Its debris is NOLF's before the DebrisTracker bank: fixed arrays of DH_MAX_DEBRIS emitters, objects,
// lives and angles. Init sets an update delta of 0.03 seconds and reads no detail setting.
// UpdateEmitter always bounces, and Update has no alpha ramp: past the record's fade time,
// each piece whose life is over goes when it is out of view.

#include "dhfx.h"	// DIEHARD: this directory's special FX headers
#include "stdafx.h"
#include "iltclient.h"
#include "client_physics.h"
#include "VarTrack.h"


// DIEHARD: Die Hard's client_physics signatures
LTBOOL UpdateMovingObject(LTFLOAT fTimeStep, PhysicsState *pState, MovingObject *pObject, LTVector *pNewPos);
LTBOOL BounceMovingObject(PhysicsState *pState, MovingObject *pObject, LTVector *pNewPos, ClientIntersectInfo* pInfo, uint32 dwQueryFlags);
// DIEHARD: Die Hard's surface types are numbered differently (sky 6, invisible 3).
// The caller masks the result to a byte.
SurfaceType GetSurfaceType(IntersectInfo & iInfo);
#define DH_ST_INVISIBLE		3
#define DH_ST_SKY			6
LTBOOL DieHard_HaveClientShell();
HOBJECT DieHard_GetCamera();
extern LTFLOAT g_fDieHardFrameTime;
HLTSOUND DieHard_PlaySoundFromPos(LTVector* pPos, char* pName, float fRadius, int nPriority,
								uint32 dwFlags, int nVolume, float fPitch);

#include "DebrisFX_dh.h"

DHDEBRISCREATESTRUCT::DHDEBRISCREATESTRUCT()
{
	rRot.Init();
	vPos.Init();
	vMinVel.Init();
	vMaxVel.Init();
	vMinDOffset.Init();
	vMaxDOffset.Init();
	fMinLifeTime		= 0.0f;
	fMaxLifeTime		= 0.0f;
	fFadeTime			= 0.0f;
	nNumDebris			= 0;
    bRotate             = LTFALSE;
	nDebrisId			= 0xff;
	nMinBounce			= 0;
	nMaxBounce			= 0;
	fMinScale			= 0.0f;
	fMaxScale			= 0.0f;
	fAlpha				= 1.0f;
	fGravityScale		= 1.0f;
    bPlayBounceSound    = LTTRUE;
    bPlayExplodeSound   = LTTRUE;
    bForceRemove        = LTFALSE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::CDHDebrisFX
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CDHDebrisFX::CDHDebrisFX() : CSpecialFX()
{
	m_fStartTime	= m_fLastTime = -1.0f;
    m_bFirstUpdate  = LTTRUE;

	memset(m_Emitters, 0, sizeof(MovingObject)*DH_MAX_DEBRIS);
    memset(m_ActiveEmitters, 0, sizeof(LTBOOL)*DH_MAX_DEBRIS);
    memset(m_BounceCount, 0, sizeof(uint8)*DH_MAX_DEBRIS);
	memset(m_hDebris, 0, sizeof(HOBJECT)*DH_MAX_DEBRIS);
    memset(m_fPitch, 0, sizeof(LTFLOAT)*DH_MAX_DEBRIS);
    memset(m_fYaw, 0, sizeof(LTFLOAT)*DH_MAX_DEBRIS);
    memset(m_fRoll, 0, sizeof(LTFLOAT)*DH_MAX_DEBRIS);
    memset(m_fPitchVel, 0, sizeof(LTFLOAT)*DH_MAX_DEBRIS);
    memset(m_fYawVel, 0, sizeof(LTFLOAT)*DH_MAX_DEBRIS);
    memset(m_fRollVel, 0, sizeof(LTFLOAT)*DH_MAX_DEBRIS);
    memset(m_fDebrisLife, 0, sizeof(LTFLOAT)*DH_MAX_DEBRIS);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::~CDHDebrisFX
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CDHDebrisFX::~CDHDebrisFX()
{
	for (int i=0; i < m_ds.nNumDebris; i++)
	{
		if (m_hDebris[i] && m_pClientDE)
		{
			m_pClientDE->DeleteObject(m_hDebris[i]);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::Init
//
//	PURPOSE:	Init the debris
//
// ----------------------------------------------------------------------- //

LTBOOL CDHDebrisFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	DHDEBRISCREATESTRUCT* pDCS = (DHDEBRISCREATESTRUCT*)psfxCreateStruct;

	m_ds = *(pDCS);

	// If a valid debris id was specified, use it to determine the debris
	// values...

	DHDEBRIS* pDebris = (DHDEBRIS*)g_pDebrisMgr->GetDebris(m_ds.nDebrisId);
	if (pDebris)
	{
		m_ds.bRotate		= pDebris->bRotate;
		m_ds.fMinLifeTime	= pDebris->fMinLifetime;
		m_ds.fMaxLifeTime	= pDebris->fMaxLifetime;
		m_ds.fFadeTime		= pDebris->fFadetime;
		m_ds.fMinScale		= pDebris->fMinScale;
		m_ds.fMaxScale		= pDebris->fMaxScale;
		m_ds.nNumDebris		= pDebris->nNumber;
		m_ds.vMaxVel		= pDebris->vMaxVel;
		m_ds.vMinVel		= pDebris->vMinVel;
		m_ds.vMinDOffset	= pDebris->vMinDOffset;
		m_ds.vMaxDOffset	= pDebris->vMaxDOffset;
		m_ds.nMaxBounce		= pDebris->nMaxBounce;
		m_ds.nMinBounce		= pDebris->nMinBounce;
		m_ds.fGravityScale	= pDebris->fGravityScale;
		m_ds.fAlpha			= pDebris->fAlpha;
	}

	m_ds.nNumDebris = (m_ds.nNumDebris > DH_MAX_DEBRIS ? DH_MAX_DEBRIS : m_ds.nNumDebris);	// DIEHARD: not LTMIN

	// DIEHARD: no detail setting; a fixed update delta
	m_fUpdateDelta = 0.03f;

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::CreateObject
//
//	PURPOSE:	Create object associated the object
//
// ----------------------------------------------------------------------- //

LTBOOL CDHDebrisFX::CreateObject(ILTClient *pClientDE)
{
    LTBOOL bRet = CSpecialFX::CreateObject(pClientDE);
	if (!bRet) return bRet;

	// Initialize the debris velocity ranges based on our rotation...

    LTVector vVelMin, vVelMax, vTemp, vU, vR, vF;
	vVelMin.Init(1.0f, 1.0f, 1.0f);
	vVelMax.Init(1.0f, 1.0f, 1.0f);

	m_pClientDE->GetRotationVectors(&m_ds.rRot, &vU, &vR, &vF);

	if (vF.y <= -0.95f || vF.y >= 0.95f)
	{
		vF.y = vF.y > 0.0f ? 1.0f : -1.0f;
		vR.Init(1.0f, 0.0f, 0.0f);
		vU.Init(0.0f, 0.0f, -1.0f * vF.y);
	}
	else if (vF.x <= -0.95f || vF.x >= 0.95f)
	{
		vF.x = vF.x > 0.0f ? 1.0f : -1.0f;
		vR.Init(0.0f, 0.0f, -1.0f * vF.x);
		vU.Init(0.0f, 1.0f, 0.0f);
	}
	else if (vF.z <= -0.95f || vF.z >= 0.95f)
	{
		vF.z = vF.z > 0.0f ? 1.0f : -1.0f;
		vR.Init(vF.z, 0.0f, 0.0f);
		vU.Init(0.0f, 1.0f, 0.0f);
	}

	vVelMin = vF * m_ds.vMinVel.y;
	vVelMax = vF * m_ds.vMaxVel.y;
	vVelMin += vR * m_ds.vMinVel.x;
	vVelMax += vR * m_ds.vMaxVel.x;
	vVelMin += vU * m_ds.vMinVel.z;
	vVelMax += vU * m_ds.vMaxVel.z;


	// Initialize our emitters...

    LTFLOAT fVal  = MATH_CIRCLE/2.0f;
    LTFLOAT fVal2 = MATH_CIRCLE;
    LTVector vVel;
	for (int i=0; i < m_ds.nNumDebris; i++)
	{
		if (m_ds.bRotate)
		{
			m_fPitchVel[i] = GetRandom(-fVal, fVal);
			m_fYawVel[i]   = GetRandom(-fVal2, fVal2);
			m_fRollVel[i]  = GetRandom(-fVal2, fVal2);
		}

		m_fDebrisLife[i] = GetRandom(m_ds.fMinLifeTime, m_ds.fMaxLifeTime);

        m_ActiveEmitters[i] = LTTRUE;
		m_BounceCount[i] = GetRandom(m_ds.nMinBounce, m_ds.nMaxBounce);

		// The draws in retail's order, last argument first, because Clang evaluates arguments left to right
		const LTFLOAT fDHArg6_z = (LTFLOAT)(GetRandom(vVelMin.z, vVelMax.z));
		const LTFLOAT fDHArg6_y = (LTFLOAT)(GetRandom(vVelMin.y, vVelMax.y));
		const LTFLOAT fDHArg6_x = (LTFLOAT)(GetRandom(vVelMin.x, vVelMax.x));
		vVel.Init(fDHArg6_x, fDHArg6_y, fDHArg6_z);

		// Add a random offset to each debris item...

        LTVector vPos;
		if (m_ds.bDirOffsetOnly)
		{
			// Only offset in the direction the debris is traveling...

			vPos = vVel;
			vPos.Norm();

			// Only use y (forward) offset...

			vPos *= GetRandom(m_ds.vMinDOffset.y, m_ds.vMaxDOffset.y);
		}
		else
		{
			// The draws in retail's order, last argument first, because Clang evaluates arguments left to right
			const LTFLOAT fDHArg7_z = (LTFLOAT)(GetRandom(m_ds.vMinDOffset.z, m_ds.vMaxDOffset.z));
			const LTFLOAT fDHArg7_y = (LTFLOAT)(GetRandom(m_ds.vMinDOffset.y, m_ds.vMaxDOffset.y));
			const LTFLOAT fDHArg7_x = (LTFLOAT)(GetRandom(m_ds.vMinDOffset.x, m_ds.vMaxDOffset.x));
			vPos.Init(fDHArg7_x, fDHArg7_y, fDHArg7_z);
		}

		vPos += m_ds.vPos;
		InitMovingObject(&(m_Emitters[i]), &vPos, &vVel);

		m_Emitters[i].m_fGravityScale = m_ds.fGravityScale;

		CreateDebris(i, vPos);
	}


	// Play the explode sound...

	if (m_ds.bPlayExplodeSound)
	{
		char* pSound = g_pDebrisMgr->GetExplodeSound(m_ds.nDebrisId);
		if (pSound)
		{
			// DIEHARD: the shell's helper
			DieHard_PlaySoundFromPos(&m_ds.vPos, pSound, 1000.0f, 0, 0, 100, 1.0f);
		}
	}

	return bRet;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::Update
//
//	PURPOSE:	Update the debris
//
// ----------------------------------------------------------------------- //

LTBOOL CDHDebrisFX::Update()
{
    if (!m_pClientDE) return LTFALSE;

    LTFLOAT fTime = m_pClientDE->GetTime();
	int i;

	if (m_bFirstUpdate)
	{
        m_bFirstUpdate = LTFALSE;
		m_fStartTime   = fTime;
		m_fLastTime	   = fTime;
	}

	// Check to see if we should start fading the debris...

	if (fTime > m_fStartTime + m_ds.fFadeTime)
	{
		for (i=0; i < m_ds.nNumDebris; i++)
		{
            LTFLOAT fEndTime = m_fStartTime + GetDebrisLife(i);

			if (fTime > fEndTime)
			{
				if (OkToRemoveDebris(i))
				{
					RemoveDebris(i);
				}
			}
		}

		// See if all the debris have been removed or not...

		for (i=0; i < m_ds.nNumDebris; i++)
		{
			if (IsValidDebris(i)) break;
		}

		// All debris have been removed so remove us...

		if (i == m_ds.nNumDebris)
		{
            return LTFALSE;
		}
	}

	// Loop over our list of emitters, updating the position of each

	for (i=0; i < m_ds.nNumDebris; i++)
	{
		if (m_ActiveEmitters[i])
		{
            LTBOOL bRemove = LTFALSE;
            LTBOOL bBounced = LTFALSE;
			if (bBounced = UpdateEmitter(&m_Emitters[i], bRemove))
			{
				if (!(m_Emitters[i].m_dwPhysicsFlags & MO_LIQUID) && (IsValidDebris(i)))
				{
					if (m_ds.bPlayBounceSound && GetRandom(1, 4) == 1)
					{
						// DIEHARD: the sound is looked up and not played
						g_pDebrisMgr->GetBounceSound(m_ds.nDebrisId);
					}
				}

				m_BounceCount[i]--;

				if (m_BounceCount[i] <= 0)
				{
					m_Emitters[i].m_dwPhysicsFlags |= MO_RESTING;
				}
			}

			// Remove the debris if necessary...

			if (bRemove)
			{
				RemoveDebris(i);
                return LTTRUE;
			}

			if (m_Emitters[i].m_dwPhysicsFlags & MO_RESTING)
			{
                m_ActiveEmitters[i] = LTFALSE;

				if (m_ds.bRotate && IsValidDebris(i))
				{
					RotateDebrisToRest(i);
				}
			}
			else if (IsValidDebris(i))
			{
				SetDebrisPos(i, m_Emitters[i].m_vPos);

				if (m_ds.bRotate)
				{
					if (bBounced)
					{
						// Adjust due to the bounce...

                        LTFLOAT fVal    = MATH_CIRCLE/2.0f;
                        LTFLOAT fVal2   = MATH_CIRCLE;
						m_fPitchVel[i] = GetRandom(-fVal, fVal);
						m_fYawVel[i]   = GetRandom(-fVal2, fVal2);
						m_fRollVel[i]  = GetRandom(-fVal2, fVal2);
					}

					if (m_fPitchVel[i] != 0 || m_fYawVel[i] != 0 || m_fRollVel[i] != 0)
					{
						// DIEHARD: the frame time, at least the update delta
                        LTFLOAT fDeltaTime = LTMAX(g_fDieHardFrameTime, m_fUpdateDelta);

						m_fPitch[i] += m_fPitchVel[i] * fDeltaTime;
						m_fYaw[i]   += m_fYawVel[i] * fDeltaTime;
						m_fRoll[i]  += m_fRollVel[i] * fDeltaTime;

                        LTRotation rRot;
						m_pClientDE->SetupEuler(&rRot, m_fPitch[i], m_fYaw[i], m_fRoll[i]);

						SetDebrisRot(i, rRot);
					}
				}
			}
		}
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::UpdateEmitter
//
//	PURPOSE:	Update emitter position
//
// ----------------------------------------------------------------------- //

LTBOOL CDHDebrisFX::UpdateEmitter(MovingObject* pObject, LTBOOL & bRemove)
{
    if (!m_pClientDE || !pObject || pObject->m_dwPhysicsFlags & MO_RESTING) return LTFALSE;

    bRemove = LTFALSE;

    LTBOOL bRet = LTFALSE;
    LTVector vNewPos;
    if (UpdateMovingObject(m_fUpdateDelta, LTNULL, pObject, &vNewPos))
	{
		ClientIntersectInfo info;

		bRet = BounceMovingObject(LTNULL, pObject, &vNewPos, &info, INTERSECT_HPOLY);

		// If we hit the sky/invisible surface we're done...

		SurfaceType eType = (SurfaceType)(GetSurfaceType(info) & 0xff);
		if (eType == DH_ST_SKY || eType == DH_ST_INVISIBLE)
		{
            bRemove = LTTRUE;
            return LTFALSE;
		}

		pObject->m_vLastPos = pObject->m_vPos;
		pObject->m_vPos = vNewPos;

        if (m_pClientDE->GetPointStatus(&vNewPos) == LT_OUTSIDE)
		{
			pObject->m_dwPhysicsFlags |= MO_RESTING;
			pObject->m_vPos = pObject->m_vLastPos;
		}
	}

	return bRet;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::CreateDebris
//
//	PURPOSE:	Create a debris model
//
// ----------------------------------------------------------------------- //

void CDHDebrisFX::CreateDebris(int i, LTVector vPos)
{
	if (i < 0 || i >= m_ds.nNumDebris) return;

	m_hDebris[i] = g_pDebrisMgr->CreateDebris(m_ds.nDebrisId, vPos);
	if (!m_hDebris[i]) return;

    LTVector vScale(1.0f, 1.0f, 1.0f);
	vScale *= GetRandom(0.8f, 1.2f);
	vScale *= GetRandom(m_ds.fMinScale, m_ds.fMaxScale);
	m_pClientDE->SetObjectScale(m_hDebris[i], &vScale);

    LTFLOAT r, g, b, a;
	m_pClientDE->GetObjectColor(m_hDebris[i], &r, &g, &b, &a);
	m_pClientDE->SetObjectColor(m_hDebris[i], r, g, b, m_ds.fAlpha);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::OkToRemoveDebris
//
//	PURPOSE:	See if this particular model can be removed.
//
// ----------------------------------------------------------------------- //

LTBOOL CDHDebrisFX::OkToRemoveDebris(int i)
{
    if (i < 0 || i >= m_ds.nNumDebris) return LTTRUE;

    if (!m_pClientDE || !DieHard_HaveClientShell() || !IsValidDebris(i) || m_ds.bForceRemove) return LTTRUE;

	// DIEHARD: the shell's camera object
	HOBJECT hCamera = DieHard_GetCamera();
	if (!hCamera) return LTTRUE;

	// The only constraint is that the client isn't currently looking
	// at the model...

    LTVector vPos, vCamPos;
    if (!GetDebrisPos(i, vPos)) return LTTRUE;

	m_pClientDE->GetObjectPos(hCamera, &vCamPos);

	// Determine if the client can see us...

    LTVector vDir;
	VEC_SUB(vDir, vPos, vCamPos);

    LTRotation rRot;
    LTVector vU, vR, vF;
	m_pClientDE->GetObjectRotation(hCamera, &rRot);
	m_pClientDE->GetRotationVectors(&rRot, &vU, &vR, &vF);

	vDir.Norm();
	vF.Norm();

    if (VEC_DOT(vDir, vF) <= 0.0f) return LTTRUE;

	// Client is looking our way, don't remove it yet...

    return LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::RemoveDebris
//
//	PURPOSE:	Remove the specified debris object
//
// ----------------------------------------------------------------------- //

void CDHDebrisFX::RemoveDebris(int i)
{
	if (i < 0 || i >= m_ds.nNumDebris) return;

	if (m_hDebris[i])
	{
		m_pClientDE->DeleteObject(m_hDebris[i]);
        m_hDebris[i] = LTNULL;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::IsValidDebris
//
//	PURPOSE:	Is the debris valid
//
// ----------------------------------------------------------------------- //

LTBOOL CDHDebrisFX::IsValidDebris(int i)
{
    if (i < 0 || i >= m_ds.nNumDebris) return LTFALSE;

    return (m_hDebris[i] != LTNULL);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::RotateDebrisToRest
//
//	PURPOSE:	Rotate the debris to the rest position
//
// ----------------------------------------------------------------------- //

void CDHDebrisFX::RotateDebrisToRest(int i)
{
	if (i < 0 || i >= m_ds.nNumDebris) return;

    LTRotation rRot;
	m_pClientDE->SetupEuler(&rRot, 0.0f, m_fYaw[i], 0.0f);
	m_pClientDE->SetObjectRotation(m_hDebris[i], &rRot);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::SetDebrisPos
//
//	PURPOSE:	Set the debris position
//
// ----------------------------------------------------------------------- //

void CDHDebrisFX::SetDebrisPos(int i, LTVector vPos)
{
	if (i < 0 || i >= m_ds.nNumDebris) return;

	m_pClientDE->SetObjectPos(m_hDebris[i], &vPos);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::GetDebrisPos
//
//	PURPOSE:	Get the debris position
//
// ----------------------------------------------------------------------- //

LTBOOL CDHDebrisFX::GetDebrisPos(int i, LTVector & vPos)
{
    if (i < 0 || i >= m_ds.nNumDebris) return LTFALSE;

	m_pClientDE->GetObjectPos(m_hDebris[i], &vPos);

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHDebrisFX::SetDebrisRot
//
//	PURPOSE:	Set the debris rotation
//
// ----------------------------------------------------------------------- //

void CDHDebrisFX::SetDebrisRot(int i, LTRotation rRot)
{
	if (i < 0 || i >= m_ds.nNumDebris) return;

	m_pClientDE->SetObjectRotation(m_hDebris[i], &rRot);
}
