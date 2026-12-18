// The player camera, which Die Hard moved out of CGameClientShell into an object of its own with the head bob manager inside it

#include <windows.h>
#include <stdlib.h>
#include <math.h>
#include "ltvector_ret.h"			// before the SDK's
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmodel.h"
#include "ilttransform.h"
#include "iltphysics.h"
#include "VarTrack.h"

extern ILTClient*		g_pLTClient;
extern ILTModel*		g_pModelLT;
extern ILTTransform*	g_pTransLT;
extern LTFLOAT			g_fDieHardFrameTime;	// the frame time, capped at 0.1

float GetRandom(float min, float max);

// What the unit calls outside itself

int		DieHard_IsZoomed();
int		DieHard_IsCameraHeld();					// this object's m_bHoldCamera
uint32	DieHard_GetDuckCommand();				// the duck command
void*	DieHard_GetSFXMgr();				// the special effect manager
		// ShellGlue.cpp defines it with four arguments, because retail's fifth is never read
void	DieHard_FlashScreen(LTVector* pColor, float fUp, float fStay, float fDown);
inline void DieHard_FlashScreen(LTVector* pColor, float fUp, float fStay, float fDown, int)
{
	DieHard_FlashScreen(pColor, fUp, fStay, fDown);
}

// The footstep player the head bob manager owns
#include "Footsteps_dh.h"

// The head bob manager, whose destructor is inline
#include "HeadBobMgr_dh.h"

// The special effect list
class CSpecialFX;
#include "SpecialFXList.h"

// The special effect manager, whose camera list the camera reads
#include "SFXMgr_dh.h"

#include "CameraFX.h"	// Die Hard's camera effect

// The settings object
#include "GameSettings_dh.h"
extern CDHGameSettings g_DHGameSettings;

// Die Hard's WEAPON record, the fields the recoil reads
#include "WeaponMgr_dh.h"

// The shell's weapon model and overlay, as this unit reads them
#include "GameClientShell_dh.h"

#include "GameClientShell_dh.h"

#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

#undef USRFLG_CAMERA_LIVE	// Die Hard's flag replaces NOLF's
#define USRFLG_CAMERA_LIVE		(1<<18)		// DIEHARD: NOLF's ClientServerShared.h has (1<<5)
#define DH_MSG_CAMERA			0xf5		// the client message the camera sends on and off
#define DH_COMMAND_FOV_UP		0x35
#define DH_COMMAND_FOV_DOWN		0x36
#define DH_COMMAND_LEAN_LEFT	0x2b
#define DH_COMMAND_LEAN_RIGHT	0x2c

#include "ShellCamera_dh.h"

#define DEG2RAD(x)		(((x)*MATH_PI)/180.0f)

static uint8 s_nLastCamType;

// ----------------------------------------------------------------------- //

void CDHShellCamera::SetFirstPersonOffset(LTVector vOffset)
{
	m_vFirstPersonOffset = vOffset;
}

LTBOOL CDHShellCamera::Init(CGameClientShell* pClientShell, ILTClient* pClientDE)
{
	if (m_HeadBobMgr.Init(pClientDE)) return LTTRUE;

	m_fRecoilDecay			= 2.0f;
	m_bUpdatePitch			= LTTRUE;
	m_pClientDE				= pClientDE;
	m_vChasePYR.Init();
	m_vChaseOffset.Init(0.0f, -60.0f, 50.0f);
	m_vFirstPersonOffset.Init();
	m_bFirstPerson			= LTTRUE;
	m_fPitch				= 0.0f;
	m_bEditOffsets			= LTFALSE;
	m_fCamDuck				= 0.0f;
	m_bStartedDuckingDown	= LTFALSE;
	m_bStartedDuckingUp		= LTFALSE;
	m_fDuckDownV			= -75.0f;
	m_fMaxDuckDistance		= -23.0f;
	m_fFov					= 90.0f;
	m_fDuckUpV				= 75.0f;
	m_bLeaning				= LTFALSE;
	m_bUnleaning			= LTFALSE;
	m_fStartDuckTime		= 0.0f;
	m_fMaxLean				= -25.0f;
	m_fLean					= 0.0f;
	m_fLeanInRate			= -75.0f;
	m_fLeanOutRate			= 75.0f;
	m_fLeanStartTime		= 0.0f;
	m_fFireJitterPitch		= 0.0f;
	m_fFireJitterYaw		= 0.0f;
	m_vRecoil.Init();
	m_vDeathCamPos.Init();
	m_rRotation.Init();
	m_vHeadPos.Init();
	m_rHeadRot.Init();
	m_vDeathStartPos.Init();
	m_rDeathStartRot.Init();
	m_bHoldCamera			= LTFALSE;
	m_fDeathCamTime			= 1.0f;
	m_bLeanRight			= LTFALSE;
	m_bLeanLeft				= LTFALSE;
	m_f20					= 0.0f;
	m_bNoHeadBob			= LTFALSE;
	m_bDeathCamStarted		= LTFALSE;
	m_f24					= -75.0f;
	m_fDeathCamStart		= 0.0f;
	m_f18c					= 1.0f;
	m_vLookAtPos.Init();
	m_hPlayerModel			= LTNULL;

	CreateInterfaceCamera();

	return LTFALSE;
}

void CDHShellCamera::CreateInterfaceCamera()
{
	ObjectCreateStruct theStruct;

	uint32 dwWidth, dwHeight;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &dwWidth, &dwHeight);

	INIT_OBJECTCREATESTRUCT(theStruct);

	m_vShakeAmount.Init();

	theStruct.m_Flags = 0;
	theStruct.m_ObjectType = OT_CAMERA;
	theStruct.m_Pos.Init();
	theStruct.m_Rotation.Init();

	m_hInterfaceCamera = g_pLTClient->CreateObject(&theStruct);
	g_pLTClient->SetCameraRect(m_hInterfaceCamera, LTFALSE, 0, 0, dwWidth, dwHeight);
	g_pLTClient->SetCameraFOV(m_hInterfaceCamera, 1.57f, 1.17f);
}

LTBOOL CDHShellCamera::IsLeaning()
{
	return (m_bLeanLeft || m_bLeanRight);
}

void CDHShellCamera::SetPitchLock(LTBOOL bLock, LTFLOAT fPitch)
{
	if (bLock)
	{
		m_bUpdatePitch = LTFALSE;
		m_fPitch = fPitch;
	}
	else
	{
		m_bUpdatePitch = LTTRUE;
	}
}

void CDHShellCamera::StartLookAt(LTVector vPos)
{
	if (m_fLookAtTime != -1.0f) return;

	m_vLookAtPos = vPos;
	m_fLookAtTime = 0.0f;

	LTVector vColor(0.25f, 0.0f, 0.0f);
	DieHard_FlashScreen(&vColor, 0.3f, 0.0f, 0.3f, 0);
}

void CDHShellCamera::SetF18c(LTFLOAT f)
{
	m_f18c = f;
}

void CDHShellCamera::RemoveInterfaceCamera()
{
	g_pLTClient->DeleteObject(m_hInterfaceCamera);
	m_hInterfaceCamera = LTNULL;
}

void CDHShellCamera::SetFOV(LTFLOAT fFov, bool bForce)
{
	if (m_fFov != fFov || bForce)
	{
		m_fFov = fFov;
		LTFLOAT fFovX = DEG2RAD(fFov);
		LTFLOAT fFovY = (480.0f * fFovX) / 640.0f;
		m_pClientDE->SetCameraFOV(m_hCamera, fFovX, fFovY);
	}
}

void CDHShellCamera::SetPitch(LTFLOAT fPitch)
{
	m_fPitch = fPitch;
}

LTFLOAT CDHShellCamera::GetPitch()
{
	return m_fPitch;
}

void CDHShellCamera::SetRotation(LTRotation* pRot)
{
	m_rRotation = *pRot;
}

LTFLOAT CDHShellCamera::GetFOV()
{
	return m_fFov;
}

void CDHShellCamera::ToggleFirstPerson()
{
	SetFirstPerson(!m_bFirstPerson);
}

void CDHShellCamera::SetEditOffsets(LTBOOL bEdit)
{
	m_bEditOffsets = bEdit;
}

void CDHShellCamera::SetPlayerObject(HOBJECT hObj)
{
	m_hPlayer = hObj;
	m_hPlayerModel = hObj;
}

void CDHShellCamera::CreateCamera(HOBJECT hPlayer)
{
	m_hPlayer = hPlayer;
	m_hPlayerModel = hPlayer;

	uint32 dwWidth = 640, dwHeight = 480;

	ObjectCreateStruct theStruct;
	m_pClientDE->GetSurfaceDims(m_pClientDE->GetScreenSurface(), &dwWidth, &dwHeight);

	INIT_OBJECTCREATESTRUCT(theStruct);

	LTVector vPos;
	VEC_INIT(vPos);
	theStruct.m_ObjectType = OT_NORMAL;

	if (m_hPlayer)
	{
		m_pClientDE->GetObjectPos(m_hPlayer, &vPos);
		m_pClientDE->GetObjectRotation(m_hPlayer, &m_rRotation);
	}

	theStruct.m_Pos = vPos;
	theStruct.m_Rotation = m_rRotation;
	theStruct.m_Flags = 0;
	theStruct.m_ObjectType = OT_CAMERA;

	m_hCamera = m_pClientDE->CreateObject(&theStruct);
	m_pClientDE->SetCameraRect(m_hCamera, LTFALSE, 0, 0, dwWidth, dwHeight);

	SetFOV(m_fFov, true);

	INIT_OBJECTCREATESTRUCT(theStruct);
	theStruct.m_Pos = vPos;
	theStruct.m_Rotation = m_rRotation;
	theStruct.m_ObjectType = OT_NORMAL;
	theStruct.m_Flags = 0;

	m_hCameraObject = m_pClientDE->CreateObject(&theStruct);

	LTVector vDims(11.0f, 20.0f, 11.0f);
	g_pLTClient->Physics()->SetObjectDims(m_hCameraObject, &vDims, 0);
}

void CDHShellCamera::RemoveCamera()
{
	if (m_bUsingExternalCamera)
	{
		TurnOffAlternativeCamera(s_nLastCamType);
	}

	m_fFov = 90.0f;

	if (m_hCamera)
	{
		m_pClientDE->DeleteObject(m_hCamera);
		m_hCamera = LTNULL;
		m_pClientDE->DeleteObject(m_hCameraObject);
		m_hCameraObject = LTNULL;
	}
}

void CDHShellCamera::UpdateEditOffsets()
{
	if (m_pClientDE->IsCommandOn(2)) m_vChasePYR.x += 0.05f;
	if (m_pClientDE->IsCommandOn(3)) m_vChasePYR.x -= 0.05f;
	if (m_pClientDE->IsCommandOn(6)) m_vChasePYR.y += 0.05f;
	if (m_pClientDE->IsCommandOn(7)) m_vChasePYR.y -= 0.05f;
	if (m_pClientDE->IsCommandOn(4)) m_vChaseOffset.z -= 5.0f;
	if (m_pClientDE->IsCommandOn(5)) m_vChaseOffset.z += 5.0f;
	if (m_pClientDE->IsCommandOn(0)) m_vChaseOffset.y += 5.0f;
	if (m_pClientDE->IsCommandOn(1)) m_vChaseOffset.y -= 5.0f;
}

void CDHShellCamera::UpdatePitch()
{
	if (!m_bUpdatePitch) return;

	LTFLOAT fRate = DieHard_IsZoomed() ? 0.5f : 1.5f;
	LTFLOAT fScale = DieHard_IsZoomed() ? 12.0f : 4.0f;

	float offsets[3];
	m_pClientDE->GetAxisOffsets(offsets);

	LTFLOAT fPitchDelta = offsets[1] / fScale;

	if (m_pClientDE->IsCommandOn(6))
	{
		m_fPitch -= g_fDieHardFrameTime * fRate;
	}

	if (m_pClientDE->IsCommandOn(7))
	{
		m_fPitch += g_fDieHardFrameTime * fRate;
	}

	// A game controller's right stick, in multiples of the keys' rate, with its own invert in the joystick menu
	LTFLOAT fPadPitch = g_DHGameSettings.PadLookAxis(1);
	if (fPadPitch != 0.0f)
	{
		m_fPitch += fPadPitch * g_fDieHardFrameTime * fRate;
	}

	if (g_DHGameSettings.m_bInvertMouse)
	{
		m_fPitch -= fPitchDelta;
	}
	else
	{
		m_fPitch += fPitchDelta;
	}

	if (m_fPitch > 1.5f) m_fPitch = 1.5f;
	if (m_fPitch < -1.5f) m_fPitch = -1.5f;
}

void CDHShellCamera::UpdateDuck()
{
	LTFLOAT fTime = m_pClientDE->GetTime();

	if (DieHard_GetDuckCommand())
	{
		m_bStartedDuckingUp = LTFALSE;

		if (!m_bStartedDuckingDown)
		{
			m_bStartedDuckingDown = LTTRUE;
			m_fStartDuckTime = fTime;
		}

		m_fCamDuck = (fTime - m_fStartDuckTime) * m_fDuckDownV;

		if (m_fCamDuck < m_fMaxDuckDistance)
		{
			m_fCamDuck = m_fMaxDuckDistance;
		}
	}
	else if (m_fCamDuck < 0.0)
	{
		m_bStartedDuckingDown = LTFALSE;

		if (!m_bStartedDuckingUp)
		{
			m_fStartDuckTime = fTime;
			m_bStartedDuckingUp = LTTRUE;
		}

		m_fCamDuck += (fTime - m_fStartDuckTime) * m_fDuckUpV;

		if (m_fCamDuck > 0.0f)
		{
			m_fCamDuck = 0.0f;
		}
	}
}

void CDHShellCamera::UpdateLeanLeft()
{
	if (m_bLeanRight) return;

	LTFLOAT fTime = m_pClientDE->GetTime();

	if (m_pClientDE->IsCommandOn(DH_COMMAND_LEAN_LEFT))
	{
		m_bUnleaning = LTFALSE;
		m_bLeanLeft = LTTRUE;

		if (!m_bLeaning)
		{
			m_bLeaning = LTTRUE;
			m_fLeanStartTime = fTime;
		}

		m_fLean = (fTime - m_fLeanStartTime) * m_fLeanInRate;

		if (m_fLean < m_fMaxLean)
		{
			m_fLean = m_fMaxLean;
		}
	}
	else if (m_fLean <= 0.0f)
	{
		m_bLeaning = LTFALSE;

		if (!m_bUnleaning)
		{
			m_bUnleaning = LTTRUE;
			m_fLeanStartTime = fTime;
		}

		m_fLean += (fTime - m_fLeanStartTime) * m_fLeanOutRate;

		if (m_fLean >= 0.0f)
		{
			m_fLean = 0.0f;
			m_bLeanLeft = LTFALSE;
		}
	}
	else
	{
		m_bLeanLeft = LTFALSE;
	}
}

void CDHShellCamera::UpdateLeanRight()
{
	if (m_bLeanLeft) return;

	LTFLOAT fTime = m_pClientDE->GetTime();

	if (m_pClientDE->IsCommandOn(DH_COMMAND_LEAN_RIGHT))
	{
		m_bUnleaning = LTFALSE;
		m_bLeanRight = LTTRUE;

		if (!m_bLeaning)
		{
			m_bLeaning = LTTRUE;
			m_fLeanStartTime = fTime;
		}

		m_fLean = (fTime - m_fLeanStartTime) * m_fLeanInRate;

		if (m_fLean < m_fMaxLean)
		{
			m_fLean = m_fMaxLean;
		}
	}
	else if (m_fLean <= 0.0f)
	{
		m_bLeaning = LTFALSE;

		if (!m_bUnleaning)
		{
			m_bUnleaning = LTTRUE;
			m_fLeanStartTime = fTime;
		}

		m_fLean += (fTime - m_fLeanStartTime) * m_fLeanOutRate;

		if (m_fLean >= 0.0f)
		{
			m_fLean = 0.0f;
			m_bLeanRight = LTFALSE;
		}
	}
	else
	{
		m_bLeanRight = LTFALSE;
	}
}

void CDHShellCamera::UpdateDeathCamera()
{
	if (g_DHGameSettings.m_nGameState != 4) return;

	LTFLOAT fTime = m_pClientDE->GetTime();

	HMODELSOCKET hSocket;
	if (g_pModelLT->GetSocket(g_pLTClient->GetClientObject(), "Head", hSocket) != LT_OK) return;

	LTransform transform;
	if (g_pModelLT->GetSocketTransform(g_pGameClientShell->m_334.m_hObject, hSocket, transform, LTTRUE) == LT_OK)
	{
		g_pTransLT->GetPos(transform, m_vHeadPos);
		g_pTransLT->GetRot(transform, m_rHeadRot);
	}

	if (!m_bDeathCamStarted)
	{
		m_bDeathCamStarted = LTTRUE;
		m_fDeathCamStart = fTime;
		m_pClientDE->GetObjectPos(m_hCamera, &m_vDeathStartPos);
		m_pClientDE->GetObjectRotation(m_hCamera, &m_rDeathStartRot);
		m_vDeathDelta = m_vDeathStartPos - m_vHeadPos;
	}

	LTFLOAT fElapsed = fTime - m_fDeathCamStart;
	if (fElapsed > m_fDeathCamTime)
	{
		m_vDeathCamPos = m_vHeadPos;
		m_rRotation = m_rHeadRot;
	}
	else
	{
		LTFLOAT fT = 1.0f - fElapsed / m_fDeathCamTime;
		m_vDeathCamPos = m_vDeathDelta * fT + m_vHeadPos;
		m_rRotation.Slerp(m_rHeadRot, m_rDeathStartRot, fT);
	}

	SetCameraPosRot(&m_vDeathCamPos, &m_rRotation);
}

void CDHShellCamera::SetFirstPerson(LTBOOL bFirstPerson)
{
	m_bFirstPerson = bFirstPerson;

	uint32 dwFlags;
	if (bFirstPerson)
	{
		dwFlags = m_pClientDE->GetObjectFlags(m_hPlayerModel) & ~FLAG_VISIBLE;
	}
	else
	{
		dwFlags = m_pClientDE->GetObjectFlags(m_hPlayerModel) | FLAG_VISIBLE;
	}

	m_pClientDE->SetObjectFlags(m_hPlayerModel, dwFlags);
}

// Scales a vector by a scalar taken by reference
static inline LTVector DH_MulRef(const LTVector& v, const float& s) { return LTVector(v.x * s, v.y * s, v.z * s); }

// The camera's three Euler rotations, by axis
static void DHCamErot(ILTClient* pClient, LTRotation* pRot, int nAxis, float fAmount)
{
	if (nAxis == 0) pClient->EulerRotateX(pRot, fAmount);
	else if (nAxis == 1) pClient->EulerRotateY(pRot, fAmount);
	else pClient->EulerRotateZ(pRot, fAmount);
}
static void DHCamErax(LTRotation* pRot, LTVector* pAxis, float fAmount)
{
	g_pLTClient->RotateAroundAxis(pRot, pAxis, fAmount);
}

void CDHShellCamera::UpdateCameraPosition()
{
	LTVector vPos;
	LTRotation rRot;
	LTVector vR, vF;

	m_pClientDE->GetObjectPos(m_hPlayer, &vPos);
	m_pClientDE->GetObjectRotation(m_hPlayer, &rRot);

	LTVector vOffset(0.0f, 0.0f, 0.0f);
	LTVector vPYR(0.0f, 0.0f, 0.0f);

	if (m_bUsingExternalCamera) return;

	if (m_bFirstPerson)
	{
		if (g_DHGameSettings.m_bPlayerClip)
		{
			vOffset = m_vFirstPersonOffset;

			if (!m_bNoHeadBob)
			{
				m_HeadBobMgr.AdjustCameraPos(vOffset, vPYR);
			}

			vOffset.y += m_fCamDuck;

			LTRotation rCamRot;
			m_pClientDE->GetObjectRotation(m_hCamera, &rCamRot);

			LTVector vU;
			m_pClientDE->GetRotationVectors(&rCamRot, &vU, &vR, &vF);

			if (m_bLeanLeft)
			{
				LTVector vTo = vPos + vR * -30.0f;

				IntersectQuery iQuery;
				IntersectInfo iInfo;

				iQuery.m_From = vPos;
				iQuery.m_To = vTo;
				iQuery.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;

				if (!m_pClientDE->IntersectSegment(&iQuery, &iInfo))
				{
					vOffset += vR * m_fLean;
					vPYR.z -= (m_fLean * (-1.0f / 22.0f)) * -0.12217305f;
				}
			}

			if (m_bLeanRight)
			{
				LTVector vTo = vPos + vR * 30.0f;

				IntersectQuery iQuery;
				IntersectInfo iInfo;

				iQuery.m_From = vPos;
				iQuery.m_To = vTo;
				iQuery.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;

				if (!m_pClientDE->IntersectSegment(&iQuery, &iInfo))
				{
					vOffset -= vR * m_fLean;
					vPYR.z -= (m_fLean * (-1.0f / 22.0f)) * 0.12217305f;
				}
			}

			if (g_DHGameSettings.m_nGameState == 4)
			{
				UpdateDeathCamera();
				return;
			}

			vPYR.y += m_fPitch;

			DHCamErot(m_pClientDE, &rRot, 1, vPYR.x);
			DHCamErot(m_pClientDE, &rRot, 0, vPYR.y);
			DHCamErot(m_pClientDE, &rRot, 2, vPYR.z);

			if (!DieHard_IsCameraHeld())
			{
				vPos += vOffset;
			}
		}
		else
		{
			m_pClientDE->EulerRotateX(&rRot, m_fPitch);
		}
	}
	else
	{
		vPYR = m_vChasePYR;
		vPYR.y += m_fPitch;

		m_pClientDE->EulerRotateY(&rRot, vPYR.x);
		m_pClientDE->EulerRotateX(&rRot, vPYR.y);
		m_pClientDE->EulerRotateZ(&rRot, vPYR.z);

		LTVector vU;
		m_pClientDE->GetRotationVectors(&rRot, &vU, &vR, &vF);

		vOffset += DH_MulRef(vR, m_vChaseOffset.x);
		vOffset += DH_MulRef(vF, m_vChaseOffset.y);
		vOffset += DH_MulRef(vU, m_vChaseOffset.z);

		vPos += vOffset;
	}

	SetCameraPosRot(&vPos, &rRot);
}

void CDHShellCamera::GetCameraPosRot(LTVector* pPos, LTRotation* pRot)
{
	m_pClientDE->GetObjectPos(m_hCamera, pPos);
	m_pClientDE->GetObjectRotation(m_hCamera, pRot);
}

void CDHShellCamera::Update()
{
	if (!m_pClientDE) return;

	if (!m_bFirstPerson && m_bEditOffsets)
	{
		UpdateEditOffsets();
	}

	if (m_pClientDE->IsCommandOn(DH_COMMAND_FOV_UP))
	{
		m_fFov += 1.0f;
		SetFOV(m_fFov, true);
	}
	else if (m_pClientDE->IsCommandOn(DH_COMMAND_FOV_DOWN))
	{
		m_fFov -= 1.0f;
		SetFOV(m_fFov, true);
	}

	UpdateAlternativeCamera();
	m_HeadBobMgr.Update();
	UpdatePitch();
	UpdateDuck();
	UpdateLeanLeft();
	UpdateLeanRight();
	UpdateCameraPosition();
	UpdateCameraShake();
	UpdateRecoil();
	UpdateLookAt();
}

void CDHShellCamera::SetCameraPosRot(LTVector* pPos, LTRotation* pRot)
{
	bool bCollide = false;
	if (!DieHard_IsCameraHeld())
	{
		if (g_DHGameSettings.m_nGameState == 4) bCollide = true;
		if (m_bLeanRight) bCollide = true;
		if (m_bLeanLeft) bCollide = true;
		if (m_vShakeAmount.Mag() > 0.001f) bCollide = true;

		if (!bCollide)
		{
			m_pClientDE->SetObjectPos(m_hCamera, pPos);
			m_pClientDE->SetObjectPos(m_hCameraObject, pPos);
		}
		else
		{
			HOBJECT hMoveObj = g_pGameClientShell->m_334.m_hObject;
			HOBJECT hClientObj = g_pLTClient->GetClientObject();

			uint32 dwMoveFlags = g_pLTClient->GetObjectFlags(hMoveObj);
			uint32 dwClientFlags = g_pLTClient->GetObjectFlags(hClientObj);

			g_pLTClient->SetObjectFlags(hMoveObj, dwMoveFlags & ~FLAG_SOLID);
			g_pLTClient->SetObjectFlags(hClientObj, dwClientFlags & ~FLAG_SOLID);
			g_pLTClient->SetObjectFlags(m_hCameraObject, FLAG_SOLID);

			g_pLTClient->Physics()->MoveObject(m_hCameraObject, pPos, 0);

			LTVector vPos;
			g_pLTClient->GetObjectPos(m_hCameraObject, &vPos);

			g_pLTClient->SetObjectFlags(hMoveObj, dwMoveFlags);
			g_pLTClient->SetObjectFlags(hClientObj, dwClientFlags);
			g_pLTClient->SetObjectFlags(m_hCameraObject, 0);

			m_pClientDE->SetObjectPos(m_hCamera, &vPos);
		}

		m_pClientDE->SetObjectRotation(m_hCamera, pRot);
	}
}

void CDHShellCamera::UpdateRecoil()
{
	if (m_fFireJitterPitch > m_vRecoil.y)
	{
		m_fFireJitterPitch -= (rand() % 5 + 1) * 0.01f;
	}

	LTRotation rRot;
	g_pLTClient->GetObjectRotation(m_hCamera, &rRot);

	LTVector vU, vR, vF;
	g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

	DHCamErax(&rRot, &vR, -m_fFireJitterPitch);

	if (m_fFireJitterYaw != 0.0f)
	{
		DHCamErax(&rRot, &vU, m_fFireJitterYaw);
	}

	LTVector vPos;
	g_pLTClient->GetObjectPos(m_hCamera, &vPos);
	SetCameraPosRot(&vPos, &rRot);

	if (g_pGameClientShell->m_WeaponModel.m_eState == 2 && g_pGameClientShell->m_WeaponModel.m_eLastFireType != 1)
	{
		int nWeaponId = g_pGameClientShell->m_WeaponModel.m_nWeaponId;
		if (nWeaponId == 1 || nWeaponId == 2 || nWeaponId == 3 || nWeaponId == 4)
		{
			SetRecoil(g_pGameClientShell->m_WeaponModel.m_pWeapon->vRecoil);
			AddRecoilPitch(g_pGameClientShell->m_WeaponModel.m_pWeapon->fFireRecoilPitch);
			SetRecoilDecay(g_pGameClientShell->m_WeaponModel.m_pWeapon->fFireRecoilDecay);
			m_fFireJitterYaw = (rand() % 4) * 0.01f - 0.015f;
		}
	}
	else
	{
		m_fFireJitterPitch -= g_fDieHardFrameTime * m_fRecoilDecay;
		m_fFireJitterYaw = 0.0f;
	}

	if (!g_pGameClientShell->m_WeaponModel.m_nWeaponId || g_DHGameSettings.m_nGameState == 4 || g_DHGameSettings.m_nGameState == 5)
	{
		m_fFireJitterPitch -= g_fDieHardFrameTime * m_fRecoilDecay;
		m_fFireJitterYaw = 0.0f;
	}

	if (m_fFireJitterPitch < 0.0f)
	{
		m_fFireJitterPitch = 0.0f;
	}
}

void CDHShellCamera::UpdateLookAt()
{
	if (m_fLookAtTime == -1.0f) return;

	LTRotation rRot;
	g_pLTClient->GetObjectRotation(m_hCamera, &rRot);

	LTVector vU, vR, vF;
	g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

	LTVector vPos;
	g_pLTClient->GetObjectPos(m_hCamera, &vPos);

	LTFLOAT fAngle = (LTFLOAT)sin(m_fLookAtTime * MATH_PI) * 0.39269909f;

	LTVector vOffset;
	vOffset.x = 0.0f;
	vOffset.z = (LTFLOAT)sin(fAngle) * 38.0f;
	vOffset.y = (LTFLOAT)cos(fAngle) * 38.0f;

	LTVector vDir = m_vLookAtPos - vPos;
	vF.y = vDir.y;
	vDir.Normalize();
	vF.Normalize();

	LTFLOAT fYaw = (LTFLOAT)acos(vF.Dot(vDir));

	LTRotation rYaw;
	g_pLTClient->SetupEuler(&rYaw, 0.0f, fYaw, 0.0f);

	LTMatrix mMat;
	g_pLTClient->SetupRotationMatrix(&mMat, &rYaw);

	LTVector vResult;
	MatVMul(&vResult, &mMat, &vOffset);
	vResult.y -= 38.0f;

	LTVector vFlat = m_vLookAtPos - vPos;
	vFlat.Normalize();
	vFlat.y = 0.0f;

	LTVector vUp(0.0f, 1.0f, 0.0f);
	LTVector vAxis = vFlat.Cross(vUp);

	DHCamErax(&rRot, &vAxis, -((LTFLOAT)sin(m_fLookAtTime * MATH_PI) * 0.19634955f));

	m_fLookAtTime += g_fDieHardFrameTime * 4.0f;
	if (m_fLookAtTime > 1.0f)
	{
		m_fLookAtTime = -1.0f;
	}

	SetCameraPosRot(&vPos, &rRot);
}

void CDHShellCamera::UpdateCameraShake()
{
	LTFLOAT fDecayAmount = 2.0f * g_fDieHardFrameTime;

	m_vShakeAmount.x -= fDecayAmount;
	m_vShakeAmount.y -= fDecayAmount;
	m_vShakeAmount.z -= fDecayAmount;

	if (m_vShakeAmount.x < 0.0f) m_vShakeAmount.x = 0.0f;
	if (m_vShakeAmount.y < 0.0f) m_vShakeAmount.y = 0.0f;
	if (m_vShakeAmount.z < 0.0f) m_vShakeAmount.z = 0.0f;

	if (m_vShakeAmount.x <= 0.0f && m_vShakeAmount.y <= 0.0f && m_vShakeAmount.z <= 0.0f) return;

	LTFLOAT faddX = GetRandom(-1.0f, 1.0f) * m_vShakeAmount.x * 3.0f;
	LTFLOAT faddY = GetRandom(-1.0f, 1.0f) * m_vShakeAmount.y * 3.0f;
	LTFLOAT faddZ = GetRandom(-1.0f, 1.0f) * m_vShakeAmount.z * 3.0f;

	LTVector vPos, vAdd;
	vAdd.Init(faddX, faddY, faddZ);

	LTRotation rRot;
	g_pLTClient->GetObjectRotation(m_hCamera, &rRot);

	g_pLTClient->GetObjectPos(m_hCamera, &vPos);
	vPos += vAdd;

	SetCameraPosRot(&vPos, &rRot);

	HLOCALOBJ hWeapon = g_pGameClientShell->m_WeaponModel.m_hObject;
	if (!hWeapon) return;

	g_pLTClient->GetObjectPos(hWeapon, &vPos);

	vAdd += 0.95f;
	vPos += vAdd;
	g_pLTClient->SetObjectPos(hWeapon, &vPos);
}

void CDHShellCamera::ShakeScreen(LTVector vShake)
{
	VEC_ADD(m_vShakeAmount, m_vShakeAmount, vShake);

	if (m_vShakeAmount.x > 10.0f) m_vShakeAmount.x = 10.0f;
	if (m_vShakeAmount.y > 10.0f) m_vShakeAmount.y = 10.0f;
	if (m_vShakeAmount.z > 10.0f) m_vShakeAmount.z = 10.0f;
}

void CDHShellCamera::SetRecoil(LTVector vRecoil)
{
	m_vRecoil = vRecoil;

	if (m_vRecoil.x > 10.0f) m_vRecoil.x = 10.0f;
	if (m_vRecoil.y > 10.0f) m_vRecoil.y = 10.0f;
	if (m_vRecoil.z > 10.0f) m_vRecoil.z = 10.0f;
}

void CDHShellCamera::SetRecoilPitch(LTFLOAT fPitch)
{
	m_fFireJitterPitch = fPitch;
}

void CDHShellCamera::AddRecoilPitch(LTFLOAT fPitch)
{
	m_fFireJitterPitch += fPitch;
}

void CDHShellCamera::SetRecoilDecay(LTFLOAT fDecay)
{
	m_fRecoilDecay = fDecay;
}

LTRESULT CDHShellCamera::RenderCamera()
{
	return m_pClientDE->RenderCamera(m_hCamera);
}

CDHShellCamera::CDHShellCamera()
{
	m_fLookAtTime			= -1.0f;
	m_bLastAllowPlayerMovement	= LTTRUE;
	m_bAllowPlayerMovement	= LTTRUE;
	m_bCameraPosInited		= LTFALSE;
	m_bUsingExternalCamera	= LTFALSE;
	m_hCamera				= LTNULL;
	m_hCameraObject			= LTNULL;
	m_HeadBobMgr.m_pFootsteps	= LTNULL;
}

CDHShellCamera::~CDHShellCamera()
{
}

LTBOOL CDHShellCamera::UpdateAlternativeCamera()
{
	m_bLastAllowPlayerMovement = m_bAllowPlayerMovement;
	m_bAllowPlayerMovement = LTTRUE;

	HOBJECT hObj = LTNULL;

	CSpecialFXList* pCameraList = ((CSFXMgr*)DieHard_GetSFXMgr())->GetCameraList();
	if (pCameraList)
	{
		int nNum = pCameraList->GetSize();

		for (int i = 0; i < nNum; i++)
		{
			CCameraFX* pCamFX = (CCameraFX*)(*pCameraList)[i];
			if (!pCamFX) continue;

			hObj = pCamFX->GetServerObj();

			if (hObj)
			{
				uint32 dwUsrFlags;
				g_pLTClient->GetObjectUserFlags(hObj, &dwUsrFlags);

				if (dwUsrFlags & USRFLG_CAMERA_LIVE)
				{
					m_bAllowPlayerMovement = pCamFX->AllowPlayerMovement();

					SetFOV(pCamFX->GetFOV(), false);

					g_pLTClient->GetObjectPos(m_hCamera, &m_vSavedPos);
					g_pLTClient->GetObjectRotation(m_hCamera, &m_rSavedRot);

					LTVector vPos;
					g_pLTClient->GetObjectPos(hObj, &vPos);
					g_pLTClient->SetObjectPos(m_hCamera, &vPos);
					m_bCameraPosInited = LTTRUE;

					LTRotation rRot;
					g_pLTClient->GetObjectRotation(hObj, &rRot);
					g_pLTClient->SetObjectRotation(m_hCamera, &rRot);

					if (pCamFX->IsListener())
					{
						g_pLTClient->SetListener(LTFALSE, &vPos, &rRot);
					}

					s_nLastCamType = pCamFX->GetType();

					if (!m_bUsingExternalCamera)
					{
						TurnOnAlternativeCamera(s_nLastCamType);
					}

					return LTTRUE;
				}
			}
		}
	}

	if (m_bUsingExternalCamera)
	{
		g_pLTClient->SetListener(LTTRUE, LTNULL, LTNULL);
		TurnOffAlternativeCamera(s_nLastCamType);
	}

	return LTFALSE;
}

void CDHShellCamera::TurnOnAlternativeCamera(uint8 nCamType)
{
	g_pGameClientShell->m_InterfaceMgr.m_bLetterBox = (nCamType == 1);
	g_pGameClientShell->m_WeaponModel.SetVisible(LTFALSE);
	g_pGameClientShell->m_OverlayModel.SetVisible(LTFALSE);

	m_bUsingExternalCamera = LTTRUE;
	m_bHoldCamera = LTTRUE;

	SetFOV(m_fFov, true);

	m_bShowClientObject = g_DHGameSettings.m_bShowClientObject;
	m_bShowServerObject = g_DHGameSettings.m_bShowServerObject;
	g_DHGameSettings.SetShowClientObject(LTFALSE);
	g_DHGameSettings.SetShowServerObject(LTFALSE);

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(DH_MSG_CAMERA);
	g_pLTClient->WriteToMessageByte(hMessage, LTTRUE);
	g_pLTClient->EndMessage(hMessage);
}

void CDHShellCamera::TurnOffAlternativeCamera(uint8 nCamType)
{
	m_bUsingExternalCamera = LTFALSE;

	g_pGameClientShell->m_InterfaceMgr.m_bLetterBox = LTFALSE;
	g_pGameClientShell->m_WeaponModel.SetVisible(LTTRUE);
	g_pGameClientShell->m_OverlayModel.SetVisible(LTTRUE);

	m_bHoldCamera = LTFALSE;

	SetFOV(90.0f, true);

	g_DHGameSettings.SetShowClientObject(m_bShowClientObject);
	g_DHGameSettings.SetShowServerObject(m_bShowServerObject);

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(DH_MSG_CAMERA);
	g_pLTClient->WriteToMessageByte(hMessage, LTFALSE);
	g_pLTClient->EndMessage(hMessage);
}

// Three empty members the shell calls from its save, load and OnEngineTerm
void CDHShellCamera::Save(HMESSAGEWRITE hWrite) {}
void CDHShellCamera::Load(HMESSAGEREAD hRead) {}
void CDHShellCamera::OnEngineTerm() {}
