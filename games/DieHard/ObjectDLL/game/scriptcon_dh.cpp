// Die Hard's script command task: the task a script line becomes when its keyword is none of
// the script's own, and the reverb preset names it reads.
//  * The constructor maps the command word to a number (m_nCmd, 1 to 0x26, or 0
//    for a word it does not know, which ParseCommand reports as a parse
//    failure), then parses the rest of the line into a property list.
//  * Start does the command. Most commands send the client message 0xd2,
//    led by the command's number. A few act on the server: the script's
//    events, the fire manager, the AI music, damage, the AI's world.
//  * "dlg" and "waitrand" wait in Update, and everything else is done at once.

#include "characterai_dh.h"
#include "proplist_dh.h"
#include "script_dh.h"
#include <stdio.h>
#include <string.h>

// An object whose constructor does nothing, which retail initializes
struct DHConEmpty
{
	DHConEmpty() {}
};
static DHConEmpty s_DHConEmpty;

// ----------------------------------------------------------------------- //
// What the unit calls and does not define

LTRESULT FindNamedObject(const char* szName, HOBJECT& hObject, LTBOOL bMultipleOkay);
LTBOOL IsAI(HOBJECT hObject);
LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, const char* szName, const char* szMsg);
int GetRandom(int lo, int hi);
LTFLOAT GetRandom(LTFLOAT min, LTFLOAT max);
void GetGlassPlane(HOBJECT hObj, LTVector vFrom, LTPlane* pPlane);
void DH_PlayerSetFloat(LTFLOAT fValue);
void DH_SetObjectives(const char* szObjectives);
LTBOOL DH_SetRelation(int nTeam, int nOtherTeam, char* szRelations);
void DH_SetNodeOpen(LTVector* pvPos, LTBOOL bOpen);
void DH_SetEdgeOpen(LTVector* pvPos, LTVector* pvVolume, LTBOOL bOpen);
void DH_ResetMusic();
void DH_AISetGoal(HOBJECT hObj, int nGoal);
void DH_SetAIFogLevel(LTFLOAT fValue);
void DH_GetLanguageDir(char* szDir);
// An empty function, which "log" calls with its flag
void DH_LogEnable(LTBOOL bEnable);

extern HOBJECT g_hDHPlayerObject;
extern LTVector g_vDHInvalidPos;
// "player UpdatePos"
extern LTBOOL g_bDHUpdatePlayerPos;
// "ltcon"'s line
extern char g_szDHConBuffer[];

// The script code's path records: a DHAIPath's points.
LTBOOL DH_SetNodePath(char* szObject, char* szNode, DHAIPath* pPath);
LTBOOL DH_SetHosePoints(HOBJECT hObj, DHAIPath* pPath);

// The managers the effects read: debris and impact effects
#include "dh/DebrisMgr.h"
#include "dh/FXButeMgr.h"

// The fire manager
#include "fire_dh.h"

#include "ai_music_dh.h"

// The dialogue manager and the sound filter record it writes
#include "dialogmgr_dh.h"

#include "dh/Destructible.h"

// ----------------------------------------------------------------------- //




// A property item's value as an int and as a flag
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

// NOLF's ServerUtilities.h DEG2RAD
#define DH_DEG2RAD(x)	(((x)*MATH_PI)/180.0f)

// "display"'s layout, kept from the last "text" line
struct DHConDisplay
{
	int			m_nOrigin;
	int			m_nAlign;
	char*		m_szFont;
	LTFLOAT		m_fTime;
	LTVector	m_vPos;
	uint8		m_nIdx;
	uint8		m_nTint;
};
static DHConDisplay s_Display;

// The command last made or started, which nothing reads
int g_nDHConCmd;

// ----------------------------------------------------------------------- //

// An EAX environment preset by name (EAX_ENVIRONMENT_GENERIC is 0); an
// unknown name is GENERIC.
int DH_ReverbFromName(const char* szName)
{
	if (!_stricmp("GENERIC", szName)) return 0;
	if (!_stricmp("PADDEDCELL", szName)) return 1;
	if (!_stricmp("ROOM", szName)) return 2;
	if (!_stricmp("BATHROOM", szName)) return 3;
	if (!_stricmp("LIVINGROOM", szName)) return 4;
	if (!_stricmp("STONEROOM", szName)) return 5;
	if (!_stricmp("AUDITORIUM", szName)) return 6;
	if (!_stricmp("CONCERTHALL", szName)) return 7;
	if (!_stricmp("CAVE", szName)) return 8;
	if (!_stricmp("ARENA", szName)) return 9;
	if (!_stricmp("HANGAR", szName)) return 10;
	if (!_stricmp("CARPETEDHALLWAY", szName)) return 11;
	if (!_stricmp("HALLWAY", szName)) return 12;
	if (!_stricmp("STONECORRIDOR", szName)) return 13;
	if (!_stricmp("ALLEY", szName)) return 14;
	if (!_stricmp("FOREST", szName)) return 15;
	if (!_stricmp("CITY", szName)) return 16;
	if (!_stricmp("MOUNTAINS", szName)) return 17;
	if (!_stricmp("QUARRY", szName)) return 18;
	if (!_stricmp("PLAIN", szName)) return 19;
	if (!_stricmp("PARKINGLOT", szName)) return 20;
	if (!_stricmp("SEWERPIPE", szName)) return 21;
	if (!_stricmp("UNDERWATER", szName)) return 22;
	if (!_stricmp("DRUGGED", szName)) return 23;
	if (!_stricmp("DIZZY", szName)) return 24;
	if (!_stricmp("PSYCHOTIC", szName)) return 25;
	return 0;
}

ScriptTaskCon::ScriptTaskCon(ScriptThread* pThread, char* szCmd, char* szArgs)
{
	m_nCmd = 0;

	if (!_stricmp(szCmd, "con")) m_nCmd = 1;
	else if (!_stricmp(szCmd, "display")) m_nCmd = 2;
	else if (!_stricmp(szCmd, "setthread")) m_nCmd = 0x1e;
	else if (!_stricmp(szCmd, "dlg")) m_nCmd = 5;
	else if (!_stricmp(szCmd, "mark")) m_nCmd = 3;
	else if (!_stricmp(szCmd, "markvlist")) m_nCmd = 4;
	else if (!_stricmp(szCmd, "aiworld")) m_nCmd = 6;
	else if (!_stricmp(szCmd, "gotorand")) m_nCmd = 7;
	else if (!_stricmp(szCmd, "waitrand")) m_nCmd = 8;
	else if (!_stricmp(szCmd, "setevent")) m_nCmd = 9;
	else if (!_stricmp(szCmd, "morale")) m_nCmd = 0xa;
	else if (!_stricmp(szCmd, "damage")) m_nCmd = 0xb;
	else if (!_stricmp(szCmd, "fireend")) m_nCmd = 0xc;
	else if (!_stricmp(szCmd, "fire")) m_nCmd = 0xd;
	else if (!_stricmp(szCmd, "menu")) m_nCmd = 0xf;
	else if (!_stricmp(szCmd, "cbradio")) m_nCmd = 0x10;
	else if (!_stricmp(szCmd, "startrender")) m_nCmd = 0x11;
	else if (!_stricmp(szCmd, "footprints")) m_nCmd = 0x14;
	else if (!_stricmp(szCmd, "weapon")) m_nCmd = 0x15;
	else if (!_stricmp(szCmd, "ltcon")) m_nCmd = 0xe;
	else if (!_stricmp(szCmd, "clippoly")) m_nCmd = 0x16;
	else if (!_stricmp(szCmd, "splash")) m_nCmd = 0x17;
	else if (!_stricmp(szCmd, "msgex")) m_nCmd = 0x18;
	else if (!_stricmp(szCmd, "music")) m_nCmd = 0x19;
	else if (!_stricmp(szCmd, "player")) m_nCmd = 0x1a;
	else if (!_stricmp(szCmd, "util")) m_nCmd = 0x1b;
	else if (!_stricmp(szCmd, "break")) m_nCmd = 0x1c;
	else if (!_stricmp(szCmd, "log")) m_nCmd = 0x1d;
	else if (!_stricmp(szCmd, "game")) m_nCmd = 0x1f;
	else if (!_stricmp(szCmd, "conv")) m_nCmd = 0x20;
	else if (!_stricmp(szCmd, "sfx")) m_nCmd = 0x21;
	else if (!_stricmp(szCmd, "reverb")) m_nCmd = 0x22;
	else if (!_stricmp(szCmd, "scriptobj")) m_nCmd = 0x23;
	else if (!_stricmp(szCmd, "fog")) m_nCmd = 0x24;
	else if (!_stricmp(szCmd, "filter")) m_nCmd = 0x25;
	else if (!_stricmp(szCmd, "credits")) m_nCmd = 0x26;

	g_nDHConCmd = m_nCmd;

	if (m_nCmd == 0xe)
	{
		if (szArgs)
		{
			DHPropValue vCommand("command", szCmd, 0);
			m_Props.Add(vCommand);
			DHPropValue vParams("params", szArgs, 0);
			m_Props.Add(vParams);
		}
	}
	else
	{
		strcpy(m_szName, szCmd);
		m_pThread = pThread;
		if (szArgs) m_Props.Parse(szArgs);

		DHPropItem* pItem = Props()->Find("FPARAM");
		m_fParam = pItem ? pItem->GetReal() : 0.0f;

		pItem = Props()->Find("LPARAM");
		if (pItem) m_nParam = DH_ItemInt(pItem);
		else m_nParam = 0;

		pItem = Props()->Find("SPARAM");
		if (pItem) m_szParam = (char*)pItem->GetString();
		else m_szParam = 0;
	}
}

// "dlg" waits for the dialogue, "waitrand" for its time.
LTBOOL ScriptTaskCon::Update(LTFLOAT fFrameTime)
{
	switch (m_nCmd)
	{
		case 5:
			return g_DHDialogMgr.IsDone();

		case 8:
			return g_pLTServer->GetTime() > m_fParam;
	}
	return LTTRUE;
}

LTBOOL ScriptTaskCon::IsSkippable()
{
	switch (m_nCmd)
	{
		case 0: case 1: case 2: case 3: case 4: case 5:
		case 8: case 0xf: case 0x10: case 0x12:
		case 0x1b: case 0x1c: case 0x1d:
			return LTTRUE;
	}
	return LTFALSE;
}

// Does the command. Every path answers TRUE but "gotorand" to a label the
// thread does not have.
LTBOOL ScriptTaskCon::Start()
{
	g_nDHConCmd = m_nCmd;

	switch (m_nCmd)
	{
		// "scriptobj stopcallbacks": the thread drops its watches.
		case 0x23:
		{
			if (Props()->Find("stopcallbacks")) m_pThread->ClearWatches();
			break;
		}

		// "conv": a conversation's start or end, sent to the client.
		case 0x20:
		{
			uint8 bEnd = 0;
			DHPropList* pProps = Props();
			uint8 bStart = 1;
			uint8 bCanSkip = 1;
			uint8 bLockPos = 1;
			uint8 bRadio = 1;

			DHPropItem* pItem = pProps->Find("start");
			if (pItem) bStart = DH_ItemBool(pItem);

			pItem = pProps->Find("end");
			if (pItem)
			{
				bStart = 0;
				bEnd = DH_ItemBool(pItem);
			}

			pItem = pProps->Find("radio");
			if (pItem) bRadio = DH_ItemBool(pItem);

			pItem = pProps->Find("lockpos");
			if (pItem) bLockPos = DH_ItemBool(pItem);

			pItem = pProps->Find("canskip");
			if (pItem) bCanSkip = DH_ItemBool(pItem);

			if (bStart == bEnd) break;

			int nThread = m_pThread->m_nId;
			if (bEnd == 1) m_pScript->SetSkipping(nThread, LTFALSE);

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, bEnd);
			g_pLTServer->WriteToMessageByte(hMsg, bRadio);
			g_pLTServer->WriteToMessageByte(hMsg, bLockPos);
			g_pLTServer->WriteToMessageByte(hMsg, bCanSkip);
			g_pLTServer->WriteToMessageDWord(hMsg, nThread);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			break;
		}

		// "sfx type=<effect> name=<record> ...": a client effect. Debris and
		// impacts are sent as instant special effects, the rest to the client
		// shell.
		case 0x21:
		{
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->Find("type");
			if (!pItem) break;

			const char* szType = pItem->GetString();
			uint8 nType = 6;
			nType = !_stricmp(szType, "PolyDebrisFX") ? 0 :
				!_stricmp(szType, "ScaleFX") ? 1 :
				!_stricmp(szType, "ProjectileFX") ? 2 :
				!_stricmp(szType, "PShowerFX") ? 3 :
				!_stricmp(szType, "DLightFX") ? 4 :
				!_stricmp(szType, "Debris") ? 5 : nType;
			if (nType == 6)
			{
				if (_stricmp(szType, "ImpactFX")) break;

				pItem = pProps->Find("cpos");
				LTVector vPos; vPos = pItem ? pItem->m_vVec : LTVector(0.0f, 0.0f, 0.0f);

				pItem = pProps->Find("name");
				IMPACTFX* pFX = g_pFXButeMgr->GetImpactFX((char*)pItem->GetString());
				int nId = pFX ? pFX->nId : 0;

				pItem = pProps->Find("radius");
				LTFLOAT fRadius = pItem ? pItem->GetReal() : 100.0f;

				pItem = pProps->Find("ceuler");
				LTVector vEuler = pItem ? pItem->m_vVec : LTVector(0.0f, 0.0f, 0.0f);
				LTRotation rRot;
				g_pLTServer->SetupEuler(&rRot, vEuler.x, vEuler.y, vEuler.z);

				HMESSAGEWRITE hMsg = g_pLTServer->StartInstantSpecialEffectMessage(&vPos);
				g_pLTServer->WriteToMessageByte(hMsg, 0x24);
				g_pLTServer->WriteToMessageByte(hMsg, nId);
				g_pLTServer->WriteToMessageFloat(hMsg, fRadius);
				g_pLTServer->WriteToMessageVector(hMsg, &vPos);
				g_pLTServer->WriteToMessageRotation(hMsg, &rRot);
				g_pLTServer->EndMessage2(hMsg, MESSAGE_NAGGLEFAST);
				break;
			}

			pItem = pProps->Find("name");
			if (!pItem) break;

			char* szName = (char*)pItem->GetString();
			HSTRING hName = g_pLTServer->CreateString(szName);

			if (nType == 5)
			{
				pItem = pProps->Find("cpos");
				LTVector vPos; vPos = pItem ? pItem->m_vVec : LTVector(0.0f, 0.0f, 0.0f);

				pItem = pProps->Find("ceuler");
				LTVector vEuler; vEuler = pItem ? pItem->m_vVec : LTVector(0.0f, 0.0f, 0.1f);
				LTRotation rRot;
				g_pLTServer->SetupEuler(&rRot, vEuler.x, vEuler.y, vEuler.z);

				HMESSAGEWRITE hMsg = g_pLTServer->StartInstantSpecialEffectMessage(&vPos);
				g_pLTServer->WriteToMessageByte(hMsg, 0x10);
				g_pLTServer->WriteToMessageRotation(hMsg, &rRot);
				g_pLTServer->WriteToMessageCompPosition(hMsg, &vPos);
				g_pLTServer->WriteToMessageByte(hMsg, g_pDebrisMgr->GetDebris(szName)->nId);
				g_pLTServer->EndMessage(hMsg);
				break;
			}

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, nType);
			g_pLTServer->WriteToMessageHString(hMsg, hName);

			if (nType == 0 || nType == 3 || nType == 4)
			{
				pItem = pProps->Find("cpos");
				LTVector vPos; vPos = pItem ? pItem->m_vVec : LTVector(0.0f, 0.0f, 0.0f);
				pItem = pProps->Find("cdir");
				LTVector vDir; vDir = pItem ? pItem->m_vVec : LTVector(0.0f, 1.0f, 0.1f);
				pItem = pProps->Find("normal");
				LTVector vNormal; vNormal = pItem ? pItem->m_vVec : LTVector(1.0f, 0.0f, 0.0f);

				g_pLTServer->WriteToMessageVector(hMsg, &vPos);
				g_pLTServer->WriteToMessageVector(hMsg, &vDir);
				g_pLTServer->WriteToMessageVector(hMsg, &vNormal);
			}

			if (nType == 1)
			{
				pItem = pProps->Find("cpos");
				LTVector vPos; vPos = pItem ? pItem->m_vVec : LTVector(0.0f, 0.0f, 0.0f);
				pItem = pProps->Find("cdir");
				LTVector vDir; vDir = pItem ? pItem->m_vVec : LTVector(0.0f, 1.0f, 0.01f);
				pItem = pProps->Find("ceuler");
				LTVector vEuler; vEuler = pItem ? pItem->m_vVec : LTVector(0.0f, 0.0f, 0.1f);
				pItem = pProps->Find("normal");
				LTVector vNormal; vNormal = pItem ? pItem->m_vVec : LTVector(1.0f, 0.0f, 0.0f);

				g_pLTServer->WriteToMessageVector(hMsg, &vPos);
				g_pLTServer->WriteToMessageVector(hMsg, &vDir);
				g_pLTServer->WriteToMessageVector(hMsg, &vNormal);
				g_pLTServer->WriteToMessageVector(hMsg, &vEuler);
			}

			if (nType == 2)
			{
				HOBJECT hObj = LTNULL;
				pItem = pProps->Find("object");
				char* szObj = pItem ? (char*)pItem->GetString() : LTNULL;
				if (szObj) FindNamedObject(szObj, hObj, LTTRUE);

				pItem = pProps->Find("weapon");
				int nWeapon = -1;
				if (pItem) nWeapon = DH_ItemInt(pItem);

				pItem = pProps->Find("ammo");
				int nAmmo = -1;
				if (pItem) nAmmo = DH_ItemInt(pItem);

				g_pLTServer->WriteToMessageObject(hMsg, hObj);
				g_pLTServer->WriteToMessageDWord(hMsg, nWeapon);
				g_pLTServer->WriteToMessageDWord(hMsg, nAmmo);
			}

			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			g_pLTServer->FreeString(hName);
			break;
		}

		// "game end".
		case 0x1f:
		{
			if (!Props()->Find("end")) break;

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, 0);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			break;
		}

		// "log enable=<b>": an empty function in this build.
		case 0x1d:
		{
			DHPropItem* pItem = Props()->Find("enable");
			if (!pItem) break;

			DH_LogEnable(DH_ItemBool(pItem));
			break;
		}

		// "setthread threadname=objectives threadval=<text>".
		case 0x1e:
		{
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->Find("threadname");
			if (!pItem) break;
			if (_stricmp(pItem->GetString(), "objectives")) break;

			pItem = pProps->Find("threadval");
			if (!pItem) break;

			DH_SetObjectives(pItem->GetString());
			break;
		}

		// "util ListObjects [File=] [Class=]" writes the level's object names
		// to a file; "util LoopObjects [File=] [Label=]" takes the next name
		// from one, makes it the thread's object and jumps.
		case 0x1b:
		{
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->GetItem(pProps->GetCount() - 1);
			if (!pItem) break;

			char* szUtil = pItem->m_szName;
			if (!_stricmp(szUtil, "ListObjects"))
			{
				pItem = pProps->Find("File");
				char* szFile = pItem ? (char*)pItem->GetString() : (char*)"c:\\objlist.txt";

				pItem = pProps->Find("Class");
				HCLASS hClass = pItem ? g_pLTServer->GetClass((char*)pItem->GetString()) : LTNULL;

				FILE* pFile = fopen(szFile, "w");
				if (!pFile) break;

				g_pLTServer->CreateObjectList();

				char szName[100];
				HOBJECT hObj;
				for (hObj = g_pLTServer->GetNextObject(LTNULL); hObj; hObj = g_pLTServer->GetNextObject(hObj))
				{
					g_pLTServer->GetObjectName(hObj, szName, 100);
					HCLASS hObjClass = g_pLTServer->GetObjectClass(hObj);
					if (szName[0] && (!hClass || hClass == hObjClass) &&
						_stricmp(szName, "player") && _stricmp(szName, "autorun"))
					{
						fprintf(pFile, "%s\n", szName);
					}
				}

				for (hObj = g_pLTServer->GetNextInactiveObject(LTNULL); hObj; hObj = g_pLTServer->GetNextInactiveObject(hObj))
				{
					g_pLTServer->GetObjectName(hObj, szName, 100);
					HCLASS hObjClass = g_pLTServer->GetObjectClass(hObj);
					if (szName[0] && (!hClass || hClass == hObjClass) &&
						_stricmp(szName, "player") && _stricmp(szName, "autorun"))
					{
						fprintf(pFile, "%s\n", szName);
					}
				}

				fclose(pFile);
			}
			else if (!_stricmp(szUtil, "LoopObjects"))
			{
				pItem = pProps->Find("File");
				FILE* pFile = fopen(pItem ? (char*)pItem->GetString() : "c:\\objlist.txt", "r");
				if (!pFile) break;

				char szName[100];
				for (int i = 0; i <= m_nParam; i++)
				{
					if (!fgets(szName, 100, pFile))
					{
						m_nParam = -1;
						break;
					}
				}

				if (++m_nParam)
				{
					if (szName[strlen(szName) - 1] == '\n') szName[strlen(szName) - 1] = 0;

					if (m_pThread->m_hObject) m_pScript->DH_SetObject(m_pThread->m_hObject);

					HOBJECT hObj;
					if (FindNamedObject(szName, hObj, LTTRUE) != LT_OK)
					{
						m_pThread->m_hObject = LTNULL;
						break;
					}

					m_pThread->m_hObject = hObj;
					m_pScript->DH_SetObject(m_pThread->m_hObject);

					pItem = pProps->Find("Label");
					m_pThread->Jump(m_pThread->FindLabel(pItem ? pItem->GetString() : "Loop"));
				}

				fclose(pFile);
			}
			break;
		}

		// "player ...": the player's position and the client's player
		// physics.
		case 0x1a:
		{
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->Find("UpdatePos");
			if (pItem) g_bDHUpdatePlayerPos = DH_ItemBool(pItem);

			pItem = pProps->Find("FakePos");
			if (pItem)
			{
				g_vDHInvalidPos = pItem->m_vVec;
				g_pLTServer->SetObjectPos(g_hDHPlayerObject, &g_vDHInvalidPos);
				if (g_pDHAINodeMgr->IsActive())
				{
					LTVector vZero(0.0f, 0.0f, 0.0f);
					g_pDHAIMgr->m_aSources[0].Set2(&g_vDHInvalidPos, &vZero);
				}
			}

			pItem = pProps->Find("Teleport");
			if (pItem)
			{
				LTVector vPos; vPos = pItem->m_vVec;

				pItem = Props()->Find("yaw");
				if (!pItem) break;
				LTFLOAT fYaw = DH_DEG2RAD(pItem->GetReal());

				pItem = Props()->Find("pitch");
				if (!pItem) break;
				LTFLOAT fPitch = pItem->GetReal();

				HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
				if (!hMsg) break;

				g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
				g_pLTServer->WriteToMessageByte(hMsg, 0);
				g_pLTServer->WriteToMessageVector(hMsg, &vPos);
				g_pLTServer->WriteToMessageFloat(hMsg, fYaw);
				g_pLTServer->WriteToMessageFloat(hMsg, DH_DEG2RAD(fPitch));
				g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
				break;
			}

			pItem = pProps->Find("ForceMove");
			if (pItem)
			{
				HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
				if (!hMsg) break;

				g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
				g_pLTServer->WriteToMessageByte(hMsg, 1);
				g_pLTServer->WriteToMessageByte(hMsg, DH_ItemBool(pItem));
				g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
				break;
			}

			pItem = pProps->Find("PendulumPhysics");
			if (pItem)
			{
				LTBOOL bOn = DH_ItemBool(pItem);

				pItem = pProps->Find("len");
				LTFLOAT fLen = pItem ? pItem->GetReal() : 0.0f;

				pItem = pProps->Find("hindge");
				LTVector vHinge; vHinge = pItem ? pItem->m_vVec : LTVector(0.0f, 0.0f, 0.0f);

				pItem = Props()->Find("movescale");
				LTFLOAT fMoveScale = pItem ? pItem->GetReal() : 1.0f;

				HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
				if (!hMsg) break;

				g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
				g_pLTServer->WriteToMessageByte(hMsg, 2);
				g_pLTServer->WriteToMessageByte(hMsg, bOn);
				g_pLTServer->WriteToMessageFloat(hMsg, fLen);
				g_pLTServer->WriteToMessageVector(hMsg, &vHinge);
				g_pLTServer->WriteToMessageFloat(hMsg, fMoveScale);
				g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
				break;
			}

			pItem = pProps->Find("LockPitch");
			if (pItem)
			{
				LTBOOL bLock = DH_ItemBool(pItem);

				pItem = Props()->Find("pitch");
				LTFLOAT fPitch = pItem ? pItem->GetReal() : 0.0f;

				HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
				if (!hMsg) break;

				g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
				g_pLTServer->WriteToMessageByte(hMsg, 3);
				g_pLTServer->WriteToMessageByte(hMsg, bLock);
				g_pLTServer->WriteToMessageFloat(hMsg, fPitch);
				g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
				break;
			}

			pItem = pProps->Find("FirehoseEdge");
			if (pItem)
			{
				HOBJECT hHose;
				FindNamedObject(pItem->GetString(), hHose, LTFALSE);
				if (!hHose) break;

				DH_SetHosePoints(hHose, m_pThread->GetPath());
				break;
			}

			pItem = pProps->Find("AIFogLevel");
			if (!pItem) break;

			DH_SetAIFogLevel(pItem->GetReal());
			break;
		}

		// "music [Intensity=] [ai=] [setlevelbase=] [transitiontype=]".
		case 0x19:
		{
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->Find("Intensity");
			if (pItem) g_DHAIMusic.SetTrack(DH_ItemInt(pItem));

			pItem = pProps->Find("ai");
			if (pItem) g_DHAIMusic.SetEnabled(DH_ItemInt(pItem));

			pItem = pProps->Find("setlevelbase");
			if (pItem) g_DHAIMusic.SetBase(DH_ItemInt(pItem));

			pItem = pProps->Find("transitiontype");
			if (!pItem) break;

			const char* szTrans = pItem->GetString();
			int nTrans = 0;
			if (!_stricmp("invalid", szTrans)) nTrans = 0;
			else if (!_stricmp("default", szTrans)) nTrans = 1;
			else if (!_stricmp("immediately", szTrans)) nTrans = 2;
			else if (!_stricmp("Beat", szTrans)) nTrans = 3;
			else if (!_stricmp("Measure", szTrans)) nTrans = 4;
			else if (!_stricmp("Grid", szTrans)) nTrans = 5;
			else if (!_stricmp("Segment", szTrans)) nTrans = 6;

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, nTrans);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			break;
		}

		// "msgex From= To= Msg=": a trigger message from one named object.
		case 0x18:
		{
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->Find("From");
			if (!pItem) break;
			const char* szFrom = pItem->GetString();

			pItem = pProps->Find("To");
			if (!pItem) break;
			const char* szTo = pItem->GetString();

			pItem = pProps->Find("Msg");
			if (!pItem) break;
			const char* szMsg = pItem->GetString();

			HOBJECT hFrom = LTNULL;
			HOBJECT hTo = LTNULL;
			FindNamedObject(szFrom, hFrom, LTFALSE);
			FindNamedObject(szTo, hTo, LTFALSE);
			if (!hFrom || !hTo) break;

			SendTriggerMsgToObjects((LPBASECLASS)g_pLTServer->HandleToObject(hFrom), szTo, szMsg);
			break;
		}

		// "splash [End] [file=]".
		case 0x17:
		{
			DHPropList* pProps = Props();
			int nMode = 0;
			char* szFile = LTNULL;
			if (pProps->Find("End")) nMode = 1;

			DHPropItem* pItem = pProps->Find("file");
			if (pItem)
			{
				szFile = (char*)pItem->GetString();
				nMode = 2;
			}

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, nMode);
			HSTRING hFile = g_pLTServer->CreateString(szFile);
			g_pLTServer->WriteToMessageHString(hMsg, hFile);
			g_pLTServer->FreeString(hFile);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			break;
		}

		// "clippoly Object= Node=": the thread's path as a node path.
		case 0x16:
		{
			DHAIPath* pPath = m_pThread->GetPath();
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->Find("Object");
			if (!pItem) break;
			char* szObject = (char*)pItem->GetString();

			pItem = pProps->Find("Node");
			if (!pItem) break;

			DH_SetNodePath(szObject, (char*)pItem->GetString(), (DHAIPath*)pPath);
			break;
		}

		// "cbradio" and "footprints [End] [Start]".
		case 0x10:
		case 0x14:
		{
			DHPropList* pProps = Props();
			int nMode = 0;
			if (pProps->Find("End")) nMode = 1;
			if (pProps->Find("Start")) nMode = 2;

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, nMode);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			break;
		}

		// "weapon <name> [ammo=]": gives the player a weapon.
		case 0x15:
		{
			DHPropList* pProps = Props();
			int nAmmo = 0;
			int nWeapon = 0;
			DHPropItem* pItem = pProps->Find("ammo");
			if (pItem) nAmmo = DH_ItemInt(pItem);

			if (pProps->Find("92F")) nWeapon = 1;
			if (pProps->Find("MP5")) nWeapon = 2;
			if (pProps->Find("M16")) nWeapon = 3;
			if (pProps->Find("AUG")) nWeapon = 4;
			if (pProps->Find("M60")) nWeapon = 5;
			if (pProps->Find("FLASHBANG")) nWeapon = 6;
			if (pProps->Find("CLIPPERS")) nWeapon = 7;
			if (pProps->Find("AXE")) nWeapon = 8;
			if (pProps->Find("FIRE EXTINGUISHER")) nWeapon = 9;
			if (pProps->Find("ZIPPO")) nWeapon = 0xa;
			if (pProps->Find("BADGE")) nWeapon = 0xb;
			if (pProps->Find("RADIO")) nWeapon = 0xc;

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, nWeapon);
			g_pLTServer->WriteToMessageDWord(hMsg, nAmmo);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			break;
		}

		// "startrender": the AI music starts over.
		case 0x11:
		{
			DH_ResetMusic();
			break;
		}

		// "menu new ...", "menu end", and "menu text|bool= onclick= [onfalse=]".
		case 0xf:
		{
			DHPropList* pProps = Props();
			if (!pProps->Find("new"))
			{
				if (pProps->Find("end"))
				{
					HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
					if (!hMsg) break;

					g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
					g_pLTServer->WriteToMessageByte(hMsg, 2);
					g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
					break;
				}

				uint8 bBool = 0;
				char* szFalse = LTNULL;
				DHPropItem* pItem = pProps->Find("text");
				if (!pItem)
				{
					pItem = pProps->Find("bool");
					if (!pItem) break;
					bBool = 1;
				}
				char* szText = (char*)pItem->GetString();

				pItem = pProps->Find("onclick");
				if (!pItem) break;
				char* szClick = (char*)pItem->GetString();

				if (bBool == 1)
				{
					pItem = pProps->Find("onfalse");
					if (!pItem) break;
					szFalse = (char*)pItem->GetString();
				}

				HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
				if (!hMsg) break;

				g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
				g_pLTServer->WriteToMessageByte(hMsg, 0);
				g_pLTServer->WriteToMessageByte(hMsg, bBool);
				HSTRING hText = g_pLTServer->CreateString(szText);
				g_pLTServer->WriteToMessageHString(hMsg, hText);
				HSTRING hClick = g_pLTServer->CreateString(szClick);
				g_pLTServer->WriteToMessageHString(hMsg, hClick);
				HSTRING hFalse = LTNULL;
				if (bBool == 1)
				{
					hFalse = g_pLTServer->CreateString(szFalse);
					g_pLTServer->WriteToMessageHString(hMsg, hFalse);
				}
				g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
				g_pLTServer->FreeString(hText);
				g_pLTServer->FreeString(hClick);
				if (hFalse) g_pLTServer->FreeString(hFalse);
				break;
			}

			LTVector vLoc(0.0f, 5.0f, 0.0f);
			LTVector vTitleLoc(0.0f, 0.0f, 0.0f);
			char* szTitle = LTNULL;
			uint8 nFont = 1;
			uint8 nCtrlFont = 0;
			int nLineHeight = 0x14;
			int nWidth = 0x19a;
			uint8 bEscape = 0;
			uint8 bBack = 0;
			uint8 bPause = 0;
			uint8 bUp = 1;

			DHPropItem* pItem = pProps->Find("loc");
			if (pItem) vLoc = pItem->m_vVec;

			pItem = pProps->Find("titleloc");
			if (pItem) vTitleLoc = pItem->m_vVec;

			pItem = pProps->Find("title");
			if (pItem) szTitle = (char*)pItem->GetString();

			pItem = pProps->Find("font");
			if (pItem) nFont = DH_ItemInt(pItem);

			pItem = pProps->Find("ctrlfont");
			if (pItem) nCtrlFont = DH_ItemInt(pItem);

			pItem = pProps->Find("lineheight");
			if (pItem) nLineHeight = DH_ItemInt(pItem);

			pItem = pProps->Find("menuwidth");
			if (pItem) nWidth = DH_ItemInt(pItem);

			pItem = pProps->Find("escape");
			if (pItem) bEscape = DH_ItemInt(pItem);

			pItem = pProps->Find("back");
			if (pItem) bBack = DH_ItemInt(pItem);

			pItem = pProps->Find("pauseserver");
			if (pItem) bPause = DH_ItemInt(pItem);

			pItem = pProps->Find("up");
			if (pItem) bUp = DH_ItemInt(pItem);

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, 1);
			HSTRING hTitle = g_pLTServer->CreateString(szTitle);
			g_pLTServer->WriteToMessageHString(hMsg, hTitle);
			g_pLTServer->WriteToMessageVector(hMsg, &vLoc);
			g_pLTServer->WriteToMessageVector(hMsg, &vTitleLoc);
			g_pLTServer->WriteToMessageByte(hMsg, nFont);
			g_pLTServer->WriteToMessageByte(hMsg, nCtrlFont);
			g_pLTServer->WriteToMessageDWord(hMsg, nLineHeight);
			g_pLTServer->WriteToMessageDWord(hMsg, nWidth);
			g_pLTServer->WriteToMessageByte(hMsg, bEscape);
			g_pLTServer->WriteToMessageByte(hMsg, bBack);
			g_pLTServer->WriteToMessageByte(hMsg, bPause);
			g_pLTServer->WriteToMessageByte(hMsg, bUp);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			g_pLTServer->FreeString(hTitle);
			break;
		}

		// "ltcon": the constructor's command and params, run on the client's
		// console.
		case 0xe:
		{
			DHPropList* pProps = Props();
			DHPropItem* pCommand = pProps->Find("command");
			if (!pCommand) break;
			DHPropItem* pParams = pProps->Find("params");
			if (!pParams) break;

			if (strcmp("ltcon", pCommand->GetString()))
			{
				sprintf(g_szDHConBuffer, "%s%s", pCommand->GetString(), pParams->GetString());
			}
			else
			{
				strcpy(g_szDHConBuffer, pParams->GetString());
			}

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			HSTRING hCon = g_pLTServer->CreateString(g_szDHConBuffer);
			g_pLTServer->WriteToMessageHString(hMsg, hCon);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			g_pLTServer->FreeString(hCon);
			break;
		}

		// "fire SetMax=": how many fires may burn.
		case 0xd:
		{
			DHPropItem* pItem = Props()->Find("SetMax");
			if (!pItem) break;

			g_FireMgr.m_n20 = DH_ItemInt(pItem);
			break;
		}

		// "fireend": every fire goes out.
		case 0xc:
		{
			g_FireMgr.RemoveAll();
			break;
		}

		// "damage [amount=] from= [hitbox=]": damages the thread's object.
		case 0xb:
		{
			DamageStruct damage;
			damage.fDamage = 100.0f;
			if (!m_pThread->m_hObject) break;

			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->Find("amount");
			if (pItem) damage.fDamage = pItem->GetReal();

			pItem = pProps->Find("from");
			if (!pItem) break;

			LTVector vFrom; vFrom = pItem->m_vVec;
			GetGlassPlane(m_pThread->m_hObject, vFrom, (LTPlane*)&damage.vDir2);

			if (IsAI(m_pThread->m_hObject))
			{
				int nHitBox = 0;
				pItem = Props()->Find("hitbox");
				if (pItem) nHitBox = DH_ItemInt(pItem);

				DH_AISetGoal(m_pThread->m_hObject, nHitBox);
			}

			damage.hDamager = LTNULL;
			damage.DoDamage((LPBASECLASS)m_pScript, m_pThread->m_hObject, LTNULL);
			break;
		}

		// "setevent <event>=<b>": the script's event flag.
		case 9:
		{
			DHPropItem* pItem = Props()->GetItem(0);
			int* pEvent = m_pScript->FindEvent(pItem->m_szName, LTTRUE);
			if (!pEvent) break;

			*pEvent = DH_ItemBool(pItem);
			break;
		}

		// "morale [add=] [sub=]".
		case 0xa:
		{
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->Find("add");
			if (pItem) DH_PlayerSetFloat(pItem->GetReal());

			pItem = pProps->Find("sub");
			if (!pItem) break;

			DH_PlayerSetFloat(-pItem->GetReal());
			break;
		}

		// "waitrand min= max=": Update waits until the time picked here.
		case 8:
		{
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->Find("min");
			LTFLOAT fMin = pItem ? pItem->GetReal() : 0.0f;

			pItem = pProps->Find("max");
			LTFLOAT fWait = GetRandom(fMin, pItem ? pItem->GetReal() : 1.0f);
			m_fParam = g_pLTServer->GetTime() + fWait;
			break;
		}

		// "con SPARAM=<text>": printed on the server's console.
		case 1:
		{
			char* szText = m_szParam;
			if (!szText) break;

			g_pLTServer->CPrint(szText);
			break;
		}

		// "display text=... <language>=<text>": a line of text on the client.
		// A line in another language than the game's takes the layout of the
		// last "text" line (kept in s_Display).
		case 2:
		{
			LTVector vPos(0.0f, 0.0f, 0.0f);
			int nOrigin = 0;
			int nAlign = 0;
			uint8 nTint = 0;
			char* szFont = "font1";
			LTFLOAT fTime = 5.0f;
			int nIdx = 5;
			char szLang[100];
			DH_GetLanguageDir(szLang);

			DHPropList* pProps = Props();
			bool bText = pProps->Find("text") != LTNULL;
			bool bEnglish = strcmp(szLang, "text") == 0;

			if (bText)
			{
				DHPropItem* pItem = pProps->Find("tint");
				if (pItem) nTint = DH_ItemInt(pItem);

				pItem = pProps->Find("idx");
				if (pItem) nIdx = DH_ItemInt(pItem);

				pItem = pProps->Find("origin");
				if (pItem) nOrigin = DH_ItemInt(pItem);

				pItem = pProps->Find("align");
				if (pItem) nAlign = DH_ItemInt(pItem);

				pItem = pProps->Find("font");
				if (pItem) szFont = (char*)pItem->GetString();

				pItem = pProps->Find("time");
				if (pItem) fTime = pItem->GetReal();

				pItem = pProps->Find("pos");
				if (pItem) vPos = pItem->m_vVec;

				if (!bEnglish)
				{
					s_Display.m_nTint = nTint;
					s_Display.m_nIdx = nIdx;
					s_Display.m_nOrigin = nOrigin;
					s_Display.m_nAlign = nAlign;
					s_Display.m_szFont = szFont;
					s_Display.m_fTime = fTime;
					s_Display.m_vPos = vPos;
				}
			}

			DHPropItem* pItem = pProps->Find(szLang);
			if (!pItem) break;
			char* szText = (char*)pItem->GetString();

			if (!bEnglish)
			{
				nTint = s_Display.m_nTint;
				nIdx = s_Display.m_nIdx;
				nOrigin = s_Display.m_nOrigin;
				nAlign = s_Display.m_nAlign;
				szFont = s_Display.m_szFont;
				fTime = s_Display.m_fTime;
				vPos = s_Display.m_vPos;
			}

			if (!szText) break;

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, nIdx);
			// Freed here and for the font, because this runs every tick while the objectives are shown
			HSTRING hText = g_pLTServer->CreateString(szText);
			g_pLTServer->WriteToMessageHString(hMsg, hText);
			g_pLTServer->FreeString(hText);
			g_pLTServer->WriteToMessageByte(hMsg, nOrigin);
			g_pLTServer->WriteToMessageByte(hMsg, nAlign);
			g_pLTServer->WriteToMessageVector(hMsg, &vPos);
			HSTRING hFont = g_pLTServer->CreateString(szFont);
			g_pLTServer->WriteToMessageHString(hMsg, hFont);
			g_pLTServer->FreeString(hFont);
			g_pLTServer->WriteToMessageFloat(hMsg, fTime);
			g_pLTServer->WriteToMessageByte(hMsg, nTint);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			break;
		}

		// "credits [active=] [gotomenu=]".
		case 0x26:
		{
			DHPropList* pProps = Props();
			LTBOOL bActive = LTTRUE;
			LTBOOL bGotoMenu = LTFALSE;

			DHPropItem* pItem = pProps->Find("active");
			if (pItem) bActive = DH_ItemBool(pItem);

			pItem = pProps->Find("gotomenu");
			if (pItem) bGotoMenu = DH_ItemBool(pItem);

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, bActive);
			g_pLTServer->WriteToMessageByte(hMsg, bGotoMenu);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			break;
		}

		// "dlg ...": the thread's object speaks; Update waits for the
		// dialogue manager.
		case 5:
		{
			g_DHDialogMgr.Start(m_pThread->m_hObject, Props());
			break;
		}

		// "mark [POS=]": an editor marker (a CSimpleModel) at a point.
		case 3:
		{
			DHPropListBuilder props("ModelFile=\"script\\xyz.ltb\" SkinFile \"script\\xyz.dtx\"");
			ObjectCreateStruct ocs;
			ocs.Clear();

			DHPropItem* pItem = Props()->Find("POS");
			ocs.m_Pos.Init();
			if (pItem) ocs.m_Pos = pItem->m_vVec;

			ocs.m_UserData = (uint32)(uintptr_t)&props;
			ocs.m_Flags = FLAG_VISIBLE;
			LPBASECLASS pMarker = g_pLTServer->CreateObject(g_pLTServer->GetClass("CSimpleModel"), &ocs);
			m_pThread->m_pScript->DH_AddMarker(pMarker->m_hObject);
			return LTTRUE;
		}

		// "markvlist": a marker at every point of the thread's path.
		case 4:
		{
			DHAIPath* pPath = m_pThread->GetPath();
			if (!pPath) break;
			if (!pPath->m_nCount) break;

			DHPropListBuilder props("ModelFile=\"script\\xyz.ltb\" SkinFile \"script\\xyz.dtx\"");
			ObjectCreateStruct ocs;
			ocs.Clear();

			ocs.m_UserData = (uint32)(uintptr_t)&props;
			ocs.m_Flags = FLAG_VISIBLE;
			HCLASS hClass = g_pLTServer->GetClass("CSimpleModel");

			int i = 0;
			do
			{
				DHAIPathPoint* pPoint = &pPath->m_aPoints[i];
				ocs.m_Pos = pPoint->m_vPos;
				LPBASECLASS pMarker = g_pLTServer->CreateObject(hClass, &ocs);
				m_pThread->m_pScript->DH_AddMarker(pMarker->m_hObject);
				i = pPoint->m_nNext;
			}
			while (i != -1);
			break;
		}

		// "aiworld rel=<relations> team1= team2=", or "aiworld enable= [ports=]
		// [regions=] [occluders=]": opens or closes the nodes, or the volume
		// edges, at the points of the thread's path.
		case 6:
		{
			DHAIPath* pPath = m_pThread->GetPath();
			LTBOOL bOpen = -1;
			LTBOOL bNodes = LTFALSE;
			LTVector vVolume(0.0f, 0.0f, 0.0f);
			LTBOOL bEdges = LTFALSE;

			DHPropList* pProps = Props();
			DHPropItem* pRel = pProps->Find("rel");
			if (pRel)
			{
				DHPropItem* pItem = pProps->Find("team1");
				if (!pItem) break;
				int nTeam1 = DH_ItemInt(pItem);

				pItem = pProps->Find("team2");
				if (!pItem) break;
				int nTeam2 = DH_ItemInt(pItem);

				DH_SetRelation(nTeam1, nTeam2, (char*)pRel->GetString());
				break;
			}

			DHPropItem* pItem = pProps->Find("enable");
			if (pItem) bOpen = DH_ItemBool(pItem);

			pItem = pProps->Find("ports");
			if (pItem) bNodes = DH_ItemBool(pItem);

			pItem = pProps->Find("regions");
			if (pItem) bNodes = DH_ItemBool(pItem);

			pItem = pProps->Find("occluders");
			if (pItem) bEdges = DH_ItemBool(pItem);

			int i = 0;
			if (bEdges)
			{
				vVolume = pPath->m_aPoints[0].m_vPos;
				i = pPath->m_aPoints[0].m_nNext;
			}

			while (i != -1)
			{
				DHAIPathPoint* pPoint = &pPath->m_aPoints[i];
				LTVector* pvPos = &pPoint->m_vPos;
				if (bNodes) DH_SetNodeOpen(pvPos, bOpen);
				if (bEdges) DH_SetEdgeOpen(pvPos, &vVolume, bOpen);
				i = pPoint->m_nNext;
			}
			break;
		}

		// "gotorand <label>, <label>, ...": jumps to one at random.
		case 7:
		{
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->GetItem(GetRandom(0, pProps->GetCount() - 1));
			if (!pItem) break;

			int nLabel = m_pThread->FindLabel(pItem->GetString());
			if (nLabel == -1) return LTFALSE;

			m_pThread->Jump(nLabel);
			break;
		}

		// "reverb Active=", or "reverb [Type=water|normal] [Volume=]
		// [Acoustics=<preset>] [ReflectTime=] [DecayTime=] [Damping=]".
		case 0x22:
		{
			LTFLOAT fVolume = 255.0f;
			LTFLOAT fReflectTime = 255.0f;
			LTFLOAT fDecayTime = 255.0f;
			LTFLOAT fDamping = 255.0f;
			int nType = 0;
			DHPropList* pProps = Props();
			int nAcoustics = 0xff;

			DHPropItem* pItem = pProps->Find("Active");
			if (pItem)
			{
				HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
				if (!hMsg) break;

				g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
				g_pLTServer->WriteToMessageByte(hMsg, 0);
				g_pLTServer->WriteToMessageByte(hMsg, DH_ItemBool(pItem));
				g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
				break;
			}

			pItem = pProps->Find("Type");
			if (pItem)
			{
				if (!_stricmp(pItem->GetString(), "water")) nType = 2;
				else if (!_stricmp(pItem->GetString(), "normal")) nType = 1;
				else break;
			}

			pItem = pProps->Find("Volume");
			if (pItem) fVolume = pItem->GetReal();

			pItem = pProps->Find("Acoustics");
			if (pItem) nAcoustics = DH_ReverbFromName(pItem->GetString());

			pItem = pProps->Find("ReflectTime");
			if (pItem) fReflectTime = pItem->GetReal();

			pItem = pProps->Find("DecayTime");
			if (pItem) fDecayTime = pItem->GetReal();

			pItem = pProps->Find("Damping");
			if (pItem) fDamping = pItem->GetReal();

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, nType);
			g_pLTServer->WriteToMessageFloat(hMsg, fVolume);
			g_pLTServer->WriteToMessageByte(hMsg, nAcoustics);
			g_pLTServer->WriteToMessageFloat(hMsg, fReflectTime);
			g_pLTServer->WriteToMessageFloat(hMsg, fDecayTime);
			g_pLTServer->WriteToMessageFloat(hMsg, fDamping);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			break;
		}

		// "filter [Type=water|normal] Name= Active= <param>=<value> ...": a
		// sound filter for the client. Every pass of the parameter loop reads
		// the same two items, the list's last pair, as retail does.
		case 0x25:
		{
			int nType;
			DHPropList* pProps = Props();
			DHPropItem* pItem = pProps->Find("Type");
			if (pItem)
			{
				if (!_stricmp(pItem->GetString(), "water")) nType = 2;
				else if (!_stricmp(pItem->GetString(), "normal")) nType = 1;
				else break;
			}

			pItem = pProps->Find("Name");
			if (!pItem) break;

			DHSoundFilter filter;
			strcpy(filter.m_szName, pItem->GetString());

			pItem = pProps->Find("Active");
			if (!pItem) break;
			filter.m_bActive = DH_ItemBool(pItem);

			filter.m_nParams = (pProps->GetCount() - 3) / 2;
			for (int i = 0; i < filter.m_nParams; i++)
			{
				pItem = Props()->GetItem(filter.m_nParams * 2 - 1);
				if (pItem) strcpy(filter.m_aszParams[i], pItem->GetString());

				pItem = Props()->GetItem(filter.m_nParams * 2 - 2);
				if (pItem) filter.m_afValues[i] = pItem->GetReal();
			}

			HMESSAGEWRITE hMsg = g_pLTServer->StartMessage(LTNULL, 0xd2);
			if (!hMsg) break;

			g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_nCmd);
			g_pLTServer->WriteToMessageByte(hMsg, nType);
			filter.Write(hMsg);
			g_pLTServer->EndMessage2(hMsg, MESSAGE_GUARANTEED);
			break;
		}
	}

	return LTTRUE;
}
