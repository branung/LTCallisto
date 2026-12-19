// Die Hard's copy of NOLF's ShellCasingFX.cpp, with its changes marked DIEHARD.
// The eject sound plays once, 0.7 seconds after the shell is made, a resting shell is removed when more than fifteen objects are within 64 units, and there is no bounce.

#include "dhfx.h"	// DIEHARD: this directory's effect headers and Die Hard's USRFLG_VISIBLE
#include "stdafx.h"
#include "ShellCasingFX.h"
#include "iltclient.h"
#include "ltlink.h"
#include "ClientUtilities.h"
#include "WeaponMgr.h"
#include "DHWeapon.h"
#include "client_physics.h"

#define MAX_BOUNCE_COUNT 3

// DIEHARD: Die Hard's client_physics signature
LTBOOL UpdateMovingObject(LTFLOAT fTimeStep, PhysicsState *pState, MovingObject *pObject, LTVector *pNewPos);
HOBJECT DieHard_GetCamera();						// in ShellGlue.cpp
extern LTFLOAT g_fDieHardFrameTime;
HLTSOUND DieHard_PlaySoundFromPos(LTVector* pPos, char* pName, float fRadius, int nPriority,
								uint32 dwFlags, int nVolume, float fPitch);


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CShellCasingFX::CShellCasingFX
//
//	PURPOSE:	Initialize
//
// ----------------------------------------------------------------------- //

CShellCasingFX::CShellCasingFX()
{
    m_rRot.Init();
	m_vStartPos.Init();
	m_vStartVel.Init();
	m_nWeaponId = WMGR_INVALID_ID;
	m_nAmmoId	= WMGR_INVALID_ID;
    m_b3rdPerson = LTFALSE;

	m_dwFlags		= FLAG_VISIBLE; // | FLAG_NOLIGHT;
	m_fExpireTime	= 0.0f;
    m_bInVisible    = LTTRUE;
    m_bResting      = LTFALSE;
	m_nBounceCount	= MAX_BOUNCE_COUNT;	// Set maximum bounces
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CShellCasingFX::Init
//
//	PURPOSE:	Create the shell casing
//
// ----------------------------------------------------------------------- //

LTBOOL CShellCasingFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!psfxCreateStruct) return LTFALSE;

	CSpecialFX::Init(psfxCreateStruct);

	SHELLCREATESTRUCT* pShell = (SHELLCREATESTRUCT*)psfxCreateStruct;

    m_rRot = pShell->rRot;
	VEC_COPY(m_vStartPos, pShell->vStartPos);
	m_nWeaponId = pShell->nWeaponId;
	m_nAmmoId	= pShell->nAmmoId;
	m_dwFlags  |= pShell->dwFlags;
	m_vStartVel = pShell->vStartVel;
	m_b3rdPerson = pShell->b3rdPerson;


	VEC_SET(m_vScale, 1.0f, 1.0f, 1.0f);

	m_fUpdateDelta = 0.03f;		// DIEHARD

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CShellCasingFX::CreateObject
//
//	PURPOSE:	Create the model associated with the shell
//
// ----------------------------------------------------------------------- //

LTBOOL CShellCasingFX::CreateObject(ILTClient *pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE)) return LTFALSE;

	// Setup the shell...

	DHAMMO* pAmmo = (DHAMMO*)g_pWeaponMgr->GetAmmo(m_nAmmoId);
    if (!pAmmo || !pAmmo->pFireFX) return LTFALSE;

	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

	SAFE_STRCPY(createStruct.m_Filename, pAmmo->pFireFX->szShellModel);
	SAFE_STRCPY(createStruct.m_SkinName, pAmmo->pFireFX->szShellSkin);
	m_vScale = pAmmo->pFireFX->vShellScale;

	createStruct.m_ObjectType = OT_MODEL;
	createStruct.m_Flags = m_dwFlags;
	VEC_COPY(createStruct.m_Pos, m_vStartPos);
    createStruct.m_Rotation = m_rRot;

	m_hObject = pClientDE->CreateObject(&createStruct);
    if (!m_hObject) return LTFALSE;

	m_pClientDE->SetObjectScale(m_hObject, &m_vScale);

	// User camera rotation if not 3rd person ;)

	if (!m_b3rdPerson)
	{
		// DIEHARD: the camera object's rotation, fetched before the interface is loaded
		HOBJECT hCamera = DieHard_GetCamera();
		m_pClientDE->GetObjectRotation(hCamera, &m_rRot);
	}

    LTVector vU, vR, vF;
	pClientDE->GetRotationVectors(&m_rRot, &vU, &vR, &vF);

	VEC_MULSCALAR(vU, vU, GetRandom(50.0f, 110.0f));
	VEC_MULSCALAR(vR, vR, GetRandom(50.0f, 110.0f));

	m_vStartVel += (vU + vR);

	InitMovingObject(&m_movingObj, &m_vStartPos, &m_vStartVel);;

	// DIEHARD: the creation time is kept, and the eject sound is still to play
	m_fStartTime = pClientDE->GetTime();
	m_fDieTime = m_fStartTime + GetRandom(10.0f, 15.0f);
	m_bPlayedSound = LTFALSE;

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CShellCasingFX::Update
//
//	PURPOSE:	Update the shell
//
// ----------------------------------------------------------------------- //

LTBOOL CShellCasingFX::Update()
{
    if (!m_hObject || !m_pClientDE) return LTFALSE;

    if (m_pClientDE->GetTime() > m_fDieTime) return LTFALSE;

	// DIEHARD: one of four eject sounds, once, 0.7 seconds after the shell was made

	if (m_pClientDE->GetTime() - m_fStartTime > 0.7f && !m_bPlayedSound)
	{
		m_bPlayedSound = LTTRUE;

		switch (GetRandom(1, 4))
		{
			case 1:
				DieHard_PlaySoundFromPos(&m_movingObj.m_vPos, "Weapons\\Sound\\Shell1.wav", 500.0f, 0, 0, 100, 1.0f);
			break;

			case 2:
				DieHard_PlaySoundFromPos(&m_movingObj.m_vPos, "Weapons\\Sound\\Shell2.wav", 500.0f, 0, 0, 100, 1.0f);
			break;

			case 3:
				DieHard_PlaySoundFromPos(&m_movingObj.m_vPos, "Weapons\\Sound\\Shell3.wav", 500.0f, 0, 0, 100, 1.0f);
			break;

			case 4:
				DieHard_PlaySoundFromPos(&m_movingObj.m_vPos, "Weapons\\Sound\\Shell4.wav", 500.0f, 0, 0, 100, 1.0f);
			break;
		}

		return LTTRUE;
	}

    if (m_bResting) return LTTRUE;

    LTRotation rRot;

	// If velocity slows enough, and we're on the ground, just stop bouncing and just wait to expire.

	if (m_movingObj.m_dwPhysicsFlags & MO_RESTING)
	{
        m_bResting = LTTRUE;

		// Stop the spinning...

		m_pClientDE->SetupEuler(&rRot, 0, m_fYaw, 0);
		m_pClientDE->SetObjectRotation(m_hObject, &rRot);

		// Shell is at rest, we can add a check here to see if we really want
		// to keep it around depending on detail settings...

		// DIEHARD: the test NOLF has commented out
		HLOCALOBJ hObjs[1];
        uint32 nNumFound, nBogus;
		m_pClientDE->FindObjectsInSphere(&m_movingObj.m_vPos, 64.0f, hObjs, 1, &nBogus, &nNumFound);

		// Remove thyself...
        if (nNumFound > 15) return LTFALSE;
	}
	else
	{
		if (m_fPitchVel != 0 || m_fYawVel != 0)
		{
			// DIEHARD: the frame time, at least the update delta
            LTFLOAT fDeltaTime = LTMAX(g_fDieHardFrameTime, m_fUpdateDelta);

			m_fPitch += m_fPitchVel * fDeltaTime;
			m_fYaw   += m_fYawVel * fDeltaTime;

			m_pClientDE->SetupEuler(&rRot, m_fPitch, m_fYaw, 0.0f);
			m_pClientDE->SetObjectRotation(m_hObject, &rRot);
		}
	}


    LTVector vNewPos;
    if (UpdateMovingObject(m_fUpdateDelta, LTNULL, &m_movingObj, &vNewPos))
	{
		// DIEHARD: no bounce, and the record is built and not used
		ClientIntersectInfo info;

		m_movingObj.m_vPos = vNewPos;

        if (m_pClientDE->GetPointStatus(&vNewPos) == LT_OUTSIDE)
		{
            return LTFALSE;
		}

		m_pClientDE->SetObjectPos(m_hObject, &vNewPos);
	}

    return LTTRUE;
}
