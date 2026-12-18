// Die Hard's game server shell: its creation, the client's messages, saving and loading, and the game's statistics

#include "dh/dhbute.h"
#include "dh/ServerSoundMgr.h"
#include "dh/AttachButeMgr.h"
#include "dh/SoundFilterMgr.h"
#include "dh/CVarTrack_dh.h"
#include "iservershell.h"
#include "character_dh.h"
#include "proplist_dh.h"
#include <map>
#include <string>
#include "DieHardLT2Knobs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// ----------------------------------------------------------------------- //
// What the unit calls and does not define

class CWeaponMgr;
class CSurfaceMgr;
class CFXButeMgr;
class CDebrisMgr;
class CPropTypeMgr;
class DHPosVelTarget;
class DHWeaponList;

extern CWeaponMgr*		g_pWeaponMgr;
extern CFXButeMgr*		g_pFXButeMgr;
extern CSurfaceMgr*		g_pSurfaceMgr;
extern CPropTypeMgr*	g_pPropTypeMgr;
extern CDebrisMgr*		g_pDebrisMgr;
// The client's character bute manager and its player record, which the client hands over in its game info
#include "CharacterButes_dh.h"
CCharacterButeSettings* g_pCharacterSettings = LTNULL;
class CPlayerButes; extern CPlayerButes* g_pPlayerButes;

extern ILTMath*			g_pMathLT;
extern ILTModel*		g_pModelLT;
extern ILTTransform*	g_pTransLT;
extern ILTPhysics*		g_pPhysicsLT;
#define g_pDHPosVelTarget (*(DHPosVelTarget**)&g_pPhysicsLT)
// The physics interface, written once by CreateServerShell
extern ILTServer*		g_pDHServerDE;

// A second copy of the interfaces
extern ILTMath*			g_pDHServerMathLT;
extern ILTModel*		g_pDHServerModelLT;
extern ILTTransform*	g_pDHServerTransLT;
extern ILTPhysics*		g_pDHServerPhysicsLT;
extern ILTCommon*		g_pDHServerCommonLT;
extern uint32			g_dwDHLoadRequested;
extern uint32			g_dwDHLoadingGame;	// Nonzero while a game loads

void DH_ServerInit(ILTServer* pServer);
bool DH_LoadFXFile(const char* szDir, const char* szFile, bool bMulti);
void DH_ServerTerm();
void DH_PlayerSetFloat(LTFLOAT fValue);


#include "gameinfo_dh.h"

// The weapon header brings missiondata_dh.h
#include "dh/Attachments.h"
#define DH_W_ID(p)				(p)->GetId()
#define DH_W_CLEARHAVE(p)		(p)->Drop()
#define DH_W_CLEARCLIP(p)		(p)->DHPort_SetAmmoInClip(0)
#define DH_WS_SETCUR(p, n)		(p)->DHPort_SetCurWeaponId(n)

#include "playerobj_dh.h"

// The player and its object
extern CPlayerObj* g_pDHPlayerObj;
extern HOBJECT g_hDHPlayerObject;


// The script object, the "autorun" CScript that DH_StartScripts creates, and the script manager
#include "script_dh.h"

void DH_ScriptNotify(LTVector* pvPos);
void DH_ScriptReset();

// The AI marker tool: message 0xcd goes to the object, and the shell updates it every frame
#include "aimarkers_dh.h"

#include "dh/ServerMark_dh.h"

LTRESULT FindNamedObject(const char* szName, HOBJECT & hObj, LTBOOL bMultipleOkay);
void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, HSTRING hMsg);
void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, LTBOOL bDisplayMsg, const char* pStr);
void PostScriptEvent(const char* szEvent);
bool ObjListFilterFn(HOBJECT hTest, void *pUserData);

// The door portals' open counts, cleared for a new level
typedef std::map<std::string, int> DoorPortalMap;
extern DoorPortalMap g_DoorPortalMap;

// The AI's animation rate, which the "aitime" tweak sets, and the current objectives
LTFLOAT		g_fDHAITime = 1.0f;
char		g_szDHObjectives[256] = "Objectives";
extern LTFLOAT	g_fCutCornerFactor;
extern HOBJECT	g_hDHLookAtObject;
extern uint8	g_bDHBlockLoadGame;
extern uint32	g_dwDHMusicReset;


#include "characterai_dh.h"
#include <new>
#include <stddef.h>
#include "fire_dh.h"

#include "ai_music_dh.h"

#include "missiondata_dh.h"

#include "gamestartpoint_dh.h"

#include "gameservershell_dh.h"

const LTFLOAT g_fDHHitBonus = 0.01f;
const LTFLOAT g_fDHLevelBonus = 0.02f;
const LTFLOAT g_fDHAccuracyBonus = 1.0f;

// ----------------------------------------------------------------------- //


CGameServerShell* g_pGameServerShell;


// ----------------------------------------------------------------------- //
// The server's bute managers

class DHServerMgrs
{
public:
	DHServerMgrs();
	~DHServerMgrs();

	void Init(DHGameInfo* pInfo);
	void Term();

	CServerSoundMgr		m_SoundMgr;
	CAttachButeMgr		m_AttachMgr;
	CSoundFilterMgr		m_FilterMgr;
	uint8				m_bInit;
};

DHServerMgrs g_DHServerMgrs;

// servershell.cpp defines it when the two units compile as one
#ifndef DH_SHELLUNIT
extern CVarTrack g_ShowDimsTrack;
#endif

void SetObjectFlagsChecked(HOBJECT hObj, uint32 dwFlags)
{
	g_pLTServer->GetObjectFlags(hObj);
	g_pLTServer->SetObjectFlags(hObj, dwFlags);
}

DHServerMgrs::DHServerMgrs()
{
	m_bInit = LTFALSE;
}

DHServerMgrs::~DHServerMgrs()
{
	Term();
}

void DHServerMgrs::Term()
{
	m_bInit = LTFALSE;
	m_SoundMgr.Term();
	m_AttachMgr.Term();
	m_FilterMgr.Term();
}

IServerShell* CreateServerShell(ILTServer *pServerDE)
{
	CGameServerShell* pShell = LTNULL;

	g_dwDHLoadRequested = 0;
	LT2Compat_SetServer(pServerDE);	// DIEHARD: g_pLTServer is LT2Compat's macro
	g_pDHServerDE = pServerDE;
	g_pMathLT = g_pDHServerMathLT = pServerDE->GetMathLT();
	g_pModelLT = g_pDHServerModelLT = pServerDE->GetModelLT();
	g_pTransLT = g_pDHServerTransLT = pServerDE->GetTransformLT();
	g_pDHServerPhysicsLT = pServerDE->Physics();
	g_pDHPosVelTarget = (DHPosVelTarget*)g_pDHServerPhysicsLT;

	try
	{
		g_pDHServerCommonLT = pServerDE->Common();
		DH_ServerInit(pServerDE);
		DH_LoadFXFile("sfx", "ClientFX.fxf", 0);
		g_ShowDimsTrack.Init(g_pLTServer, "ShowDims", LTNULL, 1.0f);

		pShell = new CGameServerShell;
		if (!pShell->m_bInitOk) return LTNULL;

		g_pGameServerShell = pShell;
	}
	catch (...)
	{
	}

	return pShell;
}

void DeleteServerShell(IServerShell *pInputShell)
{
	DH_ServerTerm();
	delete pInputShell;
}

CGameServerShell::CGameServerShell()
{
	m_hClient = LTNULL;
	m_nGameMode = 1;
	m_dw70 = 0;

	m_pMgr20 = new DHAINodeMgr;
	g_pDHAIMgr = new DHAIMgr;
	if (!m_pMgr20 || !g_pDHAIMgr)
	{
		m_bInitOk = LTFALSE;
	}
	m_bInitOk = LTTRUE;

	m_nDifficulty = 0;
	m_bE8 = LTFALSE;
	m_vSavedPos.Init(0.0f, 0.0f, 0.0f);
	m_rSavedRot.Init();

	// The LT2 server defaults, then Die Hard's knobs
	LT2Compat_ApplyLT2ServerDefaults(g_pLTServer);
	LT2Compat_ApplyLT2ServerKnobs(g_pLTServer, DIEHARD_LT2_KNOBS);
}

CGameServerShell::~CGameServerShell()
{
	if (m_pMgr20)
	{
		delete m_pMgr20;
	}

	if (g_pDHAIMgr)
	{
		delete g_pDHAIMgr;
	}
}

// Loads the world's AI file (worlds\<world>.aiw) and, with bAutorun, creates
// the "autorun" CScript for script\autorun\<world>_<start>.txt or
// script\autorun\<world>.txt, whichever exists.
void CGameServerShell::DH_StartScripts(char* szWorld, int bAutorun, char* szStart)
{
	char szFile[_MAX_PATH];
	sprintf(szFile, "worlds\\%s.aiw", szWorld);

	if (g_dwDHLoadingGame && g_pDHAINodeMgr->IsNamed(szFile))
	{
		g_pDHAINodeMgr->SetLoaded();
		return;
	}

	ILTStream* pStream;
	g_pLTServer->OpenFile(szFile, &pStream);
	if (!pStream)
	{
		g_pDHAINodeMgr->Term();
		g_pDHAIMgr->Clear();
	}
	else
	{
		g_pDHAINodeMgr->DH_Load(pStream, szFile);
		pStream->Release();
		pStream = LTNULL;
	}

	if (!bAutorun || g_dwDHLoadingGame) return;

	LTBOOL bFound = LTFALSE;
	if (szStart)
	{
		sprintf(szFile, "script\\autorun\\%s_%s.txt", szWorld, szStart);
		ILTStream* pStartScript;
		g_pLTServer->OpenFile(szFile, &pStartScript);
		if (pStartScript)
		{
			pStartScript->Release();
			bFound = LTTRUE;
		}
	}

	if (!bFound)
	{
		sprintf(szFile, "script\\autorun\\%s.txt", szWorld);
	}

	ILTStream* pScript;
	g_pLTServer->OpenFile(szFile, &pScript);
	if (!pScript) return;
	pScript->Release();

	HCLASS hClass = g_pLTServer->GetClass("CScript");

	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);

	GameStartPoint* pStartPt = FindStartPoint(LTNULL);
	if (pStartPt)
	{
		theStruct.m_Pos = pStartPt->GetPos();
	}

	strcpy(theStruct.m_Name, "autorun");

	DHPropListBuilder propList;
	propList.Add(DHPropValue("AutoRun", 1));
	propList.Add(DHPropValue("ScriptFile", strchr(szFile, '\\') + 1, 0));

	theStruct.m_UserData = (uint32)(uintptr_t)&propList;
	g_pLTServer->CreateObject(hClass, &theStruct);
}

LPBASECLASS CGameServerShell::OnClientEnterWorld(HCLIENT hClient, void *pClientData, uint32 clientDataLen)
{
	g_dwDHLoadRequested = 0;

	ObjectCreateStruct theStruct;

	uint32 nLen = 0x98;
	m_fDropTime = 0.0f;

	DHGameInfo* pInfo;
	g_pLTServer->GetGameInfo((void**)&pInfo, &nLen);
	// DIEHARD: as PreStartWorld, and a client that names no start point gets the default
	DHPort_FillGameInfo(pInfo);
	if (!pClientData) pClientData = (void*)"GameStartPoint0";

	if (pInfo && pInfo->m_bLoadGame)
	{
		strcpy(m_szWorld, "empty");
		m_bE8 = LTTRUE;
		g_DHServerMgrs.Init(pInfo);
	}

	if (!g_dwDHLoadingGame && pInfo && !pInfo->m_bLoadGame)
	{
		g_DHServerMgrs.Init(pInfo);
		m_nDifficulty = pInfo->m_nDifficulty;
		strcpy(m_szWorld, pInfo->m_szWorld);
		m_bE8 = pInfo->m_dw68;
		if (stricmp((char*)pClientData, "GameStartPoint0"))
		{
			DH_StartScripts(m_szWorld, LTTRUE, (char*)pClientData);
		}
		else
		{
			DH_StartScripts(m_szWorld, LTTRUE, LTNULL);
		}
	}

	DH_ScriptReset();
	g_DoorPortalMap.clear();

	HCLASS hClass = g_pLTServer->GetClass("CPlayerObj");
	if (!hClass) return LTNULL;

	m_hClient = hClient;

	INIT_OBJECTCREATESTRUCT(theStruct);
	theStruct.m_ObjectType = OT_NORMAL;
	theStruct.m_Pos.y = -64.0f;
	theStruct.m_Pos.z = -24.0f;

	GameStartPoint* pStartPt = FindStartPoint((char*)pClientData);
	if (pStartPt)
	{
		theStruct.m_Pos = pStartPt->GetPos();
		theStruct.m_Rotation = pStartPt->GetRotation();

		if (m_nGameMode == 3)
		{
			theStruct.m_Pos = m_vSavedPos;
			theStruct.m_Rotation = m_rSavedRot;
		}
	}

	CPlayerObj* pPlayer;
	if (g_dwDHLoadingGame && g_pDHPlayerObj)
	{
		pPlayer = g_pDHPlayerObj;
	}
	else
	{
		pPlayer = (CPlayerObj*)g_pLTServer->CreateObject(hClass, &theStruct);
	}

	if (pPlayer)
	{
		pPlayer->m_hClient = hClient;
		pPlayer->m_dw108 = (uint32)(uintptr_t)hClient;
		g_pLTServer->SetClientUserData(hClient, (void*)pPlayer);

		HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(m_hClient, 0xd4);
		if (hMessage)
		{
			LTVector vPos = theStruct.m_Pos;
			LTRotation rRot;
			g_pLTServer->GetObjectRotation(pPlayer->m_hObject, &rRot);

			g_pLTServer->WriteToMessageWord(hMessage, 1);
			g_pLTServer->WriteToMessageVector(hMessage, &vPos);
			g_pLTServer->WriteToMessageRotation(hMessage, &rRot);
			if (m_nGameMode == 3)
			{
				g_pLTServer->WriteToMessageByte(hMessage, 1);
			}
			else
			{
				g_pLTServer->WriteToMessageByte(hMessage, 0);
			}
			g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED);

			pPlayer->SendForcePos();
		}
	}

	HCONVAR hVar = g_pLTServer->GetGameConVar("CutCornerFactor");
	if (hVar)
	{
		g_fCutCornerFactor = g_pLTServer->GetVarValueFloat(hVar);
	}

	return pPlayer;
}

void DHServerMgrs::Init(DHGameInfo* pInfo)
{
	m_bInit = LTTRUE;

	g_pWeaponMgr		= pInfo->m_pWeaponMgr;
	g_pAttachButeMgr	= pInfo->m_pAttachButeMgr;
	g_pFXButeMgr		= pInfo->m_pFXButeMgr;
	g_pSurfaceMgr		= pInfo->m_pSurfaceMgr;
	g_pSoundFilterMgr	= pInfo->m_pSoundFilterMgr;
	g_pPropTypeMgr		= pInfo->m_pPropTypeMgr;
	g_pDebrisMgr		= pInfo->m_pDebrisMgr;
	g_pCharacterSettings = pInfo->m_pGameSettings;
	g_pPlayerButes = g_pCharacterSettings->m_pPlayerButes;

	CGameButeMgr* pMgr = &m_SoundMgr;
	pMgr->Init("Attributes\\ServerSnd.txt");
	pMgr = &m_AttachMgr;
	pMgr->Init("Attributes\\Attachments.txt");
	pMgr = &m_FilterMgr;
	pMgr->Init("Attributes\\SoundFilters.txt");
}

// Restores the player's weapons from the mission data a level change
// carries, and the player's health, stamina and a third value as hundredths.
void CGameServerShell::DH_ReadMissionData(HCLIENT hClient, HMESSAGEREAD hRead)
{
	m_MissionData.ReadFromMessage(hRead);

	uint8 bSkip = g_pLTServer->ReadFromMessageByte(hRead);

	uint32 nA, nB, nC, nD;
	if (!m_bE8 && !bSkip)
	{
		nA = g_pLTServer->ReadFromMessageDWord(hRead);
		nB = g_pLTServer->ReadFromMessageDWord(hRead);
		nC = g_pLTServer->ReadFromMessageDWord(hRead);
		nD = g_pLTServer->ReadFromMessageDWord(hRead);
	}

	CPlayerObj* pPlayer = (CPlayerObj*)g_pLTServer->GetClientUserData(hClient);
	if (!pPlayer) return;

	pPlayer->DH_RestoreWeapons((DHWeaponList*)&m_MissionData);

	if (!m_bE8 && !bSkip)
	{
		// By name, because x64 puts the members elsewhere
		void DHPort_PlayerSetRestored(CPlayerObj* pPlayer, LTFLOAT fHealth, LTFLOAT fStamina, LTFLOAT f1b0);
		DHPort_PlayerSetRestored(pPlayer, (LTFLOAT)nA * 0.01f, (LTFLOAT)nB * 0.01f, (LTFLOAT)nC * 0.01f);
		pPlayer->DH_SetSprint(nD);
	}
}

void CGameServerShell::OnClientExitWorld(HCLIENT hClient)
{
	g_pDHScriptMgr->ClientExit();

	LPBASECLASS pPlayer = (LPBASECLASS)g_pLTServer->GetClientUserData(hClient);
	HOBJECT hObj = g_pLTServer->ObjectToHandle(pPlayer);
	if (hObj)
	{
		g_pLTServer->RemoveObject(hObj);
	}

	g_pLTServer->SetClientUserData(hClient, LTNULL);
	m_hClient = LTNULL;
}

// Reads a count and that many strings, and keeps none of them.
void CGameServerShell::DH_ReadStrings(HMESSAGEREAD hRead)
{
	char szStrings[10][100];
	char* pStrings[10];

	int nCount = g_pLTServer->ReadFromMessageByte(hRead);
	for (int i = 0; i < nCount; i++)
	{
		HSTRING hStr = g_pLTServer->ReadFromMessageHString(hRead);
		strcpy(szStrings[i], g_pLTServer->GetStringData(hStr));
		pStrings[i] = szStrings[i];
	}
}

void CGameServerShell::Update(LTFLOAT timeElapsed)
{
	try
	{
		if (m_fDropTime != 0.0f)
		{
			LTFLOAT fTime = g_pLTServer->GetTime();
			if (fTime > m_fDropTime)
			{
				m_bDropPending = LTTRUE;
				m_fDropTime = 0.0f;
			}
		}

		if (g_pDHAINodeMgr->IsActive())
		{
			g_pDHAINodeMgr->Update();
			g_FireMgr.Update();
		}

		if (g_pDHAIMgr)
		{
			g_pDHAIMgr->Update();
		}

		g_pDHAIMarkers->Update(timeElapsed);
		g_DHAIMusic.Update();
		g_DHAIGroups.Update();
	}
	catch (...)
	{
	}
}

// The script and look-at submessages of message 0xd0, by their first byte
void CGameServerShell::DH_HandleScriptMsg(HMESSAGEREAD hRead)
{
	try
	{
		switch (g_pLTServer->ReadFromMessageByte(hRead))
		{
			// What the player looks at: its name, when it changes.
			case 0:
			{
				LTVector vFrom, vTo;
				g_pLTServer->ReadFromMessageVector(hRead, &vFrom);
				g_pLTServer->ReadFromMessageVector(hRead, &vTo);

				IntersectInfo iInfo;
				IntersectQuery iQuery;
				iQuery.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;
				HOBJECT hFilterList[] = {g_hDHPlayerObject, LTNULL, LTNULL, LTNULL, LTNULL};

				iQuery.m_FilterFn = ObjListFilterFn;
				iQuery.m_pUserData = hFilterList;
				iQuery.m_From = vFrom;
				iQuery.m_To = vTo;

				if (!g_pDHServerDE->IntersectSegment(&iQuery, &iInfo))
				{
					iInfo.m_hObject = LTNULL;
				}

				if (g_hDHLookAtObject == iInfo.m_hObject) break;
				g_hDHLookAtObject = iInfo.m_hObject;

				char szName[100];
				if (!iInfo.m_hObject)
				{
					strcpy(szName, "unknown");
				}
				else
				{
					g_pLTServer->GetObjectName(iInfo.m_hObject, szName, 100);
				}

				HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(m_hClient, 0xd0);
				if (!hMessage) break;

				HSTRING hName = g_pLTServer->CreateString(szName);
				g_pLTServer->WriteToMessageByte(hMessage, 0);
				g_pLTServer->WriteToMessageHString(hMessage, hName);
				g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED);
			}
			break;

			// What the player points at: close enough to use, and its surface.
			case 1:
			{
				g_pLTServer->ReadFromMessageByte(hRead);

				LTVector vFrom, vTo;
				g_pLTServer->ReadFromMessageVector(hRead, &vFrom);
				g_pLTServer->ReadFromMessageVector(hRead, &vTo);

				IntersectInfo iInfo;
				IntersectQuery iQuery;
				HOBJECT hFilterList[] = {g_hDHPlayerObject, LTNULL, LTNULL, LTNULL, LTNULL};

				iQuery.m_Flags = INTERSECT_OBJECTS | INTERSECT_HPOLY;
				iQuery.m_FilterFn = ObjListFilterFn;
				iQuery.m_pUserData = hFilterList;
				iQuery.m_From = vFrom;
				iQuery.m_To = vTo;

				int nUse = 0xff;
				int nSurface = 0xff;

				if (!g_pLTServer->IntersectSegment(&iQuery, &iInfo)) break;

				uint32 dwFlags = g_pLTServer->GetObjectUserFlags(iInfo.m_hObject);
				if (dwFlags & 0x100000)
				{
					LTFLOAT fDistSqr = iInfo.m_Point.DistSqr(vFrom);
					if (fDistSqr < 12321.0f)
					{
						nUse = 1;
					}
				}

				if ((dwFlags & 0xff00) == 0x300)
				{
					nSurface = 7;
				}
				else if ((dwFlags & 0xff00) == 0xa00)
				{
					nSurface = 8;
				}

				HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(m_hClient, 0xd0);
				if (!hMessage) break;

				g_pLTServer->WriteToMessageByte(hMessage, 1);
				g_pLTServer->WriteToMessageByte(hMessage, nUse);
				g_pLTServer->WriteToMessageByte(hMessage, nSurface);
				g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED);
			}
			break;

			case 2:
			{
				HSTRING hEvent = g_pLTServer->ReadFromMessageHString(hRead);
				char* szEvent = g_pLTServer->GetStringData(hEvent);
				int nValue = g_pLTServer->ReadFromMessageByte(hRead);

				char szBuf[100];
				sprintf(szBuf, "event %s %d", szEvent, nValue);
				PostScriptEvent(szBuf);

				g_pLTServer->FreeString(hEvent);
			}
			break;

			case 6:
			{
				g_pLTServer->ReadFromMessageByte(hRead);	// Nothing reads it
			}
			break;

			case 7:
			{
				uint32 dwA = g_pDHServerDE->ReadFromMessageDWord(hRead);
				uint32 dwB = g_pDHServerDE->ReadFromMessageDWord(hRead);

				HOBJECT hObj;
				FindNamedObject("autorun", hObj, LTFALSE);
				if (hObj)
				{
					((CScript*)g_pLTServer->HandleToObject(hObj))->RunKeyThread((int)dwA, dwB);
				}
			}
			break;

			case 8:
			{
				HSTRING hLabel = g_pLTServer->ReadFromMessageHString(hRead);
				char* szLabel = g_pLTServer->GetStringData(hLabel);

				HOBJECT hObj;
				FindNamedObject("autorun", hObj, LTFALSE);
				if (hObj)
				{
					CScript* pScript = (CScript*)g_pLTServer->HandleToObject(hObj);
					ScriptThread* pThread = pScript->FindThread(szLabel);
					if (pThread)
					{
						pScript->StopThread(pThread);
					}
				}
			}
			break;

			case 10:
			{
				g_pDHPlayerObj->DH_StopSteam();
			}
			break;

			case 11:
			{
				LTVector vPos;
				g_pDHServerDE->ReadFromMessageVector(hRead, &vPos);
				DH_ScriptNotify(&vPos);
			}
			break;

			case 12:
			{
				LTVector vPos;
				g_pDHServerDE->ReadFromMessageVector(hRead, &vPos);

				DHAISense stim;
				stim.m_eType = 2;
				stim.m_vPos = vPos;
				stim.m_fRadius = 300.0f;
				stim.m_n2c = 0;
				stim.Send(-1);
			}
			break;

			case 13:
			{
				uint32 nValue = g_pDHServerDE->ReadFromMessageByte(hRead);
				if (g_pDHPlayerObj)
				{
					g_pDHPlayerObj->DH_SetSprint(nValue);
				}
			}
			break;
		}
	}
	catch (...)
	{
	}
}

void DH_SetObjectives(const char* szObjectives)
{
	memset(g_szDHObjectives, 0, sizeof(g_szDHObjectives));
	strncpy(g_szDHObjectives, szObjectives, sizeof(g_szDHObjectives) - 1);
}

void CGameServerShell::OnMessage(HCLIENT hSender, uint8 messageID, HMESSAGEREAD hMessage)
{
	try
	{
		switch (messageID)
		{
			case 0x64:
			{
				CPlayerObj* pPlayer = (CPlayerObj*)g_pLTServer->GetClientUserData(hSender);
				if (pPlayer)
				{
					pPlayer->HandleClientUpdate(hMessage);
				}
			}
			break;

			case 0x6b:
			{
				int nCheat = g_pLTServer->ReadFromMessageByte(hMessage);
				uint8 nValue = g_pLTServer->ReadFromMessageByte(hMessage);

				CPlayerObj* pPlayer = (CPlayerObj*)g_pLTServer->GetClientUserData(hSender);
				if (pPlayer)
				{
					if (nCheat == 4)
					{
						pPlayer->DH_HandleTweakMsg(hMessage);
					}
					else
					{
						pPlayer->DH_Cheat(nCheat, nValue);
					}
				}
			}
			break;

			case 0x76:
			{
				CPlayerObj* pPlayer = (CPlayerObj*)g_pLTServer->GetClientUserData(hSender);
				if (pPlayer)
				{
					pPlayer->HandleActivateMsg(hMessage);
				}
			}
			break;

			case 0x77:
			{
				CPlayerObj* pPlayer = (CPlayerObj*)g_pLTServer->GetClientUserData(hSender);
				if (pPlayer)
				{
					pPlayer->HandleGameMsg(hMessage);
				}
			}
			break;

			case 0x82:
			{
				CPlayerObj* pPlayer = (CPlayerObj*)g_pLTServer->GetClientUserData(hSender);
				if (pPlayer)
				{
					pPlayer->DH_ChangeWeapon(g_pLTServer->ReadFromMessageByte(hMessage));
				}
			}
			break;

			// A noise the AI hears.
			case 0x83:
			{
				int nType = g_pDHServerDE->ReadFromMessageByte(hMessage);
				g_pDHServerDE->ReadFromMessageByte(hMessage);
				g_pDHServerDE->ReadFromMessageByte(hMessage);

				LTVector vPos;
				g_pDHServerDE->ReadFromMessageVector(hMessage, &vPos);

				DHAISense stim;
				if (nType == 6)
				{
					stim.m_eType = 2;
					stim.m_vPos = vPos;
					stim.m_fRadius = 2000.0f;
					stim.m_n2c = 0;
					stim.Send(-1);
				}
				else
				{
					new (&stim) DHAISense(-1, 1, vPos, 1000.0f);
					return;
				}
			}
			break;

			case 0x84:
			{
				CPlayerObj* pPlayer = (CPlayerObj*)g_pLTServer->GetClientUserData(hSender);
				if (pPlayer)
				{
					pPlayer->HandleFireMsg(hMessage);
				}
			}
			break;

			case 0x85:
			{
				if (g_pDHPlayerObj)
				{
					g_pDHPlayerObj->DH_ReloadWeapon();
				}
			}
			break;

			case 0x86:
			{
				uint8 nWeapon = g_pLTServer->ReadFromMessageByte(hMessage);
				uint8 nUnused = g_pLTServer->ReadFromMessageByte(hMessage);
				uint32 nAmmo = g_pLTServer->ReadFromMessageDWord(hMessage);

				CWeapons* pWeapons = g_pDHPlayerObj->m_pPlayerAttachments->GetDefaultAttachmentWeapon()->GetWeapons();
				CWeapon* pWeapon = g_pDHPlayerObj->m_pPlayerAttachments->GetWeapon(nWeapon);
				if (pWeapon)
				{
					DH_W_CLEARCLIP(pWeapon);
				}

				if (g_pDHPlayerObj && pWeapon)
				{
					g_pDHPlayerObj->DH_DropWeapon(nWeapon, nUnused, nAmmo);

					if (pWeapons->GetCurWeapon())
					{
						if (DH_W_ID(g_pDHPlayerObj->m_pPlayerAttachments->GetWeapon()) == nWeapon)
						{
							DH_W_CLEARHAVE(g_pDHPlayerObj->m_pPlayerAttachments->GetWeapon());
							DH_WS_SETCUR(pWeapons, -1);
						}
						else
						{
							DH_W_CLEARHAVE(g_pDHPlayerObj->m_pPlayerAttachments->GetWeapon(nWeapon));
						}
					}
					else
					{
						DH_W_CLEARHAVE(g_pDHPlayerObj->m_pPlayerAttachments->GetWeapon(nWeapon));
					}
				}
			}
			break;

			case 0x8a:
			{
				HOBJECT hObj = g_pLTServer->ReadFromMessageObject(hMessage);
				SendTriggerMsgToObject(LTNULL, hObj, g_pLTServer->CreateString("TIMES_UP"));
			}
			break;

			case 0x8f:
			{
				HSTRING hName = g_pLTServer->ReadFromMessageHString(hMessage);
				char* szRun = g_pLTServer->GetStringData(g_pLTServer->CreateString("Run"));

				ObjArray<HOBJECT, 10> objArray;
				g_pLTServer->FindNamedObjects(g_pLTServer->GetStringData(hName), objArray);

				int nNum = objArray.NumObjects();
				if (nNum > 0)
				{
					for (int i = 0; i < nNum; i++)
					{
						SendTriggerMsgToObject(LTNULL, objArray.GetObject(i), LTFALSE, szRun);
					}
				}
			}
			break;

			case 0xb4:
			{
				g_dwDHLoadRequested = 1;
				if (!g_bDHBlockLoadGame)
				{
					DH_HandleLoadGame(hSender, hMessage);
				}
			}
			break;

			case 0xb5:
			{
				DH_HandleSaveGame(hSender, hMessage);
			}
			break;

			case 0xb9:
			{
				DH_ReadMissionData(hSender, hMessage);
			}
			break;

			case 0xcd:
			{
				g_DHAIMarkers.HandleMessage(hMessage);
			}
			break;

			case 0xce:
			{
				HSTRING hWorld = g_pLTServer->ReadFromMessageHString(hMessage);
				DH_StartScripts(g_pLTServer->GetStringData(hWorld), LTFALSE, LTNULL);
				g_pLTServer->FreeString(hWorld);
			}
			break;

			case 0xcf:
			{
				DH_ReadStrings(hMessage);
			}
			break;

			case 0xd0:
			{
				DH_HandleScriptMsg(hMessage);
			}
			break;

			case 0xd1:
			{
				if (g_pLTServer->ReadFromMessageByte(hMessage))
				{
					g_pLTServer->SetServerFlags(g_pLTServer->GetServerFlags() | SS_PAUSED);
				}
				else
				{
					g_pLTServer->SetServerFlags(g_pLTServer->GetServerFlags() & ~SS_PAUSED);
				}
			}
			break;

			case 0xd2:
			{
				if (g_pDHServerDE->ReadFromMessageByte(hMessage) != 0x12) break;

				int nType = g_pDHServerDE->ReadFromMessageByte(hMessage);
				if (nType == 0)
				{
					PostScriptEvent("autoevent Escape");
				}
				else if (nType == 1)
				{
					uint32 dwValue = g_pDHServerDE->ReadFromMessageDWord(hMessage);

					HOBJECT hObj;
					FindNamedObject("autorun", hObj, LTFALSE);
					if (hObj)
					{
						((CScript*)g_pLTServer->HandleToObject(hObj))->SetSkipping((int)dwValue, 1);
					}
				}
			}
			break;

			case 0xf3:
			{
				HSTRING hThread = g_pLTServer->ReadFromMessageHString(hMessage);

				char szMsg[48];
				sprintf(szMsg, "RunThread %s", g_pLTServer->GetStringData(hThread));
				g_pLTServer->FreeString(hThread);

				HOBJECT hObj;
				FindNamedObject("autorun", hObj, LTFALSE);
				if (hObj)
				{
					SendTriggerMsgToObject(LTNULL, hObj, LTFALSE, szMsg);
				}
			}
			// Falls through: the message carries the badge byte as well.

			case 0xf4:
			{
				int nType = g_pLTServer->ReadFromMessageByte(hMessage);
				if (nType == 1)
				{
					HOBJECT hObj;
					FindNamedObject("autorun", hObj, LTFALSE);
					if (!hObj) break;

					if (((CScript*)g_pLTServer->HandleToObject(hObj))->RunThread("PlayerCB")) break;

					HMESSAGEWRITE hWrite = g_pLTServer->StartMessage(LTNULL, 0xd2);
					if (!hWrite) break;

					g_pLTServer->WriteToMessageByte(hWrite, 0x20);
					g_pLTServer->WriteToMessageByte(hWrite, 1);
					g_pLTServer->WriteToMessageByte(hWrite, 0);
					g_pLTServer->WriteToMessageByte(hWrite, 0);
					g_pLTServer->EndMessage2(hWrite, MESSAGE_GUARANTEED);
				}
				else if (nType == 2)
				{
					PostScriptEvent("autoevent PlayerBadge");
				}
			}
			break;

			case 0xf6:
			{
				uint8 nType = g_pDHServerDE->ReadFromMessageByte(hMessage);
				DHAISense stim;
				if (nType == 1)
				{
					LTVector vPos;
					g_pDHServerDE->ReadFromMessageVector(hMessage, &vPos);
					LTFLOAT fRadius = g_pDHServerDE->ReadFromMessageFloat(hMessage);
					new (&stim) DHAISense(-1, 1, vPos, fRadius);
				}
				else if (nType == 2)
				{
					new (&stim) DHAISense((int)g_pDHServerDE->ReadFromMessageDWord(hMessage), 9);
				}
			}
			break;

			case 0xf7:
			{
				uint8 bPending = g_pDHServerDE->ReadFromMessageByte(hMessage);
				m_fDropTime = 0.0f;
				m_bDropPending = bPending;
			}
			break;

			case 0xf8:
			{
				m_dwC = g_pDHServerDE->ReadFromMessageByte(hMessage);
			}
			break;

			case 0xf9:
			{
				char szEvent[512];
				_snprintf(szEvent, sizeof(szEvent), "autoevent %s", g_szDHObjectives);
				PostScriptEvent(szEvent);
			}
			break;

			case 0xfa:
			{
				m_dw10 = g_pDHServerDE->ReadFromMessageByte(hMessage);
				if (!m_dw10)
				{
					CServerMark::RemoveAllMarks();
				}
			}
			break;

			case 0xfb:
			{
				HSTRING hEvent = g_pLTServer->ReadFromMessageHString(hMessage);

				char szEvent[100];
				sprintf(szEvent, "%s", g_pLTServer->GetStringData(hEvent));
				g_pLTServer->FreeString(hEvent);

				g_pDHPlayerObj->SendAutoEvent(szEvent);
			}
			break;
		}
	}
	catch (...)
	{
	}
}

// The start point of that name, or "GameStartPoint0" without one.
GameStartPoint* CGameServerShell::FindStartPoint(char* szName)
{
	ObjArray<HOBJECT, 1024> objArray;
	GameStartPoint* pStartPt = LTNULL;

	g_pLTServer->FindNamedObjects("GameStartPoint", objArray);

	int nNum = objArray.NumObjects();
	if (nNum > 0)
	{
		if (szName && strlen(szName) > 1)
		{
			for (int i = 0; i < nNum; i++)
			{
				HOBJECT hObj = objArray.GetObject(i);
				HSTRING hName = ((GameStartPoint*)g_pLTServer->HandleToObject(hObj))->m_hstrName;
				if (stricmp(szName, g_pLTServer->GetStringData(hName)) == 0)
				{
					pStartPt = (GameStartPoint*)g_pLTServer->HandleToObject(hObj);
				}
			}
		}
		else
		{
			for (int i = 0; i < nNum; i++)
			{
				HOBJECT hObj = objArray.GetObject(i);
				HSTRING hName = ((GameStartPoint*)g_pLTServer->HandleToObject(hObj))->m_hstrName;
				if (stricmp("GameStartPoint0", g_pLTServer->GetStringData(hName)) == 0)
				{
					pStartPt = (GameStartPoint*)g_pLTServer->HandleToObject(hObj);
				}
			}
		}
	}

	return pStartPt;
}

void CGameServerShell::PreStartWorld(LTBOOL bSwitchingWorlds)
{
	// A level starts with the AI's music on.
	// The intro's script turns it off, and a save loaded from there would otherwise stay silent.
	g_DHAIMusic.SetEnabled(LTTRUE);

	if (g_dwDHLoadingGame) return;

	uint32 nLen = 0x98;
	DHGameInfo* pInfo;
	g_pLTServer->GetGameInfo((void**)&pInfo, &nLen);

	// The client hands over no managers
	if (!pInfo) pInfo = DHPort_GameInfo();
	else DHPort_FillGameInfo(pInfo);
	if (pInfo)
	{
		g_DHServerMgrs.Init(pInfo);
	}

	if (pInfo && !pInfo->m_bLoadGame)
	{
		m_nDifficulty = pInfo->m_nDifficulty;
		strcpy(m_szWorld, pInfo->m_szWorld);
	}
	else
	{
		m_nDifficulty = 0;
		strcpy(m_szWorld, "empty");
	}
}

// One line of a cache list: copies up to the line end, then skips the line
// ends; false at the end of the buffer.
LTBOOL DH_GetLine(char** ppCur, char* pOut, char* pEnd)
{
	char* p = *ppCur;
	while (*p && *p != '\n' && *p != '\r' && p < pEnd)
	{
		*pOut++ = *p++;
	}
	*pOut = 0;

	while ((!*p || *p == '\n' || *p == '\r') && p < pEnd)
	{
		p++;
	}

	*ppCur = p;
	return p < pEnd;
}

// Caches what world_cache\<world>.txt lists, by extension.
void CGameServerShell::CacheFiles()
{
	char szFile[256];
	sprintf(szFile, "world_cache\\%s.txt", m_szWorld);

	ILTStream* pStream;
	g_pLTServer->OpenFile(szFile, &pStream);
	if (!pStream) return;

	uint32 nLen = pStream->GetLen();

	char* pBuf = (char*)malloc(nLen + 10);
	if (!pBuf)
	{
		pStream->Release();
		return;
	}

	if (pStream->Read(pBuf, nLen) != LT_ERROR)
	{
		char* pCur = pBuf;
		char* pEnd = pBuf + nLen;
		for (int i = 0; i < (int)nLen; i++)
		{
			pCur[i] = toupper(pCur[i]);
		}

		char szLine[1024];
		while (DH_GetLine(&pCur, szLine, pEnd))
		{
			char* pName = strchr(szLine, '\\');
			if (!pName) continue;
			pName++;

			uint32 nType;
			if (strstr(pName, ".LTB"))
			{
				nType = FT_MODEL;
			}
			else if (strstr(pName, ".DTX"))
			{
				nType = FT_TEXTURE;
			}
			else if (strstr(pName, ".SPR"))
			{
				nType = FT_SPRITE;
			}
			else if (strstr(pName, ".WAV"))
			{
				nType = FT_SOUND;
			}
			else
			{
				continue;
			}

			g_pLTServer->CacheFile(nType, pName);
		}
	}

	free(pBuf);
	pStream->Release();
}

// NOLF's HandleSaveGameMsg cut down: no WorldProperties check, no error
// reports, at most 1001 active and 1001 inactive objects, and the list is
// never relinquished.
void CGameServerShell::DH_HandleSaveGame(HCLIENT hSender, HMESSAGEREAD hMessage)
{
	ObjectList* pSaveList = g_pLTServer->CreateObjectList();

	g_pLTServer->ReadFromMessageByte(hMessage);
	HSTRING hSGName = g_pLTServer->ReadFromMessageHString(hMessage);
	HMESSAGEREAD hClientData = g_pLTServer->ReadFromMessageHMessageRead(hMessage);

	CPlayerObj* pPlayer = (CPlayerObj*)g_pLTServer->GetClientUserData(hSender);
	if (pPlayer)
	{
		pPlayer->m_pClientSaveData = hClientData;
	}

	if (!hSGName) return;

	char* pSGFileName = g_pLTServer->GetStringData(hSGName);
	if (!pSGFileName || pSGFileName[0] == ' ' || !pSaveList) return;

	HOBJECT hObj = g_pLTServer->GetNextObject(LTNULL);
	int nCount = 0;
	while (hObj && nCount++ <= 1000)
	{
		g_pLTServer->AddObjectToList(pSaveList, hObj);
		hObj = g_pLTServer->GetNextObject(hObj);
	}

	hObj = g_pLTServer->GetNextInactiveObject(LTNULL);
	nCount = 0;
	while (hObj && nCount++ <= 1000)
	{
		g_pLTServer->AddObjectToList(pSaveList, hObj);
		hObj = g_pLTServer->GetNextInactiveObject(hObj);
	}

	if (pSaveList->m_nInList > 0)
	{
		g_pLTServer->SaveObjects(pSGFileName, pSaveList, 3, 3);
	}

	g_pLTServer->FreeString(hSGName);
}

// NOLF's HandleLoadGameMsg cut down: no error checks, and the world's scripts
// start between LoadWorld and RestoreObjects.
void CGameServerShell::DH_HandleLoadGame(HCLIENT hSender, HMESSAGEREAD hMessage)
{
	g_dwDHMusicReset = 0;
	g_dwDHLoadingGame = 1;

	m_nGameMode		= g_pLTServer->ReadFromMessageByte(hMessage);
	m_nDifficulty	= g_pLTServer->ReadFromMessageByte(hMessage);
	m_dw7c			= g_pLTServer->ReadFromMessageByte(hMessage);
	HSTRING hLGName = g_pLTServer->ReadFromMessageHString(hMessage);
	HSTRING hSGName = g_pLTServer->ReadFromMessageHString(hMessage);
	HSTRING hROName = g_pLTServer->ReadFromMessageHString(hMessage);

	ObjectList* pKeepAliveList = g_pLTServer->CreateObjectList();

	char* pLGFileName = LTNULL;
	char* pROFileName = LTNULL;

	if (hLGName) pLGFileName = g_pLTServer->GetStringData(hLGName);
	if (hSGName) g_pLTServer->GetStringData(hSGName);
	if (hROName) pROFileName = g_pLTServer->GetStringData(hROName);

	LTBOOL bLoadWorldObjects	= LTFALSE;
	LTBOOL bSaveKeepAlives		= LTFALSE;
	LTBOOL bRestoreLevelObjects	= LTFALSE;

	if (m_nGameMode == 1)
	{
		bLoadWorldObjects = LTTRUE;
	}
	else if (m_nGameMode == 2)
	{
		bLoadWorldObjects = LTTRUE;
		bSaveKeepAlives = LTTRUE;
		CPlayerObj* pPlayer = (CPlayerObj*)g_pLTServer->GetClientUserData(hSender);
		if (pPlayer)
		{
			pPlayer->BuildKeepAlives(pKeepAliveList);
		}
		g_pLTServer->SaveObjects("Save\\Kpalv.sav", pKeepAliveList, m_nGameMode, 0);
	}
	else if (m_nGameMode == 3)
	{
		bRestoreLevelObjects = LTTRUE;
	}

	g_pLTServer->LoadWorld(pLGFileName, (bLoadWorldObjects ? LOADWORLD_LOADWORLDOBJECTS : 0) | LOADWORLD_NORELOADGEOMETRY);

	char* pWorld = strchr(pLGFileName, '/') + 1;
	DH_StartScripts(pWorld, LTTRUE, LTNULL);

	if (bRestoreLevelObjects)
	{
		g_pLTServer->RestoreObjects(pROFileName, m_nGameMode, RESTOREOBJECTS_RESTORETIME);
	}

	if (bSaveKeepAlives && pKeepAliveList && pKeepAliveList->m_nInList > 0)
	{
		g_pLTServer->RestoreObjects("Save\\Kpalv.sav", m_nGameMode, 0);
	}

	g_pLTServer->RunWorld();

	g_dwDHLoadingGame = 0;
}

void CGameServerShell::DH_OnDropWeapon()
{
	if (m_bDropPending)
	{
		m_fDropTime = g_pLTServer->GetTime() + 2.0f;
		m_bDropPending = LTFALSE;
	}
}


DHStats::DHStats()
{
	Reset();
}

DHStats::~DHStats()
{
	Reset();
}

void DHStats::AddHit(LTBOOL bBonus, LTFLOAT fDamage)
{
	if (bBonus)
	{
		DH_PlayerSetFloat(g_fDHHitBonus * 100.0f);
	}
	m_nHits++;
}

void DHStats::EndLevel()
{
	LTFLOAT fBonus = g_fDHLevelBonus;
	DH_PlayerSetFloat(fBonus * 100.0f);

	m_nStreak = 0;
	LTFLOAT fRatio = m_nShots > 0 ? (LTFLOAT)m_nHits / (LTFLOAT)m_nShots : 1.0f;

	if (fRatio > 0.92f)
	{
		DH_PlayerSetFloat(g_fDHAccuracyBonus);
	}
}

void DHStats::AddFallDamage(LTFLOAT fAmount)
{
	DH_PlayerSetFloat(fAmount * -120.0000076f);
}

void DHStats::AddShot()
{
	m_nShots++;
	m_nStreak++;
	if (m_nStreak > 40)
	{
		DH_PlayerSetFloat(-10.0f);
		m_nStreak = 0;
	}
}

void DHStats::AddDamage(LTFLOAT fAmount)
{
	DH_PlayerSetFloat(fAmount * -100.0f);
}

void DHStats::AddHealed(LTFLOAT fAmount)
{
	DH_PlayerSetFloat(fAmount * 100.0f);
}

// Retail's body is empty
void DHStats::AddOtherDamage(LTFLOAT fAmount)
{
}
