// Die Hard's client move manager, written against NOLF's CMoveMgr.cpp, whose names it keeps where the body is NOLF's

#include <stddef.h>
#include <math.h>
#include <windows.h>
#include "CMoveMgr_dh.h"
#include "ContainerCodes.h"
#include "MsgIDs.h"
#include "DamageTypes.h"
#include "SoundTypes.h"

// An int in retail that carries a pointer (a font, a surface, a string, a sound, an object), pointer sized here
#ifndef intptr_t
#include <stdint.h>
#endif

// The camera's pitch
float DieHard_GetCameraPitch();

// Die Hard's PlayerShared.h camera offset, which each unit that includes it gets a copy of

// The unit's five console variables. The first is set up outside the unit.
// HandleFallLand reads it where NOLF reads g_vtCamLandMinHeight.
VarTrack	g_vtCamLandMinHeight;
VarTrack	g_vtFallDamageMinHeight;
VarTrack	g_vtFallDamageMaxHeight;
VarTrack	g_vtFallDamageMin;
VarTrack	g_vtFallDamageMax;

// NOLF's body, with the return type ObjectFilterFn has on Jupiter
static bool ObjListFilterFn(HOBJECT hTest, void *pUserData)
{
	HOBJECT *hList = (HOBJECT*)pUserData;
	while (hList && *hList)
	{
		if (hTest == *hList)
			return false;
		++hList;
	}
	return true;
}
int GetRandom(int lo, int hi);

#include "ClientSoundMgr_dh.h"
extern CClientSoundMgr* g_pClientSoundMgr;

// The client shell's camera
#include "ShellCamera_dh.h"

// The shell's members OnPhysicsUpdate reaches
#include "GameClientShell_dh.h"

#include "PlayerStats_dh.h"

#include "MissionData_dh.h"

#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

// The player's butes, from which OnPhysicsUpdate builds the player's model: the camera, the model, skins and an animation
#include "CharacterButeMgr_dh.h"

// NOLF's SharedMovement.h bits, as OnPhysicsUpdate tests them
#define PSTATE_MODELFILENAMES	(1<<0)
#define PSTATE_CONTAINERTYPE	(1<<2)

// OnPhysicsUpdate's other helpers
void	DieHard_SetCameraRotation(intptr_t n);
void	DieHard_SetFirstPersonOffset(LTVector v);
float	DieHard_VectorYaw(LTVector* pForward);
extern int g_bDieHardNoWeaponDrop;	// No weapon is dropped on a change while set

#include "StaminaSound_dh.h"
CDHStaminaSound* DieHard_GetStaminaSound();
class CPlayerButes; extern CPlayerButes* g_pPlayerButes;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::CMoveMgr
//
// ----------------------------------------------------------------------- //

CMoveMgr::CMoveMgr()
{
	m_ClientMoveCode	= 0;
	m_hObject			= LTNULL;
	m_bDH10				= LTFALSE;
	m_bBodyInLiquid			= 0;
	m_bBodyOnLadder			= 0;

	InitWorldData();

	m_nDH1c0			= -1;
	m_fDH74				= 0.0f;
	m_eCurContainerCode			= 0;
	m_fDH78				= 0.0f;
	m_dwDimsFlags		= SETDIMS_PUSHOBJECTS;
	m_dwDH18			= 1;
	m_fLastLandTime			= 0.0f;
	m_dwDH14			= 0;
	m_bOnPlatform			= 0;
	m_fLastAirTime			= 0.0f;
	m_bDH50			= 0;
	m_nDH70			= 0;
	m_hDH8cSound			= 0;
	m_dwDH6c			= 0;
	m_bSprint			= 0;
}

CMoveMgr::~CMoveMgr()
{
	m_vTotalCurrent.Init();
	m_fTotalViscosity = 0.0f;
}

void CMoveMgr::InitWorldData()
{
	m_bOnGround					= LTTRUE;
	m_fYaw					= 0.0f;
	m_dwControlFlags				= 0;
	m_dwLastControlFlags				= 0;
	m_bJumped					= LTFALSE;
	m_dwDH64				= 0;
	m_nContainers				= 0;
	m_eStandingOnSurface	= 0;
	m_fLastOnGroundY		= MIN_ONGROUND_Y;
	m_pCharFX				= LTNULL;
}

void CMoveMgr::OnLoadWorld()
{
	m_1d4.SetObject(LTNULL);
	m_nDH70	= 0;
	m_fDH74		= 0.0f;
	m_fDH78		= 0.0f;
}

void CMoveMgr::OnExitWorld()
{
	if (m_hObject)
	{
		g_pLTClient->RemoveObject(m_hObject);
		m_hObject = LTNULL;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::Init
//
//	PURPOSE:	NOLF's four fall-damage variables, Die Hard's defaults
//
// ----------------------------------------------------------------------- //

LTRESULT CMoveMgr::Init(ILTClient* pClientDE)
{
	g_pLTClient = pClientDE;

	g_vtFallDamageMinHeight.Init(g_pLTClient, "FallDamageMinHeight", LTNULL, 200.0f);
	g_vtFallDamageMaxHeight.Init(g_pLTClient, "FallDamageMaxHeight", LTNULL, 420.0f);
	g_vtFallDamageMin.Init(g_pLTClient, "FallDamageMin", LTNULL, 1.0f);
	g_vtFallDamageMax.Init(g_pLTClient, "FallDamageMax", LTNULL, 100.0f);

	InitWorldData();

	m_bDH10 = LTTRUE;

	return LT_OK;
}

#include "dh_portmsg.h"
// Jupiter's server cannot ask the engine which commands a client holds, so the client reports them.
// Without it the server reads every command as off and the stamina never drains.
static void DHPort_SendCommands()
{
	uint32 aWords[2] = {0, 0};
	for (int n = 0; n < 64; n++)
		if (g_pLTClient->IsCommandOn(n))
			aWords[n >> 5] |= 1u << (n & 31);

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(DHPORT_MSG_COMMANDS);
	g_pLTClient->WriteToMessageDWord(hMessage, aWords[0]);
	g_pLTClient->WriteToMessageDWord(hMessage, aWords[1]);
	g_pLTClient->EndMessage(hMessage);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::SendPlayerUpdate
//
//	PURPOSE:	MID_PLAYER_UPDATE (100): the position info, then the pitch and
//				the yaw in thousandths and a zero word. The argument is unused.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::SendPlayerUpdate(int nUnused)
{
	DHPort_SendCommands();
	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(100);

	WritePositionInfo(hMessage);

	uint16 nRot[3];
	// Through int, then truncated, because arm64 saturates a negative value to 0 where x86 wraps it
	nRot[0] = (uint16)(int)(DieHard_GetCameraPitch() * 1000.0f);
	nRot[1] = (uint16)(int)(m_fYaw * 1000.0f);

	g_pLTClient->WriteToMessageWord(hMessage, nRot[0]);
	g_pLTClient->WriteToMessageWord(hMessage, nRot[1]);
	g_pLTClient->WriteToMessageWord(hMessage, 0);
	g_pLTClient->EndMessage2(hMessage, 0);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::AreDimsCorrect
//
// ----------------------------------------------------------------------- //

LTBOOL CMoveMgr::AreDimsCorrect()
{
	LTVector curDims;

	if (!m_hObject || !g_pDieHardPhysicsLT)
		return LTTRUE;

	g_pDieHardPhysicsLT->GetObjectDims(m_hObject, &curDims);
	return fabs(curDims.x-m_vWantedDims.x) < 0.1f && fabs(curDims.y-m_vWantedDims.y) < 0.1f &&
		fabs(curDims.z-m_vWantedDims.z) < 0.1f;
}

// ----------------------------------------------------------------------- //
//
//	The yaw: the shell's glue sets it and the interface manager reads it
//
// ----------------------------------------------------------------------- //

void CMoveMgr::SetYaw(float fYaw)
{
	m_fYaw = fYaw;
}

float CMoveMgr::GetYaw()
{
	return m_fYaw;
}

void CMoveMgr::AllowMovement(LTBOOL b)
{
	m_bDH10 = b;
}

void CMoveMgr::OnEnterWorld()
{
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::OnTouchNotify
//
//	PURPOSE:	Not NOLF's: touching a world polygon while jumping sets the
//				downward speed to the force of the touch. The outer one passes
//				on the shell's touches of the player's object only.
//
// ----------------------------------------------------------------------- //

LTRESULT CMoveMgr::OnTouchNotify(CollisionInfo* pInfo, float forceMag)
{
	if (pInfo->m_hPoly != INVALID_HPOLY && m_bJumped)
	{
		LTVector vVel;
		g_pDieHardPhysicsLT->GetVelocity(m_hObject, &vVel);
		vVel.y = -forceMag;
		g_pDieHardPhysicsLT->SetVelocity(m_hObject, &vVel);
	}

	return LT_OK;
}

LTRESULT CMoveMgr::OnShellTouchNotify(HOBJECT hMain, CollisionInfo* pInfo, float forceMag)
{
	if (hMain != m_hObject) return LT_OK;

	return OnTouchNotify(pInfo, forceMag);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::OnPhysicsUpdate
//
//	PURPOSE:	The server's physics settings (the shell's message 0xd4): NOLF's
//				containers, with each one's object, ladder normal and a
//				platform for code 15; then, for a new model, the player's
//				model rebuilt from the player's butes, the camera set
//				up on it, the player's settings sent back (message 0xb9) and
//				the stamina sound restarted. Answers whether the model part
//				ran. NOLF's name; PSTATE_CONTAINERTYPE (4) and
//				PSTATE_MODELFILENAMES (1) are NOLF's bits.
//
// ----------------------------------------------------------------------- //

LTBOOL CMoveMgr::OnPhysicsUpdate(HMESSAGEREAD hRead)
{
    uint16 changeFlags = g_pLTClient->ReadFromMessageWord(hRead);
	LTBOOL bRet = LTFALSE;

	// See if our container state changed...

	if (changeFlags & PSTATE_CONTAINERTYPE)
	{
		m_nContainers = g_pLTClient->ReadFromMessageByte(hRead);
		if ((uint32)m_nContainers >= DH_MAX_TRACKED_CONTAINERS) return LTFALSE;

		for (DWORD i=0; i < (DWORD)m_nContainers; i++)
		{
			m_Containers[i].m_hObject = g_pLTClient->ReadFromMessageObject(hRead);
			m_Containers[i].m_ContainerCode = g_pLTClient->ReadFromMessageByte(hRead);
			g_pLTClient->ReadFromMessageVector(hRead, &m_Containers[i].m_vLadderNormal);
			g_pLTClient->ReadFromMessageVector(hRead, &m_Containers[i].m_Current);
			m_Containers[i].m_fGravity = g_pLTClient->ReadFromMessageFloat(hRead);
			m_Containers[i].m_fViscosity = g_pLTClient->ReadFromMessageFloat(hRead);
			m_Containers[i].m_bHidden = g_pLTClient->ReadFromMessageByte(hRead);

			if (m_Containers[i].m_ContainerCode == 15)
			{
				m_Containers[i].m_hPlatform = g_pLTClient->ReadFromMessageObject(hRead);
				g_pLTClient->ReadFromMessageVector(hRead, &m_Containers[i].m_vPlatformOffset);
				if (!m_Containers[i].m_hPlatform) m_Containers[i].m_ContainerCode = 0;
			}
		}

        LTFLOAT fCoeff = g_pLTClient->ReadFromMessageFloat(hRead);
		g_pDieHardPhysicsLT->SetFrictionCoefficient(m_hObject, fCoeff);
	}

	// Change our model file?

	if (changeFlags & PSTATE_MODELFILENAMES)
	{
		if (m_hObject)
		{
			g_pLTClient->DeleteObject(m_hObject);
            m_hObject = LTNULL;
		}

		ObjectCreateStruct theStruct;
		INIT_OBJECTCREATESTRUCT(theStruct);

		LTVector vPos;
		g_pLTClient->ReadFromMessageVector(hRead, &vPos);
		g_pLTClient->ReadFromMessageRotation(hRead, &theStruct.m_Rotation);
		theStruct.m_Pos = vPos;

		DieHard_SetCameraRotation((intptr_t)&theStruct.m_Rotation);
		DieHard_SetFirstPersonOffset(g_pPlayerButes->m_vPOVCameraOffset);

		strcpy(theStruct.m_Filename, g_pPlayerButes->m_szModelFileName);
		for (int i = 0; i < g_pPlayerButes->m_nNumSkins; i++)
		{
			if (i >= MAX_MODEL_TEXTURES) break;
			SAFE_STRCPY(theStruct.m_SkinNames[i], g_pPlayerButes->m_aszSkins[i]);
		}

        theStruct.m_ObjectType = OT_MODEL;
		theStruct.m_Flags = 0x72000;
		theStruct.m_Flags2 &= ~0x10;

		g_pLTClient->GetClientObject();

		m_bForcePos = g_pLTClient->ReadFromMessageByte(hRead);
		if (m_bForcePos)
		{
			m_nForcePosCount = 2;
		}
		else
		{
			m_nForcePosCount = 0;
		}

		m_nDH1c0 = -1;
		if (m_bForcePos) m_dwDimsFlags = 0;

		m_hObject = g_pLTClient->CreateObject(&theStruct);

		if (m_hObject)
		{
            uint32 dwCFlags = g_pLTClient->GetObjectClientFlags(m_hObject);
			g_pLTClient->SetObjectClientFlags(m_hObject, dwCFlags | CF_DONTSETDIMS);

			SetAnimation(g_pPlayerButes->m_szBase, LTTRUE);
			m_nDH1c0 = -1;

			g_pDieHardPhysicsLT->SetObjectMass(m_hObject, 100.0f);
			g_pDieHardPhysicsLT->SetForceIgnoreLimit(m_hObject, 1000.0f);
			g_pDieHardPhysicsLT->SetFrictionCoefficient(m_hObject, 5.0f);

			LTVector vU, vR, vF;
			g_pLTClient->GetRotationVectors(&theStruct.m_Rotation, &vU, &vR, &vF);
			m_fYaw = DieHard_VectorYaw(&vF);

			g_pGameClientShell->m_568.CreateCamera(m_hObject);
			m_fLastOnGroundY = MIN_ONGROUND_Y;
			m_1d4.SetPlayer(m_hObject);
		}

		if (m_bForcePos)
		{
			m_dwDimsFlags = 1;
			g_pGameClientShell->DH_FillMissionData();
		}

		HMESSAGEWRITE hMsg = g_pLTClient->StartMessage(0xb9);
		g_pGameClientShell->m_MissionData.WriteToMessage(hMsg);
		if (!m_dwDH14 && !m_bForcePos)
		{
			g_pLTClient->WriteToMessageByte(hMsg, 0);
			g_pLTClient->WriteToMessageDWord(hMsg, g_pGameClientShell->m_PlayerStats.m_nHealth);
			g_pLTClient->WriteToMessageDWord(hMsg, g_pGameClientShell->m_PlayerStats.m_nStamina);
			g_pLTClient->WriteToMessageDWord(hMsg, g_pGameClientShell->m_PlayerStats.m_nMorale);
			g_pLTClient->WriteToMessageDWord(hMsg, m_bSprint);
		}
		else
		{
			g_pLTClient->WriteToMessageByte(hMsg, 1);
		}
		g_pLTClient->EndMessage(hMsg);

		g_bDieHardNoWeaponDrop = 1;
		if (g_pGameClientShell->m_PlayerStats.m_nCurWeapon != 0xff)
		{
			g_pGameClientShell->m_WeaponModel.ChangeWeapon(g_pGameClientShell->m_PlayerStats.m_nCurWeapon, LTFALSE, LTTRUE);
		}
		g_bDieHardNoWeaponDrop = 0;

		if (m_dwDH14)
		{
			CWeaponModel* pWeaponModel = &g_pGameClientShell->m_WeaponModel;
			pWeaponModel->ChangeWeapon(g_pGameClientShell->m_PlayerStats.GetPrimary(), LTFALSE, LTFALSE);
			m_dwDH14 = 0;
		}

		((CDHStaminaSound*)DieHard_GetStaminaSound())->Init("Sound\\Actions\\Stamina1.wav", 100.0f, 0.0f, 0.05f, 0.5f);

		bRet = LTTRUE;
	}

	return bRet;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::OnServerForcePos
//
//	PURPOSE:	MID_SERVERFORCEPOS (214). NOLF's, but the position is read back
//				after the move, the dims are restored with m_dwDimsFlags, the
//				velocity is set before the acceleration and never restored from
//				a save, and a pending forced position is applied afterwards.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::OnServerForcePos(HMESSAGEREAD hRead)
{
	if (!g_pLTClient || !g_pDieHardPhysicsLT) return;

	m_ClientMoveCode = g_pLTClient->ReadFromMessageByte(hRead);

	// Teleport to where it says.
	if (m_hObject)
	{
		SetClientObjNonsolid();

		// Move there.  We make our object a point first and then resize the dims so
		// we don't teleport clipping into the world.

		LTVector vPos, vCurDims;
		g_pLTClient->ReadFromMessageVector(hRead, &vPos);

		LTVector vTempDims(DH_FORCEPOS_DIMS, DH_FORCEPOS_DIMS, DH_FORCEPOS_DIMS);

		g_pDieHardPhysicsLT->GetObjectDims(m_hObject, &vCurDims);
		g_pDieHardPhysicsLT->SetObjectDims(m_hObject, &vTempDims, 0);
		g_pDieHardPhysicsLT->MoveObject(m_hObject, &vPos, MOVEOBJECT_TELEPORT);
		g_pLTClient->GetObjectPos(m_hObject, &vPos);
		g_pDieHardPhysicsLT->SetObjectDims(m_hObject, &vCurDims, m_dwDimsFlags);

		// Clear our velocity and acceleration.

		LTVector vVel(0, 0, 0);
		g_pDieHardPhysicsLT->SetVelocity(m_hObject, &vVel);
		g_pDieHardPhysicsLT->SetAcceleration(m_hObject, &vVel);

		if (m_bForcePos && m_nForcePosCount)
		{
			g_pDieHardPhysicsLT->SetObjectDims(m_hObject, &m_vForceDims, 0);
			g_pLTClient->SetObjectPos(m_hObject, &m_vForcePos, LTFALSE);
			m_nForcePosCount--;
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::ResetDims
//
//	PURPOSE:	NOLF's without the flag juggling and the "cat physics" choice:
//				a point, the optional move, then the wanted dims
//
// ----------------------------------------------------------------------- //

void CMoveMgr::ResetDims(LTVector* pOffset)
{
	LTVector smallDims(DH_FORCEPOS_DIMS, DH_FORCEPOS_DIMS, DH_FORCEPOS_DIMS), pos;

	g_pDieHardPhysicsLT->SetObjectDims(m_hObject, &smallDims, 0);

	// Move them if they want.
	if (pOffset)
	{
		g_pLTClient->GetObjectPos(m_hObject, &pos);
		pos += *pOffset;
		g_pDieHardPhysicsLT->MoveObject(m_hObject, &pos, 0);
	}

	g_pDieHardPhysicsLT->SetObjectDims(m_hObject, &m_vWantedDims, m_dwDimsFlags);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::WritePositionInfo
//
//	PURPOSE:	The move code, the position, the velocity as three words, and
//				one byte; nothing at all without a client object.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::WritePositionInfo(HMESSAGEWRITE hWrite)
{
	if (!g_pLTClient || !m_hObject) return;

	LTVector myPos, myVel;
	uint16 nVel[3];

	g_pLTClient->GetObjectPos(m_hObject, &myPos);
	g_pDieHardPhysicsLT->GetVelocity(m_hObject, &myVel);

	g_pLTClient->WriteToMessageByte(hWrite, m_ClientMoveCode);
	g_pLTClient->WriteToMessageVector(hWrite, &myPos);

	// Through int, then truncated, because arm64 saturates a negative value to 0 where x86 wraps it
	nVel[0] = (uint16)(int)myVel.x;
	nVel[1] = (uint16)(int)myVel.y;
	nVel[2] = (uint16)(int)myVel.z;

	g_pLTClient->WriteToMessageWord(hWrite, nVel[0]);
	g_pLTClient->WriteToMessageWord(hWrite, nVel[1]);
	g_pLTClient->WriteToMessageWord(hWrite, nVel[2]);
	g_pLTClient->WriteToMessageByte(hWrite, (uint8)(m_bJumped == LTFALSE));
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::GetVelMagnitude
//
// ----------------------------------------------------------------------- //

LTFLOAT CMoveMgr::GetVelMagnitude()
{
	if (!g_pDieHardPhysicsLT || !m_hObject) return 0.0f;

	LTVector vVel;
	g_pDieHardPhysicsLT->GetVelocity(m_hObject, &vVel);
	return vVel.Mag();
}

LTVector CMoveMgr::GetVelocity() const
{
	LTVector vVel(0, 0, 0);

	if (g_pDieHardPhysicsLT && m_hObject)
	{
		g_pDieHardPhysicsLT->GetVelocity(m_hObject, &vVel);
	}

	return vVel;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::CanDoFootstep
//
//	PURPOSE:	NOLF's without the head-in-liquid case; the surface is tested
//				as a byte
//
// ----------------------------------------------------------------------- //

LTBOOL CMoveMgr::CanDoFootstep()
{
	uint32 eSurface = m_eStandingOnSurface & 0xff;
	if (eSurface == DH_ST_INVISIBLE || eSurface == DH_ST_SKY)
	{
		return LTFALSE;
	}

	if (m_bBodyOnLadder) return LTTRUE;
	if (m_bOnGround) return LTTRUE;
	if (m_bJumped) return LTFALSE;

	LTVector vPos;
	g_pLTClient->GetObjectPos(m_hObject, &vPos);

	ClientIntersectQuery iQuery;
	ClientIntersectInfo  iInfo;

	iQuery.m_Flags = IGNORE_NONSOLID | INTERSECT_OBJECTS | INTERSECT_HPOLY;
	iQuery.m_From  = vPos;
	iQuery.m_To	   = iQuery.m_From;
	iQuery.m_To.y -= 150.0f;

	HOBJECT hFilterList[] = {g_pLTClient->GetClientObject(), m_hObject, LTNULL};

	iQuery.m_FilterFn  = ObjListFilterFn;
	iQuery.m_pUserData = hFilterList;

	if (!g_pLTClient->IntersectSegment(&iQuery, &iInfo))
	{
		m_eStandingOnSurface = 0;
		return LTFALSE;
	}

	return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::Save
//
//	PURPOSE:	Die Hard's: the control flags, the containers, the rope swing
//				raw, the dims and the position
//
// ----------------------------------------------------------------------- //

void CMoveMgr::Save(HMESSAGEWRITE hWrite)
{
	g_pLTClient->WriteToMessageDWord(hWrite, m_dwLastControlFlags);
	g_pLTClient->WriteToMessageDWord(hWrite, m_dwControlFlags);
	g_pLTClient->WriteToMessageDWord(hWrite, m_bBodyOnLadder);
	g_pLTClient->WriteToMessageDWord(hWrite, m_bOnPlatform);
	g_pLTClient->WriteToMessageDWord(hWrite, m_nContainers);

	for (uint32 i=0; i < m_nContainers; i++)
	{
		hWrite->WriteObject(m_Containers[i].m_hObject);
		hWrite->WriteDWord(m_Containers[i].m_ContainerCode);
		hWrite->WriteVector(m_Containers[i].m_Current);
		hWrite->WriteFloat(m_Containers[i].m_fGravity);
		hWrite->WriteFloat(m_Containers[i].m_fViscosity);
		hWrite->WriteDWord(m_Containers[i].m_bHidden);

		if (m_Containers[i].m_ContainerCode == 15)
		{
			hWrite->WriteObject(m_Containers[i].m_hPlatform);
			hWrite->WriteVector(m_Containers[i].m_vPlatformOffset);
		}
	}

	hWrite->WriteRaw(&m_1d4, sizeof(m_1d4));
	hWrite->WriteFloat(m_fLastLandTime);
	hWrite->WriteFloat(m_fLastAirTime);
	hWrite->WriteDWord(m_dwLastControlFlags);
	hWrite->WriteDWord(m_dwControlFlags);

	LTVector vDims;
	g_pDieHardPhysicsLT->GetObjectDims(m_hObject, &vDims);
	hWrite->WriteVector(vDims);

	LTVector vPos;
	g_pLTClient->GetObjectPos(m_hObject, &vPos);
	hWrite->WriteVector(vPos);

	hWrite->WriteByte(m_bBodyInLiquid);
	hWrite->WriteByte(m_bSprint);
	hWrite->WriteByte(m_nDH70);
	hWrite->WriteByte(m_bDH50);
	hWrite->WriteFloat(m_fDH74);
	hWrite->WriteFloat(m_fDH78);
}

void CMoveMgr::Load(HMESSAGEREAD hRead)
{
	m_dwLastControlFlags	= g_pLTClient->ReadFromMessageDWord(hRead);
	m_dwControlFlags		= g_pLTClient->ReadFromMessageDWord(hRead);
	m_bBodyOnLadder			= g_pLTClient->ReadFromMessageDWord(hRead);
	m_bOnPlatform			= g_pLTClient->ReadFromMessageDWord(hRead);
	m_nContainers			= g_pLTClient->ReadFromMessageDWord(hRead);

	for (uint32 i=0; i < m_nContainers; i++)
	{
		m_Containers[i].m_hObject		= hRead->ReadObject();
		m_Containers[i].m_ContainerCode	= hRead->ReadDWord();
		m_Containers[i].m_Current		= hRead->ReadVector();
		m_Containers[i].m_fGravity		= hRead->ReadFloat();
		m_Containers[i].m_fViscosity	= hRead->ReadFloat();
		m_Containers[i].m_bHidden		= hRead->ReadDWord();

		if (m_Containers[i].m_ContainerCode == 15)
		{
			m_Containers[i].m_hPlatform			= hRead->ReadObject();
			m_Containers[i].m_vPlatformOffset	= hRead->ReadVector();
		}
	}

	hRead->ReadRawFL(&m_1d4, sizeof(m_1d4));
	m_fLastLandTime			= hRead->ReadFloat();
	m_fLastAirTime		= hRead->ReadFloat();
	m_dwLastControlFlags	= hRead->ReadDWord();
	m_dwControlFlags		= hRead->ReadDWord();
	m_vForceDims			= hRead->ReadVector();
	m_vForcePos				= hRead->ReadVector();
	m_bBodyInLiquid			= hRead->ReadByte();
	m_bSprint				= hRead->ReadByte();
	m_nDH70					= hRead->ReadByte();
	m_bDH50					= hRead->ReadByte();
	m_fDH74					= hRead->ReadFloat();
	m_fDH78					= hRead->ReadFloat();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::CanStandUp
//
//	PURPOSE:	Four rays up from the corners of the object's footprint
//				(90% of its x half-dims), each 76 units long; TRUE when
//				none hits. UpdateControlFlags keeps the duck on while FALSE.
//
// ----------------------------------------------------------------------- //

LTBOOL CMoveMgr::CanStandUp()
{
	LTVector vDims;
	g_pDieHardPhysicsLT->GetObjectDims(m_hObject, &vDims);

	float fOffset = vDims.x - vDims.x * 0.1f;

	LTVector vCorners[4] =
	{
		LTVector(-fOffset, 0.0f, -fOffset),
		LTVector(fOffset, 0.0f, -fOffset),
		LTVector(fOffset, 0.0f, fOffset),
		LTVector(-fOffset, 0.0f, fOffset)
	};

	LTVector vPos;
	g_pLTClient->GetObjectPos(m_hObject, &vPos);

	ClientIntersectQuery iQuery;
	ClientIntersectInfo  iInfo;

	for (int i=0; i < 4; i++)
	{
		iQuery.m_Flags = IGNORE_NONSOLID | INTERSECT_OBJECTS | INTERSECT_HPOLY;
		iQuery.m_From  = vPos + vCorners[i];
		iQuery.m_To	   = iQuery.m_From;
		iQuery.m_To.y += 76.0f;

		HOBJECT hFilterList[] = {g_pLTClient->GetClientObject(), m_hObject, LTNULL};

		iQuery.m_FilterFn  = ObjListFilterFn;
		iQuery.m_pUserData = hFilterList;

		if (g_pLTClient->IntersectSegment(&iQuery, &iInfo))
		{
			return LTFALSE;
		}
	}

	return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::IsMovingQuietly
//
//	PURPOSE:	CCharacterFX asks it for the local player's footsteps:
//				on the ground, out of water and off a ladder,
//				and not running forward unless ducked.
//
// ----------------------------------------------------------------------- //

LTBOOL CMoveMgr::IsMovingQuietly()
{
	LTBOOL bRet = LTFALSE;

	if ((m_dwControlFlags & DH_CFLG_DUCK) || !(m_dwControlFlags & DH_CFLG_RUN) ||
		!(m_dwControlFlags & DH_CFLG_FORWARD))
	{
		if (!IsFreeMovement((ContainerCode)m_eCurContainerCode) && !m_bBodyOnLadder && m_bOnGround)
		{
			bRet = LTTRUE;
		}
	}

	return bRet;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::HandleFallLand
//
//	PURPOSE:	NOLF's damage and landing sound, without the camera deltas and
//				the vehicle; Die Hard's two calls on the shell's camera
//				instead, on every landing. A set flag skips one landing.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::HandleFallLand(LTFLOAT fDistFell)
{
	if (m_dwDH6c)
	{
		m_dwDH6c = 0;
		return;
	}

	float fMinLandHeight	= g_vtCamLandMinHeight.GetFloat();
	float fDamageMinHeight	= g_vtFallDamageMinHeight.GetFloat();
	float fDamageMaxHeight	= g_vtFallDamageMaxHeight.GetFloat();
	float fFallDamageMin	= g_vtFallDamageMin.GetFloat();
	float fFallDamageMax	= g_vtFallDamageMax.GetFloat();

	if (fDistFell > fMinLandHeight)
	{
		if (fDistFell >= fDamageMinHeight)
		{
			float fHeightRange = fDamageMaxHeight - fDamageMinHeight;
			float fDamageRange = fFallDamageMax - fFallDamageMin;
			float fDamage = fFallDamageMin + fDamageRange / fHeightRange * (fDistFell - fDamageMinHeight);

			// See if we're in a SafteyNet, if so, no damage...

			if (m_eCurContainerCode != CC_SAFTEY_NET)
			{
				LTVector vDir(0, 1, 0); // Ground caused damage...

				HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(MID_PLAYER_CLIENTMSG);
				g_pLTClient->WriteToMessageByte(hMessage, CP_DAMAGE);
				g_pLTClient->WriteToMessageByte(hMessage, DT_CRUSH);
				g_pLTClient->WriteToMessageFloat(hMessage, fDamage);
				g_pLTClient->WriteToMessageVector(hMessage, &vDir);
				g_pLTClient->WriteToMessageByte(hMessage, 0);
				g_pLTClient->WriteToMessageObject(hMessage, g_pLTClient->GetClientObject());
				g_pLTClient->EndMessage(hMessage);
			}

			// Play land sound...

			if (!IsLiquid((ContainerCode)m_eCurContainerCode))
			{
				LTBOOL bPlaySound = (m_bBodyInLiquid ? m_bOnGround : ((uint8)m_eStandingOnSurface != DH_ST_INVISIBLE));

				if (bPlaySound)
				{
					char* pSounds[] = { "Chars\\Snd\\player\\landing1.wav", "Chars\\Snd\\player\\landing2.wav" };
					g_pClientSoundMgr->PlaySoundLocal(pSounds[GetRandom(0,1)], SOUNDPRIORITY_PLAYER_HIGH, 0, 100, 1.0f);
				}
			}
		}
	}

	g_pGameClientShell->m_568.SetRecoilPitch(0.1f);
	g_pGameClientShell->m_568.SetRecoilDecay(0.7f);
}

void CMoveMgr::SetDefaultAnimation()
{
	SetAnimation(g_pPlayerButes->m_szPlayerDie, LTFALSE);
}

// NOLF's text
void CMoveMgr::SetClientObjNonsolid()
{
	HOBJECT hObj;

	if(hObj = g_pLTClient->GetClientObject())
	{
		g_pLTClient->SetObjectFlags(hObj, g_pLTClient->GetObjectFlags(hObj)|FLAG_CLIENTNONSOLID);
	}
}
