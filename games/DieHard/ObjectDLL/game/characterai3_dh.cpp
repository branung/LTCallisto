// The rest of CharacterAI's second unit: the floor probe, the scripted mode switch,
// the AI script task (ScriptTaskAI) and the property list.

#include "characterai_dh.h"
#include "proplist_dh.h"
#include "script_dh.h"
#include "port_fpu_dh.h"
#include "iltmodel.h"
#include <windows.h>
#include "dh/TemplateList.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

bool DH_MoveFilterFn(HOBJECT hObj, void* pUserData);	// characterai2_dh.cpp
LTBOOL DH_GetElevatorStandPos(HOBJECT hObj, HOBJECT hElevator, IntersectInfo* pInfo);

void CharacterAI::SetPosition(LTVector* pvPos)
{
	m_vPos = *pvPos;
}

// Puts a position on the floor under it (or on an elevator the AI stands
// in), at the AI's standing height.
LTVector* CharacterAI::DH_FindFloor(LTVector* pvPos)
{
	if (m_dwState3c00 & 4) return pvPos;

	LTVector vPos = *pvPos;
	IntersectQuery IQuery;
	IntersectInfo IInfo;

	IQuery.m_From = LTVector(vPos.x, vPos.y + 40.0f, vPos.z);
	IQuery.m_To = LTVector(vPos.x, vPos.y - 250.0f, vPos.z);
	IQuery.m_Flags = 7;
	IQuery.m_FilterFn = DH_MoveFilterFn;
	IQuery.m_pUserData = this;

	if (g_pLTServer->IntersectSegment(&IQuery, &IInfo))
	{
		vPos.y = IInfo.m_Point.y + m_fDimsY;
	}

	if (m_dwState3c00 & 1)
	{
		LTVector vObj;
		g_pLTServer->GetObjectPos(m_hObject, &vObj);

		HOBJECT ahContainers[10];
		int nCount = g_pLTServer->GetPointContainers(&vObj, ahContainers, 10);
		int nGuard = 0;
		for (int i = 0; i < nCount; i++)
		{
			if (nGuard++ > 1000) break;

			uint16 nCode;
			if (g_pLTServer->GetContainerCode(ahContainers[i], &nCode) && nCode == 15 &&
				DH_GetElevatorStandPos(m_hObject, ahContainers[i], &IInfo) &&
				vPos.y - m_fDimsY < IInfo.m_Point.y)
			{
				vPos.y = IInfo.m_Point.y + m_fDimsY;
			}
		}
	}

	*pvPos = vPos;
	if (m_dwState3c00 & 0x40)
	{
		m_f3be0 = vPos.y;
		pvPos->y = m_f3be4;
	}

	return pvPos;
}

void CharacterAI::DH_GetTargetPos(LTVector* pvPos)
{
	*pvPos = m_dw3e38 ? m_Path.m_vEnd : m_vPos;
}

// TRUE once the AI stands at the path's end; else, while idle and not
// moving, plans the path to it again.
LTBOOL CharacterAI::DH_ResumePath()
{
	LTVector vPos = m_vPos;
	vPos.y = m_v4184.y;
	if (vPos.Dist(m_v4184) < 0.1f)
	{
		m_n4190 = 0;
		m_n4194 = 3;
		return LTTRUE;
	}

	if (m_eState == 4 && !m_dw3e38 && !m_dw3e3c && m_n4190)
	{
		LTVector vFrom = m_vPos;
		vFrom.y -= m_fDimsY;
		LTVector vTo = m_v4184;
		BuildPath(&vFrom, &vTo);
		m_dw3e3c = m_n4190;
		m_dw3e74 = m_n4194;
	}

	return LTFALSE;
}

// A script's facing keyword.
int DH_ParseFace(char* szFace)
{
	if (!_stricmp("ENEMY", szFace)) return 1;
	else if (!_stricmp("BEST", szFace)) return 5;
	else if (!_stricmp("LEFT90", szFace)) return 6;
	else if (!_stricmp("RIGHT90", szFace)) return 7;
	else if (!_stricmp("RIGHT180", szFace)) return 8;
	else if (!_stricmp("LEFT180", szFace)) return 9;
	else if (!_stricmp("LASTNODE", szFace)) return 10;
	else if (!_stricmp("LASTNODEREVERSE", szFace)) return 11;
	else if (!_stricmp("FOLLOW", szFace)) return 12;
	else return _stricmp("AVOID", szFace) ? 0 : 13;
}

void CharacterAI::PushMoveMode()
{
	m_n3c5c = m_n3c60;
}

void CharacterAI::PopMoveMode()
{
	m_n3c60 = m_n3c5c;
}

void CharacterAI::SetScripted(uint8 bScripted)
{
	m_bScripted = bScripted;
	if (m_bScripted)
	{
		m_n3c5c = m_n3c60;
		SetNextState(4, 6);
		m_dw128 = 10;
		SetMode(10);
	}
	else
	{
		m_bAnimUpdate = 1;
		m_pAnimator->m_dw94 = 1;
		m_n3df0 = 0;
		m_n3dec = 0;
		m_dw3e38 = 0;
		m_dw3e3c = 0;
		m_n3c60 = m_n3c5c;
		DH_Idle();
	}
}

LTFLOAT CharacterAI::GetYawLeft()
{
	return (LTFLOAT)fabs(m_fYaw - m_fDestYaw);
}

// The two model lookups are CCharacterButeSettings' members, in ObjectDLL/src/port_charbutes.cpp

// ----------------------------------------------------------------------- //
// The AI script task ("AI <keyword>=<value>, ..."). script_dh.cpp declares it as far as its parser needs.

LTBOOL IsAI(HOBJECT hObj);
int DH_ParseSenseFlags(char* szSenses);
int DH_SenseIdFromName(char* szName);


int GetRandom(int min, int max);

// NOLF's ServerUtilities.h DEG2RAD
#define DH_DEG2RAD(x)	(((x)*MATH_PI)/180.0f)

// A property item's value as an int and as a flag (script_dh.cpp's).
inline int DH_ItemInt(DHPropItem* p)
{
	switch (p->m_eType)
	{
		case 5: return p->m_nInt;
		case 6: return (int)p->m_fReal;
		case 7: return p->m_dwUint;
	}
	return 0;
}

inline LTBOOL DH_ItemBool(DHPropItem* p)
{
	switch (p->m_eType)
	{
		case 5: return p->m_nInt != 0;
		case 6: return p->m_fReal != 0.0f;
		case 7: return p->m_dwUint;
	}
	return 0;
}

ScriptTaskAI::ScriptTaskAI(HOBJECT* phObject, ScriptThread* pThread, char* szArgs)
{
	m_pThread = pThread;
	sprintf(m_szName, "AIScriptTask( %s )", szArgs);

	DHPropListBuilder props(szArgs);
	DHPropList* pProps = (DHPropList*)&props;
	DHPropItem* pItem;
	m_nType = 0;
	m_nParam = 0;

	if ((pItem = pProps->Find("SETMOVESPEED")) != LTNULL)
	{
		m_nType = 0x1f;
		m_fSpeed = pItem->GetReal();
	}
	else if ((pItem = pProps->Find("SETPOSE")) != LTNULL)
	{
		m_nType = 0x1e;
		if (!_stricmp(pItem->GetString(), "CROUCH")) m_nParam = 4;
		else if (!_stricmp(pItem->GetString(), "STAND")) m_nParam = 0;
	}
	else if ((pItem = pProps->Find("PATH")) != LTNULL)
	{
		if (!_stricmp(pItem->GetString(), "SET")) m_nType = 1;
		else if (!_stricmp(pItem->GetString(), "MAKE")) m_nType = 2;
		else if (!_stricmp(pItem->GetString(), "MAKERAND")) m_nType = 3;
	}
	else if ((pItem = pProps->Find("MOVE")) != LTNULL)
	{
		if (!_stricmp(pItem->GetString(), "WALKRDY")) m_nType = 6;
		else if (!_stricmp(pItem->GetString(), "WALK")) m_nType = 4;
		else if (!_stricmp(pItem->GetString(), "WALKBACK")) m_nType = 5;
		else if (!_stricmp(pItem->GetString(), "RUN")) m_nType = 7;
		else if (!_stricmp(pItem->GetString(), "NONE")) m_nType = 8;
	}
	else if ((pItem = pProps->Find("WAIT")) != LTNULL)
	{
		if (!_stricmp(pItem->GetString(), "MOVE")) m_nType = 9;
		else if (!_stricmp(pItem->GetString(), "ACTION")) m_nType = 10;
		else if (!_stricmp(pItem->GetString(), "YAW")) m_nType = 11;
		else if (!_stricmp(pItem->GetString(), "SAY")) m_nType = 12;
	}
	else if ((pItem = pProps->Find("ACTION")) != LTNULL)
	{
		if (!_stricmp(pItem->GetString(), "FIRE"))
		{
			DHPropItem* pCount = pProps->Find("COUNT");
			if (pCount) m_nParam = pCount->m_nInt;
			else m_nParam = 1;
			m_nType = 0xe;
		}
		else if (!_stricmp(pItem->GetString(), "RELOAD"))
		{
			m_nType = 0xf;
			m_nParam = 1;
		}
	}
	else if ((pItem = pProps->Find("YAW")) != LTNULL)
	{
		m_nType = 0x10;
		m_fParam = pItem->m_fReal;
	}
	else if ((pItem = pProps->Find("FACE")) != LTNULL)
	{
		m_nType = 0x1d;
		m_nParam = DH_ParseFace((char*)pItem->GetString());
	}
	else if ((pItem = pProps->Find("SAY")) != LTNULL)
	{
		m_nType = 0x11;
		m_nParam = (int)(intptr_t)g_pLTServer->CreateString((char*)pItem->GetString());
	}
	else if ((pItem = pProps->Find("PORTENABLE")) != LTNULL)
	{
		m_nParam = (int)(intptr_t)g_pLTServer->CreateString((char*)pItem->GetString());
		m_nType = 0x13;
	}
	else if ((pItem = pProps->Find("PORTDISABLE")) != LTNULL)
	{
		m_nParam = (int)(intptr_t)g_pLTServer->CreateString((char*)pItem->GetString());
		m_nType = 0x12;
	}
	else if ((pItem = pProps->Find("ADDHEALTH")) != LTNULL)
	{
		m_nParam = DH_ItemInt(pItem);
		m_nType = 0x14;
	}
	else if ((pItem = pProps->Find("SETHEALTH")) != LTNULL)
	{
		m_nParam = DH_ItemInt(pItem);
		m_nType = 0x15;
	}
	else if ((pItem = pProps->Find("INVINCIBLE")) != LTNULL)
	{
		m_nParam = DH_ItemBool(pItem);
		m_nType = 0x16;
	}
	else if ((pItem = pProps->Find("ADJUSTACCURACY")) != LTNULL)
	{
		m_nParam = DH_ItemInt(pItem);
		m_nType = 0x17;
	}
	else if ((pItem = pProps->Find("SETACCURACY")) != LTNULL)
	{
		m_nParam = DH_ItemInt(pItem);
		m_nType = 0x18;
	}
	else if ((pItem = pProps->Find("SETCONDITION")) != LTNULL)
	{
		if (!_stricmp(pItem->GetString(), "None"))
		{
			m_nParam = -1;
			m_nType = 0x1b;
		}
		else
		{
			m_nParam = DH_ParseSenseFlags((char*)pItem->GetString());
			if (DH_ItemBool(pProps->Find("Value"))) m_nType = 0x19;
			else m_nType = 0x1a;
		}
	}
	else if ((pItem = pProps->Find("SETCONDITIONUPDATE")) != LTNULL)
	{
		m_nType = 0x1c;
		m_nParam = DH_SenseIdFromName((char*)pItem->GetString());
		m_fSpeed = pProps->Find("Value")->m_fReal;
	}
	else if ((pItem = pProps->Find("WAIT_SCHEDULE")) != LTNULL)
	{
		m_nType = 0xd;
	}

	m_phObject = phObject;
}

// 1 (done) when there is no AI, or it is mid-script and not yet free, or the task is not a pose change;
// 5 after a pose change.
LTBOOL ScriptTaskAI::Start()
{
	if (m_phObject && *m_phObject && IsAI(*m_phObject))
	{
		CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(*m_phObject);
		if (pAI->m_n3c60 == 6 && !(pAI->m_dwState3c00 & 0x100)) return 1;

		if (m_nType != 0x1e) return 1;
		if (pAI->SetPose(m_nParam)) m_nType = 0;
		return 5;
	}
	return 1;
}

// Stores a float passed by value
inline void DH_SetFloat(LTFLOAT* pf, LTFLOAT f) { *pf = f; }

// Runs the keyword against the AI: TRUE when it is done, FALSE while a WAIT has to wait or the thread has no path
LTBOOL ScriptTaskAI::Update(LTFLOAT fFrameTime)
{
	if (!m_phObject || !*m_phObject || !IsAI(*m_phObject)) return LTTRUE;

	CharacterAI* pAI = (CharacterAI*)g_pLTServer->HandleToObject(*m_phObject);
	if (pAI->m_n3c60 == 6 && !(pAI->m_dwState3c00 & 0x100)) return LTTRUE;

	switch (m_nType)
	{
		case 0x1f:
			DH_SetFloat(&pAI->m_f3a68, m_fSpeed);
			break;

		case 0x1e:
			return pAI->IsPoseDone();

		case 0x1d:
			pAI->Face(m_nParam);
			break;

		case 0x13:
			if (!m_pThread->GetPath()) return LTFALSE;
			pAI->DH_PortEnable(m_pThread->GetPath());
			break;

		case 0x14:
			pAI->m_fHealth += (LTFLOAT)m_nParam * 0.01f;
			break;

		case 0x15:
			pAI->m_fHealth = (LTFLOAT)m_nParam * 0.01f;
			break;

		case 0x12:
		{
			DHAIPath* pPath = m_pThread->GetPath();
			if (!pPath) return LTFALSE;
			pAI->DH_PortDisable(pPath);
			break;
		}

		case 1:
			pAI->DH_SetScriptPath(m_pThread->GetPath());
			break;

		case 3:
		{
			DHAIPath* pPath = m_pThread->GetPath();
			if (!pPath) return LTFALSE;

			// Picks a point at random and walks to it, then plans to the
			// first point anyway: the walk's answer is never read.
			int nRand = GetRandom(0, pPath->m_nCount - 1);
			int nGuard = 0;
			int nPoint = 0;
			while (nPoint != -1)
			{
				if (nGuard++ > 1000) break;
				if (!nRand) break;
				nPoint = pPath->m_aPoints[nPoint].m_nNext;
			}

			LTVector vFrom, vTo;
			vFrom = pAI->m_vPos;
			vFrom.y -= pAI->m_fDimsY;
			vTo = pPath->m_aPoints[0].m_vPos;
			pAI->BuildPath(&vFrom, &vTo);
			break;
		}

		case 2:
		{
			DHAIPath* pPath = m_pThread->GetPath();
			if (!pPath) return LTFALSE;

			LTVector vFrom, vTo;
			if (pPath->m_aPoints[0].m_nNext != -1)
			{
				vFrom = pPath->m_aPoints[0].m_vPos;
				vTo = pPath->m_aPoints[pPath->m_aPoints[0].m_nNext].m_vPos;
			}
			else
			{
				vFrom = pAI->m_vPos;
				vFrom.y -= pAI->m_fDimsY;
				vTo = pPath->m_aPoints[0].m_vPos;
			}
			pAI->BuildPath(&vFrom, &vTo);
			break;
		}

		case 4:
			pAI->m_n4180 = 1;
			pAI->SetCover(1, 3);
			pAI->m_n4190 = 1;
			pAI->m_n4194 = 3;
			return LTTRUE;

		case 5:
			pAI->m_n4180 = 1;
			pAI->SetCover(1, 4);
			pAI->m_n4190 = 1;
			pAI->m_n4194 = 4;
			return LTTRUE;

		case 6:
			pAI->m_n4180 = 1;
			pAI->SetCover(0xc, 3);
			pAI->m_n4190 = 0xc;
			pAI->m_n4194 = 3;
			return LTTRUE;

		case 7:
			pAI->m_n4180 = 1;
			pAI->SetCover(2, 3);
			pAI->m_n4190 = 2;
			pAI->m_n4194 = 3;
			return LTTRUE;

		case 8:
			pAI->SetCover(0, 3);
			pAI->m_n4190 = 0;
			pAI->m_n4194 = 3;
			break;

		case 9:
			return pAI->DH_ResumePath() != 0;

		case 0xd:
			if (!(pAI->m_dwState3c00 & 0x20000)) return LTFALSE;
			pAI->m_dwState3c00 &= ~0x20000;
			break;

		case 10:
			return pAI->m_dw3dc8 == 0;

		case 11:
			if (pAI->GetYawLeft() > 0.01f) return LTFALSE;
			break;

		// Falls into ACTION's arm while m_n3ddc is clear, as retail
		case 12:
			if (pAI->m_n3ddc) break;

		case 0xe:
			pAI->SetMoveTarget(1, m_nParam);
			return LTTRUE;

		case 0xf:
			pAI->SetMoveTarget(3, m_nParam);
			break;

		case 0x10:
			pAI->SetDestYaw(DH_DEG2RAD(m_fParam));
			break;

		case 0x11:
			pAI->SayString((HSTRING)m_nParam);
			break;

		case 0x16:
			pAI->m_dw3e90 = m_nParam;
			break;

		case 0x17:
			pAI->m_n3e98 = 1;
			pAI->m_f3e94 = (LTFLOAT)m_nParam * 0.01f;
			return LTTRUE;

		case 0x18:
			pAI->m_n3e98 = 2;
			pAI->m_f3e94 = (LTFLOAT)m_nParam * 0.01f;
			break;

		case 0x19:
			pAI->m_dwSenseOn = m_nParam;
			break;

		case 0x1a:
			pAI->m_dwSenseOff = m_nParam;
			break;

		case 0x1b:
			pAI->m_dwSenseOff = 0;
			pAI->m_dwSenseOn = 0;
			break;

		case 0x1c:
			DH_SetFloat(&pAI->m_afSenseRate[m_nParam - 1], m_fSpeed);
			break;
	}
	return LTTRUE;
}

LTRESULT FindNamedObject(const char* szName, HOBJECT& hObject, LTBOOL bMultipleOkay);
LTBOOL DH_CanHear(HOBJECT hListener, HOBJECT hSource);

// "MarkDeathAll"; nothing in the module reads it
extern int g_bDHMarkDeathAll;

// CharacterAI's property list (vtable slot 4). Unless the AI is in mode 6 without CanScriptDead,
// it walks the list (guarded at 1000 items) and compares each item's name with the keywords in turn;
// then CCharacter's. "cpos" returns at once, without CCharacter's; a bad "anim_set", "SetCowerState"
// and a failed "fakeattach" end the walk.
LTBOOL CharacterAI::DH_SetProps(DHPropList* pPropList)
{
	if (m_n3c60 == 6 && !(m_dwState3c00 & 0x100)) return LTTRUE;

	int nCount = pPropList->GetCount();
	int nGuard = 0;
	for (int i = 0; i < nCount; i++)
	{
		if (nGuard++ > 1000) break;

		DHPropItem* pItem = pPropList->GetItem(i);
		if (!pItem) continue;
		const char* szName = pItem->m_szName;

		if (!_stricmp(szName, "Scripted"))
		{
			SetScripted(DH_ItemBool(pItem) == LTTRUE);
			continue;
		}
		if (!_stricmp(szName, "Schedule"))
		{
			if (m_n3c60 == 6) continue;

			int nState = GetStateIndex(pItem->GetString());
			if (!_stricmp(pItem->GetString(), "sTPREPARE_ATTACK") ||
				!_stricmp(pItem->GetString(), "sTSTAND_ATTACKFLASHBANG") ||
				!_stricmp(pItem->GetString(), "sTCROUCH_ATTACKFLASHBANG") ||
				!_stricmp(pItem->GetString(), "sTATTACK92F"))
			{
				if (!m_pMemory->GetTarget() && !m_pMemory->AlertAll())
				{
					nState = GetIdleState();
				}
			}

			m_dwState3c00 &= ~0x20000;
			m_dwState3c00 |= 0x40000;
			if (m_n3c50) m_n3c50 = nState;
			SetNextState(nState, 6);
			continue;
		}
		if (!_stricmp(szName, "DodgeDir"))
		{
			if (m_Dodge.IsDodging()) continue;

			int nDir = 2;
			LTBOOL bFire = LTFALSE;
			LTBOOL bRoll = LTTRUE;
			LTBOOL bStep = LTTRUE;
			LTBOOL bJump = LTFALSE;

			if (!_stricmp(pItem->GetString(), "left"))
			{
				nDir = 1;
			}
			else if (!_stricmp(pItem->GetString(), "right"))
			{
				nDir = 0;
			}

			DHPropItem* pFound = pPropList->Find("DodgeRoll");
			if (pFound) bRoll = DH_ItemBool(pFound);
			pFound = pPropList->Find("DodgeFire");
			if (pFound) bFire = DH_ItemBool(pFound);
			pFound = pPropList->Find("DodgeStep");
			if (pFound) bStep = DH_ItemBool(pFound);
			pFound = pPropList->Find("DodgeJump");
			if (pFound) bJump = DH_ItemBool(pFound);

			m_Dodge.Setup(nDir, m_n3dec == 4, bFire, bRoll, bStep, bJump);
			continue;
		}
		if (!_stricmp(szName, "MarkPath"))
		{
			m_dwState3c00 &= ~0x10;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0x10 : 0;
			continue;
		}
		if (!_stricmp(szName, "DoHeadshot"))
		{
			m_dw3c04 &= ~0x1;
			m_dw3c04 |= !DH_ItemBool(pItem);
			continue;
		}
		if (!_stricmp(szName, "NoDie"))
		{
			m_dw3c04 &= ~0x10;
			m_dw3c04 |= DH_ItemBool(pItem) ? 0x10 : 0;
			continue;
		}
		if (!_stricmp(szName, "AfraidOfBurn"))
		{
			m_dw3c04 &= ~0x100;
			m_dw3c04 |= DH_ItemBool(pItem) ? 0 : 0x100;
			continue;
		}
		if (!_stricmp(szName, "WillLooseEnemy"))
		{
			m_dwState3c00 &= ~0x80000000;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0 : 0x80000000;
			continue;
		}
		if (!_stricmp(szName, "WillFollow"))
		{
			m_dwState3c00 &= ~0x4000000;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0x4000000 : 0;
			continue;
		}
		if (!_stricmp(szName, "WillCough"))
		{
			m_dwState3c00 &= ~0x20000000;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0 : 0x20000000;
			continue;
		}
		if (!_stricmp(szName, "WillCower"))
		{
			m_dwState3c00 &= ~0x40000000;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0 : 0x40000000;
			continue;
		}
		if (!_stricmp(szName, "DoFlinch"))
		{
			m_dwState3c00 &= ~0x8000000;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0 : 0x8000000;
			continue;
		}
		if (!_stricmp(szName, "UpdateYawDead"))
		{
			m_dw3c04 &= ~0x4;
			m_dw3c04 |= DH_ItemBool(pItem) ? 0x4 : 0;
			continue;
		}
		if (!_stricmp(szName, "DoDeathAnim"))
		{
			m_dw3c04 &= ~0x2;
			m_dw3c04 |= DH_ItemBool(pItem) ? 0 : 0x2;
			continue;
		}
		if (!_stricmp(szName, "MarkDeathAll"))
		{
			g_bDHMarkDeathAll = DH_ItemBool(pItem);
			continue;
		}
		if (!_stricmp(szName, "ShowAnims"))
		{
			continue;
		}
		if (!_stricmp(szName, "CoverPos"))
		{
			m_vCoverPos = pItem->m_vVec;
			m_fCoverRadius = 200.0f;
			m_fCoverPenalty = 1500.0f;

			DHPropItem* pFound = pPropList->Find("CoverRadius");
			if (pFound) m_fCoverRadius = pFound->GetReal();
			pFound = pPropList->Find("CoverPenalty");
			if (pFound) m_fCoverPenalty = pFound->GetReal();
			continue;
		}
		if (!_stricmp(szName, "AddEnemy"))
		{
			HOBJECT hObj;
			if (FindNamedObject(pItem->GetString(), hObj, LTFALSE) == LT_OK &&
				m_pMemory->GetTarget() != hObj &&
				DH_CanHear(m_hObject, hObj))
			{
				m_pMemory->SetTarget(hObj, LTTRUE);
			}
			continue;
		}
		if (!_stricmp(szName, "ClearEnemies"))
		{
			ResetMemory();
			if (m_eState == 4) continue;

			m_pAnimator->SetSkeleton(DH_AI_MODEL8->m_aszStandI[GetRandom(0, DH_AI_MODEL8->m_nStandICount - 1)], 1, 0);
			SetNextState(m_dw124, 6);
			continue;
		}
		if (!_stricmp(szName, "Solid"))
		{
			LTBOOL bSolid = DH_ItemBool(pItem);
			DHAISoundSource* pSource = g_pDHAIMgr->GetSource(m_n3c08);
			pSource->m_dw44 = (pSource->m_dw44 & ~1) | (bSolid != 0);
			continue;
		}
		if (!_stricmp(szName, "AnimUpdate"))
		{
			if (m_n3c60 == 6) continue;

			m_bAnimUpdate = DH_ItemBool(pItem);
			m_pAnimator->m_dw94 = m_bAnimUpdate;
			continue;
		}
		if (!_stricmp(szName, "HoldPosition"))
		{
			m_dwState3c00 &= ~0x100000;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0x100000 : 0;
			continue;
		}
		if (!_stricmp(szName, "RushPlayer"))
		{
			m_dw3c04 &= ~0x8;
			m_dw3c04 |= DH_ItemBool(pItem) ? 0 : 0x8;
			continue;
		}
		if (!_stricmp(szName, "CanActivateDead"))
		{
			m_dwState3c00 &= ~0x200000;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0x200000 : 0;
			continue;
		}
		if (!_stricmp(szName, "CanScriptDead"))
		{
			m_dwState3c00 &= ~0x100;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0x100 : 0;
			continue;
		}
		if (!_stricmp(szName, "Dead"))
		{
			Kill((char*)pItem->GetString(), false);
			continue;
		}
		if (!_stricmp(szName, "cpos"))
		{
			LTVector vPos = pItem->m_vVec;
			uint32 dwState = m_dwState3c00;
			m_dwState3c00 &= ~0x40;
			DH_FindFloor(&vPos);
			SetPosition(&vPos);
			m_f3be0 = m_f3be4 = m_vPos.y;
			m_dwState3c00 = dwState;
			DH_SetObjectPos(m_vPos);
			m_dwState3c00 |= 0x200;
			return LTTRUE;
			continue;
		}
		if (!_stricmp(szName, "ceuler"))
		{
			// At the precision retail's x87 had (port_fpu_dh.h).
			m_fDestYaw = m_fYaw = DH_PortDegToRad(pItem->m_vVec.y);
			continue;
		}
		if (!_stricmp(szName, "FCheckGroundAlways"))
		{
			m_dwState3c00 &= ~0x1;
			m_dwState3c00 |= DH_ItemBool(pItem) != 0;
			continue;
		}
		if (!_stricmp(szName, "FNoToGround"))
		{
			m_dwState3c00 &= ~0x4;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0x4 : 0;
			if (!(m_dwState3c00 & 0x4))
			{
				m_f3be0 = m_f3be4 = m_vPos.y;
			}
			continue;
		}
		if (!_stricmp(szName, "prox_min"))
		{
			DH_AI_PROXMIN = pItem->GetReal();
			continue;
		}
		if (!_stricmp(szName, "prox_max"))
		{
			m_f3bf4 = pItem->GetReal();
			if (m_f3bf4 < 250.0f) m_f3bf4 = 250.0f;
			continue;
		}
		if (!_stricmp(szName, "fall_forward"))
		{
			m_dwState3c00 &= ~0x80;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0x80 : 0;
			continue;
		}
		if (!_stricmp(szName, "anim_set"))
		{
			CAIAnimButes* pModel = g_pCharacterSettings->FindModel(pItem->GetString());
			if (!pModel) break;

			DH_AI_MODEL8 = pModel;
			m_Dodge.SetModel(DH_AI_MODEL8);
			m_Flinch.SetModel(DH_AI_MODEL8);
			continue;
		}
		if (!_stricmp(szName, "walkanim"))
		{
			const char* szAnim = pItem->GetString();
			m_bWalkAnim = 1;
			strcpy(m_szWalkAnim, szAnim);
			continue;
		}
		if (!_stricmp(szName, "runanim"))
		{
			const char* szAnim = pItem->GetString();
			m_bRunAnim = 1;
			strcpy(m_szRunAnim, szAnim);
			continue;
		}
		if (!_stricmp(szName, "canbenudged"))
		{
			m_dwState3c00 &= ~0x400;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0 : 0x400;
			continue;
		}
		if (!_stricmp(szName, "SendFireEvents"))
		{
			m_dw3c04 &= ~0x80;
			m_dw3c04 |= DH_ItemBool(pItem) ? 0x80 : 0;
			continue;
		}
		if (!_stricmp(szName, "wontnudge"))
		{
			m_dwState3c00 &= ~0x1000;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0x1000 : 0;
			continue;
		}
		if (!_stricmp(szName, "clippolynudge"))
		{
			m_dw3c04 &= ~0x20;
			m_dw3c04 |= DH_ItemBool(pItem) ? 0x20 : 0;
			continue;
		}
		if (!_stricmp(szName, "leavebody"))
		{
			m_dwState3c00 &= ~0x8;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0x8 : 0;
			continue;
		}
		if (!_stricmp(szName, "SetCowerState"))
		{
			m_f4164 = m_fTime;
			m_n4160 = DH_ItemInt(pItem);
			break;
			continue;
		}
		if (!_stricmp(szName, "fakeattach"))
		{
			m_dwState3c00 &= ~0x10000000;
			m_dwState3c00 |= DH_ItemBool(pItem) ? 0x10000000 : 0;

			if (DH_ItemBool(pItem))
			{
				DHPropItem* pObject = pPropList->Find("object");
				if (!pObject)
				{
					m_dwState3c00 &= ~0x10000000;
					break;
				}

				DHPropItem* pSocket = pPropList->Find("socket");
				if (!pSocket)
				{
					m_dwState3c00 &= ~0x10000000;
					break;
				}

				if (FindNamedObject(pObject->GetString(), m_h3a4c, LTFALSE) != LT_OK)
				{
					m_dwState3c00 &= ~0x10000000;
					break;
				}

				if (g_pLTServer->GetModelLT()->GetSocket(m_h3a4c, (char*)pSocket->GetString(), (HMODELSOCKET&)m_dw3a50) != LT_OK)
				{
					m_dwState3c00 &= ~0x10000000;
					break;
				}
			}
		}
	}

	return CCharacter::DH_SetProps(pPropList);
}
