// Die Hard's HingedDoor, after NOLF's HingedDoor.cpp, whose property list and functions it
// keeps. Each Die Hard change is marked DIEHARD:. The class is in dh/RotatingDoor.h.

#include "dh/RotatingDoor.h"

BEGIN_CLASS(CHingedDoor)
	ADD_BOOLPROP_FLAG(OpenAway, 1, 0)
	ADD_VECTORPROP_VAL_FLAG(RotationAngles, 0.0f, 90.0f, 0.0f, 0)
	PROP_DEFINEGROUP(StateFlags, PF_GROUP4)
		ADD_BOOLPROP_FLAG(ActivateTrigger, LTTRUE, PF_GROUP4)
		ADD_BOOLPROP_FLAG(StartOpen, LTFALSE, PF_GROUP4)
		ADD_BOOLPROP_FLAG(TriggerClose, LTTRUE, PF_GROUP4)
		ADD_BOOLPROP_FLAG(RemainsOpen, LTTRUE, PF_GROUP4)
		ADD_BOOLPROP_FLAG(ForceMove, LTFALSE, PF_GROUP4)
	ADD_STRINGPROP(OpenSound, "Snd\\Doors\\03Start.wav")
	ADD_STRINGPROP(CloseSound, "Snd\\Doors\\03Start.wav")
	ADD_STRINGPROP(LockedSound, "Snd\\Doors\\03Locked.wav")
END_CLASS_DEFAULT(CHingedDoor, CRotatingDoor, NULL, NULL)

uint32 CHingedDoor::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			uint32 dwRet = CRotatingDoor::EngineMessageFn(messageID, pData, fData);

			// DIEHARD: ReadProp is inline.
			if (fData == PRECREATE_WORLDFILE)
			{
				ILTServer* pServerDE = g_pLTServer;
				if (pServerDE)
				{
					pServerDE->GetPropBool("OpenAway", &m_bOpenAway);
				}
			}

			return dwRet;
		}
		break;

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				uint32 dwRet = CRotatingDoor::EngineMessageFn(messageID, pData, fData);
				InitialUpdate();
				return dwRet;
			}
		}
		break;

		default : break;
	}

	return CRotatingDoor::EngineMessageFn(messageID, pData, fData);
}

void CHingedDoor::InitialUpdate()
{
	ILTServer* pServerDE = g_pLTServer;
	if (!pServerDE) return;

	m_vOriginalOpenAngles   = m_vOpenAngles;
	m_vOriginalOpenDir		= m_vOpenDir;
}

// DIEHARD: CRotatingDoor's slot 30, and then the move
void CHingedDoor::SetOpenPosition()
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
	g_pLTServer->MoveObject(m_hObject, &vPos);
}

void CHingedDoor::SetClosed(LTBOOL bInitialize)
{
	// DIEHARD: a StartOpen door opens from InitialUpdate.
	if (bInitialize == LTTRUE && (m_dwStateFlags & DF_STARTOPEN))
	{
		CDoor::SetOpening(LTFALSE);
		return;
	}

	ILTServer* pServerDE = g_pLTServer;
	if (!pServerDE) return;

	if (!bInitialize)
	{
		m_vOpenAngles = m_vOriginalOpenAngles;
		m_vOpenDir	  = m_vOriginalOpenDir;
	}

	CRotatingDoor::SetClosed(bInitialize);
}

void CHingedDoor::SetOpening(LTBOOL bChangeDir)
{
	if (m_dwDoorState == DOORSTATE_CLOSED)
	{
		g_pLTServer->GetObjectPos(m_hObject, &m_vOriginalPos);
	}

	if (m_bOpenAway)
	{
		if (m_hActivateObj)
		{
			LTVector vObjPos;
			g_pLTServer->GetObjectPos(m_hActivateObj, &vObjPos);

			LTVector vOldAngles(m_fPitch, m_fYaw, m_fRoll);

			m_fPitch = m_vOriginalOpenAngles.x;
			m_fYaw	 = m_vOriginalOpenAngles.y;
			m_fRoll	 = m_vOriginalOpenAngles.z;

			LTVector vTestPos1, vTestPos2;
			LTRotation rTestRot;
			CalcPosAndRot(vTestPos1, rTestRot);

			m_fPitch = m_vOriginalOpenAngles.x;
			m_fYaw	 = m_vOriginalOpenAngles.y - MATH_PI;
			m_fRoll	 = m_vOriginalOpenAngles.z;

			CalcPosAndRot(vTestPos2, rTestRot);

			m_fPitch = vOldAngles.x;
			m_fYaw	 = vOldAngles.y;
			m_fRoll	 = vOldAngles.z;

			// DIEHARD: a door that reverses keeps the side it was opening to.
			if (bChangeDir)
			{
				if (m_bOpeningNormal)
				{
					m_vOpenAngles	 = m_vOriginalOpenAngles;
					m_vOpenDir		 = m_vOriginalOpenDir;
				}
				else
				{
					m_vOpenAngles.y	 = m_vOriginalOpenAngles.y - MATH_PI;
					m_vOpenDir.y     = -m_vOriginalOpenDir.y;
				}
			}
			else if (VEC_DISTSQR(vObjPos, vTestPos1) < VEC_DISTSQR(vObjPos, vTestPos2))
			{
				m_bOpeningNormal = LTFALSE;
				m_vOpenAngles.y	 = m_vOriginalOpenAngles.y - MATH_PI;
				m_vOpenDir.y     = -m_vOriginalOpenDir.y;
			}
			else
			{
				m_bOpeningNormal = LTTRUE;
				m_vOpenAngles	 = m_vOriginalOpenAngles;
				m_vOpenDir		 = m_vOriginalOpenDir;
			}
		}
	}
	else
	{
		m_bOpeningNormal = LTTRUE;
	}

	CRotatingDoor::SetOpening(bChangeDir);
}

void CHingedDoor::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	CRotatingDoor::Save(hWrite, dwSaveFlags);
	hWrite->WriteRaw((uint8*)&m_nHingeSaveMarker + 1, (uint8*)&m_dw198 - ((uint8*)&m_nHingeSaveMarker + 1));
}

void CHingedDoor::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	CRotatingDoor::Load(hRead, dwLoadFlags);
	hRead->ReadRawFL((uint8*)&m_nHingeSaveMarker + 1, (uint8*)&m_dw198 - ((uint8*)&m_nHingeSaveMarker + 1));
}
