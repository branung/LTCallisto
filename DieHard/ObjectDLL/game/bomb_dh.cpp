// CBomb, a timed bomb NOLF does not have: it ticks, beeps and detonates unless it is disarmed

#include "gamebase_dh.h"
#include "iltcommon.h"
#include "iltmodel.h"
#include "ltanimtracker.h"
#include <string.h>
#include <stdio.h>

// Plays a sound described by a PlaySoundInfo
LTRESULT DH_PlaySound(PlaySoundInfo* pInfo, int bAlert);	// ai_nodemgr_dh.cpp

#define MID_DAMAGE	1001	// NOLF's MsgIDs.h

// The "bombs" tweak (CPlayerObj::DH_HandleTweak), 1 by default; with it 0 a bomb neither updates nor detonates
extern int g_nDHBombs;
// The player's object and position (playerobj_dh.cpp)
extern HOBJECT g_hDHPlayerObject;
extern LTVector g_vDHInvalidPos;

// serverutilities_dh.cpp.
LTBOOL MoveObjectToFloor(HOBJECT hObj);
LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, const char* pName, const char* pMsg);
void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, HSTRING hMsg);

#include "dh/Destructible.h"	// DamageStruct

// Die Hard's property reader
void SetPropSource(uint32 dwSource);
void DH_GetPropHString(const char* pName, HSTRING* phStr);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
LTBOOL DH_GetPropVector(const char* pName, LTVector* pVal);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);

#include "dh/Explosion_dh.h"

class CBomb : public GameBase
{
public:
	CBomb();
	virtual ~CBomb();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	virtual void Remove();
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	LTBOOL ReadProp(ObjectCreateStruct* pStruct);
	void PostPropRead(ObjectCreateStruct* pStruct);
	void InitialUpdate();
	void Update();
	void Detonate();
	LTBOOL Activate();
	void StartTicking();
	void StopTicking();
	void PlayBombSound(HSTRING hstrSound, LTBOOL bLoop);
	void StartFX();
	LTBOOL Deactivate();
	void TriggerFXObject();
	void CreateExplosionFX();
	void StartFade();
	LTBOOL DamagePlayer();
	void CreateExplosion(LTVector vPos, LTVector vDir);
	void CreateFlareFX();
	void SetFXLifeTime(LTFLOAT fLifeTime);
	void StopFX();
	void RemoveFX();

	uint32		m_dw24;
	HOBJECT		m_hObj28;			// saved as an object
	HOBJECT		m_hObj2c;			// saved as an object
	HSTRING		m_hstr30;	// the destructor frees each string but m_hBeepSound's slot
	HSTRING		m_hstr34;
	HSTRING		m_hstr38;
	HSTRING		m_hstr3c;
	HLTSOUND	m_hBeepSound;		// KillSoundLoop'ed by the destructor
	HSTRING		m_hstr44;
	HSTRING		m_hstr48;
	uint32		m_dw4c;				// not set
	uint32		m_dwFlags50;	// 0xa00000
	uint32		m_dw54;
	LTVector	m_vScale;			// 1, 1, 1
	LTVector	m_vColor;			// 255, 255, 255
	LTBOOL		m_bTicking;			// set by StartTicking
	uint32		m_dw74;
	uint32		m_dw78;				// 1
	LTBOOL		m_bRemoved;			// set by Remove
	uint32		m_dw80;
	uint32		m_dw84;
	uint32		m_dw88;
	uint32		m_dw8c;				// 1
	uint32		m_dw90;
	uint32		m_dw94;
	uint32		m_dw98;
	uint32		m_dw9c;
	uint32		m_dwa0;
	LTFLOAT		m_fSoundRadius;		// "Sound Radius", 50.0; Detonate sets 25000
	uint32		m_dwa8;				// not set
	LTFLOAT		m_fLifeTime;		// "LifeTime", 20.0 (the property default is 60)
	LTFLOAT		m_fStartTime;		// GetTime() when the timer started
	LTFLOAT		m_fb4;
	LTFLOAT		m_fb8;				// 1.0
	LTFLOAT		m_fbc;				// 3.0
	LTFLOAT		m_fc0;
	LTFLOAT		m_fc4;
	char		m_szModel[0x100];	// "Weapons\\Models\\w_bomb.ltb"
	char		m_szSkin[0x100];
	LTBOOL		m_bDestroyed;		// 0, 1 once the destructor runs
	LTBOOL		m_b2cc;				// 1
	uint32		m_dw2d0;			// not set
};

// The property array is generated in props_dh.cpp and repeated here for the ClassDef's count
BEGIN_CLASS(CBomb)
	PropDef("Filename", 0, NOCOLOR, 0.0f, "Weapons\\Models\\w_bomb.ltb", 0x4014),
	PropDef("Skin", 0, NOCOLOR, 0.0f, "Weapons\\Textures\\w_bomb.dtx", 0x4000),
	PropDef("Scale", 1, LTVector(1.0f, 1.0f, 1.0f), 0.0f, (char*)0, 0x0),
	PropDef("FadeIn", 5, NOCOLOR, (float)0, (char*)0, 0x1),
	PropDef("FadeOut", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("FadeTime", 3, NOCOLOR, 1.5f, "", 0x0),
	PropDef("FadeStayTime", 3, NOCOLOR, 10.0f, "", 0x0),
	PropDef("FXObjectName", 0, NOCOLOR, 0.0f, "", 0x2000),
	PropDef("UseDLightFX", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("UseScaleFX", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("MoveToFloor", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("ActiveSound", 0, NOCOLOR, 0.0f, "Weapons\\Sound\\bomb_beep.wav", 0x4000),
	PropDef("DetonateSound", 0, NOCOLOR, 0.0f, "Weapons\\Sound\\bomb_explode.wav", 0x4000),
	PropDef("DisarmSound", 0, NOCOLOR, 0.0f, "Weapons\\Sound\\bomb_disarm.wav", 0x4000),
	PropDef("Sound Radius", 3, NOCOLOR, 50.0f, "", 0x0),
	PropDef("LifeTime", 3, NOCOLOR, 60.0f, "", 0x0),
	PropDef("StartOn", 5, NOCOLOR, (float)0, (char*)0, 0x0),
END_CLASS_DEFAULT(CBomb, GameBase, NULL, NULL)

// GameBase's slots 6 and 7, which gamebase_dh.h declares out of line
LTBOOL GameBase::HasSense(void* p)
{
	return LTFALSE;
}

void GameBase::SetForwardObject(HOBJECT hForward)
{
	m_hForward = hForward;
}

CBomb::CBomb() : GameBase(OT_MODEL)
{
	m_fStartTime = 0.0f;
	m_fbc = 3.0f;
	m_dw74 = 0;
	m_fb4 = 0.0f;
	m_fLifeTime = 20.0f;
	m_fSoundRadius = 50.0f;
	m_fc0 = 0.0f;
	m_bTicking = 0;
	m_dw78 = 1;
	m_fc4 = 0.0f;
	m_bRemoved = LTFALSE;
	m_dw80 = 0;
	m_fb8 = 1.0f;
	m_dw84 = 0;
	m_dw88 = 0;
	m_dw90 = 0;
	m_dw94 = 0;
	m_dw98 = 0;
	m_dw9c = 0;
	m_dw8c = 1;
	m_bDestroyed = LTFALSE;
	m_b2cc = LTTRUE;
	m_dwa0 = 0;
	m_dwFlags50 = 0xa00000;
	m_hstr3c = LTNULL;
	m_dw54 = 0;
	m_hstr30 = LTNULL;
	m_hstr34 = LTNULL;
	m_hstr38 = LTNULL;
	m_hstr44 = LTNULL;
	m_hstr48 = LTNULL;
	m_hBeepSound = LTNULL;
	m_hObj28 = LTNULL;
	m_vScale.Init(1.0f, 1.0f, 1.0f);
	m_vColor.Init(255.0f, 255.0f, 255.0f);
	m_hObj2c = LTNULL;
	m_dw24 = 0;
}

// As retail, each of the last three clears m_hstr34, not its own field
CBomb::~CBomb()
{
	m_bDestroyed = LTTRUE;

	if (m_hBeepSound)
	{
		g_pLTServer->KillSoundLoop(m_hBeepSound);
		m_hBeepSound = LTNULL;
	}
	if (m_hstr30)
	{
		g_pLTServer->FreeString(m_hstr30);
		m_hstr30 = LTNULL;
	}
	if (m_hstr38)
	{
		g_pLTServer->FreeString(m_hstr38);
		m_hstr38 = LTNULL;
	}
	if (m_hstr34)
	{
		g_pLTServer->FreeString(m_hstr34);
		m_hstr34 = LTNULL;
	}
	if (m_hstr3c)
	{
		g_pLTServer->FreeString(m_hstr3c);
		m_hstr34 = LTNULL;
	}
	if (m_hstr44)
	{
		g_pLTServer->FreeString(m_hstr44);
		m_hstr34 = LTNULL;
	}
	if (m_hstr48)
	{
		g_pLTServer->FreeString(m_hstr48);
		m_hstr34 = LTNULL;
	}
}

uint32 CBomb::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			ReadProp((ObjectCreateStruct*)pData);
			uint32 dwRet = GameBase::EngineMessageFn(messageID, pData, fData);
			PostPropRead((ObjectCreateStruct*)pData);
			return dwRet;
		}

		case MID_INITIALUPDATE:
		{
			InitialUpdate();
		}
		break;

		case MID_UPDATE:
		{
			Update();
		}
		break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

uint32 CBomb::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	if (messageID == MID_DAMAGE)
	{
		Detonate();
	}

	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

LTBOOL CBomb::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData) SetPropSource(pStruct->m_UserData);

	DH_GetPropHString("Filename", &m_hstr44);
	DH_GetPropHString("Skin", &m_hstr48);
	DH_GetPropVector("Scale", &m_vScale);
	DH_GetPropBool("FadeOut", (LTBOOL*)&m_dw8c);
	DH_GetPropReal("FadeTime", &m_fb8);
	DH_GetPropReal("FadeStayTime", &m_fbc);
	DH_GetPropHString("FXObjectName", &m_hstr3c);
	DH_GetPropBool("UseDLightFX", (LTBOOL*)&m_dw98);
	DH_GetPropBool("UseScaleFX", (LTBOOL*)&m_dw9c);
	DH_GetPropBool("MoveToFloor", (LTBOOL*)&m_dw78);
	DH_GetPropHString("ActiveSound", &m_hstr30);
	DH_GetPropHString("DetonateSound", &m_hstr38);
	DH_GetPropHString("DisarmSound", &m_hstr34);
	DH_GetPropReal("Sound Radius", &m_fSoundRadius);
	DH_GetPropReal("LifeTime", &m_fLifeTime);
	DH_GetPropBool("StartOn", (LTBOOL*)&m_dw74);

	if (pStruct->m_UserData) SetPropSource(0);

	return LTTRUE;
}

// The model, skin and three sounds are fixed here, whatever the properties
// said; the sounds overwrite the strings ReadProp made without freeing them.
void CBomb::PostPropRead(ObjectCreateStruct* pStruct)
{
	if (!pStruct) return;

	SAFE_STRCPY(m_szModel, "Weapons\\Models\\w_bomb.ltb");
	SAFE_STRCPY(m_szSkin, "Weapons\\Textures\\w_bomb.dtx");

	m_hstr30 = g_pLTServer->CreateString("Weapons\\Sound\\bomb_beep.wav");
	m_hstr38 = g_pLTServer->CreateString("Weapons\\Sound\\bomb_explode.wav");
	m_hstr34 = g_pLTServer->CreateString("Weapons\\Sound\\bomb_disarm.wav");

	SAFE_STRCPY(pStruct->m_Filename, m_szModel);
	SAFE_STRCPY(pStruct->m_SkinNames[0], m_szSkin);

	pStruct->m_ObjectType = OT_MODEL;
	pStruct->m_Flags = (pStruct->m_Flags & ~0x2000) | 0x18001;
	m_dwFlags50 |= pStruct->m_Flags;
}

// The flags PostPropRead gathered, the color scaled to 0..1, the scale, the dims of the current animation,
// the floor, the "Flare" socket and the flare effect.
void CBomb::InitialUpdate()
{
	uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
	g_pLTServer->SetObjectFlags(m_hObject, dwFlags | m_dwFlags50);

	LTFLOAT r = m_vColor.x *= 0.003921569f;
	LTFLOAT g = m_vColor.y *= 0.003921569f;
	LTFLOAT b = m_vColor.z *= 0.003921569f;
	g_pLTServer->SetObjectColor(m_hObject, r, g, b, 1.0f);
	g_pLTServer->ScaleObject(m_hObject, &m_vScale);

	LTVector vDims;
	g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, g_pLTServer->GetModelAnimation(m_hObject));
	g_pLTServer->SetObjectDims(m_hObject, &vDims);

	if (m_dw78)
	{
		MoveObjectToFloor(m_hObject);
	}

	g_pLTServer->GetModelLT()->GetSocket(m_hObject, "Flare", (HMODELSOCKET&)m_dw54);
	m_dw98 = 0;
	g_pLTServer->SetObjectUserFlags(m_hObject, 0x100000);
	CreateFlareFX();
	g_pLTServer->SetNextUpdate(m_hObject, 0.001f);
}

// After a load a ticking bomb restarts its sound and effect and tells the effect the time left;
// "StartOn" starts the timer. Once detonated, the player is damaged after half a second
// and the bomb fades and is removed after five.
void CBomb::Update()
{
	if (!g_nDHBombs) return;

	g_pLTServer->SetNextUpdate(m_hObject, 0.5f);
	LTFLOAT fTime = g_pLTServer->GetTime();

	if (m_dw24)
	{
		m_dw24 = 0;

		if (m_bTicking)
		{
			m_bTicking = LTTRUE;
			PlayBombSound(m_hstr30, LTTRUE);
			StartFX();
		}

		SetFXLifeTime(m_fStartTime + m_fLifeTime - fTime);
	}

	if (m_dw74)
	{
		m_bTicking = LTTRUE;
		StartTicking();
		m_dw74 = 0;
	}

	if (!m_dw88) return;

	m_fc0 = fTime - m_fb4;

	if (m_fc0 > 0.5f && !m_dwa0)
	{
		DamagePlayer();
		m_fc4 = g_pLTServer->GetTime();
	}

	if (m_fc0 > 5.0 && m_dwa0)
	{
		StartFade();
		Remove();
	}
}

// "TIMES_UP" and MID_DAMAGE: an explosion at the bomb, the effect removed,
// the model hidden, the explosion sound, the FX object triggered and the
// explosion effect sent.
void CBomb::Detonate()
{
	if (!g_nDHBombs || m_dw88) return;

	m_bTicking = LTFALSE;

	if (m_hBeepSound)
	{
		g_pLTServer->KillSoundLoop(m_hBeepSound);
		m_hBeepSound = LTNULL;
	}

	m_dw88 = LTTRUE;

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	CreateExplosion(vPos, LTVector(0.0f, 0.0f, 0.0f));
	RemoveFX();

	uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
	g_pLTServer->SetObjectFlags(m_hObject, dwFlags & ~FLAG_VISIBLE);

	m_fSoundRadius = 25000.0f;
	PlayBombSound(m_hstr38, LTFALSE);
	TriggerFXObject();
	CreateExplosionFX();
	m_fb4 = g_pLTServer->GetTime();
}
// ACTIVATE: only when not already ticking, disarmed or done
LTBOOL CBomb::Activate()
{
	if (m_dw88 || m_bTicking || m_dw90) return LTFALSE;

	if (m_hBeepSound)
	{
		g_pLTServer->KillSoundLoop(m_hBeepSound);
		m_hBeepSound = LTNULL;
	}

	StartTicking();
	return LTTRUE;
}

void CBomb::StartTicking()
{
	m_bTicking = LTTRUE;
	m_fStartTime = g_pLTServer->GetTime();
	PlayBombSound(m_hstr30, LTTRUE);
	StartFX();
}

// The detonation sound is played local and at priority 2; the others are 3D
// and attached, with radii 300/10. A looping sound's handle is kept in
// m_hBeepSound.
void CBomb::PlayBombSound(HSTRING hstrSound, LTBOOL bLoop)
{
	if (!hstrSound) return;

	char* szSound = g_pLTServer->GetStringData(hstrSound);
	char* szDetonate = g_pLTServer->GetStringData(m_hstr38);
	if (!szSound) return;

	PlaySoundInfo playSoundInfo;
	memset(&playSoundInfo, 0, sizeof(PlaySoundInfo));

	playSoundInfo.m_dwFlags = (_stricmp(szSound, szDetonate) ? (PLAYSOUND_ATTACHED | PLAYSOUND_3D) : 0) | PLAYSOUND_GETHANDLE;
	if (bLoop)
	{
		playSoundInfo.m_dwFlags |= PLAYSOUND_LOOP;
	}

	strncpy(playSoundInfo.m_szSoundName, szSound, _MAX_PATH);
	playSoundInfo.m_hObject = m_hObject;

	if (!_stricmp(szSound, szDetonate))
	{
		playSoundInfo.m_nPriority = 2;
		DH_PlaySound(&playSoundInfo, 2);
	}
	else
	{
		playSoundInfo.m_fOuterRadius = 300.0f;
		playSoundInfo.m_fInnerRadius = 10.0f;
		playSoundInfo.m_nPriority = 1;
		DH_PlaySound(&playSoundInfo, 0);
	}

	if (bLoop)
	{
		m_hBeepSound = playSoundInfo.m_hSound;
	}
	else
	{
		m_hBeepSound = LTNULL;
	}
}
// The four effect messages go to every client as the special effect message: the effect id, the bomb and a command string

// An Explosion object at vPos facing vDir, set up as ammo 9 fired by the bomb
void CBomb::CreateExplosion(LTVector vPos, LTVector vDir)
{
	HCLASS hClass = g_pLTServer->GetClass("Explosion");
	if (!hClass) return;

	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);

	theStruct.m_Pos = vPos;

	LTRotation rRot;
	g_pLTServer->AlignRotation(&rRot, &vDir, &vDir);
	theStruct.m_Rotation = rRot;

	Explosion* pExplosion = (Explosion*)g_pLTServer->CreateObject(hClass, &theStruct);
	if (pExplosion)
	{
		pExplosion->Setup(m_hObject, 9, -1, LTNULL);
	}
}

// The bomb's special effect message for its flare
void CBomb::CreateFlareFX()
{
	HSTRING hstrFX = g_pLTServer->CreateString("Flare");
	HMESSAGEWRITE hMessage = g_pLTServer->StartSpecialEffectMessage(this);
	g_pLTServer->WriteToMessageByte(hMessage, 0x30);
	g_pLTServer->WriteToMessageHString(hMessage, hstrFX);
	g_pLTServer->WriteToMessageByte(hMessage, (uint8)m_dw9c);
	g_pLTServer->WriteToMessageDWord(hMessage, 0x14);
	g_pLTServer->WriteToMessageByte(hMessage, (uint8)m_dw98);
	g_pLTServer->WriteToMessageDWord(hMessage, 3);
	g_pLTServer->WriteToMessageFloat(hMessage, m_fLifeTime);
	g_pLTServer->EndMessage2(hMessage, 2);
	g_pLTServer->FreeString(hstrFX);
}

// "ON"
void CBomb::StartFX()
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0xe7);
	g_pLTServer->WriteToMessageByte(hMessage, 0x30);
	g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
	HSTRING hstrMsg = g_pLTServer->CreateString("ON");
	g_pLTServer->WriteToMessageHString(hMessage, hstrMsg);
	g_pLTServer->EndMessage2(hMessage, 2);
	g_pLTServer->FreeString(hstrMsg);
}

// "LIFETIME %0.3f"
void CBomb::SetFXLifeTime(LTFLOAT fLifeTime)
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0xe7);
	g_pLTServer->WriteToMessageByte(hMessage, 0x30);
	g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
	char szMsg[100];
	sprintf(szMsg, "LIFETIME %0.3f", fLifeTime);
	HSTRING hstrMsg = g_pLTServer->CreateString(szMsg);
	g_pLTServer->WriteToMessageHString(hMessage, hstrMsg);
	g_pLTServer->EndMessage2(hMessage, 2);
	g_pLTServer->FreeString(hstrMsg);
}

// "OFF"
void CBomb::StopFX()
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0xe7);
	g_pLTServer->WriteToMessageByte(hMessage, 0x30);
	g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
	HSTRING hstrMsg = g_pLTServer->CreateString("OFF");
	g_pLTServer->WriteToMessageHString(hMessage, hstrMsg);
	g_pLTServer->EndMessage2(hMessage, 2);
	g_pLTServer->FreeString(hstrMsg);
}

// "REMOVE"
void CBomb::RemoveFX()
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0xe7);
	g_pLTServer->WriteToMessageByte(hMessage, 0x30);
	g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
	HSTRING hstrMsg = g_pLTServer->CreateString("REMOVE");
	g_pLTServer->WriteToMessageHString(hMessage, hstrMsg);
	g_pLTServer->EndMessage2(hMessage, 2);
	g_pLTServer->FreeString(hstrMsg);
}

// DEACTIVATE and CLIP: only while ticking and neither detonated nor already disarmed.
// The disarm sound, the "Dead" animation and the defused event.
LTBOOL CBomb::Deactivate()
{
	if (m_dw88 || !m_bTicking || m_dw90) return LTFALSE;

	if (m_hBeepSound)
	{
		g_pLTServer->KillSoundLoop(m_hBeepSound);
		m_hBeepSound = LTNULL;
	}

	PlayBombSound(m_hstr34, LTFALSE);
	m_dw90 = LTTRUE;

	HMODELANIM hAnim = g_pLTServer->GetAnimIndex(m_hObject, "Dead");
	ILTModel* pModelLT = g_pLTServer->GetModelLT();
	LTAnimTracker* pTracker;
	pModelLT->GetMainTracker(m_hObject, pTracker);
	pModelLT->SetCurAnim(pTracker, hAnim);
	pModelLT->SetLooping(pTracker, LTTRUE);
	pModelLT->ResetAnim(pTracker);

	StopTicking();
	return LTTRUE;
}

// Stops the timer and tells "Autorun" which of the seven named bombs was
// defused ("Event Bomb<n>Defused 1"); a bomb of any other name sends nothing.
void CBomb::StopTicking()
{
	if (m_hBeepSound)
	{
		g_pLTServer->KillSoundLoop(m_hBeepSound);
		m_hBeepSound = LTNULL;
	}

	m_bTicking = LTFALSE;
	StopFX();

	char* szName = g_pLTServer->GetObjectName(m_hObject);
	if (!_stricmp(szName, "Bomb1"))
	{
		char szMsg[50];
		strcpy(szMsg, "Event Bomb1Defused 1");
		SendTriggerMsgToObjects(this, "Autorun", szMsg);
	}
	else if (!_stricmp(szName, "Bomb2"))
	{
		char szMsg[50];
		strcpy(szMsg, "Event Bomb2Defused 1");
		SendTriggerMsgToObjects(this, "Autorun", szMsg);
	}
	else if (!_stricmp(szName, "Bomb3"))
	{
		char szMsg[50];
		strcpy(szMsg, "Event Bomb3Defused 1");
		SendTriggerMsgToObjects(this, "Autorun", szMsg);
	}
	else if (!_stricmp(szName, "Bomb4"))
	{
		char szMsg[50];
		strcpy(szMsg, "Event Bomb4Defused 1");
		SendTriggerMsgToObjects(this, "Autorun", szMsg);
	}
	else if (!_stricmp(szName, "Bomb5"))
	{
		char szMsg[50];
		strcpy(szMsg, "Event Bomb5Defused 1");
		SendTriggerMsgToObjects(this, "Autorun", szMsg);
	}
	else if (!_stricmp(szName, "Bomb6"))
	{
		char szMsg[50];
		strcpy(szMsg, "Event Bomb6Defused 1");
		SendTriggerMsgToObjects(this, "Autorun", szMsg);
	}
	else if (!_stricmp(szName, "Bomb7"))
	{
		char szMsg[50];
		strcpy(szMsg, "Event Bomb7Defused 1");
		SendTriggerMsgToObjects(this, "Autorun", szMsg);
	}
}

// Sends "ON" to the object named by "FXObjectName"
void CBomb::TriggerFXObject()
{
	if (!m_hstr3c) return;

	char* pName = g_pLTServer->GetStringData(m_hstr3c);

	ObjArray<HOBJECT, 1> objArray;
	g_pLTServer->FindNamedObjects(pName, objArray, LTNULL);

	if (objArray.NumObjects())
	{
		HOBJECT hObj = objArray.GetObject(0);
		HSTRING hstrMsg = g_pLTServer->CreateString("ON");
		SendTriggerMsgToObject(this, hObj, hstrMsg);
		g_pLTServer->FreeString(hstrMsg);
	}
}

// An instant special effect at the bomb
void CBomb::CreateExplosionFX()
{
	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	LTRotation rRot;
	g_pLTServer->GetObjectRotation(m_hObject, &rRot);

	HMESSAGEWRITE hMsg = g_pLTServer->StartInstantSpecialEffectMessage(&vPos);
	g_pLTServer->WriteToMessageByte(hMsg, 0x24);
	g_pLTServer->WriteToMessageByte(hMsg, 0xe);
	g_pLTServer->WriteToMessageFloat(hMsg, 1000000.0f);
	g_pLTServer->WriteToMessageVector(hMsg, &vPos);
	g_pLTServer->WriteToMessageRotation(hMsg, &rRot);
	g_pLTServer->WriteToMessageObject(hMsg, m_hObject);
	g_pLTServer->EndMessage2(hMsg, 2);
}

// "FadeOut": the screen fade effect (as CMultiTrigger::DoFade) over "FadeTime" from 1 to 0, held for "FadeStayTime"
void CBomb::StartFade()
{
	if (!m_dw8c) return;

	m_dw80 = LTTRUE;

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	HMESSAGEWRITE hMsg = g_pLTServer->StartInstantSpecialEffectMessage(&vPos);
	g_pLTServer->WriteToMessageByte(hMsg, 0x2f);
	g_pLTServer->WriteToMessageFloat(hMsg, m_fb8);
	g_pLTServer->WriteToMessageFloat(hMsg, 1.0f);
	g_pLTServer->WriteToMessageFloat(hMsg, 0.0f);
	g_pLTServer->WriteToMessageFloat(hMsg, m_fbc);
	g_pLTServer->WriteToMessageByte(hMsg, 0);
	g_pLTServer->WriteToMessageByte(hMsg, (uint8)m_dw8c);
	g_pLTServer->WriteToMessageByte(hMsg, 0);
	g_pLTServer->EndMessage2(hMsg, 2);
}

// 1000 damage of type 7 to the player, at the player's position, scaled by 10
LTBOOL CBomb::DamagePlayer()
{
	if (!g_hDHPlayerObject) return LTFALSE;

	DamageStruct damage;
	damage.eType = (DamageType)7;
	damage.hDamager = m_hObject;
	damage.vPos = g_vDHInvalidPos;
	damage.fDamage = 1000.0f;
	damage.fScale = 10.0f;
	damage.DoDamage(this, g_hDHPlayerObject);

	m_dwa0 = LTTRUE;
	return LTTRUE;
}

void CBomb::Remove()
{
	if (m_bRemoved) return;

	if (m_hBeepSound)
	{
		g_pLTServer->KillSoundLoop(m_hBeepSound);
		m_hBeepSound = LTNULL;
	}

	g_pLTServer->RemoveObject(m_hObject);
	m_bRemoved = LTTRUE;
}

static char* s_szDeactivate = "DEACTIVATE";
static char* s_szActivate = "ACTIVATE";
static char* s_szTimesUp = "TIMES_UP";

void CBomb::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	ConParse parse;
	parse.Init((char*)szMsg);
	ILTCommon* pCommon = g_pLTServer->Common();

	if (!pCommon) return;

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0])
		{
			if (!_stricmp(parse.m_Args[0], s_szDeactivate)) Deactivate();
			if (!_stricmp(parse.m_Args[0], "CLIP")) Deactivate();
			if (!_stricmp(parse.m_Args[0], s_szActivate)) Activate();
			if (!_stricmp(parse.m_Args[0], s_szTimesUp)) Detonate();
		}
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

// The members after the first byte of m_dw4c are saved raw
void CBomb::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);

	// By its members, because the 32-bit offsets move on x64
	hWrite->WriteRaw((uint8*)&m_dw4c + 1, (uint8*)(&m_dw2d0) - (uint8*)((uint8*)&m_dw4c + 1));
	hWrite->WriteObject(m_hObj28);
	hWrite->WriteObject(m_hObj2c);
	hWrite->WriteHString(m_hstr30);
	hWrite->WriteHString(m_hstr34);
	hWrite->WriteHString(m_hstr38);
	hWrite->WriteHString(m_hstr3c);
	hWrite->WriteHString(m_hstr44);
	hWrite->WriteHString(m_hstr48);
}

void CBomb::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);

	// By its members, because the 32-bit offsets move on x64
	hRead->ReadRawFL((uint8*)&m_dw4c + 1, (uint8*)(&m_dw2d0) - (uint8*)((uint8*)&m_dw4c + 1));
	hRead->ReadObjectFL(m_hObj28);
	hRead->ReadObjectFL(m_hObj2c);
	hRead->ReadHStringFL(m_hstr30);
	hRead->ReadHStringFL(m_hstr34);
	hRead->ReadHStringFL(m_hstr38);
	hRead->ReadHStringFL(m_hstr3c);
	hRead->ReadHStringFL(m_hstr44);
	hRead->ReadHStringFL(m_hstr48);

	m_dw24 = 1;
}

