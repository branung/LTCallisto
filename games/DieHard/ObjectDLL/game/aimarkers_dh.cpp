// The AI marker tool: loads a marker path from aimarkers.bin, sends an AI the markers to walk,
// drops a Terrorist or a Hostage at the path's first point, and shows the editor the nearest script's status and menu.


#pragma auto_inline(off)

#include "ltbasedefs.h"
#include "iltserver.h"
#include "characterai_dh.h"
#include "script_dh.h"
#include <stdio.h>
#include <string.h>

HCLASS DH_GetClass(char* szClass);
void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, LTBOOL bDisplayMsg, const char* pStr);

// The point the nearest script is measured from
extern LTVector g_vDHInvalidPos;


#include "aimarkers_dh.h"

#pragma auto_inline(on)
DHAIMarkers g_DHAIMarkers;
#pragma auto_inline(off)

// The pointer the game server shell updates the tool through, and the
// script object reads the show flag through.
DHAIMarkers* g_pDHAIMarkers = &g_DHAIMarkers;

DHAIMarkers::DHAIMarkers()
{
	memset(this, 0, sizeof(DHAIMarkers));
	m_pPath = new DHAIList;
}

// Each script shows its model, or hides it, as the markers are wanted.
void DHAIMarkers::ShowScripts()
{
	for (int i = 0; i < g_pDHScriptMgr->GetCount(); i++)
	{
		CScript* pScript = g_pDHScriptMgr->GetScript(i);
		if (m_bShow)
		{
			pScript->CreateModel();
		}
		else
		{
			pScript->RemoveModel();
		}
	}
}

// The client's message: a sub-message byte, then its arguments
void DHAIMarkers::HandleMessage(HMESSAGEREAD hRead)
{
	switch (g_pLTServer->ReadFromMessageByte(hRead))
	{
		case 6:
		{
			m_bShow = g_pLTServer->ReadFromMessageByte(hRead);
			ShowScripts();
		}
		// fall through: the AI then walks the path

		case 1:
		{
			m_hAI = g_pLTServer->ReadFromMessageObject(hRead);
			SendTriggerMsgToObject(LTNULL, m_hAI, LTFALSE, "RUNMARKERPATH");
		}
		break;

		case 2:
		{
			m_hAI = g_pLTServer->ReadFromMessageObject(hRead);
			SendTriggerMsgToObject(LTNULL, m_hAI, LTFALSE, "RUNMARKERPATHLOOPING");
		}
		break;

		case 4:
		{
			m_hAI = g_pLTServer->ReadFromMessageObject(hRead);
			SendTriggerMsgToObject(LTNULL, m_hAI, LTFALSE, "STOPMOVING");
		}
		break;

		case 10:
		{
			HCLASS hClass = DH_GetClass("HostageAI");

			ObjectCreateStruct theStruct;
			INIT_OBJECTCREATESTRUCT(theStruct);

			DHPropListBuilder propList;
			propList.Add(DHPropValue("cname", "Hostage", 0));
			propList.Add(DHPropValue("ModelName", "Hostage", 0));
			theStruct.m_UserData = (uint32)(uintptr_t)&propList;

			LTVector* pvPoint = m_pPath->GetPoint(0);
			theStruct.m_Pos.Init(pvPoint->x, pvPoint->y + 60.0f, pvPoint->z);
			g_pLTServer->CreateObject(hClass, &theStruct);
		}
		break;

		case 9:
		{
			HCLASS hClass = DH_GetClass("TerroristAI");

			ObjectCreateStruct theStruct;
			INIT_OBJECTCREATESTRUCT(theStruct);

			DHPropListBuilder propList;
			propList.Add(DHPropValue("cname", "Terrorist", 0));
			propList.Add(DHPropValue("ModelName", "Terrorist", 0));
			theStruct.m_UserData = (uint32)(uintptr_t)&propList;

			LTVector* pvPoint = m_pPath->GetPoint(0);
			theStruct.m_Pos.Init(pvPoint->x, pvPoint->y + 60.0f, pvPoint->z);
			g_pLTServer->CreateObject(hClass, &theStruct);
		}
		break;

		case 3:
		{
			LoadPath();
		}
		break;

		case 7:
		{
			HSTRING hMsg = g_pLTServer->ReadFromMessageHString(hRead);
			HOBJECT hObj = g_pLTServer->ReadFromMessageObject(hRead);
			if (!hObj)
			{
				CScript* pScript = g_pDHScriptMgr ? g_pDHScriptMgr->m_pAutorun : LTNULL;
				if (!pScript) return;
				hObj = pScript->m_hObject;
				if (!hObj) return;
			}

			HMESSAGEWRITE hWrite = g_pLTServer->StartMessageToObject(LTNULL, hObj, 1000);
			g_pLTServer->WriteToMessageHString(hWrite, hMsg);
			g_pLTServer->EndMessage(hWrite);
			g_pLTServer->FreeString(hMsg);
		}
		break;
	}
}

void DHAIMarkers::LoadPath()
{
	FILE* pFile = fopen("aimarkers.bin", "rb");
	if (pFile)
	{
		m_pPath->Read((ILTStream*)pFile);
		fclose(pFile);
	}
}

// Finds the script nearest the reference point and, when its model is not
// the one last reported, sends the client that script's status and menu.
void DHAIMarkers::Update(LTFLOAT fFrameTime)
{
	CScript* pNearest = LTNULL;
	LTFLOAT fNearest = 1.0e11f;

	for (int i = 0; i < g_pDHScriptMgr->GetCount(); i++)
	{
		CScript* pScript = g_pDHScriptMgr->GetScript(i);

		LTVector vPos;
		g_pLTServer->GetObjectPos(pScript->m_hObject, &vPos);

		LTFLOAT fDist = g_vDHInvalidPos.DistSqr(vPos);
		if (fDist < fNearest)
		{
			fNearest = fDist;
			pNearest = pScript;
		}
	}

	if (pNearest)
	{
		if (pNearest->GetModelObject() == m_hModel) return;
		m_hModel = pNearest->GetModelObject();

		char* szStatus = pNearest->GetStatus();
		HSTRING hStatus = g_pLTServer->CreateString(szStatus);
		HOBJECT hModel = pNearest->GetModelObject();

		HMESSAGEWRITE hWrite = g_pLTServer->StartMessage(LTNULL, 0xcd);
		g_pLTServer->WriteToMessageByte(hWrite, 8);
		g_pLTServer->WriteToMessageDWord(hWrite, (uint32)(uintptr_t)hModel);
		g_pLTServer->WriteToMessageHString(hWrite, hStatus);
		pNearest->WriteMenu(hWrite);
		g_pLTServer->EndMessage2(hWrite, 2);
		g_pLTServer->FreeString(hStatus);
	}
	else
	{
		m_hModel = LTNULL;
	}
}
