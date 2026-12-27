// The second unit of Die Hard's client move manager: CMoveMgr::Update and the steps it runs each frame.
// Update builds a step mask and runs one function per step, and some steps clear the bits of the steps they replace.
// Where a step is NOLF's it keeps NOLF's name.

#include <stddef.h>
#include <math.h>
#include <windows.h>
#include "ltvector_ret.h"	// Before the SDK's, so compound operators return *this
#include "CMoveMgr_dh.h"
#include "ContainerCodes.h"
#include "MsgIDs.h"
#include "DamageTypes.h"
#include "SoundTypes.h"
#include "GameSettings_dh.h"

// Die Hard's PlayerShared.h: the camera offset, which each unit that includes it gets a copy of

// ----------------------------------------------------------------------- //
// What the unit calls outside itself
// ----------------------------------------------------------------------- //

int		DieHard_AllowPlayerMovement();
int		DieHard_GetContainerCode();
LTBOOL	DieHard_PlayerNotDead();
int		DieHard_IsZoomed();	// Set, the mouse turns at a third
void	DieHard_GetCameraRotation(LTRotation* pRot);
int		DieHard_IsLeaning();	// Set, UpdateHeld runs
void	DieHard_ClearPitchLock();
uint32	DieHard_GetStamina();	// 0-100 in tens
void	DieHard_SendSprint(LTBOOL bValue);
#include "CMoveMgr_dh.h"
CMoveMgr* DieHard_GetMoveMgr();
HOBJECT	DieHard_GetCamera();

// Always 0. UpdateControlFlags and UpdateRotation ask it before reading the keys.
int		DieHard_F66380();

extern int		g_nDieHardForceMove;	// Clear, Update drops step 0x800
extern int		g_nDieHardStartRender;	// Clear, Update drops step 1
extern float	g_fDieHardSpeedScale;	// When not 0, it scales every acceleration

// While the radio holds the player, Update runs UpdateStopped
#include "Radio_dh.h"
extern CDHRadio g_DieHardRadio;

// Two objects MoveLocalSolidObject hands the new position and velocity to
#include "AIList_dh.h"
extern CDHNodeOutline* g_pDHNodeOutline;

#include "AIPushTable_dh.h"
extern CDHPushTable* g_pDHPushTable;

#include "ClientSoundMgr_dh.h"
extern CClientSoundMgr* g_pClientSoundMgr;

#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

int GetRandom(int lo, int hi);
extern LTVector g_vDieHardUp;

SurfaceType GetSurfaceType(HOBJECT hObj);
SurfaceType GetSurfaceType(CollisionInfo & Info);	// The surface stood on

#define DH_SPECTATOR_SPEED		2975.0f
#define DH_SPECTATOR_MAXVEL		300.0f
#define DH_WALK_ACCEL			850.0f
#define DH_RUN_ACCEL			2975.0f
#define DH_JUMP_VEL				450.0f
#define DH_MAX_RUNJUMP_VEL		350.0f
#define DH_MAX_VEL				240.0f

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::Update
//
//	PURPOSE:	The frame's movement: the step mask, then each step
//
// ----------------------------------------------------------------------- //

void CMoveMgr::Update()
{
	if (!m_bDH10 || !m_hObject || !g_pLTClient->GetClientObject() || !DieHard_AllowPlayerMovement()) return;

	uint32 dwMask = 0xffffffff;
	if (!g_nDieHardForceMove) dwMask = 0xfffff7ff;
	if (!g_nDieHardStartRender) dwMask &= ~DH_STEP_CONTROLFLAGS;

	m_eCurContainerCode = DieHard_GetContainerCode();

	LTVector vRight, vForward;

	UpdateControlFlags(&dwMask);
	UpdateRotation(&dwMask, &vRight, &vForward);

	if (!g_DHGameSettings.m_bPlayerClip)
	{
		UpdateSpectatorMotion(&dwMask, &vRight, &vForward);
		return;
	}

	UpdateAnimation(&dwMask);
	UpdateContainers(&dwMask);

	if (m_bOnPlatform)
	{
		UpdateOnPlatform(&dwMask);
	}

	if (m_bBodyInLiquid)
	{
		UpdateSwimMotion(&dwMask, &vRight, &vForward);
	}

	UpdateExposure(&dwMask);

	if (m_bBodyOnLadder)
	{
		UpdateLadderMotion(&dwMask, &vRight, &vForward);
	}

	if (DieHard_IsLeaning() && m_bOnGround)
	{
		UpdateHeld(&dwMask);
	}

	if (g_DieHardRadio.IsPosLocked())
	{
		UpdateStopped(&dwMask);
	}

	if (m_1d4.m_hObject)
	{
		m_1d4.Update(&dwMask, m_dwControlFlags, &vRight, &vForward);
	}

	UpdateContainerMotion(&dwMask);
	UpdateOnGround(&dwMask);
	UpdateAcceleration(&dwMask, &vRight, &vForward);
	UpdateVelocity(&dwMask);
	UpdateNormalFriction(&dwMask);
	MoveLocalSolidObject(&dwMask);
}

LTVector* CMoveMgr::GetLastVelocity()
{
	return &m_vLastVel;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateExposure
//
//	PURPOSE:	A timer: 15 s after it is set, 0.1 of damage type 4
//				(NOLF's DT_CHOKE) every 2 s; after it clears, the same amount
//				back through client message 6, 0.1 every 2 s, until what was
//				dealt is repaid. The argument is unused.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateExposure(uint32* pMask)
{
	LTFLOAT fTime = g_pLTClient->GetTime();

	if (m_nDH70 == 0)
	{
		if (m_bDH50)
		{
			m_fDH74 = fTime;
			m_nDH70 = 1;
		}
	}
	else if (m_nDH70 == 1)
	{
		if (!m_bDH50)
		{
			m_fDH74 = fTime;

			if (m_fDH78 != 0.0f)
			{
				m_nDH70 = 3;
			}
			else
			{
				m_nDH70 = 0;
			}
		}
		else if (fTime - m_fDH74 > 15.0f)
		{
			m_fDH74 = fTime;
			m_nDH70 = 2;
			m_fDH78 = 0.0f;
		}
	}
	else if (m_nDH70 == 2)
	{
		if (!m_bDH50)
		{
			m_fDH74 = fTime;
			m_nDH70 = 3;
		}
		else if (fTime - m_fDH74 > 2.0f)
		{
			m_fDH74 = fTime;
			m_fDH78 += 0.1f;
			m_nDH70 = 2;

			LTVector vDir(0, 1, 0);

			HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(MID_PLAYER_CLIENTMSG);
			g_pLTClient->WriteToMessageByte(hMessage, CP_DAMAGE);
			g_pLTClient->WriteToMessageByte(hMessage, DT_CHOKE);
			g_pLTClient->WriteToMessageFloat(hMessage, 0.1f);
			g_pLTClient->WriteToMessageVector(hMessage, &vDir);
			g_pLTClient->WriteToMessageByte(hMessage, 0);
			g_pLTClient->WriteToMessageObject(hMessage, g_pLTClient->GetClientObject());
			g_pLTClient->EndMessage(hMessage);
		}
	}
	else if (m_nDH70 == 3)
	{
		if (m_fDH78 < 0.01f)
		{
			m_nDH70 = 0;
			m_fDH78 = 0.0f;
			m_fDH74 = fTime;
		}
		else if (m_bDH50 && fTime - m_fDH74 > 1.0f)
		{
			m_fDH74 = fTime;
			m_nDH70 = 1;
		}
		else if (fTime - m_fDH74 > 2.0f)
		{
			m_fDH74 = fTime;
			m_fDH78 -= 0.1f;
			m_nDH70 = 3;

			LTVector vDir(0, 1, 0);

			HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(MID_PLAYER_CLIENTMSG);
			g_pLTClient->WriteToMessageByte(hMessage, 6);
			g_pLTClient->WriteToMessageByte(hMessage, DT_CHOKE);
			g_pLTClient->WriteToMessageFloat(hMessage, 0.1f);
			g_pLTClient->WriteToMessageVector(hMessage, &vDir);
			g_pLTClient->WriteToMessageByte(hMessage, 0);
			g_pLTClient->WriteToMessageObject(hMessage, g_pLTClient->GetClientObject());
			g_pLTClient->EndMessage(hMessage);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::ToggleSprint
//
//	PURPOSE:	Off if on; on only with half the stamina or more.
//				ApplyStamina turns it off below 30.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::ToggleSprint()
{
	if (m_bSprint)
	{
		m_bSprint = LTFALSE;
	}
	else if (DieHard_GetStamina() >= 50)
	{
		m_bSprint = LTTRUE;
	}

	DieHard_SendSprint(m_bSprint);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateControlFlags
//
//	PURPOSE:	The server's control bits from the client's commands. Duck
//				stays on while there is no room to stand (CanStandUp).
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateControlFlags(uint32* pMask)
{
	if (!(*pMask & DH_STEP_CONTROLFLAGS)) return;

	m_dwLastControlFlags = m_dwControlFlags;
	m_dwControlFlags = 0;

	if (g_DHGameSettings.m_nGameState == 4) return;

	if (g_pLTClient->IsCommandOn(10) && !DieHard_F66380())
	{
		m_dwControlFlags |= DH_CFLG_DUCK;
	}

	if (g_pLTClient->IsCommandOn(12) || m_bSprint)
	{
		m_dwControlFlags |= DH_CFLG_RUN;
	}

	if (g_pLTClient->IsCommandOn(11) && !(m_dwControlFlags & DH_CFLG_DUCK))
	{
		m_dwControlFlags |= DH_CFLG_JUMP;
	}

	if (g_pLTClient->IsCommandOn(0)) m_dwControlFlags |= DH_CFLG_FORWARD;
	if (g_pLTClient->IsCommandOn(1)) m_dwControlFlags |= DH_CFLG_REVERSE;
	if (g_pLTClient->IsCommandOn(2)) m_dwControlFlags |= DH_CFLG_LEFT;
	if (g_pLTClient->IsCommandOn(3)) m_dwControlFlags |= DH_CFLG_RIGHT;
	if (g_pLTClient->IsCommandOn(4)) m_dwControlFlags |= DH_CFLG_STRAFE_LEFT;
	if (g_pLTClient->IsCommandOn(5)) m_dwControlFlags |= DH_CFLG_STRAFE_RIGHT;

	uint32 dwMoving = m_dwControlFlags & DH_CFLG_MOVING;

	if (g_pLTClient->IsCommandOn(0x2b) && !dwMoving)
	{
		m_dwControlFlags |= DH_CFLG_LLEAN;
	}

	if (g_pLTClient->IsCommandOn(0x2c) & !dwMoving)
	{
		m_dwControlFlags |= DH_CFLG_RLEAN;
	}

	if ((m_dwLastControlFlags & DH_CFLG_DUCK) && !(m_dwControlFlags & DH_CFLG_DUCK) && !CanStandUp())
	{
		m_dwControlFlags &= ~DH_CFLG_JUMP;
		m_dwControlFlags |= DH_CFLG_DUCK;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateRotation
//
//	PURPOSE:	The yaw: the mouse (a quarter, or a twelfth while zoomed)
//				and the turn keys (1.5 a second). The object
//				gets SetupEuler(0, yaw, 0); the right vector is flattened.
//				The yaw is never wrapped.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateRotation(uint32* pMask, LTVector* pRight, LTVector* pForward)
{
	if (!(*pMask & DH_STEP_ROTATION)) return;

	float offsets[3];
	g_pLTClient->GetAxisOffsets(offsets);

	if (DieHard_PlayerNotDead())
	{
		float fScale = DieHard_IsZoomed() ? 0.0833333358f : 0.25f;
		m_fYaw += offsets[0] * fScale;

		if (!DieHard_F66380())
		{
			if (g_pLTClient->IsCommandOn(2))
			{
				m_fYaw -= g_fDieHardFrameTime * 1.5f;
			}

			if (g_pLTClient->IsCommandOn(3))
			{
				m_fYaw += g_fDieHardFrameTime * 1.5f;
			}

			// A game controller's right stick, as the mouse turns
			float fPadYaw = g_DHGameSettings.PadLookAxis(0);
			if (fPadYaw != 0.0f)
			{
				m_fYaw += fPadYaw * g_fDieHardFrameTime * (DieHard_IsZoomed() ? 0.5f : 1.5f);
			}
		}
	}

	LTRotation rRot;
	g_pLTClient->SetupEuler(&rRot, 0.0f, m_fYaw, 0.0f);
	g_pLTClient->SetObjectRotation(m_hObject, &rRot);
	DieHard_GetCameraRotation(&rRot);

	LTVector vUp;
	g_pLTClient->GetRotationVectors(&rRot, &vUp, pRight, pForward);
	pRight->y = 0.0f;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateNormalFriction
//
//	PURPOSE:	NOLF's, with a constant 2400 for m_fRunVel/fSlideToStopTime.
//				The slowed velocity is computed into vCurVel and never used:
//				what is set is vVel, still zero, so standing still on the
//				ground stops the object dead (all three axes).
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateNormalFriction(uint32* pMask)
{
	if (!(*pMask & DH_STEP_FRICTION)) return;

	LTVector vZero(0, 0, 0);

	if ( !(m_dwControlFlags & DH_CFLG_MOVING) && !m_bJumped && m_bOnGround &&
		 m_vTotalCurrent == vZero && m_fTotalViscosity == 0.0f)
	{
		LTVector vCurVel = GetVelocity();

		LTFLOAT fYVal = vCurVel.y;
		vCurVel.y = 0.0f;

		LTVector vVel(0, 0, 0);

		if (vCurVel.Mag() > 5.0f)
		{
			LTVector vDir = vCurVel;
			vDir.Norm();

			LTFLOAT fAdjust = g_fDieHardFrameTime * 2400.0f;

			LTVector vSlow = (vDir * fAdjust);

			if (VEC_MAGSQR(vSlow) < VEC_MAGSQR(vCurVel))
			{
				vCurVel -= vSlow;
			}
			else
			{
				vCurVel.Init();
			}

			vCurVel.y = fYVal;
		}
		else
		{
			vCurVel.Init();
		}

		m_vLastVel = vVel;
		g_pDieHardPhysicsLT->SetVelocity(m_hObject, &vVel);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::MoveLocalSolidObject
//
//	PURPOSE:	NOLF's, with a guard: an offset longer than 100 is zeroed and
//				the object stopped; step 0x800 lifts the offset by 0.1; and two
//				global objects see the new position and velocity first.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::MoveLocalSolidObject(uint32* pMask)
{
	if (!(*pMask & DH_STEP_MOVE)) return;

	MoveInfo info;
	LTVector vVel, curPos, newPos;

	info.m_hObject = m_hObject;
	info.m_dt = g_fDieHardFrameTime;
	((ILTClientPhysics*)g_pDieHardPhysicsLT)->UpdateMovement(&info);

	if (info.m_Offset.y*info.m_Offset.y + info.m_Offset.x*info.m_Offset.x + info.m_Offset.z*info.m_Offset.z > 10000.0f)
	{
		info.m_Offset.Normalize();
		info.m_Offset = info.m_Offset * 0.0f;

		m_vLastVel.Init();
		g_pDieHardPhysicsLT->SetVelocity(m_hObject, &LTVector(0, 0, 0));
		g_pDieHardPhysicsLT->SetAcceleration(m_hObject, &LTVector(0, 0, 0));
	}

	if (*pMask & 0x800)
	{
		info.m_Offset.y += 0.1f;
	}

	if (info.m_Offset.y*info.m_Offset.y + info.m_Offset.x*info.m_Offset.x + info.m_Offset.z*info.m_Offset.z > 0.001f)
	{
		g_pDieHardPhysicsLT->GetVelocity(m_hObject, &vVel);
		g_pLTClient->GetObjectPos(m_hObject, &curPos);
		newPos = curPos + info.m_Offset;

		if (g_pDHPushTable)
		{
			g_pDHPushTable->PushOut(&newPos, &vVel);
		}

		if (g_pDHNodeOutline)
		{
			g_pDHNodeOutline->PushOut(&newPos, &vVel);
		}

		g_pDieHardPhysicsLT->MoveObject(m_hObject, &newPos, 0);
	}
	else if (g_pDHNodeOutline && g_pDHNodeOutline->HasModel())
	{
		g_pDieHardPhysicsLT->GetVelocity(m_hObject, &vVel);
		g_pLTClient->GetObjectPos(m_hObject, &curPos);
		newPos = curPos;

		g_pDHPushTable->PushOut(&newPos, &vVel);
		g_pDHNodeOutline->PushOut(&newPos, &vVel);

		if (newPos.DistSqr(curPos) > 0.001f)
		{
			g_pDieHardPhysicsLT->MoveObject(m_hObject, &newPos, 0);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateSpectatorMotion
//
//	PURPOSE:	While g_DHGameSettings.m_bPlayerClip is clear, the only step: the object
//				flies with the keys at 2975 a second, capped at 300, by
//				SetObjectPos, with no acceleration.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateSpectatorMotion(uint32* pMask, LTVector* pRight, LTVector* pForward)
{
	float fSpeed = DH_SPECTATOR_SPEED;
	if (g_fDieHardSpeedScale != 0.0f)
	{
		fSpeed *= g_fDieHardSpeedScale;
	}

	LTVector vZero(0, 0, 0);
	g_pDieHardPhysicsLT->SetAcceleration(m_hObject, &vZero);

	LTVector vMove(0, 0, 0);

	if (m_dwControlFlags & DH_CFLG_FORWARD)
	{
		vMove = *pForward * fSpeed;
	}

	if (m_dwControlFlags & DH_CFLG_REVERSE)
	{
		vMove -= *pForward * fSpeed;
	}

	if (m_dwControlFlags & DH_CFLG_STRAFE_LEFT)
	{
		vMove -= *pRight * fSpeed;
	}

	if (m_dwControlFlags & DH_CFLG_STRAFE_RIGHT)
	{
		vMove += *pRight * fSpeed;
	}

	if (vMove.Mag() > DH_SPECTATOR_MAXVEL)
	{
		vMove.Norm();
		vMove *= DH_SPECTATOR_MAXVEL;
	}

	LTVector vPos;
	g_pLTClient->GetObjectPos(m_hObject, &vPos);
	vPos += vMove * g_fDieHardFrameTime;
	g_pLTClient->SetObjectPos(m_hObject, &vPos);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateContainers
//
//	PURPOSE:	The ladder, the water and the platform from the containers
//				the server sent, the water's two sounds, and gravity off in
//				water or on a ladder unless on a platform.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateContainers(uint32* pMask)
{
	if (!(*pMask & DH_STEP_CONTAINERS)) return;

	uint32 dwGravity = g_pLTClient->GetObjectFlags(m_hObject) & FLAG_GRAVITY;

	uint32 i;

	m_bBodyOnLadder = LTFALSE;
	for (i=0; i < m_nContainers; i++)
	{
		if (!m_Containers[i].m_bHidden && m_Containers[i].m_ContainerCode == CC_LADDER)
		{
			m_hLadderObject = m_Containers[i].m_hObject;
			m_vLadderNormal = m_Containers[i].m_vLadderNormal;
			m_bBodyOnLadder = LTTRUE;
			break;
		}
	}

	{
		LTBOOL bWasInLiquid = m_bBodyInLiquid;

		m_bBodyInLiquid = LTFALSE;
		for (i=0; i < m_nContainers; i++)
		{
			if (!m_Containers[i].m_bHidden && m_Containers[i].m_ContainerCode == CC_WATER)
			{
				if (IsLiquid((ContainerCode)m_Containers[i].m_ContainerCode))
				{
					m_bBodyInLiquid = LTTRUE;
					m_hLiquidObject = m_Containers[i].m_hObject;
				}
				break;
			}
		}

		if (!bWasInLiquid)
		{
			if (m_bBodyInLiquid)
			{
				g_pClientSoundMgr->PlaySoundLocal("Sound\\Surface\\Water\\waterjumpin.wav", SOUNDPRIORITY_PLAYER_HIGH, 0, 100, 1.0f);
			}
		}
		else if (!m_bBodyInLiquid)
		{
			m_dwDH64 = 0;
			g_pClientSoundMgr->PlaySoundLocal("Sound\\Surface\\Water\\waterjump.wav", SOUNDPRIORITY_PLAYER_HIGH, 0, 100, 1.0f);

			if (m_hDH8cSound)
			{
				LTBOOL bDone;
				g_pLTClient->SoundMgr()->IsSoundDone(m_hDH8cSound, bDone);
				if (bDone)
				{
					m_hDH8cSound = LTNULL;
				}

				if (m_hDH8cSound)
				{
					g_pLTClient->SoundMgr()->KillSound(m_hDH8cSound);
					m_hDH8cSound = LTNULL;
				}
			}
		}
	}

	m_bOnPlatform = LTFALSE;
	for (i=0; i < m_nContainers; i++)
	{
		if (!m_Containers[i].m_bHidden && m_Containers[i].m_ContainerCode == 15)
		{
			m_bOnPlatform = LTTRUE;
			break;
		}
	}

	LTBOOL bGravity = (m_bOnPlatform || (!m_bBodyInLiquid && !m_bBodyOnLadder));
	if (bGravity)
	{
		if (!dwGravity)
		{
			dwGravity = g_pLTClient->GetObjectFlags(m_hObject) | FLAG_GRAVITY;
			g_pLTClient->SetObjectFlags(m_hObject, dwGravity);
		}
	}
	else if (dwGravity)
	{
		dwGravity = g_pLTClient->GetObjectFlags(m_hObject) & ~FLAG_GRAVITY;
		g_pLTClient->SetObjectFlags(m_hObject, dwGravity);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateLadderMotion
//
//	PURPOSE:	On a ladder: no gravity's acceleration, the surface 0x400, and
//				the velocity set straight from the keys (an eighth of the
//				acceleration forward, a half with the jump key, a sixteenth
//				back and sideways). Forward climbs: off the ladder's ends
//				(more than 32 units from its top and bottom, not on the
//				ground) the step drops the forward key's x and z, and at an
//				end it drops them only while the player is behind the
//				ladder's front face and pushing into it along an axis-aligned
//				normal. Only MOVE runs after it.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateLadderMotion(uint32* pMask, LTVector* pRight, LTVector* pForward)
{
	LTVector vPos, vDims;
	g_pLTClient->GetObjectPos(m_hObject, &vPos);
	g_pDieHardPhysicsLT->GetObjectDims(m_hObject, &vDims);

	LTVector vZero;
	VEC_SET(vZero, 0.0f, 0.0f, 0.0f);
	m_eStandingOnSurface = DH_ST_LADDER;
	g_pDieHardPhysicsLT->SetAcceleration(m_hObject, &vZero);

	UpdateOnGround(pMask);

	float fAccel = DH_WALK_ACCEL;

	if ((m_dwControlFlags & DH_CFLG_RUN) && !(m_dwControlFlags & DH_CFLG_JUMP))
	{
		fAccel = DH_RUN_ACCEL;
		ApplyStamina(pMask, &fAccel);
	}

	if (g_fDieHardSpeedScale != 0.0f)
	{
		fAccel *= g_fDieHardSpeedScale;
	}

	LTVector vVel(0.0f, 0.0f, 0.0f);

	if (m_dwControlFlags & DH_CFLG_FORWARD)
	{
		vVel = *pForward * fAccel * 0.125f;
	}
	else if (m_dwControlFlags & DH_CFLG_JUMP)
	{
		vVel = *pForward * fAccel * 0.5f;
	}
	else if (m_dwControlFlags & DH_CFLG_REVERSE)
	{
		vVel -= *pForward * fAccel * 0.0625f;
	}

	if (m_dwControlFlags & DH_CFLG_STRAFE_LEFT)
	{
		vVel -= *pRight * fAccel * 0.0625f;
	}

	if (m_dwControlFlags & DH_CFLG_STRAFE_RIGHT)
	{
		vVel += *pRight * fAccel * 0.0625f;
	}

	LTVector vLadderPos, vLadderDims;
	g_pLTClient->GetObjectPos(m_hLadderObject, &vLadderPos);
	g_pDieHardPhysicsLT->GetObjectDims(m_hLadderObject, &vLadderDims);

	float fTop		= vLadderPos.y + vLadderDims.y;
	float fBottom	= vLadderPos.y - vLadderDims.y;
	float fFeet		= vPos.y - vDims.y;

	float fDistTop		= (float)fabs(fTop - fFeet);
	float fDistBottom	= (float)fabs(fFeet - fBottom);
	float fDepth		= (float)fabs(VEC_DOT(vLadderDims, m_vLadderNormal)) * 2.0f;

	LTBOOL bAtEnd = (fDistTop < 32.0f || fDistBottom < 32.0f || m_bOnGround);

	if (m_dwControlFlags & DH_CFLG_FORWARD)
	{
		if (!bAtEnd)
		{
			vVel.x -= fAccel * pForward->x * 0.125f;
			vVel.z -= fAccel * pForward->z * 0.125f;
		}
		else
		{
			float fOffset = fDepth * 0.5f - 5.0f - vDims.x;
			LTVector vFront = vLadderPos + m_vLadderNormal * fOffset;

			LTVector vDir = vPos - vFront;
			vDir.y = 0.0f;
			vDir.Mag();
			vDir.Normalize();

			if (vDir.Dot(m_vLadderNormal) < 0.0f && !m_bOnGround)
			{
				if (m_vLadderNormal.x == 1.0f && pForward->x < 0.0f)
				{
					vVel.x -= fAccel * pForward->x * 0.125f;
				}

				if (m_vLadderNormal.x == -1.0f && pForward->x > 0.0f)
				{
					vVel.x -= fAccel * pForward->x * 0.125f;
				}

				if (m_vLadderNormal.z == 1.0f && pForward->z < 0.0f)
				{
					vVel.z -= fAccel * pForward->z * 0.125f;
				}

				if (m_vLadderNormal.z == -1.0f && pForward->z > 0.0f)
				{
					vVel.z -= fAccel * pForward->z * 0.125f;
				}
			}
		}
	}

	m_fLastOnGroundY = vPos.y;
	m_vLastVel = vVel;
	g_pDieHardPhysicsLT->SetVelocity(m_hObject, &vVel);

	*pMask = DH_STEP_MOVE;
}

// Whether the head is under liquid, the flag UpdateExposure times
LTBOOL CMoveMgr::IsHeadInLiquid()
{
	return m_bDH50;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateSwimMotion
//
//	PURPOSE:	In water: no acceleration from the engine, the velocity
//				integrated here with a drag of 1 a second (3 above 150 units a
//				second). Head under, the player sinks at 20 and the jump key
//				rises at 50; head out, he is pulled to 10 units above the
//				surface, and the jump key climbs out when he is on the
//				ground or a ledge is within reach ahead. Wading fast with the
//				head out loops a water footstep. Only ONGROUND and MOVE
//				run after it.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateSwimMotion(uint32* pMask, LTVector* pRight, LTVector* pForward)
{
	LTVector vAccel;
	VEC_SET(vAccel, 0.0f, 0.0f, 0.0f);
	*pMask = DH_STEP_ONGROUND | DH_STEP_MOVE;
	g_pDieHardPhysicsLT->SetAcceleration(m_hObject, &vAccel);

	float fAccel = 400.0f;

	if (m_dwControlFlags & DH_CFLG_RUN)
	{
		fAccel = 800.0f;
		ApplyStamina(pMask, &fAccel);
	}

	if (g_fDieHardSpeedScale != 0.0f)
	{
		fAccel *= g_fDieHardSpeedScale;
	}

	if (m_dwControlFlags & DH_CFLG_DUCK)
	{
		fAccel *= 0.5f;
	}

	if (m_dwControlFlags & DH_CFLG_REVERSE)
	{
		fAccel *= 0.5f;
	}

	LTBOOL bHeadOut = (m_eCurContainerCode != CC_WATER);

	LTVector vLiquidPos, vLiquidDims, vCamPos;
	g_pLTClient->GetObjectPos(m_hLiquidObject, &vLiquidPos);
	g_pLTClient->Physics()->GetObjectDims(m_hLiquidObject, &vLiquidDims);
	g_pLTClient->GetObjectPos(DieHard_GetCamera(), &vCamPos);

	float fSurface = vLiquidDims.y + vLiquidPos.y;

	VEC_SET(vAccel, 0.0f, 0.0f, 0.0f);

	if (m_dwControlFlags & DH_CFLG_FORWARD)
	{
		vAccel = *pForward * fAccel;
	}

	if (m_dwControlFlags & DH_CFLG_REVERSE)
	{
		vAccel -= *pForward * fAccel;
	}

	if (m_dwControlFlags & DH_CFLG_STRAFE_LEFT)
	{
		vAccel -= *pRight * fAccel * 0.5f;
	}

	if (m_dwControlFlags & DH_CFLG_STRAFE_RIGHT)
	{
		vAccel += *pRight * fAccel * 0.5f;
	}

	if ((m_dwControlFlags & DH_CFLG_JUMP) && !bHeadOut)
	{
		vAccel += LTVector(0.0f, 50.0f, 0.0f);
	}

	if (m_dwControlFlags & DH_CFLG_DUCK)
	{
		vAccel -= LTVector(0.0f, 20.0f, 0.0f);
	}

	if (!bHeadOut)
	{
		vAccel -= LTVector(0.0f, 20.0f, 0.0f);
	}

	float fAbove = vCamPos.y - fSurface;
	if (fAbove > 60.0f)
	{
		vAccel += LTVector(0.0f, -20.0f - (fAbove - 60.0f) * 100.0f, 0.0f);
	}

	if ((m_dwControlFlags & DH_CFLG_JUMP) && bHeadOut)
	{
		if (m_bOnGround)
		{
			m_dwDH64 = 1;
		}
		else
		{
			ClientIntersectQuery iQuery;
			ClientIntersectInfo iInfo;

			LTRotation rRot;
			DieHard_GetCameraRotation(&rRot);

			LTVector vUp, vRight, vForward;
			g_pLTClient->GetRotationVectors(&rRot, &vUp, &vRight, &vForward);

			if (!(vForward.y < 0.5f))
			{
				vForward.y = 0.0f;
				vForward.Normalize();

				iQuery.m_From	= vCamPos + vForward * 30.0f + g_vDieHardUp * 50.0f;
				iQuery.m_To		= iQuery.m_From - g_vDieHardUp * 100.0f;
				iQuery.m_Flags	= IGNORE_NONSOLID;

				if (g_pLTClient->IntersectSegment(&iQuery, &iInfo))
				{
					m_dwDH64 = 1;
				}
			}
		}
	}

	if (fSurface - 5.0f < vCamPos.y && !m_bOnGround && !m_dwDH64)
	{
		float fFloat = fSurface + 10.0f;
		if (vCamPos.y > fFloat)
		{
			vAccel.y += (fFloat - vCamPos.y) * 50.0f;
		}
		else
		{
			vAccel.y += (fFloat - vCamPos.y) * 30.0f;
		}
	}

	LTVector vVel;
	g_pDieHardPhysicsLT->GetVelocity(m_hObject, &vVel);

	vVel += vAccel * g_fDieHardFrameTime;
	vVel = vVel - vVel * 1.0f * g_fDieHardFrameTime;

	if (vVel.Mag() > 150.0f)
	{
		vVel = vVel - vVel * 2.0f * g_fDieHardFrameTime;
	}

	if ((m_dwControlFlags & DH_CFLG_JUMP) && bHeadOut && (m_bOnGround || m_dwDH64))
	{
		vVel += LTVector(0.0f, 30.0f, 0.0f);
	}

	if (m_dwDH64 && vVel.y < 0.0f)
	{
		m_dwDH64 = 0;
	}

	if ((m_dwControlFlags & DH_CFLG_JUMP) && !bHeadOut && m_bOnGround)
	{
		vVel += LTVector(0.0f, 30.0f, 0.0f);
	}

	m_vLastVel = vVel;
	g_pDieHardPhysicsLT->SetVelocity(m_hObject, &vVel);

	LTBOOL bDone;
	g_pLTClient->SoundMgr()->IsSoundDone(m_hDH8cSound, bDone);
	if (bDone)
	{
		m_hDH8cSound = LTNULL;
	}

	if (bHeadOut && VEC_MAG(m_vLastVel) > 200.0f)
	{
		char* aSounds[] =
		{
			"Sound\\Surface\\Water\\waterfstep1.wav",
			"Sound\\Surface\\Water\\waterfstep2.wav",
			"Sound\\Surface\\Water\\waterfstep3.wav"
		};

		if (!m_hDH8cSound)
		{
			m_hDH8cSound = g_pClientSoundMgr->PlaySoundLocal(aSounds[GetRandom(0, 2)], SOUNDPRIORITY_PLAYER_MEDIUM,
				PLAYSOUND_CLIENT | PLAYSOUND_GETHANDLE | PLAYSOUND_LOOP, 100, 1.0f);
		}
	}
	else if (m_hDH8cSound)
	{
		g_pLTClient->KillSoundLoop(m_hDH8cSound);
		m_hDH8cSound = LTNULL;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateOnPlatform
//
//	PURPOSE:	Container code 15: a platform object whose top is its
//				position plus the container's offset. When the player's
//				feet are within a unit of the top (or, moving down onto it,
//				within 20), he is stood on it: on the ground, velocity y
//				zeroed, moved by the physics offset at the platform's height,
//				and steps ONGROUND and MOVE are dropped. The platform's last
//				top is a function static.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateOnPlatform(uint32* pMask)
{
	CContainerInfo* pInfo = LTNULL;

	for (int i=0; i < m_nContainers; i++)
	{
		if (!m_Containers[i].m_bHidden && m_Containers[i].m_ContainerCode == 15)
		{
			pInfo = &m_Containers[i];
			break;
		}
	}

	if (!pInfo) return;

	LTVector vPlatformPos;
	g_pLTClient->GetObjectPos(pInfo->m_hPlatform, &vPlatformPos);

	float fTop = vPlatformPos.y + pInfo->m_vPlatformOffset.y;

	static float s_fLastTop = fTop;
	float fRise = (fTop - s_fLastTop) / g_fDieHardFrameTime;
	s_fLastTop = fTop;

	LTVector vPos, vVel, vDims;
	g_pLTClient->GetObjectPos(m_hObject, &vPos);
	g_pDieHardPhysicsLT->GetVelocity(m_hObject, &vVel);
	g_pLTClient->Physics()->GetObjectDims(m_hObject, &vDims);

	float fBottom	= vPos.y - vDims.y;
	float fHead		= vDims.y + vPos.y;

	if (fHead > fTop && fBottom < fTop + 1.0f)
	{
		if (m_bJumped && !(fRise + 1.0f >= vVel.y)) return;
	}
	else if (!(vVel.y < 1.0f && fRise < vVel.y && fHead > fTop && fBottom < fTop + 20.0f))
	{
		return;
	}

	m_bOnGround = LTTRUE;
	m_eStandingOnSurface = GetSurfaceType(m_hObject);
	*pMask &= ~(DH_STEP_ONGROUND | DH_STEP_MOVE);

	vVel.y = 0.0f;

	MoveInfo info;
	info.m_hObject = m_hObject;
	info.m_dt = g_fDieHardFrameTime;

	m_vLastVel = vVel;
	g_pDieHardPhysicsLT->SetVelocity(m_hObject, &vVel);
	((ILTClientPhysics*)g_pDieHardPhysicsLT)->UpdateMovement(&info);

	// Retail does this only when the frame's offset squared is over 0.001.
	// At high frame rates gravity's offset stays under that, and the platform rose through the player.
	{
		vPos.y = vDims.y + fTop;
		g_pLTClient->SetObjectPos(m_hObject, &vPos);

		vPos = vPos + info.m_Offset;
		vPos.y = vDims.y + fTop;
		g_pDieHardPhysicsLT->MoveObject(m_hObject, &vPos, 0);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateHeld
//
//	PURPOSE:	While the shell holds the player and he
//				is on the ground: no acceleration, the velocity cut to half
//				of one frame's worth, then only the container motion,
//				velocity, friction and move steps, and none after.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateHeld(uint32* pMask)
{
	LTRotation rRot;
	g_pLTClient->SetupEuler(&rRot, 0.0f, m_fYaw, 0.0f);
	g_pLTClient->SetObjectRotation(m_hObject, &rRot);

	LTVector vAccel(0, 0, 0);
	g_pDieHardPhysicsLT->SetAcceleration(m_hObject, &vAccel);

	LTVector vVel;
	g_pDieHardPhysicsLT->GetVelocity(m_hObject, &vVel);

	LTVector vNewVel;
	vNewVel = vVel * 0.5f * g_fDieHardFrameTime;
	m_vLastVel = vNewVel;
	g_pDieHardPhysicsLT->SetVelocity(m_hObject, &vNewVel);

	*pMask = DH_STEP_CONTAINERMOTION | DH_STEP_VELOCITY | DH_STEP_FRICTION | DH_STEP_MOVE;

	UpdateContainerMotion(pMask);
	UpdateVelocity(pMask);
	UpdateNormalFriction(pMask);
	MoveLocalSolidObject(pMask);

	*pMask = 0;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateStopped
//
//	PURPOSE:	While g_DieHardRadio says so: UpdateHeld's first half, and
//				no step after it, unless the player is in a jump or a fall.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateStopped(uint32* pMask)
{
	LTRotation rRot;
	g_pLTClient->SetupEuler(&rRot, 0.0f, m_fYaw, 0.0f);
	g_pLTClient->SetObjectRotation(m_hObject, &rRot);

	if (m_bJumped || m_bFalling) return;

	LTVector vAccel(0, 0, 0);
	g_pDieHardPhysicsLT->SetAcceleration(m_hObject, &vAccel);

	LTVector vVel;
	g_pDieHardPhysicsLT->GetVelocity(m_hObject, &vVel);

	LTVector vNewVel;
	vNewVel = vVel * 0.5f * g_fDieHardFrameTime;
	m_vLastVel = vNewVel;
	g_pDieHardPhysicsLT->SetVelocity(m_hObject, &vNewVel);

	*pMask = 0;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateAcceleration
//
//	PURPOSE:	850 walking, 2975 running (less by the stamina bands), times
//				g_fDieHardSpeedScale when it is set, halved for each of duck,
//				reverse and zoom; along the flattened forward
//				and right vectors. The acceleration's y is -0.001.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateAcceleration(uint32* pMask, LTVector* pRight, LTVector* pForward)
{
	if (!(*pMask & DH_STEP_ACCELERATION)) return;

	LTVector vForward = *pForward;
	vForward.y = 0.0f;

	if (vForward.x * vForward.x + vForward.z * vForward.z != 0.0f)
	{
		vForward.Normalize();
	}

	float fAccel = DH_WALK_ACCEL;

	if (m_dwControlFlags & DH_CFLG_RUN)
	{
		fAccel = DH_RUN_ACCEL;
		ApplyStamina(pMask, &fAccel);
	}

	if (g_fDieHardSpeedScale != 0.0f)
	{
		fAccel *= g_fDieHardSpeedScale;
	}

	if (m_dwControlFlags & DH_CFLG_DUCK)
	{
		fAccel *= 0.5f;
	}

	if (m_dwControlFlags & DH_CFLG_REVERSE)
	{
		fAccel *= 0.5f;
	}

	if (g_pGameClientShell->m_n324)
	{
		fAccel *= 0.5f;
	}

	LTVector vAccel(0, 0, 0);

	if (m_dwControlFlags & DH_CFLG_FORWARD)
	{
		vAccel = vForward * fAccel;
	}

	if (m_dwControlFlags & DH_CFLG_REVERSE)
	{
		vAccel -= vForward * fAccel;
	}

	if (m_dwControlFlags & DH_CFLG_STRAFE_LEFT)
	{
		vAccel -= *pRight * fAccel;
	}

	if (m_dwControlFlags & DH_CFLG_STRAFE_RIGHT)
	{
		vAccel += *pRight * fAccel;
	}

	vAccel.y = -0.001f;
	g_pDieHardPhysicsLT->SetAcceleration(m_hObject, &vAccel);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateVelocity
//
//	PURPOSE:	The viscosity, the jump, the landing, the horizontal speed
//				cap, the ceiling, and the currents.
//
// ----------------------------------------------------------------------- //

// The `* 1.0f` on the stamina term is a tuning factor of 1
void CMoveMgr::UpdateVelocity(uint32* pMask)
{
	if (!(*pMask & DH_STEP_VELOCITY)) return;

	LTVector vPos;
	g_pLTClient->GetObjectPos(m_hObject, &vPos);

	LTVector vVel;
	g_pDieHardPhysicsLT->GetVelocity(m_hObject, &vVel);

	LTVector vMoveVel;
	vMoveVel = vVel;
	vMoveVel.y = 0.0f;

	// Slow down in viscous containers (NOLF's slide-to-stop arithmetic, with
	// MAX_CONTAINER_VISCOSITY as the rate)...

	if (m_fTotalViscosity > 0.0f && VEC_MAG(vVel) > 1.0f)
	{
		LTVector vDir = vVel;
		vDir.Norm();

		LTFLOAT fAdjust = g_fDieHardFrameTime * m_fTotalViscosity * MAX_CONTAINER_VISCOSITY;

		LTVector vSlow = (vDir * fAdjust);

		if (VEC_MAGSQR(vSlow) < VEC_MAGSQR(vVel))
		{
			vVel = vVel - vSlow;
		}
		else
		{
			vVel.Init();
		}
	}

	// Jump, once the stamina allows: 0.2 s after landing at half stamina or
	// more, up to 0.7 s at none...

	if (*pMask & DH_STEP_JUMP)
	{
		float fStamina = (float)DieHard_GetStamina() * 0.01f;
		float fDelay = (fStamina > 0.5f ? 0.0f : (0.5f - fStamina) * 1.0f) + 0.2f;

		bool bCanJump = !m_bJumped && m_bOnGround;

		if ((m_dwControlFlags & DH_CFLG_JUMP) && bCanJump)
		{
			if (g_pLTClient->GetTime() - m_fLastLandTime > fDelay)
			{
				vVel.y += DH_JUMP_VEL;

				// A running jump doubles the horizontal velocity...

				if (m_dwControlFlags & DH_CFLG_RUN)
				{
					LTVector vRunJump = vVel;
					vRunJump.y = 0.0f;
					vVel += vRunJump;
				}

				m_bJumped = LTTRUE;
				m_bOnGround = LTFALSE;
			}
		}
	}

	LTFLOAT fTime = g_pLTClient->GetTime();

	// Landing...

	if ((m_bJumped && m_bOnGround) || (m_bFalling && m_bOnGround))
	{
		vVel.y = 0.0f;
		m_bJumped = LTFALSE;

		LTFLOAT fDistFell = m_fLastOnGroundY - vPos.y;
		m_fLastOnGroundY = vPos.y;
		m_bFalling = LTFALSE;

		if (fDistFell > 50.0f)
		{
			HandleFallLand(fDistFell);
		}

		m_fLastLandTime = g_pLTClient->GetTime();
	}

	if (m_bOnGround || vPos.y > m_fLastOnGroundY)
	{
		m_fLastOnGroundY = vPos.y;
	}

	// Cap the horizontal velocity: 350 in a running jump, 240 otherwise...

	if (m_bJumped && (m_dwControlFlags & DH_CFLG_RUN))
	{
		if (vMoveVel.Mag() > DH_MAX_RUNJUMP_VEL)
		{
			vMoveVel.Norm();
			vMoveVel *= DH_MAX_RUNJUMP_VEL;

			vVel.x = vMoveVel.x;
			vVel.z = vMoveVel.z;
		}
	}
	else if (vMoveVel.Mag() > DH_MAX_VEL)
	{
		vMoveVel.Norm();
		vMoveVel *= DH_MAX_VEL;

		vVel.x = vMoveVel.x;
		vVel.z = vMoveVel.z;
	}

	// Stop rising when the head would hit something...

	if (m_bJumped && vVel.y > 0.0f)
	{
		ClientIntersectQuery iQuery;
		ClientIntersectInfo  iInfo;

		g_pLTClient->GetObjectPos(m_hObject, &iQuery.m_From);

		LTVector vDims;
		g_pDieHardPhysicsLT->GetObjectDims(m_hObject, &vDims);

		iQuery.m_Flags = IGNORE_NONSOLID;
		iQuery.m_To	   = iQuery.m_From;
		iQuery.m_To.y += vDims.y + 3.0f;

		if (g_pLTClient->IntersectSegment(&iQuery, &iInfo))
		{
			vVel.y = 0.0f;
		}
	}

	// Add any container currents, two and a half times running...

	if (m_dwControlFlags & DH_CFLG_RUN)
	{
		m_vTotalCurrent *= 2.5f;
	}

	vVel += m_vTotalCurrent;

	m_vLastVel = vVel;
	g_pDieHardPhysicsLT->SetVelocity(m_hObject, &vVel);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateContainerMotion
//
//	PURPOSE:	NOLF's totals: the viscosities summed, and of the currents
//				(each times the frame time) the largest per axis.
//
// ----------------------------------------------------------------------- //

// Whether a current component outweighs the running total's
static inline LTBOOL DH_CurrentOutweighs(float fAbsNew, float fTotal)
{
	float fAbsTotal = (float)fabs(fTotal);
	return fAbsTotal < fAbsNew;
}

void CMoveMgr::UpdateContainerMotion(uint32* pMask)
{
	if (!(*pMask & DH_STEP_CONTAINERMOTION)) return;

	m_vTotalCurrent.Init();
	m_fTotalViscosity = 0.0f;

	for (int i=0; i < m_nContainers; i++)
	{
		if (m_Containers[i].m_bHidden && m_Containers[i].m_ContainerCode != CC_WATER) continue;

		m_fTotalViscosity += m_Containers[i].m_fViscosity;

		if (DH_CurrentOutweighs((float)fabs(g_fDieHardFrameTime * m_Containers[i].m_Current.x), m_vTotalCurrent.x))
		{
			m_vTotalCurrent.x = g_fDieHardFrameTime * m_Containers[i].m_Current.x;
		}

		if (DH_CurrentOutweighs((float)fabs(g_fDieHardFrameTime * m_Containers[i].m_Current.y), m_vTotalCurrent.y))
		{
			m_vTotalCurrent.y = g_fDieHardFrameTime * m_Containers[i].m_Current.y;
		}

		if (DH_CurrentOutweighs((float)fabs(g_fDieHardFrameTime * m_Containers[i].m_Current.z), m_vTotalCurrent.z))
		{
			m_vTotalCurrent.z = g_fDieHardFrameTime * m_Containers[i].m_Current.z;
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::ApplyStamina
//
//	PURPOSE:	The run acceleration in stamina bands: 2975 at full, a tenth
//				of the way down to 850 for each ten points lost, 850 at none.
//				Below 30 the sprint toggle goes off. Not while
//				g_fDieHardSpeedScale is set.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::ApplyStamina(uint32* pMask, float* pAccel)
{
	if (!(*pMask & DH_STEP_STAMINA)) return;
	if (g_fDieHardSpeedScale != 0.0f) return;

	float fStep = (*pAccel - DH_WALK_ACCEL) * 0.1f;

	uint32 nStamina = DieHard_GetStamina();

	if (nStamina == 100) return;

	if (nStamina == 90)
	{
		*pAccel -= fStep;
	}
	else if (nStamina == 80)
	{
		*pAccel -= fStep * 2.0f;
	}
	else if (nStamina == 70)
	{
		*pAccel -= fStep * 3.0f;
	}
	else if (nStamina == 60)
	{
		*pAccel -= fStep * 4.0f;
	}
	else if (nStamina == 50)
	{
		*pAccel -= fStep * 5.0f;
	}
	else if (nStamina == 40)
	{
		*pAccel -= fStep * 6.0f;
	}
	else if (nStamina == 30)
	{
		*pAccel -= fStep * 7.0f;
	}
	else if (nStamina == 20)
	{
		*pAccel -= fStep * 8.0f;
	}
	else if (nStamina == 10)
	{
		*pAccel -= fStep * 9.0f;
	}
	else if (nStamina == 0)
	{
		*pAccel = DH_WALK_ACCEL;
	}

	if (nStamina < 30)
	{
		m_bSprint = LTFALSE;
		DieHard_SendSprint(0);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::UpdateOnGround
//
//	PURPOSE:	NOLF's standing-on test (a slope steeper than 0.707 is not
//				ground), without the landing, which UpdateVelocity does.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::UpdateOnGround(uint32* pMask)
{
	if (!(*pMask & DH_STEP_ONGROUND)) return;

	m_bOnGround = LTFALSE;

	CollisionInfo Info;
	g_pDieHardPhysicsLT->GetStandingOn(m_hObject, &Info);

	if (Info.m_hObject)
	{
		m_bOnGround = LTTRUE;
		m_eStandingOnSurface = GetSurfaceType(Info);

		// Make sure we fall down step slopes...

		if (Info.m_Plane.m_Normal.y < 0.707)
		{
			m_bOnGround = LTFALSE;
		}
	}

	if (!m_bOnGround)
	{
		m_bFalling = LTTRUE;
		m_fLastAirTime = g_pLTClient->GetTime();
	}

	if (m_bBodyOnLadder)
	{
		m_eStandingOnSurface = DH_ST_LADDER;
	}
	else if (m_bBodyInLiquid)
	{
		m_eStandingOnSurface = DH_ST_LIQUID;
	}
}

// ----------------------------------------------------------------------- //
//
//	CDHPendulum: the move manager's rope swing
//
// ----------------------------------------------------------------------- //

CDHPendulum::CDHPendulum()
{
	m_vPos.Init();
	m_vVel.Init();
	m_vAnchor.Init();
	m_hObject = LTNULL;
}

// Clearing a set object puts the player back where Start found him, with that
// velocity.
void CDHPendulum::SetObject(HOBJECT hObj)
{
	HOBJECT hOld = m_hObject;
	m_hObject = hObj;

	if (!hObj && hOld)
	{
		g_pLTClient->SetObjectPos(m_hPlayer, &m_vPos);
		((CMoveMgr*)DieHard_GetMoveMgr())->m_vLastVel = m_vVel;
		g_pDieHardPhysicsLT->SetVelocity(m_hPlayer, &m_vVel);
		DieHard_ClearPitchLock();
	}
}

// With no length, the anchor is the point given and the length the distance to
// it; with one, the anchor is that far above the player.
void CDHPendulum::Start(LTVector* pAnchor, float fLength, float fForce)
{
	m_hPlayer = ((CMoveMgr*)DieHard_GetMoveMgr())->m_hObject;
	g_pDieHardPhysicsLT->GetVelocity(m_hPlayer, &m_vVel);
	g_pLTClient->GetObjectPos(m_hPlayer, &m_vPos);

	if (fLength == 0.0f)
	{
		m_vAnchor = *pAnchor;
		m_fLength = m_vAnchor.Dist(m_vPos);
	}
	else
	{
		m_fLength = fLength;
		m_vAnchor = m_vPos;
		m_vAnchor.y += m_fLength;
	}

	m_fForce = fForce;
}

// The swing: the position moves by the velocity, is held to the rope's length
// from the anchor, and is handed to MoveObject. The velocity loses its part
// along the rope, gains the keys' acceleration and gravity, is damped by a third
// a second and capped at 500. The jump key lets go, with three times the velocity.
static inline float DH_Length(const LTVector& v) { return (float)sqrt(v.Dot(v)); }
static inline float DH_DistSqr(const LTVector& a, const LTVector& b) { LTVector d = a - b; float f = d.Dot(d); return f; }

void CDHPendulum::Update(uint32* pMask, uint32 dwControlFlags, LTVector* pRight, LTVector* pForward)
{
	float fFrameTime = g_pLTClient->GetFrameTime();
	float fAccel = m_fForce * 50.0f;

	LTVector vOldPos;
	LTVector* pPos = &m_vPos;
	VEC_COPY(vOldPos, *pPos);
	m_vPos += m_vVel * fFrameTime;

	LTVector vDir = m_vPos - m_vAnchor;
	float fDist = DH_Length(vDir);
	if (fDist == 0.0f)
	{
		vDir.y = -1.0f;
	}
	else
	{
		vDir.Normalize();
		if (fDist > m_fLength)
		{
			float fLength = m_fLength;
			m_vPos = vDir * fLength + m_vAnchor;
		}
	}

	g_pDieHardPhysicsLT->MoveObject(m_hPlayer, &m_vPos, 0);

	LTVector vNewPos;
	g_pLTClient->GetObjectPos(m_hPlayer, &vNewPos);

	if (!(DH_DistSqr(vNewPos, m_vPos) <= 0.1f * 0.1f))
	{
		LTVector vMove = m_vPos - vOldPos;
		vMove.Normalize();
		if (DH_Length(vMove) != 0.0f)
		{
			float fDot = m_vVel.Dot(vMove);
			if (fDot > 0.0f)
			{
				m_vVel -= vMove * fDot;
			}
		}
	}

	m_vPos = vNewPos;

	LTVector vAccel;
	VEC_SET(vAccel, 0.0f, 0.0f, 0.0f);

	if (dwControlFlags & DH_CFLG_FORWARD)
	{
		vAccel += *pForward * fAccel;
	}

	if (dwControlFlags & DH_CFLG_REVERSE)
	{
		vAccel -= *pForward * fAccel;
	}

	if (dwControlFlags & DH_CFLG_STRAFE_LEFT)
	{
		vAccel -= *pRight * fAccel;
	}

	if (dwControlFlags & DH_CFLG_STRAFE_RIGHT)
	{
		vAccel += *pRight * fAccel;
	}

	if (g_pLTClient->IsCommandOn(13))
	{
		vAccel -= *pForward * 200.0f;
	}

	vAccel.y -= 1000.0f;

	if (DH_Length(vAccel) != 0.0f)
	{
		vAccel -= vDir * vAccel.Dot(vDir);
	}

	m_vVel += vAccel * fFrameTime;

	if (DH_Length(m_vVel) != 0.0f)
	{
		m_vVel -= vDir * m_vVel.Dot(vDir);
		m_vVel *= 1.0f - fFrameTime * 0.33333334f;

		if (DH_Length(m_vVel) > 500.0f)
		{
			m_vVel.Normalize();
			m_vVel *= 500.0f;
		}
	}

	if (dwControlFlags & DH_CFLG_JUMP)
	{
		m_vVel *= 3.0f;
		SetObject(LTNULL);
	}

	*pMask = 0;
}

// SetPlayer, and DieHard_F66380, a game `return 0` that UpdateControlFlags and UpdateRotation test
void CDHPendulum::SetPlayer(HOBJECT hPlayer)
{
	m_hPlayer = hPlayer;
}

int DieHard_F66380()
{
	return 0;
}
