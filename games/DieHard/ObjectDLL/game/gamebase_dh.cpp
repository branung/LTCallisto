// Die Hard's GameBase, named after NOLF's where the shape agrees. It has no bounding box virtuals,
// forwards MID_TRIGGER to a second object, turns MID_DAMAGE into an "autoevent", and posts "removed" on Remove.


#include "gamebase_dh.h"
#include "iltcommon.h"
#include "port_fpu_dh.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>


// The command manager (dh/CommandMgr.cpp, compiled against NOLF's header).
// Its Process is ProcessCmd(pCmd, -1), inline.
#include "CommandMgr.h"

// Die Hard's property reader: SetPropSource points it at the create struct's user data and back at 0
// around the reads; GetPropString fills a buffer with a named string property and answers whether there was one.
void SetPropSource(uint32 dwUserData);
LTBOOL GetPropString(const char* szName, char* szBuf);
// NOLF's ServerUtilities FindNamedObject
LTRESULT FindNamedObject(const char* szName, HOBJECT & hObj, LTBOOL bMultipleOkay);
// Reads the object's flags and then sets them
void SetObjectFlagsChecked(HOBJECT hObj, uint32 dwFlags);
// A "cflag" property string's FLAG_ bits
uint32 GetFlagsFromString(char* szFlags);

// A "cflag2" string's bits, with Die Hard's 0x1000 ("visoff") moved to FLAG2_LT2_5VISOFF,
// because Jupiter's bit 12 is FLAG2_MIRRORBRUSH. The other bits pass as they are.
static uint32 DH_Flags2FromString(char* szFlags)
{
	uint32 dwFlags = GetFlagsFromString(szFlags);
	if (dwFlags & 0x1000) dwFlags = (dwFlags & ~0x1000u) | FLAG2_LT2_5VISOFF;
	return dwFlags;
}

// Hands a string to the script manager
void PostScriptEvent(const char* szEvent);
// NOLF's ServerUtilities SendTriggerMsgToObjects (serverutilities_dh.cpp)
LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, const char* pName, const char* pMsg);

BEGIN_CLASS(GameBase)
END_CLASS_DEFAULT_FLAGS(GameBase, BaseClass, LTNULL, LTNULL, CF_HIDDEN)

GameBase::GameBase(uint8 nType) : BaseClass(nType)
{
	m_pMarkList = LTNULL;
	m_dwOriginalFlags = 0;
	m_hForward = LTNULL;
}

GameBase::~GameBase()
{
	if (m_pMarkList)
	{
		g_pLTServer->RelinquishList(m_pMarkList);
	}
}

uint32 GameBase::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			uint32 dwRet = BaseClass::EngineMessageFn(messageID, pData, fData);

			int nInfo = (int)fData;

			// A save may carry the raw 0x1000 "visoff": move it as DH_Flags2FromString does.
			// Nothing in Die Hard sets Jupiter's FLAG2_MIRRORBRUSH.
			if (nInfo == PRECREATE_SAVEGAME)
			{
				ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
				if (pStruct->m_Flags2 & 0x1000)
					pStruct->m_Flags2 = (pStruct->m_Flags2 & ~0x1000u) | FLAG2_LT2_5VISOFF;
			}

			if (nInfo == PRECREATE_WORLDFILE || nInfo == PRECREATE_STRINGPROP || nInfo == PRECREATE_NORMAL)
			{
				ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
				static int s_nNoName;

				if (!pStruct->m_Name[0])
				{
					sprintf(pStruct->m_Name, "noname%d", s_nNoName++);
				}

				if (pStruct->m_UserData)
				{
					SetPropSource(pStruct->m_UserData);
				}

				char szBuf[256];
				if (GetPropString("cflagon", szBuf))
				{
					pStruct->m_Flags |= GetFlagsFromString(szBuf);
				}
				if (GetPropString("cflagoff", szBuf))
				{
					pStruct->m_Flags &= ~GetFlagsFromString(szBuf);
				}
				if (GetPropString("cflag2on", szBuf))
				{
					pStruct->m_Flags2 |= DH_Flags2FromString(szBuf);
				}
				if (GetPropString("cflag2off", szBuf))
				{
					pStruct->m_Flags2 &= ~DH_Flags2FromString(szBuf);
				}

				if (pStruct->m_UserData)
				{
					SetPropSource(0);
				}
			}

			return dwRet;
		}

		case MID_LINKBROKEN:
		{
			HandleLinkBroken((HOBJECT)pData);
		}
		break;

		case MID_MODELSTRINGKEY:
		{
			uint32 dwRet = BaseClass::EngineMessageFn(messageID, pData, fData);

			ArgList* pArgs = (ArgList*)pData;
			char szBuf[256];
			sprintf(szBuf, "");
			for (int i = 0; i < pArgs->argc; i++)
			{
				strcat(szBuf, pArgs->argv[i]);
				strcat(szBuf, " ");
			}
			szBuf[strlen(szBuf) - 1] = '\0';

			g_pCmdMgr->Process(szBuf);
			HandleModelString(pArgs);
			return dwRet;
		}

		case MID_LOADOBJECT:
		{
			OnLoad();
			Load((HMESSAGEREAD)pData, (uint32)fData);
		}
		break;

		case MID_SAVEOBJECT:
		{
			Save((HMESSAGEWRITE)pData, (uint32)fData);
		}
		break;
	}

	return BaseClass::EngineMessageFn(messageID, pData, fData);
}

uint32 GameBase::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	if (!g_pLTServer) return 0;

	switch (messageID)
	{
		case MID_TRIGGER:
		{
			HSTRING hMsg = g_pLTServer->ReadFromMessageHString(hRead);
			if (hMsg)
			{
				const char* szMsg = g_pLTServer->GetStringData(hMsg);
				if (szMsg)
				{
					TriggerMsg(hSender, szMsg);

					if (m_hForward)
					{
						((BaseClass*)g_pLTServer->HandleToObject(m_hForward))->ObjectMessageFn(hSender, MID_TRIGGER, hRead);
					}
				}

				g_pLTServer->FreeString(hMsg);
			}

			g_pLTServer->ResetRead(hRead);
		}
		break;

		case MID_DAMAGE:
		{
			SendAutoEvent("damaged");
		}
		break;
	}

	return BaseClass::ObjectMessageFn(hSender, messageID, hRead);
}

void GameBase::SendAutoEvent(const char* szEvent)
{
	char szBuf[300];
	char szName[100];

	strcpy(szBuf, "autoevent ");
	g_pLTServer->GetObjectName(m_hObject, szName, 100);
	strcat(szBuf, szName);
	strcat(szBuf, szEvent);
	PostScriptEvent(szBuf);
}

void GameBase::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	ILTCommon* pCommon = g_pLTServer->Common();

	ConParse parse;
	parse.Init((char*)szMsg);

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0])
		{
			uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
			if (!m_dwOriginalFlags)
			{
				m_dwOriginalFlags = dwFlags;
			}

			if (_stricmp(parse.m_Args[0], "VISIBLE") == 0)
			{
				if (parse.m_nArgs > 1 && parse.m_Args[1])
				{
					if ((_stricmp(parse.m_Args[1], "1") == 0) ||
						(_stricmp(parse.m_Args[1], "TRUE") == 0))
					{
						dwFlags |= FLAG_VISIBLE;
					}
					else
					{
						if ((_stricmp(parse.m_Args[1], "0") == 0) ||
							(_stricmp(parse.m_Args[1], "FALSE") == 0))
						{
							dwFlags &= ~FLAG_VISIBLE;
						}
					}
				}
			}
			else if (_stricmp(parse.m_Args[0], "SOLID") == 0)
			{
				if (parse.m_nArgs > 1 && parse.m_Args[1])
				{
					if ((_stricmp(parse.m_Args[1], "1") == 0) ||
						(_stricmp(parse.m_Args[1], "TRUE") == 0))
					{
						dwFlags |= FLAG_SOLID;

						if (m_dwOriginalFlags & FLAG_RAYHIT)
						{
							dwFlags |= FLAG_RAYHIT;
						}
					}
					else
					{
						if ((_stricmp(parse.m_Args[1], "0") == 0) ||
							(_stricmp(parse.m_Args[1], "FALSE") == 0))
						{
							dwFlags &= ~FLAG_SOLID;
							dwFlags &= ~FLAG_RAYHIT;
						}
					}
				}
			}
			else if (_stricmp(parse.m_Args[0], "ATTACH") == 0)
			{
				if (parse.m_nArgs > 2 && parse.m_Args[1] && parse.m_Args[2])
				{
					char* pSocket = (char*)parse.m_Args[2];
					HOBJECT hObj;
					if (FindNamedObject(parse.m_Args[1], hObj, LTFALSE) != LT_OK) return;
					if (hObj == m_hObject) return;

					LTVector vOffset = LTVector(0.0f, 0.0f, 0.0f);
					LTRotation rOffset;
					rOffset.Init();
					HATTACHMENT hAttachment;

					if (g_pLTServer->CreateAttachment(m_hObject, hObj, pSocket, &vOffset, &rOffset, &hAttachment) != LT_OK) return;
				}
			}
			else if (_stricmp(parse.m_Args[0], "REMOVE") == 0)
			{
				Remove();
				return;
			}
			else if (_stricmp(parse.m_Args[0], "DEATTACH") == 0)
			{
				if (parse.m_nArgs > 2 && parse.m_Args[1] && parse.m_Args[2])
				{
					HOBJECT hObj;
					if (FindNamedObject(parse.m_Args[1], hObj, LTFALSE) != LT_OK) return;

					HATTACHMENT hAttachment;
					if (g_pLTServer->FindAttachment(m_hObject, hObj, &hAttachment) != LT_OK) return;
					g_pLTServer->RemoveAttachment(hAttachment);
				}
			}
			else if (_stricmp(parse.m_Args[0], "CLIP") == 0)
			{
				SendAutoEvent("Clipped");
				return;
			}

			SetObjectFlagsChecked(m_hObject, dwFlags);
		}
	}
}

void GameBase::HandleModelString(ArgList* pArgs)
{
	int i;
	for (i = 0; i < pArgs->argc; i++)
	{
		if (strcmp(pArgs->argv[i], "KEY_TRIGGER") == 0)
		{
			if (pArgs->argc < 3) return;

			char szMsg[256];
			szMsg[0] = '\0';
			for (i = 2; i < pArgs->argc; i++)
			{
				strcat(szMsg, pArgs->argv[i]);
				strcat(szMsg, " ");
			}

			SendTriggerMsgToObjects(LTNULL, pArgs->argv[1], szMsg);
			return;
		}
	}
}

void GameBase::Remove()
{
	SendAutoEvent("removed");
	g_pLTServer->RemoveObject(m_hObject);
}

void GameBase::AddMark(HOBJECT hMark)
{
	if (!hMark) return;

	if (!m_pMarkList)
	{
		m_pMarkList = g_pLTServer->CreateObjectList();
		if (!m_pMarkList) return;
	}

	g_pLTServer->AddObjectToList(m_pMarkList, hMark);
	g_pLTServer->CreateInterObjectLink(m_hObject, hMark);
}

void GameBase::HandleLinkBroken(HOBJECT hLink)
{
	if (!m_pMarkList || !hLink) return;

	ObjectLink* pLink = m_pMarkList->m_pFirstLink;
	ObjectLink* pPrevious = LTNULL;

	while (pLink)
	{
		if (pLink->m_hObject == hLink)
		{
			m_pMarkList->m_nInList--;

			if (pLink == m_pMarkList->m_pFirstLink)
			{
				m_pMarkList->m_pFirstLink = pLink->m_pNext;
			}
			else if (pPrevious)
			{
				pPrevious->m_pNext = pLink->m_pNext;
			}

			if (!m_pMarkList->m_nInList)
			{
				g_pLTServer->RelinquishList(m_pMarkList);
				m_pMarkList = LTNULL;
			}

			return;
		}

		pPrevious = pLink;
		pLink = pLink->m_pNext;
	}
}

void GameBase::SetNextUpdate(LTFLOAT fDelta, uint32 eControl)
{
	if (!m_hObject) return;

	fDelta = fDelta <= 0.0f ? 0.0f : fDelta;
	g_pLTServer->SetNextUpdate(m_hObject, fDelta);

	if (eControl == 0)
	{
		if (fDelta == 0.0f)
		{
			g_pLTServer->SetDeactivationTime(m_hObject, 0.001f);
			g_pLTServer->SetObjectState(m_hObject, OBJSTATE_AUTODEACTIVATE_NOW);
		}
		else
		{
			g_pLTServer->SetDeactivationTime(m_hObject, fDelta + 1.0f);
		}
	}
}

void GameBase::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	g_pLTServer->WriteToMessageDWord(hWrite, m_dwOriginalFlags);

	uint8 nNumInList = m_pMarkList ? m_pMarkList->m_nInList : 0;
	g_pLTServer->WriteToMessageByte(hWrite, nNumInList);
	g_pLTServer->WriteToMessageObject(hWrite, m_hForward);

	if (m_pMarkList && nNumInList)
	{
		ObjectLink* pLink = m_pMarkList->m_pFirstLink;
		while (pLink)
		{
			g_pLTServer->WriteToLoadSaveMessageObject(hWrite, pLink->m_hObject);
			pLink = pLink->m_pNext;
		}
	}
}

void GameBase::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	m_dwOriginalFlags = g_pLTServer->ReadFromMessageDWord(hRead);

	uint8 nNumInList = g_pLTServer->ReadFromMessageByte(hRead);
	m_hForward = g_pLTServer->ReadFromMessageObject(hRead);

	if (nNumInList > 0)
	{
		if (m_pMarkList)
		{
			g_pLTServer->RelinquishList(m_pMarkList);
		}

		m_pMarkList = g_pLTServer->CreateObjectList();

		if (m_pMarkList)
		{
			HOBJECT hObj = LTNULL;
			for (int i=0; i < nNumInList; i++)
			{
				g_pLTServer->ReadFromLoadSaveMessageObject(hRead, &hObj);
				g_pLTServer->AddObjectToList(m_pMarkList, hObj);
			}
		}
	}
}

uint32 GetFlagFromName(char* szName)
{
	if (!_stricmp("VISIBLE", szName)) return 0x1;
	if (!_stricmp("SHADOW", szName)) return 0x2;
	if (!_stricmp("UNSIGNED", szName)) return 0x2;
	if (!_stricmp("SPRITEBIAS", szName)) return 0x4;
	if (!_stricmp("MODELTINT", szName)) return 0x4;
	if (!_stricmp("CASTSHADOWS", szName)) return 0x8;
	if (!_stricmp("ROTATEABLESPRITE", szName)) return 0x8;
	if (!_stricmp("DETAILTEXTURE", szName)) return 0x8;
	if (!_stricmp("UPDATEUNSEEN", szName)) return 0x8;
	if (!_stricmp("SOLIDLIGHT", szName)) return 0x10;
	if (!_stricmp("MODELWIREFRAME", szName)) return 0x10;
	if (!_stricmp("WASDRAWN", szName)) return 0x10;
	if (!_stricmp("SPRITE_NOZ", szName)) return 0x10;
	if (!_stricmp("GLOWSPRITE", szName)) return 0x20;
	if (!_stricmp("ONLYLIGHTWORLD", szName)) return 0x20;
	if (!_stricmp("ENVIRONMENTMAP", szName)) return 0x20;
	if (!_stricmp("ENVIRONMENTMAPONLY", szName)) return 0x20;
	if (!_stricmp("DONTLIGHTBACKFACING", szName)) return 0x40;
	if (!_stricmp("REALLYCLOSE", szName)) return 0x40;
	if (!_stricmp("FOGDISABLE", szName)) return 0x80;
	if (!_stricmp("ANIMTRANSITION", szName)) return 0x80;
	if (!_stricmp("ONLYLIGHTOBJECTS", szName)) return 0x80;
	if (!_stricmp("FULLPOSITIONRES", szName)) return 0x100;
	if (!_stricmp("NOLIGHT", szName)) return 0x200;
	if (!_stricmp("HARDWAREONLY", szName)) return 0x400;
	if (!_stricmp("PORTALVISIBLE", szName)) return 0x400;
	if (!_stricmp("YROTATION", szName)) return 0x800;
	if (!_stricmp("RAYHIT", szName)) return 0x1000;
	if (!_stricmp("SOLID", szName)) return 0x2000;
	if (!_stricmp("BOXPHYSICS", szName)) return 0x4000;
	if (!_stricmp("NOGLOBALLIGHTSCALE", szName)) return 0x4000;
	if (!_stricmp("CLIENTNONSOLID", szName)) return 0x8000;
	if (!_stricmp("TOUCH_NOTIFY", szName)) return 0x10000;
	if (!_stricmp("GRAVITY", szName)) return 0x20000;
	if (!_stricmp("STAIRSTEP", szName)) return 0x40000;
	if (!_stricmp("MODELKEYS", szName)) return 0x80000;
	if (!_stricmp("KEEPALIVE", szName)) return 0x100000;
	if (!_stricmp("GOTHRUWORLD", szName)) return 0x200000;
	if (!_stricmp("DONTFOLLOWSTANDING", szName)) return 0x800000;
	if (!_stricmp("FORCECLIENTUPDATE", szName)) return 0x1000000;
	if (!_stricmp("NOSLIDING", szName)) return 0x2000000;
	if (!_stricmp("POINTCOLLIDE", szName)) return 0x4000000;
	if (!_stricmp("REMOVEIFOUTSIDE", szName)) return 0x8000000;
	if (!_stricmp("FORCEOPTIMIZEOBJECT", szName)) return 0x10000000;
	if (!_stricmp("CONTAINER", szName)) return 0x20000000;
	if (!_stricmp("PORTALINVISIBLE2", szName)) return 0x1;
	if (!_stricmp("CHROMAKEY2", szName)) return 0x2;
	if (!_stricmp("ADDITIVE2", szName)) return 0x4;
	if (!_stricmp("MULTIPLY2", szName)) return 0x8;
	if (!_stricmp("PLAYERCOLLIDE2", szName)) return 0x10;
	if (!_stricmp("CYLINDER_CD2", szName)) return 0x10;
	if (!_stricmp("DYNAMICDIRLIGHT2", szName)) return 0x20;
	if (!_stricmp("SKYOBJECT2", szName)) return 0x40;
	if (!_stricmp("SPHERE_CD2", szName)) return 0x100;
	if (!_stricmp("FORCETRANSLUCENT2", szName)) return 0x400;
	if (!_stricmp("VISOFF", szName)) return 0x1000;
	return 0;
}

uint32 GetFlagsFromString(char* szFlags)
{
	ConParse parse(szFlags);
	if (g_pLTServer->Common()->Parse(&parse) != LT_OK) return 0;

	uint32 dwFlags = 0;
	for (int i = 0; i < parse.m_nArgs; i++)
	{
		dwFlags |= GetFlagFromName((char*)parse.m_Args[i]);
	}

	return dwFlags;
}

uint32 GetUserFlagFromName(char* szName)
{
	if (!_stricmp("CAN_ACTIVATE", szName)) return 0x100000;
	if (!_stricmp("ST_AIR", szName)) return 0x1;
	if (!_stricmp("MOVEABLE", szName)) return 0x20000;
	return 0;
}

void SaveObjectList(HMESSAGEWRITE hWrite, uint32 dwSaveFlags, ObjectList* pList)
{
	uint32 nCount = pList ? pList->m_nInList : 0;
	hWrite->WriteWord((uint16)nCount);

	if (nCount)
	{
		for (ObjectLink* pLink = pList->m_pFirstLink; pLink; pLink = pLink->m_pNext)
		{
			hWrite->WriteObject(pLink->m_hObject);
		}
	}
}

void LoadObjectList(HMESSAGEREAD hRead, uint32 dwLoadFlags, ObjectList** ppList)
{
	if (*ppList)
	{
		g_pLTServer->RelinquishList(*ppList);
		*ppList = LTNULL;
	}

	uint16 nCount;
	hRead->ReadWordFL(nCount);

	if (nCount)
	{
		*ppList = g_pLTServer->CreateObjectList();

		for (int i = 0; i < nCount; i++)
		{
			HOBJECT hObj;
			hRead->ReadObjectFL(hObj);
			g_pLTServer->AddObjectToList(*ppList, hObj);
		}
	}
}


// "cposvel" calls g_pPhysicsLT's SetVelocity
class DHPosVelTarget
{
public:
	virtual void Slot0();
	virtual void Slot1();
	virtual void Slot2();
	virtual void Slot3();
	virtual void Slot4();
	virtual void SetPosVel(HOBJECT hObj, LTVector* pVec);
};
extern ILTPhysics* g_pPhysicsLT;	// commonutilities_dh.cpp's
// By name, because Jupiter's ILTPhysics has another order
#define DH_POSVEL(hObj, pVec) g_pPhysicsLT->SetVelocity(hObj, pVec)

// The surface manager, by name
#include "dh/SurfaceMgr.h"

// Die Hard's ILTModel, as far as slot 4 calls it: GetPieceHideStatus and SetPieceHideStatus
// sit where NOLF's header has FindWeightSet.
class DH_ILTModel
{
public:
	virtual LTRESULT GetSocket(HOBJECT hObj, char *pSocketName, HMODELSOCKET &hSocket);
	virtual LTRESULT GetNode(HOBJECT hObj, char *pNodeName, HMODELNODE &hNode);
	virtual LTRESULT GetPiece(HOBJECT hObj, char *pPieceName, HMODELPIECE &hPiece);
	virtual LTRESULT GetPieceHideStatus(HOBJECT hObj, HMODELPIECE hPiece, LTBOOL &bHidden);
	virtual LTRESULT SetPieceHideStatus(HOBJECT hObj, HMODELPIECE hPiece, LTBOOL bHidden);
};

uint32 GetUserFlagFromName(char* szName);

// Slot 4: applies a list of named values to the object: position, dims,
// user flags, surface, flags and flags2, piece visibility, rotation (in
// degrees), alpha, color, model and skins, scale, and "cposvel". Answers 1.
LTBOOL GameBase::DH_SetProps(DHPropList* pPropList)
{
	int nCount = pPropList->GetCount();

	for (int i = 0; i < nCount; i++)
	{
		DHPropItem* pItem = pPropList->GetItem(i);
		if (!pItem) continue;

		char* szName = pItem->m_szName;

		if (_stricmp(szName, "cpos") == 0)
		{
			LTVector vPos;
			if (pItem->m_eType == 3)
			{
				HOBJECT hObj;
				if (FindNamedObject(pItem->GetString(), hObj, LTFALSE) != LT_OK) continue;
				g_pLTServer->GetObjectPos(hObj, &vPos);
			}
			else
			{
				vPos = pItem->m_vVec;
			}
			g_pLTServer->SetObjectPos(m_hObject, &vPos);
		}
		else if (_stricmp(szName, "cdims") == 0)
		{
			g_pLTServer->SetObjectDims(m_hObject, &pItem->m_vVec);
		}
		else if (_stricmp(szName, "cuflagon") == 0)
		{
			uint32 dwFlags = GetUserFlagFromName((char*)pItem->GetString());
			g_pLTServer->SetObjectUserFlags(m_hObject, g_pLTServer->GetObjectUserFlags(m_hObject) | dwFlags);
		}
		else if (_stricmp(szName, "csurface") == 0)
		{
			SURFACE* pSurf = g_pSurfaceMgr->GetSurface((char*)pItem->GetString());
			uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
			g_pLTServer->SetObjectUserFlags(m_hObject, (dwUsrFlags & 0xffffff00) | (uint32)pSurf->eType);
		}
		else if (_stricmp(szName, "cuflagoff") == 0)
		{
			uint32 dwFlags = GetUserFlagFromName((char*)pItem->GetString());
			g_pLTServer->SetObjectUserFlags(m_hObject, g_pLTServer->GetObjectUserFlags(m_hObject) & ~dwFlags);
		}
		else if (_stricmp(szName, "cflagon") == 0)
		{
			uint32 dwFlags = GetFlagsFromString((char*)pItem->GetString());
			g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) | dwFlags);
		}
		else if (_stricmp(szName, "cflagoff") == 0)
		{
			uint32 dwFlags = GetFlagsFromString((char*)pItem->GetString());
			g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) & ~dwFlags);
		}
		else if (_stricmp(szName, "cflag2on") == 0)
		{
			uint32 dwFlags = DH_Flags2FromString((char*)pItem->GetString());
			uint32 dwFlags2;
			g_pLTServer->Common()->GetObjectFlags(m_hObject, OFT_Flags2, dwFlags2);
			g_pLTServer->Common()->SetObjectFlags(m_hObject, OFT_Flags2, dwFlags2 | dwFlags);
		}
		else if (_stricmp(szName, "cflag2off") == 0)
		{
			uint32 dwFlags = DH_Flags2FromString((char*)pItem->GetString());
			uint32 dwFlags2;
			g_pLTServer->Common()->GetObjectFlags(m_hObject, OFT_Flags2, dwFlags2);
			g_pLTServer->Common()->SetObjectFlags(m_hObject, OFT_Flags2, dwFlags2 & ~dwFlags);
		}
		else if (_stricmp(szName, "cpiecehide") == 0)
		{
			DH_ILTModel* pModelLT = (DH_ILTModel*)g_pLTServer->GetModelLT();
			HMODELPIECE hPiece;
			pModelLT->GetPiece(m_hObject, (char*)pItem->GetString(), hPiece);
			LTBOOL bHidden;
			((DH_ILTModel*)g_pLTServer->GetModelLT())->GetPieceHideStatus(m_hObject, hPiece, bHidden);
			if (!bHidden)
			{
				((DH_ILTModel*)g_pLTServer->GetModelLT())->SetPieceHideStatus(m_hObject, hPiece, LTTRUE);
			}
		}
		else if (_stricmp(szName, "cpieceshow") == 0)
		{
			DH_ILTModel* pModelLT = (DH_ILTModel*)g_pLTServer->GetModelLT();
			HMODELPIECE hPiece;
			pModelLT->GetPiece(m_hObject, (char*)pItem->GetString(), hPiece);
			LTBOOL bHidden;
			((DH_ILTModel*)g_pLTServer->GetModelLT())->GetPieceHideStatus(m_hObject, hPiece, bHidden);
			if (bHidden)
			{
				((DH_ILTModel*)g_pLTServer->GetModelLT())->SetPieceHideStatus(m_hObject, hPiece, LTFALSE);
			}
		}
		else if (_stricmp(szName, "ceuler") == 0)
		{
			LTRotation rRot;
			// At the precision retail's x87 had (port_fpu_dh.h).
			g_pLTServer->SetupEuler(&rRot, DH_PortDegToRad(pItem->m_vVec.x),
				DH_PortDegToRad(pItem->m_vVec.y), DH_PortDegToRad(pItem->m_vVec.z));
			g_pLTServer->SetObjectRotation(m_hObject, &rRot);
		}
		else if (_stricmp(szName, "calpha") == 0)
		{
			LTFLOAT r, g, b, a;
			g_pLTServer->GetObjectColor(m_hObject, &r, &g, &b, &a);
			a = pItem->GetReal();
			g_pLTServer->SetObjectColor(m_hObject, r, g, b, a);
		}
		else if (_stricmp(szName, "ccolor") == 0)
		{
			LTFLOAT r, g, b, a;
			g_pLTServer->GetObjectColor(m_hObject, &r, &g, &b, &a);
			r = pItem->m_vVec.x;
			g = pItem->m_vVec.y;
			b = pItem->m_vVec.z;
			g_pLTServer->SetObjectColor(m_hObject, r, g, b, a);
		}
		else if (_stricmp(szName, "cmodel") == 0)
		{
			const char* szModel = pItem->GetString();
			const char* szSkin = pPropList->Find("ctexture")->GetString();

			if (!pPropList->Find("ctexture2"))
			{
				g_pLTServer->SetModelFilenames(m_hObject, (char*)szModel, (char*)szSkin);
				i++;
				continue;
			}

			ObjectCreateStruct ocs;
			ocs.Clear();
			strcpy(ocs.m_SkinName, szSkin);
			strcpy(ocs.m_SkinNames[0], szSkin);
			strcpy(ocs.m_Filename, szModel);

			for (int n = 2; n < MAX_MODEL_TEXTURES; n++)
			{
				char szTexture[32];
				sprintf(szTexture, "ctexture%d", n);
				DHPropItem* pTexture = pPropList->Find(szTexture);
				if (!pTexture) break;
				strcpy(ocs.m_SkinNames[n - 1], pTexture->GetString());
			}

			g_pLTServer->Common()->SetObjectFilenames(m_hObject, &ocs);
		}
		else if (_stricmp(szName, "cscale") == 0)
		{
			g_pLTServer->ScaleObject(m_hObject, &pItem->m_vVec);
		}
		else if (_stricmp(szName, "cposvel") == 0)
		{
			DH_POSVEL(m_hObject, &pItem->m_vVec);
		}
	}

	return LTTRUE;
}

static char s_szBuf[32];

const char* DHPropItem::GetString()
{
	switch (m_eType)
	{
		case 5: return _ltoa(m_nInt, s_szBuf, 10);
		case 7: return _itoa(m_dwUint, s_szBuf, 10);
	}

	if (m_szString) return m_szString;

	strcpy(s_szBuf, "bad_code_or_script_string");
	return s_szBuf;
}


// Empty in retail
void GameBase::OnLoad()
{
}


