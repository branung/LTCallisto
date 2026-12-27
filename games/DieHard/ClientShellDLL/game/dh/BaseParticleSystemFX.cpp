// Die Hard's copy of NOLF's BaseParticleSystemFX.cpp, edited where Die Hard differs (DIEHARD marks)
// ----------------------------------------------------------------------- //
//
// MODULE  : BaseParticleSystemFX.cpp
//
// PURPOSE : BaseParticleSystem special FX - Implementation
//
// CREATED : 10/21/97
//
// (c) 1997-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhfx.h"	// DIEHARD: this directory's special FX headers and Die Hard's USRFLG_VISIBLE
#include "BaseParticleSystemFX.h"	// DIEHARD: this directory's copy, ahead of NOLF's
#include "stdafx.h"
#include "BaseParticleSystemFX.h"
#include "iltclient.h"
#include "ClientUtilities.h"
#include "GameClientShell.h"
#include "iltcustomdraw.h"

extern CGameClientShell* g_pGameClientShell;

// DIEHARD: both constructors are out of line here, where NOLF's are inline in the header
BPSCREATESTRUCT::BPSCREATESTRUCT()
{
    bRelToCameraPos         = LTFALSE;
	fInnerCamRadius			= 0.0f;
	fOuterCamRadius			= 0.0f;
    bAdditive               = LTFALSE;
    bMultiply               = LTFALSE;
    bClientControlsPos      = LTFALSE;
    bAdjustParticleAlpha    = LTFALSE;
    bAdjustParticleScale    = LTFALSE;
	fStartParticleScale		= 0.0f;
	fEndParticleScale		= 0.0f;
	fStartParticleAlpha		= 0.0f;
	fEndParticleAlpha		= 0.0f;
	nDieHard38				= 0;	// DIEHARD
}

CBaseParticleSystemFX::CBaseParticleSystemFX() : CSpecialFX()
{
    m_pTextureName      = LTNULL;
	m_fGravity			= PSFX_DEFAULT_GRAVITY;
	m_fRadius			= PSFX_DEFAULT_RADIUS;
	m_dwFlags			= 0;
	m_fColorScale		= 1.0f;

	m_vRotAmount.Init();
	m_vRotVel.Init();
	m_vPos.Init();
	m_vPosOffset.Init();
	m_vColorRange.Init();
	m_vColor1.Init(255.0f, 255.0f, 255.0f);
	m_vColor2.Init( 255.0f, 255.0f, 255.0f);
    m_rRot.Init();
}

// DIEHARD: out of line here, between the constructor and the other Init; NOLF's is inline in the header
LTBOOL CBaseParticleSystemFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead)
{
	return CSpecialFX::Init(hServObj, hRead);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CBaseParticleSystemFX::Init
//
//	PURPOSE:	Init the base particle system
//
// ----------------------------------------------------------------------- //

LTBOOL CBaseParticleSystemFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	m_basecs		= *((BPSCREATESTRUCT*)psfxCreateStruct);

	m_fGravity		= PSFX_DEFAULT_GRAVITY;
	m_fRadius		= PSFX_DEFAULT_RADIUS;
	m_dwFlags		= 0;
	m_pTextureName	= "SFX\\Particle\\particle.dtx";

	VEC_INIT(m_vPos);
	VEC_INIT(m_vPosOffset);
	VEC_INIT(m_vVel);
    m_rRot.Init();

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CBaseParticleSystemFX::CreateObject
//
//	PURPOSE:	Create object associated the particle system.
//
// ----------------------------------------------------------------------- //

LTBOOL CBaseParticleSystemFX::CreateObject(ILTClient *pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE)) return LTFALSE;

    LTVector vPos = m_vPos;
    LTRotation rRot;
	rRot.Init();

	// Use server object position if a position wasn't specified...

	if (m_hServerObject)
	{
        LTVector vZero(0, 0, 0), vServObjPos;
		// DIEHARD: operator==, not Equals
        if (vZero == vPos)
        {
			pClientDE->GetObjectPos(m_hServerObject, &vServObjPos);
			vPos = vServObjPos;
		}
		else
		{
            m_basecs.bClientControlsPos = LTTRUE;
		}

		// Calculate our offset from the server object...

		m_vPosOffset = vPos - vServObjPos;
	}

	// Use the specified rotation if applicable

	if (!m_rRot.IsIdentity())
	{
		rRot = m_rRot;
	}


	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

	createStruct.m_ObjectType = OT_PARTICLESYSTEM;
	createStruct.m_Flags = FLAG_VISIBLE | FLAG_UPDATEUNSEEN | FLAG_FOGDISABLE;
	createStruct.m_Pos = vPos;
	createStruct.m_Rotation = rRot;

	m_hObject = m_pClientDE->CreateObject(&createStruct);

	// Setup the ParticleSystem...

	return SetupSystem();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CBaseParticleSystemFX::SetupSystem
//
//	PURPOSE:	Setup the particle system...
//
// ----------------------------------------------------------------------- //

LTBOOL CBaseParticleSystemFX::SetupSystem()
{
    if (!m_hObject || !m_pClientDE) return LTFALSE;

    uint32 dwWidth, dwHeight;
	HSURFACE hScreen = m_pClientDE->GetScreenSurface();
	m_pClientDE->GetSurfaceDims (hScreen, &dwWidth, &dwHeight);
    if (dwWidth < 1) return LTFALSE;

    m_fRadius /= ((LTFLOAT)dwWidth);

	m_pClientDE->SetupParticleSystem(m_hObject, m_pTextureName,
									 m_fGravity, m_dwFlags, m_fRadius);

	// Set blend modes if applicable...

    uint32 dwFlags2;
    g_pLTClient->Common()->GetObjectFlags(m_hObject, OFT_Flags2, dwFlags2);

	if (m_basecs.bAdditive)
	{
		dwFlags2 |= FLAG2_ADDITIVE;
	}
	else if (m_basecs.bMultiply)
	{
		dwFlags2 |= FLAG2_MULTIPLY;
	}
    g_pLTClient->Common()->SetObjectFlags(m_hObject, OFT_Flags2, dwFlags2);


	VEC_SET(m_vColorRange, m_vColor2.x - m_vColor1.x,
						   m_vColor2.y - m_vColor1.y,
						   m_vColor2.z - m_vColor1.z);

	if (m_vColorRange.x < 0.0f) m_vColorRange.x = 0.0f;
	if (m_vColorRange.y < 0.0f) m_vColorRange.y = 0.0f;
	if (m_vColorRange.z < 0.0f) m_vColorRange.z = 0.0f;

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CBaseParticleSystemFX::Update
//
//	PURPOSE:	Update the particle system
//
// ----------------------------------------------------------------------- //

// DIEHARD: the frame time, and a function that adjusts a position (it looks up a "foam" node)
extern LTFLOAT g_fDieHardFrameTime;
LTBOOL DieHard_AdjustParticlePos(LTVector *pPos);
HOBJECT DieHard_GetCamera();

LTBOOL CBaseParticleSystemFX::Update()
{
    if (!CSpecialFX::Update() || !m_hObject || !m_pClientDE) return LTFALSE;


	// See if we should rotate this bad-boy...

	if (m_vRotVel.x != 0.0f || m_vRotVel.y != 0.0f || m_vRotVel.z != 0.0f)
	{
		// DIEHARD: LTMAX of the frame time and the update delta
        LTFLOAT fDelta = LTMAX(g_fDieHardFrameTime, m_fUpdateDelta);

        LTRotation rRot;
		m_pClientDE->GetObjectRotation(m_hObject, &rRot);

        LTVector vTemp;
		VEC_MULSCALAR(vTemp, m_vRotVel, fDelta);
		VEC_ADD(m_vRotAmount, m_vRotAmount, vTemp);

		if (m_vRotVel.x != 0.0f) m_pClientDE->EulerRotateX(&rRot, m_vRotAmount.x);
		if (m_vRotVel.y != 0.0f) m_pClientDE->EulerRotateY(&rRot, m_vRotAmount.y);
		if (m_vRotVel.z != 0.0f) m_pClientDE->EulerRotateZ(&rRot, m_vRotAmount.z);

		m_pClientDE->SetObjectRotation(m_hObject, &rRot);
	}


	// Update each particles scale / alpha if necessary...

    LTParticle *pCur, *pTail;

	if (m_basecs.bAdjustParticleScale || m_basecs.bAdjustParticleAlpha)
	{
		if (m_pClientDE->GetParticles(m_hObject, &pCur, &pTail))
		{
            LTFLOAT fLifetime = 0.0f, fTotalLifetime = 0.0f;
            LTFLOAT fAlphaRange = m_basecs.fEndParticleAlpha - m_basecs.fStartParticleAlpha;
            LTFLOAT fScaleRange = m_basecs.fEndParticleScale - m_basecs.fStartParticleScale;

			while (pCur && pCur != pTail)
			{
				m_pClientDE->GetParticleLifetime(m_hObject, pCur, fLifetime);
				m_pClientDE->GetParticleTotalLifetime(m_hObject, pCur, fTotalLifetime);

				if (fLifetime > 0.0f && fTotalLifetime > 0.0f)
				{
                    LTFLOAT fLifePercent = 1.0f - (fLifetime / fTotalLifetime);

					// Adjust scale...

					if (m_basecs.bAdjustParticleScale)
					{
						pCur->m_Size = m_fRadius * (m_basecs.fStartParticleScale + (fScaleRange * fLifePercent));
					}

					// Adjust alpha...

					if (m_basecs.bAdjustParticleAlpha)
					{
						pCur->m_Alpha = m_basecs.fStartParticleAlpha + (fAlphaRange * fLifePercent);
					}
				}

				pCur = pCur->m_pNext;
			}
		}
	}


	// Make sure we update our position relative to the server object
	// (if the server object is valid and the client isn't controling
	// the particle system pos)...

	if (m_hServerObject && !m_basecs.bClientControlsPos)
	{
        LTVector vObjPos, vNewPos;
		// DIEHARD: the object's own position is read and not used; a "really close" object sits at the origin;
		// and with the create struct's extra dword set the position goes through the foam adjustment.
		m_pClientDE->GetObjectPos(m_hObject, &vObjPos);
		m_pClientDE->GetObjectPos(m_hServerObject, &vNewPos);
		if (m_pClientDE->GetObjectFlags(m_hObject) & FLAG_REALLYCLOSE)
		{
			vNewPos.Init();
		}
		else
		{
			vNewPos += m_vPosOffset;
		}

		if (m_basecs.nDieHard38)
		{
			DieHard_AdjustParticlePos(&vNewPos);
		}

		m_pClientDE->SetObjectPos(m_hObject, &vNewPos);
	}

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CBaseParticleSystemFX::GetRandomColorInRange
//
//	PURPOSE:	Get a random color in our color range
//
// ----------------------------------------------------------------------- //

void CBaseParticleSystemFX::GetRandomColorInRange(LTVector & vColor)
{
    LTFLOAT fColorR = GetRandom(m_vColor1.x, m_vColor2.x);

	if (m_vColorRange.x <= 0.0f)
	{
		VEC_COPY(vColor, m_vColor1);
	}
	else
	{
		vColor.x = fColorR;
		vColor.y = (m_vColorRange.y * fColorR) / m_vColorRange.x;
		vColor.z = (m_vColorRange.z * fColorR) / m_vColorRange.x;
	}

	return;
}




// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CBaseParticleSystemFX::GetNumParticles
//
//	PURPOSE:	Get num particles to add based on the camera pos
//
// ----------------------------------------------------------------------- //

int CBaseParticleSystemFX::GetNumParticles(int nDefaultNum)
{
    LTFLOAT fNum = (LTFLOAT) nDefaultNum;

	if (m_basecs.bRelToCameraPos)
	{
		// DIEHARD: the shell's camera; the distance squared written out and the outer radius squared only inside the branch
		HLOCALOBJ hCamera = DieHard_GetCamera();
		if (hCamera)
		{
            LTVector vCamPos, vPos;
			m_pClientDE->GetObjectPos(m_hObject, &vPos);
			m_pClientDE->GetObjectPos(hCamera, &vCamPos);
			LTVector vDist(vCamPos.x - vPos.x, vCamPos.y - vPos.y, vCamPos.z - vPos.z);

            LTFLOAT fInnerSqr = m_basecs.fInnerCamRadius*m_basecs.fInnerCamRadius;
            LTFLOAT fDistSqr  = vDist.x*vDist.x + vDist.y*vDist.y + vDist.z*vDist.z;

			if (fDistSqr > fInnerSqr)
			{
                LTFLOAT  fDistFromInnerSqr = fDistSqr - fInnerSqr;
                LTFLOAT  fRangeSqr = m_basecs.fOuterCamRadius*m_basecs.fOuterCamRadius - fInnerSqr;
				fNum *= (1.0f - (fDistFromInnerSqr / fRangeSqr));
				fNum = fNum < 1.0f ? 1.0f : fNum;
			}
		}
	}

	return (int)fNum;
}



// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CBaseParticleSystemFX::RemoveAllParticles
//
//	PURPOSE:	Remove all the particles in system
//
// ----------------------------------------------------------------------- //

void CBaseParticleSystemFX::RemoveAllParticles()
{
	if (!m_hObject || !m_pClientDE) return;

    LTParticle *pCur, *pTail, *pNext;

	if (m_pClientDE->GetParticles(m_hObject, &pCur, &pTail))
	{
		while (pCur && pCur != pTail)
		{
			pNext = pCur->m_pNext;
			m_pClientDE->RemoveParticle(m_hObject, pCur);
			pCur = pNext;
		}
	}
}
