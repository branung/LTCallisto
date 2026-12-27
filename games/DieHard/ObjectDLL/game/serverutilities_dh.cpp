// Die Hard's ServerUtilities, after NOLF's ServerUtilities.cpp, whose shape most of these
// functions keep. Its differences from NOLF:
//  * No cached class handles: every Is*() asks GetClass on each call.
//  * The trigger senders have no command manager test and no ShowTriggers
//    print. A message travels as an HSTRING, and the const char* senders create
//    and free one around each send.
//  * FindNamedObject is out of line and prints nothing when there is more than
//    one object of the name.
//  * New: a global "invalid position" vector and the player's view position.

#include "ltserverobj.h"
#include "ltengineobjects.h"

#define MAX_OBJECT_ARRAY_SIZE	32	// Globals.h
#define MID_TRIGGER				1000	// MsgIDs.h

HCLASS DH_GetClass(char* szClass);

#include "playerobj_dh.h"

// The player, its object and its view angles
CPlayerObj*	g_pDHPlayerObj;
HOBJECT		g_hDHPlayerObject;
LTFLOAT		g_fDHPlayerYaw;
LTFLOAT		g_fDHPlayerPitch;

#include "gameservershell_dh.h"

#include "script_dh.h"

LTVector g_vDHInvalidPos = LTVector(100000000000.0f, 100000000000.0f, 100000000000.0f);

void DH_GetPlayerViewPos(LTVector* pvPos)
{
	if (g_pDHPlayerObj)
	{
		g_pDHPlayerObj->DH_GetAttachmentPos(pvPos);
		return;
	}

	pvPos->Init(100000000000.0f, 100000000000.0f, 100000000000.0f);
}

LTBOOL IsKindOf(HOBJECT hObject, const char* szClass)
{
	HCLASS hClassTest = g_pLTServer->GetClass((char*)szClass);
	HCLASS hClass = g_pLTServer->GetObjectClass(hObject);
	return g_pLTServer->IsKindOf(hClass, hClassTest);
}

LTBOOL IsCharacter(HOBJECT hObject)
{
	HCLASS hTest = g_pLTServer->GetClass("CCharacter");
	HCLASS hClass = g_pLTServer->GetObjectClass(hObject);
	return g_pLTServer->IsKindOf(hClass, hTest);
}

LTBOOL IsSimpleModel(HOBJECT hObject)
{
	HCLASS hTest = DH_GetClass("CSimpleModel");
	HCLASS hClass = g_pLTServer->GetObjectClass(hObject);
	return g_pLTServer->IsKindOf(hClass, hTest);
}

LTBOOL IsFire(HOBJECT hObject)
{
	HCLASS hTest = DH_GetClass("CFire");
	HCLASS hClass = g_pLTServer->GetObjectClass(hObject);
	return g_pLTServer->IsKindOf(hClass, hTest);
}

LTBOOL IsAI(HOBJECT hObject)
{
	HCLASS hTest = DH_GetClass("CharacterAI");
	HCLASS hClass = g_pLTServer->GetObjectClass(hObject);
	return g_pLTServer->IsKindOf(hClass, hTest);
}

LTBOOL IsPlayer(HOBJECT hObject)
{
	HCLASS hTest = g_pLTServer->GetClass("CPlayerObj");
	HCLASS hClass = g_pLTServer->GetObjectClass(hObject);
	return g_pLTServer->IsKindOf(hClass, hTest);
}

LTBOOL IsTerroristAI(HOBJECT hObject)
{
	HCLASS hTest = DH_GetClass("TerroristAI");
	HCLASS hClass = g_pLTServer->GetObjectClass(hObject);
	return g_pLTServer->IsKindOf(hClass, hTest);
}

LTBOOL IsHostageAI(HOBJECT hObject)
{
	HCLASS hTest = DH_GetClass("HostageAI");
	HCLASS hClass = g_pLTServer->GetObjectClass(hObject);
	return g_pLTServer->IsKindOf(hClass, hTest);
}

LTBOOL IsGameBase(HOBJECT hObject)
{
	HCLASS hTest = g_pLTServer->GetClass("GameBase");
	HCLASS hClass = g_pLTServer->GetObjectClass(hObject);
	return g_pLTServer->IsKindOf(hClass, hTest);
}

LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, const char* pName, const char* pMsg);
void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, HSTRING hMsg);

LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, HSTRING hName, HSTRING hMsg)
{
	if (!hMsg) return LTFALSE;

	char* pMsg = g_pLTServer->GetStringData(hMsg);

	if (!hName) return LTFALSE;

	char* pName = g_pLTServer->GetStringData(hName);

	return SendTriggerMsgToObjects(pSender, pName, pMsg);
}

LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, const char* pName, const char* pMsg)
{
	if (!pMsg) return LTFALSE;

	if (!pName || pName[0] == '\0') return LTFALSE;

	ObjArray <HOBJECT, MAX_OBJECT_ARRAY_SIZE> objArray;
	g_pLTServer->FindNamedObjects((char*)pName, objArray);

	int numObjects = objArray.NumObjects();
	if (!numObjects) return LTFALSE;

	for (int i = 0; i < numObjects; i++)
	{
		HOBJECT hObj = objArray.GetObject(i);
		HSTRING hMsg = g_pLTServer->CreateString((char*)pMsg);
		SendTriggerMsgToObject(pSender, hObj, hMsg);
		g_pLTServer->FreeString(hMsg);
	}

	return LTTRUE;
}

void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, HSTRING hMsg)
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessageToObject(pSender, hObj, MID_TRIGGER);
	if (hMessage)
	{
		g_pLTServer->WriteToMessageHString(hMessage, hMsg);
		g_pLTServer->EndMessage(hMessage);
	}
}

void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, LTBOOL, const char* szMessage)
{
	if (!szMessage) return;

	HSTRING hMsg = g_pLTServer->CreateString((char*)szMessage);
	SendTriggerMsgToObject(pSender, hObj, hMsg);
	g_pLTServer->FreeString(hMsg);
}

LTBOOL MoveObjectToFloor(HOBJECT hObj)
{
	if (!hObj) return LTFALSE;

	LTVector vPos, vDims;
	g_pLTServer->GetObjectPos(hObj, &vPos);
	g_pLTServer->GetObjectDims(hObj, &vDims);

	IntersectQuery IQuery;
	IntersectInfo IInfo;

	IQuery.m_From		= vPos;
	IQuery.m_Direction	= LTVector(0.0f, -1.0f, 0.0f);
	IQuery.m_Flags		= IGNORE_NONSOLID | INTERSECT_OBJECTS | INTERSECT_HPOLY;
	IQuery.m_FilterFn	= LTNULL;
	IQuery.m_pUserData	= LTNULL;

	if (g_pLTServer->CastRay(&IQuery, &IInfo))
	{
		LTFLOAT fDist = vPos.y - IInfo.m_Point.y;
		if (fDist > vDims.y)
		{
			vPos.y -= (fDist - (vDims.y + 0.1f));
			g_pLTServer->SetObjectPos(hObj, &vPos);
			return LTTRUE;
		}
	}

	return LTFALSE;
}

LTBOOL IsKindOf(HOBJECT hObject, HOBJECT hObject2)
{
	HCLASS hClass = g_pLTServer->GetObjectClass(hObject);
	HCLASS hClassTest = g_pLTServer->GetObjectClass(hObject2);
	return g_pLTServer->IsKindOf(hClass, hClassTest);
}

LTRESULT FindNamedObject(const char* szName, HOBJECT& hObject, LTBOOL bMultipleOkay)
{
	if (!szName || !*szName) return LT_NOTFOUND;

	ObjArray<HOBJECT, MAX_OBJECT_ARRAY_SIZE> objArray;
	g_pLTServer->FindNamedObjects((char*)szName, objArray);

	switch (objArray.NumObjects())
	{
		case 1:
		{
			hObject = objArray.GetObject(0);
			return LT_OK;
		}
		case 0:
		{
			hObject = LTNULL;
			return LT_NOTFOUND;
		}
		default:
		{
			if (bMultipleOkay)
			{
				hObject = objArray.GetObject(0);
				return LT_OK;
			}
			else
			{
				hObject = LTNULL;
				return LT_ERROR;
			}
		}
	}
}

LTBOOL Equal(const LTVector & v1, const LTVector & v2)
{
	LTBOOL bRet = LTTRUE;
	const LTFLOAT c_fError = 0.001f;

	LTVector vTemp;
	VEC_SUB(vTemp, v1, v2);

	if (vTemp.x < -c_fError || vTemp.x > c_fError)
	{
		bRet = LTFALSE;
	}
	else if (vTemp.y < -c_fError || vTemp.y > c_fError)
	{
		bRet = LTFALSE;
	}
	else if (vTemp.z < -c_fError || vTemp.z > c_fError)
	{
		bRet = LTFALSE;
	}

	return bRet;
}

// The game's difficulty
int DH_GetDifficulty()
{
	return g_pGameServerShell->m_nDifficulty;
}

void PostScriptEvent(const char* szEvent)
{
	g_pDHScriptMgr->PostEvent(szEvent);
}
