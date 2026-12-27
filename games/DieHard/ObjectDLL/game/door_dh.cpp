// CDoor, after NOLF's Door.cpp, whose function bodies it keeps where Die Hard's code is NOLF's.
// The property array is generated in props_dh.cpp and repeated below for the class macros.


#include "dh/Door.h"
#include "iltcommon.h"
#include <windows.h>
#undef GetObject
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <map>
#include <string>

// Retail's is 0.01, which its server's 0.01 s step floor makes every frame.
// Jupiter's step is the true frame, so a lift moves every frame only with a shorter one.
#define UPDATE_DELTA			0.001f
#define INVALID_ANI				((HMODELANIM)-1)

// Die Hard's user flags (the movable flag is bit 17)
#define DH_USRFLG_DOOR			0x20800	// InitialUpdate
#define DH_USRFLG_CAN_ACTIVATE	0x100000	// InitialUpdate, AttachObject

LTBOOL IsKindOf(HOBJECT hObj, const char* szClass);
// IsKindOf "CCharacter"
LTBOOL IsCharacter(HOBJECT hObject);
// NOLF ServerUtilities' SendTriggerMsgToObject
void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, HSTRING hMsg);
// Plays a sound described by a PlaySoundInfo
LTRESULT DH_PlaySound(PlaySoundInfo* pInfo, int bAlert);	// ai_nodemgr_dh.cpp
// gamebase_dh.cpp
void SaveObjectList(HMESSAGEWRITE hWrite, uint32 dwSaveFlags, ObjectList* pList);
void LoadObjectList(HMESSAGEREAD hRead, uint32 dwLoadFlags, ObjectList** ppList);
// Die Hard's property reader
void DH_GetPropHString(const char* pName, HSTRING* phStr);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);

// How many open doors hold each portal open; the server shell clears it on a new level
typedef std::map<std::string, int> DoorPortalMap;
DoorPortalMap g_DoorPortalMap;

BEGIN_CLASS(CDoor)
	ADD_LONGINTPROP_FLAG(Properties, 0, 0x60)
	ADD_REALPROP_FLAG(Mass, 10000.0f, 0x40)
	ADD_LONGINTPROP_FLAG(StateFlags, 0, 0x220)
	ADD_BOOLPROP_FLAG(ActivateTrigger, LTTRUE, 0x200)
	ADD_BOOLPROP_FLAG(StartOpen, LTFALSE, 0x200)
	ADD_BOOLPROP_FLAG(TriggerClose, LTTRUE, 0x200)
	ADD_BOOLPROP_FLAG(RemainsOpen, LTTRUE, 0x200)
	ADD_BOOLPROP_FLAG(ForceMove, LTFALSE, 0x200)
	ADD_BOOLPROP(Visible, LTTRUE)
	ADD_BOOLPROP(Solid, LTTRUE)
	ADD_BOOLPROP(Locked, LTFALSE)
	ADD_REALPROP(Speed, 200.0f)
	ADD_REALPROP(ClosingSpeed, 0.0f)
	ADD_REALPROP(MoveDist, 124.0f)
	ADD_BOOLPROP(Chromakey, LTFALSE)
	ADD_BOOLPROP(Trigger, LTFALSE)
	ADD_STRINGPROP_FLAG(TiggerObject, "", PF_OBJECTLINK)
	ADD_STRINGPROP(TriggerMessage, "")
	ADD_REALPROP(OpenWaitTime, 0.0f)
	ADD_REALPROP(CloseWaitTime, 0.0f)
	ADD_VECTORPROP_VAL(MoveDir, 1.0f, 0.0f, 0.0f)
	ADD_VECTORPROP(SoundPos)
	ADD_STRINGPROP_FLAG(OpenSound, "Snd\\Doors\\01wood_o.wav", PF_FILENAME)
	ADD_STRINGPROP_FLAG(CloseSound, "Snd\\Doors\\01wood_c.wav", PF_FILENAME)
	ADD_STRINGPROP_FLAG(LockedSound, "Snd\\Doors\\01Locked.wav", PF_FILENAME)
	ADD_BOOLPROP(LoopSounds, LTFALSE)
	ADD_BOOLPROP(BoxPhysics, LTFALSE)
	ADD_STRINGPROP(PortalName, "")
	ADD_STRINGPROP(Attachments, "")
	ADD_BOOLPROP(RemoveAttachments, LTTRUE)
	ADD_BOOLPROP(CheckForPlayer, LTTRUE)
	ADD_VECTORPROP_VAL(AttachDir, 0.0f, 200.0f, 0.0f)
	ADD_REALPROP_FLAG(SoundRadius, 1000.0f, PF_RADIUS)
	ADD_STRINGPROP_FLAG(DoorLink, "", PF_OBJECTLINK)
END_CLASS_DEFAULT(CDoor, GameBase, NULL, NULL)

// The result is never read
static BOOL s_bDoorLogDeleted = DeleteFileA("c:\\door.txt");

static char *g_szTouch			= "TOUCHNOTIFY";
static char *g_szActivate		= "ACTIVATE";
static char *g_szTrigger		= "TRIGGER";
static char *g_szTriggerClose	= "TRIGGERCLOSE";
static char *g_szTriggerOpen	= "TRIGGEROPEN";
static char *g_szLock			= "LOCK";
static char *g_szUnLock			= "UNLOCK";
static char *g_szAttach			= "ATTACH";
static char *g_szDetach			= "DETACH";
static char *g_szTarget			= "TARGET";

LTFLOAT GetDoorWaveValue(LTFLOAT fSpeed, LTFLOAT fPercent, uint32 nWaveType)
{
	if (nWaveType == DOORWAVE_LINEAR) return fSpeed;

	LTFLOAT fNewSpeed;
	LTFLOAT f10Percent = fSpeed * 0.1f;

	switch (nWaveType)
	{
		case DOORWAVE_SINE:
			fNewSpeed = fSpeed * ((LTFLOAT)sin(fPercent * MATH_PI)) + f10Percent;
		break;

		case DOORWAVE_SLOWOFF:
			fNewSpeed = fSpeed * ((LTFLOAT)cos(fPercent * MATH_HALFPI)) + f10Percent;
		break;

		case DOORWAVE_SLOWON:
			fNewSpeed = fSpeed * ((LTFLOAT)sin(fPercent * MATH_HALFPI)) + f10Percent;
		break;

	}

	return fNewSpeed;
}

// The AI region's door test: whether the door is locked
bool DH_DoorLocked(HOBJECT hDoor)
{
	return ((CDoor*)g_pLTServer->HandleToObject(hDoor))->IsLocked() ? true : false;
}

CDoor::CDoor() : GameBase(OT_WORLDMODEL)
{
	m_fMoveStartTime		= 0.0f;
	m_fMoveDelay			= 0.0f;
	m_hstrOpenSound			= LTNULL;
	m_fDoorStopTime			= 0.0f;
	m_hstrCloseSound		= LTNULL;
	m_hstrLockedSound		= LTNULL;
	m_hstrOpenCmd			= LTNULL;
	m_hstrCloseCmd			= LTNULL;
	m_hstrAttachments		= LTNULL;
	m_hstrPortalName		= LTNULL;
	m_bFirstUpdate			= LTTRUE;
	m_bLocked				= LTFALSE;
	m_bLoopSounds			= LTFALSE;
	m_bBoxPhysics			= LTTRUE;
	m_bRemoveAttachments	= LTTRUE;
	m_fSoundRadius			= 1000.0f;
	m_dwStateFlags			= 0;
	m_vMoveDir.Init();
	m_vSoundPos.Init();
	m_dwWaveform			= DOORWAVE_LINEAR;
	m_sndLastSound			= LTNULL;
	m_fF8					= 0.0f;
	m_hActivateObj			= LTNULL;
	m_hDoorLink				= LTNULL;
	m_hstrDoorLink			= LTNULL;
	m_pAttachmentList		= LTNULL;
	m_bDestroying			= LTFALSE;
	m_hstrTriggerObject		= LTNULL;
	m_hstrTriggerMessage	= LTNULL;
	m_bTrigger				= LTFALSE;
	m_bOpeningNormal		= LTTRUE;
}

CDoor::~CDoor()
{
	m_bDestroying = LTTRUE;

	if (m_hstrAttachments)
	{
		g_pLTServer->FreeString(m_hstrAttachments);
		m_hstrAttachments = LTNULL;
	}
	if (m_hstrOpenSound)
	{
		g_pLTServer->FreeString(m_hstrOpenSound);
		m_hstrOpenSound = LTNULL;
	}
	if (m_hstrLockedSound)
	{
		g_pLTServer->FreeString(m_hstrLockedSound);
		m_hstrLockedSound = LTNULL;
	}
	if (m_hstrCloseSound)
	{
		g_pLTServer->FreeString(m_hstrCloseSound);
		m_hstrCloseSound = LTNULL;
	}
	if (m_hstrCloseCmd)
	{
		g_pLTServer->FreeString(m_hstrCloseCmd);
		m_hstrCloseCmd = LTNULL;
	}
	if (m_hstrPortalName)
	{
		g_pLTServer->FreeString(m_hstrPortalName);
		m_hstrPortalName = LTNULL;
	}
	if (m_hstrDoorLink)
	{
		g_pLTServer->FreeString(m_hstrDoorLink);
		m_hstrDoorLink = LTNULL;
	}
	if (m_hstrTriggerObject)
	{
		g_pLTServer->FreeString(m_hstrTriggerObject);
		m_hstrTriggerObject = LTNULL;
	}
	if (m_hstrTriggerMessage)
	{
		g_pLTServer->FreeString(m_hstrTriggerMessage);
		m_hstrTriggerMessage = LTNULL;
	}

	StopSound();

	RemoveAttachments();
}

void CDoor::RemoveAttachments()
{
	if (m_pAttachmentList)
	{
		ObjectLink* pLink = m_pAttachmentList->m_pFirstLink;

		while (pLink && pLink->m_hObject)
		{
			DetachObject(pLink->m_hObject);

			if (m_bRemoveAttachments)
			{
				g_pLTServer->RemoveObject(pLink->m_hObject);
			}

			pLink = pLink->m_pNext;
		}

		g_pLTServer->RelinquishList(m_pAttachmentList);
		m_pAttachmentList = LTNULL;
	}
}

uint32 CDoor::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_UPDATE:
		{
			Update();
		}
		break;

		case MID_TOUCHNOTIFY:
		{
			if (IsCharacter((HOBJECT)pData))
			{
				TouchNotify((HOBJECT)pData);
			}
		}
		break;

		case MID_LINKBROKEN:
		{
			HandleLinkBroken((HOBJECT)pData);
		}
		break;

		case MID_PRECREATE:
		{
			uint32 dwRet = GameBase::EngineMessageFn(messageID, pData, fData);

			if (fData == PRECREATE_WORLDFILE)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}

			if (fData != PRECREATE_SAVEGAME)
			{
				PostPropRead((ObjectCreateStruct*)pData);
			}

			return dwRet;
		}
		break;

		case MID_INITIALUPDATE:
		{
			InitialUpdate((int)fData);
			CacheFiles();
		}
		break;

		default : break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

// What ObjectMessageFn reads of a damage message (its stores are kept).
struct DoorDamageInfo
{
	LTVector	vPos;
	LTFLOAT		fImpulse;
	LTVector	vPos2;
};

uint32 CDoor::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	// Damage is read off the message and dropped.
	if (messageID == MID_DAMAGE)
	{
		LTVector vDir;
		DoorDamageInfo damage;

		g_pLTServer->ReadFromMessageVector(hRead, &vDir);
		g_pLTServer->ReadFromMessageFloat(hRead);
		g_pLTServer->ReadFromMessageFloat(hRead);
		g_pLTServer->ReadFromMessageByte(hRead);
		g_pLTServer->ReadFromMessageObject(hRead);
		g_pLTServer->ReadFromMessageObject(hRead);
		g_pLTServer->ReadFromMessageVector(hRead, &damage.vPos);
		damage.fImpulse = g_pLTServer->ReadFromMessageFloat(hRead);
		g_pLTServer->ReadFromMessageVector(hRead, &damage.vPos2);
		g_pLTServer->ReadFromMessageFloat(hRead);
		g_pLTServer->ReadFromMessageByte(hRead);
	}

	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

LTBOOL CDoor::Update()
{
	if (m_bFirstUpdate)
	{
		FirstUpdate();
		return LTTRUE;
	}

	SetNextUpdate(UPDATE_DELTA);

	switch (m_dwDoorState)
	{
		case DOORSTATE_OPEN: Open(); break;
		case DOORSTATE_OPENING: Opening(); break;
		case DOORSTATE_CLOSED: Closed(); break;
		case DOORSTATE_CLOSING: Closing(); break;
	}

	return LTTRUE;
}

void CDoor::FirstUpdate()
{
	if (!m_bFirstUpdate) return;

	SetNextUpdate(0.0f);

	m_bFirstUpdate = LTFALSE;

	if (m_hstrDoorLink)
	{
		ObjArray <HOBJECT, 1> objArray;
		g_pLTServer->FindNamedObjects(g_pLTServer->GetStringData(m_hstrDoorLink), objArray);

		if (objArray.NumObjects() > 0)
		{
			m_hDoorLink = objArray.GetObject(0);
			g_pLTServer->CreateInterObjectLink(m_hObject, m_hDoorLink);
		}
	}

	if (!m_hstrAttachments) return;

	char* pAttachmentNames = g_pLTServer->GetStringData(m_hstrAttachments);
	if (!pAttachmentNames) return;

	ILTCommon* pCommon = g_pLTServer->Common();
	if (!pCommon) return;

	ConParse parse;
	parse.Init(pAttachmentNames);

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0])
		{
			ObjArray <HOBJECT, 32> objArray;
			g_pLTServer->FindNamedObjects(parse.m_Args[0], objArray);

			int numObjects = objArray.NumObjects();
			for (int i = 0; i < numObjects; i++)
			{
				AttachObject(objArray.GetObject(i));
			}
		}
	}
}

void CDoor::TriggerHandler(LTBOOL bTriggerLink)
{
	if (m_bLocked)
	{
		if (m_dwDoorState == DOORSTATE_CLOSED || m_dwDoorState == DOORSTATE_OPEN)
		{
			if (m_hstrLockedSound)
			{
				StartSound(m_hstrLockedSound, LTFALSE);
			}

			PlayDoorKnobAni("Locked");
		}

		return;
	}

	if (bTriggerLink && m_hDoorLink)
	{
		CDoor* pDoorLink = (CDoor*) g_pLTServer->HandleToObject(m_hDoorLink);
		if (pDoorLink)
		{
			pDoorLink->TriggerLink(m_hActivateObj);
		}
	}

	switch (m_dwDoorState)
	{
		case DOORSTATE_CLOSED:
		{
			if (m_pController)
			{
				m_pController->RequestOpen(2, m_hActivateObj);
			}
			else
			{
				SetOpening();
			}
		}
		break;

		case DOORSTATE_CLOSING:
		{
			if (m_pController)
			{
				m_pController->RequestOpen(2, m_hActivateObj);
			}
			else
			{
				ChangeMoveDir();
			}
		}
		break;

		case DOORSTATE_OPENING:
		{
			if (m_pController)
			{
				m_pController->RequestClose(2, m_hActivateObj);
			}
			else
			{
				ChangeMoveDir();
			}
		}
		break;

		case DOORSTATE_OPEN:
		{
			if (m_dwStateFlags & DF_TRIGGERCLOSE)
			{
				if (g_pLTServer->GetTime() > m_fDoorStopTime + m_fOpenWaitTime)
				{
					if (m_pController)
					{
						m_pController->RequestClose(2, m_hActivateObj);
					}
					else
					{
						SetClosing();
					}
				}
			}
			else
			{
				SetOpen(LTTRUE);
			}
		}
		break;

		default : break;
	}
}

void CDoor::TriggerLink(HOBJECT hActivateObj)
{
	SetActivateObj(hActivateObj);
	TriggerHandler(LTFALSE);
}

void CDoor::PlayDoorKnobAni(char* pAniName)
{
	if (!pAniName || !m_pAttachmentList) return;

	ObjectLink* pLink = m_pAttachmentList->m_pFirstLink;
	int nCount = 0;
	while (pLink)
	{
		if (nCount++ > 1000) break;

		if (pLink->m_hObject && IsKindOf(pLink->m_hObject, "CDoorKnob"))
		{
			HMODELANIM hAnim = g_pLTServer->GetAnimIndex(pLink->m_hObject, pAniName);
			if (hAnim != INVALID_ANI)
			{
				g_pLTServer->SetModelLooping(pLink->m_hObject, LTFALSE);
				g_pLTServer->SetModelAnimation(pLink->m_hObject, hAnim);
				g_pLTServer->ResetModelAnimation(pLink->m_hObject);
			}
		}

		pLink = pLink->m_pNext;
	}
}

void CDoor::TriggerOpen()
{
	if (m_dwDoorState == DOORSTATE_CLOSED || m_dwDoorState == DOORSTATE_CLOSING)
	{
		if (g_pLTServer->GetTime() > m_fDoorStopTime + m_fCloseWaitTime)
		{
			if (m_pController)
			{
				m_pController->RequestOpen(2, m_hActivateObj);
			}
			else
			{
				SetOpening();
			}
		}
	}
}

void CDoor::TriggerClose()
{
	if (m_dwDoorState == DOORSTATE_OPEN || m_dwDoorState == DOORSTATE_OPENING)
	{
		if (m_pController)
		{
			m_pController->RequestClose(2, m_hActivateObj);
		}
		else
		{
			SetClosing();
		}
	}
}

void CDoor::HandleCommand(int nCmd, HOBJECT hActivateObj)
{
	SetActivateObj(hActivateObj);

	if (m_dwDoorState == DOORSTATE_CLOSING)
	{
		ChangeMoveDir();
	}
	else if (m_dwDoorState == DOORSTATE_OPENING)
	{
		ChangeMoveDir();
	}
	else
	{
		switch (nCmd)
		{
			case 1: SetOpening(); break;
			case 2: SetClosing(); break;
		}
	}
}

LTBOOL CDoor::InitialUpdate(int nInfo)
{
	m_pController = LTNULL;

	if (nInfo == PRECREATE_SAVEGAME) return LTTRUE;

	uint32 dwUsrFlgs = g_pLTServer->GetObjectUserFlags(m_hObject);
	dwUsrFlgs |= DH_USRFLG_DOOR;

	if (m_dwStateFlags & DF_ACTIVATETRIGGER)
	{
		dwUsrFlgs |= DH_USRFLG_CAN_ACTIVATE;
	}

	g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlgs);

	g_pLTServer->SetBlockingPriority(m_hObject, 255);

	LTVector vt, pos;

	VEC_NORM(m_vMoveDir)

	g_pLTServer->GetObjectPos(m_hObject, &pos);
	VEC_COPY(m_vClosedPos, pos);

	VEC_MULSCALAR(vt, m_vMoveDir, m_fMoveDist);
	VEC_ADD(m_vOpenPos, m_vClosedPos, vt);

	if (m_dwStateFlags & DF_STARTOPEN)
	{
		SetOpenPosition();
	}

	SetClosed(LTTRUE);

	SetNextUpdate(0.0001f);

	return LTTRUE;
}

void CDoor::SetOpenPosition()
{
	m_dwDoorState = DOORSTATE_OPEN;
	g_pLTServer->MoveObject(m_hObject, &m_vOpenPos);
}

void CDoor::CacheFiles()
{
	char* pFile = LTNULL;

	if (m_hstrOpenSound)
	{
		pFile = g_pLTServer->GetStringData(m_hstrOpenSound);
		if (pFile)
		{
			g_pLTServer->CacheFile(FT_SOUND, pFile);
		}
	}

	if (m_hstrLockedSound)
	{
		pFile = g_pLTServer->GetStringData(m_hstrLockedSound);
		if (pFile)
		{
			g_pLTServer->CacheFile(FT_SOUND, pFile);
		}
	}

	if (m_hstrCloseSound)
	{
		pFile = g_pLTServer->GetStringData(m_hstrCloseSound);
		if (pFile)
		{
			g_pLTServer->CacheFile(FT_SOUND, pFile);
		}
	}
}

LTBOOL CDoor::GetMoveTestPosRot(LTVector & vTestPos, LTRotation & rTestRot)
{
	LTVector vFinalPos(0.0f, 0.0f, 0.0f);
	LTFLOAT fSpeed = 0.0f;

	switch (m_dwDoorState)
	{
		case DOORSTATE_CLOSING:
		{
			vFinalPos = m_vOpenPos;
			fSpeed    = m_fSpeed;
		}
		break;

		case DOORSTATE_OPENING:
		{
			vFinalPos = m_vClosedPos;
			fSpeed    = m_fClosingSpeed;
		}
		break;

		default:
			return LTFALSE;
		break;
	}

	CalculateNewPos(vTestPos, vFinalPos, fSpeed);

	g_pLTServer->GetObjectRotation(m_hObject, &rTestRot);

	return LTTRUE;
}

void CDoor::ChangeMoveDir()
{
	if (m_dwStateFlags & DF_FORCEMOVE)
	{
		return;
	}

	LTVector vTestPos;
	LTRotation rTestRot;

	LTBOOL bOkayToChangeState = LTTRUE;

	if (m_hActivateObj)
	{
		if (GetMoveTestPosRot(vTestPos, rTestRot))
		{
			bOkayToChangeState = !ActivateObjectCollision(vTestPos, rTestRot);
		}
	}

	if (bOkayToChangeState)
	{
		switch (m_dwDoorState)
		{
			case DOORSTATE_CLOSING:
			{
				SetOpening(LTTRUE);
			}
			break;

			case DOORSTATE_OPENING:
			{
				SetClosing();
			}
			break;

			default : break;
		}
	}
}

void CDoor::DetachObject(HOBJECT hObj, LTBOOL bBreakLink)
{
	if (!hObj) return;

	if (bBreakLink)
	{
		g_pLTServer->BreakInterObjectLink(m_hObject, hObj);
	}

	HATTACHMENT hAttachment;
	if (g_pLTServer->FindAttachment(m_hObject, hObj, &hAttachment) == LT_OK)
	{
		g_pLTServer->RemoveAttachment(hAttachment);
	}

	if (m_bDestroying) return;

	uint32 dwFlags = g_pLTServer->GetObjectFlags(hObj);

	if (IsKindOf(hObj, "Prop") && (dwFlags & FLAG_GRAVITY))
	{
		LTVector vVel;
		g_pLTServer->GetVelocity(hObj, &vVel);
		vVel.y -= 10.0f;
		g_pLTServer->SetVelocity(hObj, &vVel);
	}
}

LTBOOL CDoor::ReadProp(ObjectCreateStruct *)
{
	GenericProp genProp;
	LTBOOL bFlag;

	g_pLTServer->GetPropBool("ActivateTrigger", &bFlag);
	m_dwStateFlags |= bFlag ? DF_ACTIVATETRIGGER : 0;

	g_pLTServer->GetPropBool("StartOpen", &bFlag);
	m_dwStateFlags |= bFlag ? DF_STARTOPEN : 0;

	g_pLTServer->GetPropBool("TriggerClose", &bFlag);
	m_dwStateFlags |= bFlag ? DF_TRIGGERCLOSE : 0;
	m_dwStateFlags |= DF_TRIGGERCLOSE;

	g_pLTServer->GetPropBool("RemainsOpen", &bFlag);
	m_dwStateFlags |= bFlag ? DF_REMAINSOPEN : 0;

	g_pLTServer->GetPropBool("ForceMove", &bFlag);
	m_dwStateFlags |= bFlag ? DF_FORCEMOVE : 0;

	g_pLTServer->GetPropBool("BoxPhysics", &m_bBoxPhysics);
	g_pLTServer->GetPropBool("Locked", &m_bLocked);
	g_pLTServer->GetPropBool("LoopSounds", &m_bLoopSounds);
	g_pLTServer->GetPropReal("Speed", &m_fSpeed);
	g_pLTServer->GetPropVector("MoveDir", &m_vMoveDir);
	g_pLTServer->GetPropReal("MoveDist", &m_fMoveDist);

	if (g_pLTServer->GetPropGeneric("Attachments", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrAttachments = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("OpenSound", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrOpenSound = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("LockedSound", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrLockedSound = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("CloseSound", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrCloseSound = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("DoorLink", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrDoorLink = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	if (g_pLTServer->GetPropGeneric("PortalName", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
			m_hstrPortalName = g_pLTServer->CreateString(genProp.m_String);
		}
	}

	g_pLTServer->GetPropReal("CloseWaitTime", &m_fCloseWaitTime);
	g_pLTServer->GetPropReal("OpenWaitTime", &m_fOpenWaitTime);
	g_pLTServer->GetPropReal("ClosingSpeed", &m_fClosingSpeed);
	g_pLTServer->GetPropReal("SoundRadius", &m_fSoundRadius);
	g_pLTServer->GetPropVector("SoundPos", &m_vSoundPos);

	DH_GetPropHString("TriggerMessage", &m_hstrTriggerMessage);
	DH_GetPropHString("TiggerObject", &m_hstrTriggerObject);
	DH_GetPropBool("Trigger", &m_bTrigger);

	return LTTRUE;
}

void CDoor::PostPropRead(ObjectCreateStruct *pStruct)
{
	SAFE_STRCPY(pStruct->m_Filename, pStruct->m_Name);
	pStruct->m_SkinName[0] = '\0';
	pStruct->m_Flags |= 0xa10100;
	pStruct->m_ObjectType = OT_WORLDMODEL;

	m_fClosingSpeed = m_fClosingSpeed ? m_fClosingSpeed : m_fSpeed;
}

void CDoor::Open()
{
	if (m_pController)
	{
		m_pController->RequestClose(1, LTNULL);
		return;
	}

	SetClosing();
}

void CDoor::SetOpening(LTBOOL)
{
	if (m_dwDoorState == DOORSTATE_CLOSED)
	{
		g_pLTServer->GetObjectPos(m_hObject, &m_vClosedPos);

		LTVector vTemp;
		VEC_MULSCALAR(vTemp, m_vMoveDir, m_fMoveDist);
		m_vOpenPos = m_vClosedPos + vTemp;
	}

	m_fMoveStartTime = g_pLTServer->GetTime();

	SetNextUpdate(UPDATE_DELTA);

	StartSound(m_hstrOpenSound, m_bLoopSounds);

	m_dwDoorState = DOORSTATE_OPENING;

	if (m_pController)
	{
		m_pController->SetDoorState(m_dwDoorState, m_bOpeningNormal != 0);
	}

	if (m_hstrPortalName)
	{
		char* pName = g_pLTServer->GetStringData(m_hstrPortalName);
		if (pName)
		{
			uint32 dwFlags = 0;
			g_pLTServer->GetPortalFlags(pName, &dwFlags);

			dwFlags |= PORTAL_OPEN;
			g_pLTServer->SetPortalFlags(pName, dwFlags);

			DoorPortalMap::iterator it = g_DoorPortalMap.find(pName);
			if (it == g_DoorPortalMap.end())
			{
				g_DoorPortalMap[pName] = 1;
			}
			else
			{
				(*it).second++;
			}
		}
	}

	PlayDoorKnobAni("Open");
}

void CDoor::Opening()
{
	float fPercent;

	if (g_pLTServer->GetTime() < m_fMoveStartTime + m_fMoveDelay)
	{
		return;
	}

	LTVector vNewPos(0.0f, 0.0f, 0.0f);
	CalculateNewPos(vNewPos, m_vOpenPos, m_fSpeed, &fPercent);

	g_pLTServer->MoveObject(m_hObject, &vNewPos);

	if (m_vOpenPos == vNewPos)
	{
		SetOpen();
	}
}

void CDoor::CalculateNewPos(LTVector & vNewPos, LTVector vFinalPos, LTFLOAT fSpeed, LTFLOAT *pPercent)
{
	LTVector vDir;
	g_pLTServer->GetObjectPos(m_hObject, &vNewPos);

	VEC_SUB(vDir, vFinalPos, vNewPos)
	LTFLOAT distTo = (LTFLOAT)VEC_MAG(vDir);
	VEC_NORM(vDir)

	LTFLOAT fPercent    = 1 - distTo / m_fMoveDist;
	LTFLOAT fFrameSpeed = GetDoorWaveValue(fSpeed, fPercent, m_dwWaveform);

	LTFLOAT moveDist = fFrameSpeed * g_pLTServer->GetFrameTime();

	if(pPercent)
	{
		*pPercent = moveDist / m_fMoveDist;
		*pPercent = LTCLAMP(*pPercent, 0.0f, 1.0f);
	}

	if (moveDist > distTo)
	{
		vNewPos = vFinalPos;
	}
	else
	{
		VEC_MULSCALAR(vDir, vDir, moveDist)
		VEC_ADD(vNewPos, vNewPos, vDir)
	}
}

void CDoor::Closing()
{
	float fPercent;

	if (g_pLTServer->GetTime() < m_fMoveStartTime + m_fMoveDelay)
	{
		return;
	}

	LTVector vNewPos(0.0f, 0.0f, 0.0f);
	CalculateNewPos(vNewPos, m_vClosedPos, m_fClosingSpeed, &fPercent);

	LTRotation rRot;
	g_pLTServer->GetObjectRotation(m_hObject, &rRot);

	if (TestObjectCollision(LTNULL, vNewPos, rRot)) return;

	g_pLTServer->MoveObject(m_hObject, &vNewPos);

	if (m_vClosedPos == vNewPos)
	{
		SetClosed();
	}
}

HOBJECT CDoor::AttachObject(HOBJECT hObj, LTBOOL bAddToList)
{
	if (!hObj) return LTNULL;

	LTVector vPos, vParentPos;
	g_pLTServer->GetObjectPos(m_hObject, &vParentPos);

	LTRotation rRot, rParentRot;
	g_pLTServer->GetObjectRotation(m_hObject, &rParentRot);

	g_pLTServer->GetObjectPos(hObj, &vPos);
	g_pLTServer->GetObjectRotation(hObj, &rRot);
	LTVector vOffset = vPos - vParentPos;

	LTRotation rOffset;
	rOffset.Init();

	LTMatrix m1, m2, m3;
	g_pLTServer->SetupRotationMatrix(&m1, &rParentRot);
	g_pLTServer->SetupRotationMatrix(&m2, &rRot);
	MatTranspose3x3(&m1);
	MatMul(&m3, &m2, &m1);
	g_pLTServer->SetupRotationFromMatrix(&rOffset, &m3);

	HATTACHMENT hAttachment;
	LTRESULT dRes = g_pLTServer->CreateAttachment(m_hObject, hObj, LTNULL,
												 &vOffset, &rOffset, &hAttachment);

	if (dRes == LT_OK)
	{
		if (bAddToList)
		{
			if (!m_pAttachmentList)
			{
				m_pAttachmentList = g_pLTServer->CreateObjectList();
			}

			g_pLTServer->AddObjectToList(m_pAttachmentList, hObj);
		}

		g_pLTServer->CreateInterObjectLink(m_hObject, hObj);

		// DIEHARD: the attached object forwards its triggers to the door.
		GameBase* pObj = (GameBase*)g_pLTServer->HandleToObject(hObj);
		pObj->SetForwardObject(m_hObject);

		uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(hObj);
		g_pLTServer->SetObjectUserFlags(hObj, dwUsrFlags | DH_USRFLG_CAN_ACTIVATE);
	}

	return hObj;
}

void CDoor::SetOpen(LTBOOL bInitialize)
{
	if (!bInitialize)
	{
		StopSound();

		if (m_hstrOpenCmd)
		{
			g_pLTServer->GetStringData(m_hstrOpenCmd);
		}
	}

	SendAutoEvent("opened");

	m_dwDoorState = DOORSTATE_OPEN;

	if (m_pController)
	{
		m_pController->SetDoorState(m_dwDoorState, m_bOpeningNormal != 0);
	}

	m_fDoorStopTime = g_pLTServer->GetTime();

	if (m_dwStateFlags & DF_TRIGGERCLOSE)
	{
		SetNextUpdate(0.0f);
	}

	if (m_dwStateFlags & DF_REMAINSOPEN)
	{
		SetNextUpdate(0.0f);
	}
	else
	{
		SetNextUpdate(m_fOpenWaitTime + 0.001f);
	}
}

void CDoor::SetClosing()
{
	if (m_dwDoorState == DOORSTATE_OPEN)
	{
		g_pLTServer->GetObjectPos(m_hObject, &m_vOpenPos);

		LTVector vTemp;
		VEC_MULSCALAR(vTemp, m_vMoveDir, m_fMoveDist);
		m_vClosedPos = m_vOpenPos - vTemp;
	}

	m_fMoveStartTime = g_pLTServer->GetTime();

	SetNextUpdate(UPDATE_DELTA);

	m_dwDoorState = DOORSTATE_CLOSING;

	if (m_pController)
	{
		m_pController->SetDoorState(m_dwDoorState, m_bOpeningNormal != 0);
	}

	PlayDoorKnobAni("Close");
}

void CDoor::SetClosed(LTBOOL bInitialize)
{
	if (!bInitialize)
	{
		HSTRING hstrSound = m_hstrCloseSound ? m_hstrCloseSound : m_hstrOpenSound;
		StartSound(hstrSound, m_bLoopSounds);

		if (m_hstrCloseCmd)
		{
			g_pLTServer->GetStringData(m_hstrCloseCmd);
		}
	}

	if (bInitialize == LTTRUE && (m_dwStateFlags & DF_STARTOPEN))
	{
		SetOpening();
		return;
	}

	m_fDoorStopTime = g_pLTServer->GetTime();

	SetNextUpdate(0.0f);

	SendAutoEvent("closed");

	m_dwDoorState = DOORSTATE_CLOSED;

	if (m_pController)
	{
		m_pController->SetDoorState(m_dwDoorState, m_bOpeningNormal != 0);
	}

	if (m_hstrPortalName)
	{
		char* pName = g_pLTServer->GetStringData(m_hstrPortalName);
		if (pName)
		{
			uint32 dwFlags = 0;
			g_pLTServer->GetPortalFlags(pName, &dwFlags);

			int nCount;
			DoorPortalMap::iterator it = g_DoorPortalMap.find(pName);
			if (it != g_DoorPortalMap.end())
			{
				nCount = g_DoorPortalMap[pName];
				if (nCount)
				{
					nCount--;
					g_DoorPortalMap[pName] = nCount;
				}
			}

			if (!nCount || it == g_DoorPortalMap.end())
			{
				dwFlags &= ~PORTAL_OPEN;
				g_pLTServer->SetPortalFlags(pName, dwFlags);
			}
		}
	}
}

void CDoor::StartSound(HSTRING hstrSoundName, LTBOOL bLoop)
{
	StopSound();

	if (!hstrSoundName) return;

	char *pSoundName = g_pLTServer->GetStringData(hstrSoundName);
	if (!pSoundName) return;

	PlaySoundInfo playSoundInfo;
	PLAYSOUNDINFO_INIT(playSoundInfo);

	playSoundInfo.m_dwFlags = PLAYSOUND_3D;

	if (LTVector(0, 0, 0) == m_vSoundPos)
	{
		playSoundInfo.m_dwFlags |= PLAYSOUND_ATTACHED;
	}
	else
	{
		playSoundInfo.m_vPosition = m_vSoundPos;
	}

	if (bLoop && m_bLoopSounds)
	{
		playSoundInfo.m_dwFlags |= PLAYSOUND_LOOP;
	}

	strncpy(playSoundInfo.m_szSoundName, pSoundName, _MAX_PATH);
	playSoundInfo.m_hObject = m_hObject;
	playSoundInfo.m_fOuterRadius = m_fSoundRadius;
	playSoundInfo.m_fInnerRadius = m_fSoundRadius * 0.5f;
	playSoundInfo.m_nPriority = 1;

	DH_PlaySound(&playSoundInfo, 1);

	if (bLoop && m_bLoopSounds)
	{
		m_sndLastSound = playSoundInfo.m_hSound;
	}
	else
	{
		m_sndLastSound = LTNULL;
	}
}

LTBOOL CDoor::TestObjectCollision(HOBJECT hTest, LTVector vTestPos,
								LTRotation rTestRot, HOBJECT* pCollisionObj)
{
	const int cArraySize = 100;

	ObjArray<HOBJECT, cArraySize> objArray;
	if (g_pLTServer->FindWorldModelObjectIntersections(m_hObject, vTestPos,
		rTestRot, objArray) != LT_OK)
	{
		return LTFALSE;
	}

	for (uint32 i=0; i < objArray.NumObjects(); i++)
	{
		HOBJECT hObj = objArray.GetObject(i);
		uint32 dwFlags = g_pLTServer->GetObjectFlags(hObj);
		if (hObj && IsCharacter(hObj) && (dwFlags & FLAG_SOLID))
		{
			if (!hTest || hObj == hTest)
			{
				if (pCollisionObj)
				{
					*pCollisionObj = hObj;
				}

				return LTTRUE;
			}
		}
	}

	return LTFALSE;
}

void CDoor::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	g_pLTServer->SetDeactivationTime(m_hObject, 20.0f);

	ConParse parse;
	parse.Init((char*)szMsg);

	ILTCommon* pCommon = g_pLTServer->Common();
	if (!pCommon) return;

	int nCount = 0;
	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (nCount++ > 1000) break;

		if (parse.m_nArgs > 0 && parse.m_Args[0])
		{
			if (_stricmp(parse.m_Args[0], g_szTouch) == 0)
			{
				TouchNotify(hSender);
			}
			else if (_stricmp(parse.m_Args[0], g_szActivate) == 0)
			{
				Activate(hSender);
			}
			else if (_stricmp(parse.m_Args[0], g_szTriggerClose) == 0)
			{
				TriggerClose();
			}
			else if (_stricmp(parse.m_Args[0], g_szTriggerOpen) == 0)
			{
				TriggerOpen();
			}
			else if (_stricmp(parse.m_Args[0], g_szTrigger) == 0)
			{
				TriggerHandler(LTTRUE);
			}
			else if (_stricmp(parse.m_Args[0], g_szUnLock) == 0)
			{
				if (m_bLocked)
				{
					m_bLocked = LTFALSE;
				}
			}
			else if (_stricmp(parse.m_Args[0], g_szLock) == 0)
			{
				if (!m_bLocked)
				{
					m_bLocked = LTTRUE;
				}
			}
			else if (_stricmp(parse.m_Args[0], g_szTarget) == 0)
			{
				m_hstrTriggerObject = g_pLTServer->CreateString(parse.m_Args[1]);
			}
		}
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

void CDoor::HandleLinkBroken(HOBJECT hObj)
{
	if (!hObj) return;

	if (hObj == m_hActivateObj)
	{
		m_hActivateObj = LTNULL;
		return;
	}

	if (m_hDoorLink == hObj)
	{
		m_hDoorLink = LTNULL;
		return;
	}

	if (m_pAttachmentList)
	{
		ObjectLink* pLink = m_pAttachmentList->m_pFirstLink;
		while (pLink)
		{
			if (pLink->m_hObject == hObj)
			{
				DetachObject(hObj, LTFALSE);
				g_pLTServer->RemoveObjectFromList(m_pAttachmentList, hObj);
				return;
			}

			pLink = pLink->m_pNext;
		}
	}
}

void CDoor::Activate(HOBJECT hObj)
{
	if (!hObj) return;

	if (!(m_dwStateFlags & DF_ACTIVATETRIGGER)) return;

	SetActivateObj(hObj);

	if (m_bTrigger && !m_bLocked)
	{
		SendTriggerMessage();
	}

	TriggerHandler();
}

void CDoor::SetActivateObj(HOBJECT hObj)
{
	if (m_hActivateObj != hObj)
	{
		if (m_hActivateObj)
		{
			g_pLTServer->BreakInterObjectLink(m_hObject, m_hActivateObj);
		}

		m_hActivateObj = hObj;

		if (m_hActivateObj)
		{
			g_pLTServer->CreateInterObjectLink(m_hObject, m_hActivateObj);
		}
	}
}

void CDoor::SendTriggerMessage()
{
	if (!m_hstrTriggerObject || !m_hstrTriggerMessage) return;

	char* pName = g_pLTServer->GetStringData(m_hstrTriggerObject);

	ObjArray <HOBJECT, 1> objArray;
	g_pLTServer->FindNamedObjects(pName, objArray);

	if (objArray.NumObjects())
	{
		SendTriggerMsgToObject(this, objArray.GetObject(0), m_hstrTriggerMessage);
	}
}

void CDoor::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);

	hWrite->WriteRaw((uint8*)&m_nSaveMarker + 1, (uint8*)&m_dw10C - ((uint8*)&m_nSaveMarker + 1));
	hWrite->WriteObject(m_hActivateObj);
	hWrite->WriteObject(m_hDoorLink);
	hWrite->WriteHString(m_hstrOpenSound);
	hWrite->WriteHString(m_hstrCloseSound);
	hWrite->WriteHString(m_hstrLockedSound);
	hWrite->WriteHString(m_hstrOpenCmd);
	hWrite->WriteHString(m_hstrCloseCmd);
	hWrite->WriteHString(m_hstrPortalName);
	hWrite->WriteHString(m_hstrDoorLink);
	hWrite->WriteHString(m_hstrAttachments);
	hWrite->WriteHString(m_hstrTriggerObject);
	hWrite->WriteHString(m_hstrTriggerMessage);

	SaveObjectList(hWrite, dwSaveFlags, m_pAttachmentList);
}

void CDoor::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);

	m_pAttachmentList = LTNULL;

	hRead->ReadRawFL((uint8*)&m_nSaveMarker + 1, (uint8*)&m_dw10C - ((uint8*)&m_nSaveMarker + 1));
	hRead->ReadObjectFL(m_hActivateObj);
	hRead->ReadObjectFL(m_hDoorLink);
	hRead->ReadHStringFL(m_hstrOpenSound);
	hRead->ReadHStringFL(m_hstrCloseSound);
	hRead->ReadHStringFL(m_hstrLockedSound);
	hRead->ReadHStringFL(m_hstrOpenCmd);
	hRead->ReadHStringFL(m_hstrCloseCmd);
	hRead->ReadHStringFL(m_hstrPortalName);
	hRead->ReadHStringFL(m_hstrDoorLink);
	hRead->ReadHStringFL(m_hstrAttachments);
	hRead->ReadHStringFL(m_hstrTriggerObject);
	hRead->ReadHStringFL(m_hstrTriggerMessage);

	LoadObjectList(hRead, dwLoadFlags, &m_pAttachmentList);
}

void CDoor::SetController(CDoorController* pController)
{
	m_pController = pController;
	pController->SetDoorState(m_dwDoorState, m_bOpeningNormal != 0);
}

// ----------------------------------------------------------------------- //
