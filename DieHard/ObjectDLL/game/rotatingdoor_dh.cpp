// Die Hard's RotatingDoor, after NOLF's RotatingDoor.cpp, whose functions it keeps where Die
// Hard's are NOLF's. Each Die Hard change is marked DIEHARD:. The class is in dh/RotatingDoor.h,
// and its property array is generated in props_dh.cpp and repeated here for the class macros.

#include "dh/RotatingDoor.h"
#include <stdlib.h>
#include <string.h>

#define DEG2RAD(x)		(((x)*MATH_PI)/180.0f)

BEGIN_CLASS(CRotatingDoor)
	ADD_REALPROP_FLAG(MoveDist, 0.0f, PF_HIDDEN)
	ADD_VECTORPROP_FLAG(MoveDir, PF_HIDDEN)
	ADD_VECTORPROP_FLAG(RotationPoint, 0)
	ADD_VECTORPROP_FLAG(RotationAngles, 0)
	ADD_REALPROP(Speed, 50.0f)
	ADD_BOOLPROP(BoxPhysics, LTFALSE)
	ADD_STRINGPROP(OpenSound, "Snd\\Doors\\02Start.wav")
	ADD_STRINGPROP(CloseSound, "Snd\\Doors\\02Start.wav")
	ADD_STRINGPROP(LockedSound, "Snd\\Doors\\02Locked.wav")
END_CLASS_DEFAULT(CRotatingDoor, CDoor, NULL, NULL)

void RotatingDoor_CalcPosAndRot(
	ILTMath *pMathLT,
	LTVector vOriginalPos,
	LTVector vRotationPoint,
	LTVector vAngles,
	LTVector &vOutPos,
	LTRotation &rOutRot)
{
	LTVector vDes, vPoint;
	LTVector vOriginTranslation;
	LTMatrix mMat;

	pMathLT->SetupEuler(rOutRot, vAngles.x, vAngles.y, vAngles.z);
	vPoint = vOriginalPos - vRotationPoint;

	pMathLT->SetupRotationMatrix(mMat, rOutRot);
	MatVMul_H(&vDes, &mMat, &vPoint);

	vOriginTranslation = vDes - vPoint;
	vOutPos = vOriginalPos + vOriginTranslation;
}

CRotatingDoor::CRotatingDoor() : CDoor()
{
	m_vRotationPoint.Init();
	m_vRotPtOffset.Init();
	m_vRotationAngles.Init();
	m_vOpenAngles.Init();
	m_vClosedAngles.Init();
	m_vOriginalPos.Init();
	m_vOpenDir.Init();

	m_fPitch = 0.0f;
	m_fYaw	 = 0.0f;
	m_fRoll	 = 0.0f;
}

uint32 CRotatingDoor::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			uint32 dwRet = CDoor::EngineMessageFn(messageID, pData, fData);

			if (fData == 1.0f)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}

			m_fSpeed		= MATH_DEGREES_TO_RADIANS(m_fSpeed);
			m_fClosingSpeed	= MATH_DEGREES_TO_RADIANS(m_fClosingSpeed);

			return dwRet;
		}

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				InitialUpdate();
			}
			break;
		}

		default : break;
	}

	return CDoor::EngineMessageFn(messageID, pData, fData);
}

LTBOOL CRotatingDoor::ReadProp(ObjectCreateStruct *)
{
	g_pLTServer->GetPropVector("RotationAngles", &m_vRotationAngles);
	g_pLTServer->GetPropVector("RotationPoint", &m_vRotationPoint);

	LTVector vTemp;
	g_pLTServer->GetPropRotationEuler("Rotation", &vTemp);

	m_fPitch = vTemp.x;
	m_fYaw	 = vTemp.y;
	m_fRoll	 = vTemp.z;

	return LTTRUE;
}

void CRotatingDoor::InitialUpdate()
{
	VEC_SET(m_vClosedAngles, m_fPitch, m_fYaw, m_fRoll);
	m_vOpenAngles.x = DEG2RAD(m_vRotationAngles.x) + m_fPitch;
	m_vOpenAngles.y = DEG2RAD(m_vRotationAngles.y) + m_fYaw;
	m_vOpenAngles.z = DEG2RAD(m_vRotationAngles.z) + m_fRoll;

	g_pLTServer->GetObjectPos(m_hObject, &m_vOriginalPos);

	m_vRotPtOffset = m_vRotationPoint - m_vOriginalPos;

	const LTFLOAT c_fMinDelta = DEG2RAD(1.0f);

	LTFLOAT fOffset = m_vClosedAngles.x - m_vOpenAngles.x;
	if (fOffset > c_fMinDelta)
	{
		m_vOpenDir.x = -1.0f;
	}
	else if (fOffset < c_fMinDelta)
	{
		m_vOpenDir.x = 1.0f;
	}

	fOffset = m_vClosedAngles.y - m_vOpenAngles.y;
	if (fOffset > c_fMinDelta)
	{
		m_vOpenDir.y = -1.0f;
	}
	else if (fOffset < c_fMinDelta)
	{
		m_vOpenDir.y = 1.0f;
	}

	fOffset = m_vClosedAngles.z - m_vOpenAngles.z;
	if (fOffset > c_fMinDelta)
	{
		m_vOpenDir.z = -1.0f;
	}
	else if (fOffset < c_fMinDelta)
	{
		m_vOpenDir.z = 1.0f;
	}
}

// DIEHARD: slot 30 turns the door to its open angles (InitialUpdate with
// StartOpen). It rotates the door and does not move it.
void CRotatingDoor::SetOpenPosition()
{
	m_dwDoorState = DOORSTATE_OPEN;

	g_pLTServer->GetObjectPos(m_hObject, &m_vOriginalPos);
	m_vRotPtOffset = m_vRotationPoint - m_vOriginalPos;

	m_fPitch = m_vOpenAngles.x;
	m_fYaw	 = m_vOpenAngles.y;
	m_fRoll	 = m_vOpenAngles.z;

	LTVector vPos;
	LTRotation rRot;
	CalcPosAndRot(vPos, rRot);

	g_pLTServer->RotateObject(m_hObject, &rRot);
}

void CRotatingDoor::SetOpening(LTBOOL bChangeDir)
{
	if (m_dwDoorState == DOORSTATE_CLOSED)
	{
		g_pLTServer->GetObjectPos(m_hObject, &m_vOriginalPos);
	}

	CDoor::SetOpening(bChangeDir);
}

void CRotatingDoor::Opening()
{
	LTBOOL bDoneInX = LTFALSE;
	LTBOOL bDoneInY = LTFALSE;
	LTBOOL bDoneInZ = LTFALSE;

	LTVector vOldAngles(m_fPitch, m_fYaw, m_fRoll);

	bDoneInX = CalcAngle(m_fPitch, m_vClosedAngles.x, m_vOpenAngles.x, m_vOpenDir.x, m_fSpeed);
	bDoneInY = CalcAngle(m_fYaw,   m_vClosedAngles.y, m_vOpenAngles.y, m_vOpenDir.y, m_fSpeed);
	bDoneInZ = CalcAngle(m_fRoll,  m_vClosedAngles.z, m_vOpenAngles.z, m_vOpenDir.z, m_fSpeed);

	LTVector vPos;
	LTRotation rRot;

	if (!CalcPosAndRot(vPos, rRot, LTTRUE) && !(m_dwStateFlags & DF_FORCEMOVE))
	{
		m_fPitch = vOldAngles.x;
		m_fYaw	 = vOldAngles.y;
		m_fRoll	 = vOldAngles.z;
		return;
	}

	// DIEHARD: SetObjectPos, where NOLF calls MoveObject.
	g_pLTServer->RotateObject(m_hObject, &rRot);
	g_pLTServer->SetObjectPos(m_hObject, &vPos);

	if (bDoneInX && bDoneInY && bDoneInZ)
	{
		SetOpen();
	}
}

void CRotatingDoor::Closing()
{
	LTBOOL bDoneInX = LTFALSE;
	LTBOOL bDoneInY = LTFALSE;
	LTBOOL bDoneInZ = LTFALSE;

	LTVector vOldAngles(m_fPitch, m_fYaw, m_fRoll);

	bDoneInX = CalcAngle(m_fPitch, m_vOpenAngles.x, m_vClosedAngles.x, -m_vOpenDir.x, m_fClosingSpeed);
	bDoneInY = CalcAngle(m_fYaw,   m_vOpenAngles.y, m_vClosedAngles.y, -m_vOpenDir.y, m_fClosingSpeed);
	bDoneInZ = CalcAngle(m_fRoll,  m_vOpenAngles.z, m_vClosedAngles.z, -m_vOpenDir.z, m_fClosingSpeed);

	LTVector vPos;
	LTRotation rRot;

	if (!CalcPosAndRot(vPos, rRot, LTTRUE) && !(m_dwStateFlags & DF_FORCEMOVE))
	{
		m_fPitch = vOldAngles.x;
		m_fYaw	 = vOldAngles.y;
		m_fRoll	 = vOldAngles.z;
		return;
	}

	g_pLTServer->RotateObject(m_hObject, &rRot);
	g_pLTServer->SetObjectPos(m_hObject, &vPos);

	if (bDoneInX && bDoneInY && bDoneInZ)
	{
		SetClosed();
	}
}

LTBOOL CRotatingDoor::CalcPosAndRot(LTVector & vPos, LTRotation & rRot,
									LTBOOL bTestCollisions)
{
	RotatingDoor_CalcPosAndRot(
		g_pLTServer->GetMathLT(),
		m_vOriginalPos,
		m_vOriginalPos + m_vRotPtOffset,
		LTVector(m_fPitch, m_fYaw, m_fRoll),
		vPos, rRot);

	if (bTestCollisions)
	{
		return !TestObjectCollision(LTNULL, vPos, rRot);
	}

	return LTTRUE;
}

LTBOOL CRotatingDoor::CalcAngle(LTFLOAT & fAngle, LTFLOAT fInitial, LTFLOAT fTarget, LTFLOAT fDir, LTFLOAT fSpeed)
{
	LTBOOL bRet = LTFALSE;

	// DIEHARD: a door that has nowhere to turn is there.
	if (fTarget == fInitial)
	{
		fAngle = fInitial;
		return LTTRUE;
	}

	LTFLOAT fPercent = 1.0f - (fTarget - fAngle) / (fTarget - fInitial);
	LTFLOAT fAmount  = GetDoorWaveValue(fSpeed, fPercent, m_dwWaveform) * g_pLTServer->GetFrameTime();

	if (fDir != 0.0f)
	{
		if (fDir > 0.0f)
		{
			if (fAngle < fTarget)
			{
				fAngle += fAmount;
			}
			else
			{
				fAngle = fTarget;
				bRet   = LTTRUE;
			}
		}
		else
		{
			if (fAngle > fTarget)
			{
				fAngle -= fAmount;
			}
			else
			{
				fAngle = fTarget;
				bRet   = LTTRUE;
			}
		}
	}

	if (fDir != 0.0f)
	{
		if (fDir > 0.0f)
		{
			if (fAngle < fTarget)
			{
				fAngle += fAmount;
			}
			else
			{
				fAngle = fTarget;
				bRet   = LTTRUE;
			}
		}
		else
		{
			if (fAngle > fTarget)
			{
				fAngle -= fAmount;
			}
			else
			{
				fAngle = fTarget;
				bRet   = LTTRUE;
			}
		}
	}
	else
	{
		bRet = LTTRUE;
	}

	return bRet;
}

LTBOOL CRotatingDoor::GetMoveTestPosRot(LTVector & vTestPos, LTRotation & rTestRot)
{
	LTVector vOldAngles(m_fPitch, m_fYaw, m_fRoll);

	switch (m_dwDoorState)
	{
		case DOORSTATE_CLOSING:
		{
			CalcAngle(m_fPitch, m_fPitch, m_vOpenAngles.x, m_vOpenDir.x, m_fSpeed);
			CalcAngle(m_fYaw,   m_fYaw,   m_vOpenAngles.y, m_vOpenDir.y, m_fSpeed);
			CalcAngle(m_fRoll,  m_fRoll,  m_vOpenAngles.z, m_vOpenDir.z, m_fSpeed);
		}
		break;

		case DOORSTATE_OPENING:
		{
			CalcAngle(m_fPitch, m_fPitch, m_vClosedAngles.x, -m_vOpenDir.x, m_fClosingSpeed);
			CalcAngle(m_fYaw,   m_fYaw,   m_vClosedAngles.y, -m_vOpenDir.y, m_fClosingSpeed);
			CalcAngle(m_fRoll,  m_fRoll,  m_vClosedAngles.z, -m_vOpenDir.z, m_fClosingSpeed);
		}
		break;

		default:
			return LTFALSE;
		break;
	}

	CalcPosAndRot(vTestPos, rTestRot);

	m_fPitch = vOldAngles.x;
	m_fYaw	 = vOldAngles.y;
	m_fRoll	 = vOldAngles.z;

	return LTTRUE;
}

LTBOOL CRotatingDoor::TestObjectCollision(HOBJECT hTest, LTVector vTestPos,
			LTRotation rTestRot, HOBJECT* pCollisionObj)
{
	HOBJECT hCollisionObj = LTNULL;
	if (CDoor::TestObjectCollision(hTest, vTestPos, rTestRot, &hCollisionObj))
	{
		if (hTest || m_hActivateObj == hCollisionObj)
		{
			LTVector vObjPos, vDoorCurPos;
			g_pLTServer->GetObjectPos(m_hActivateObj, &vObjPos);
			g_pLTServer->GetObjectPos(m_hObject, &vDoorCurPos);

			LTFLOAT fCurDist  = VEC_DISTSQR(vDoorCurPos, vObjPos);
			LTFLOAT fTestDist = VEC_DISTSQR(vTestPos, vObjPos);

			if (fCurDist <= fTestDist)
			{
				return LTFALSE;
			}
			else
			{
				return LTTRUE;
			}
		}
		else
		{
			return LTTRUE;
		}
	}

	return LTFALSE;
}

void CRotatingDoor::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	CDoor::Save(hWrite, dwSaveFlags);
	hWrite->WriteRaw((uint8*)&m_nRotSaveMarker + 1, (uint8*)&m_bStuck - ((uint8*)&m_nRotSaveMarker + 1));
}

void CRotatingDoor::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	CDoor::Load(hRead, dwLoadFlags);
	hRead->ReadRawFL((uint8*)&m_nRotSaveMarker + 1, (uint8*)&m_bStuck - ((uint8*)&m_nRotSaveMarker + 1));
}

// ----------------------------------------------------------------------- //
