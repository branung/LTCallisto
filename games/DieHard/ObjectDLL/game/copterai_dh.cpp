// CopterAI, the police helicopter NOLF does not have: a GameBase with attachments, a rotor blur prop,
// a spotlight the client drives through special effect messages, the rotor sound, and its flight and gun code.

#include "gamebase_dh.h"
#include "proplist_dh.h"
#include "iaggregate.h"
#include <string.h>
#include <math.h>

#define DH_DEG2RAD(x)	(((x)*MATH_PI)/180.0f)

// Unit vectors the flight code uses
LTVector g_vDHCopterRight(1.0f, 0.0f, 0.0f);
LTVector g_vDHCopterUp(0.0f, 1.0f, 0.0f);
static LTVector s_vDH_Down(0.0f, -1.0f, 0.0f);

// ----------------------------------------------------------------------- //
// What the unit calls and does not define.

// Plays a sound described by a PlaySoundInfo
LTRESULT DH_PlaySound(PlaySoundInfo* pInfo, int bAlert);	// ai_nodemgr_dh.cpp

int DH_GetDifficulty();
void DH_SendSFXString(HOBJECT hObj, int nPos, const char* szMsg, HOBJECT hTarget);
void DH_AttachWeapon(class CAttachments* pAttach, const char* szWeapon, int nPos);
class CAttachments* DH_CreateVehicleAttachments(IAggregate** ppAggregate);

extern LTFLOAT g_fDHCopterScale;

#include "dh/Attachments.h"	// CAttachments
#include "dh/Weapon_dh.h"	// WFireInfo


// ----------------------------------------------------------------------- //

#include "copterai_dh.h"

CopterAI* g_pCopterAI;

BEGIN_CLASS(CopterAI)
END_CLASS_DEFAULT(CopterAI, GameBase, LTNULL, LTNULL)

// The copter's scale: the model, the rotor sound's radii, and every distance and speed of the flight
LTFLOAT g_fDHCopterScale = 0.5f;

CopterAI::CopterAI() : GameBase(OT_MODEL)
{
	g_pCopterAI = this;
	m_pAttachments = LTNULL;
	m_pAggregate = LTNULL;
	m_hRotorSound = LTNULL;
	m_bFirstUpdate = LTTRUE;
}

CopterAI::~CopterAI()
{
}

uint32 CopterAI::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_INITIALUPDATE:
		{
			GameBase::EngineMessageFn(MID_INITIALUPDATE, pData, fData);
			InitialUpdate(pData, fData);
			g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
			return 1;
		}

		case MID_UPDATE:
		{
			if (m_bFirstUpdate)
			{
				m_bFirstUpdate = LTFALSE;
				PlayRotorSound();
				CreateBlur();
				m_bSpotlightOn = LTFALSE;
				SetSpotlight(LTTRUE);
			}
			else if (m_bLoaded)
			{
				PlayRotorSound();
				m_pAttachments->Init(this);
				DH_AttachWeapon(m_pAttachments, "M60", 0x33);
				SendCreateMsg();

				LTBOOL bOn = m_bSpotlightOn;
				m_bSpotlightOn = LTFALSE;
				SetSpotlight(bOn);

				SendSpotState();
				m_bLoaded = LTFALSE;
			}

			Update();
			g_pLTServer->SetNextUpdate(m_hObject, 0.01f);
			return 1;
		}

		case MID_PRECREATE:
		{
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;

			memset(pStruct->m_SkinNames, 0, sizeof(pStruct->m_SkinNames));
			strcpy(pStruct->m_Filename, "Props\\Models\\vehicles\\huey.ltb");
			strcpy(pStruct->m_SkinNames[0], "Props\\Textures\\vehicles\\huey_blades01.dtx");
			strcpy(pStruct->m_SkinNames[1], "Props\\Textures\\vehicles\\huey_body01.dtx");
			strcpy(pStruct->m_SkinNames[2], "Props\\Textures\\vehicles\\huey_door01.dtx");
			strcpy(pStruct->m_SkinNames[3], "Props\\Textures\\vehicles\\machinegun_mount.dtx");
			strcpy(pStruct->m_SkinNames[4], "Characters\\Textures\\pilot_body.dtx");
			strcpy(pStruct->m_SkinNames[5], "Characters\\Textures\\pilot_head.dtx");
			pStruct->m_Flags |= 0x200101;
			pStruct->m_Scale.Init(g_fDHCopterScale, g_fDHCopterScale, g_fDHCopterScale);

			if (!m_pAttachments)
			{
				m_pAttachments = DH_CreateVehicleAttachments(&m_pAggregate);
				AddAggregate(m_pAggregate);
			}
		}
		break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

// The first update, unless restored from a save: home is where it starts,
// the flight constants are scaled, the attack box and the no-fly box are
// fixed numbers (the one level's), the difficulty tables are 1, 1, 30, 2
// and 20 degrees, and it holds its fire until a script says otherwise.
void CopterAI::InitialUpdate(void* pData, LTFLOAT fData)
{
	if (fData == INITIALUPDATE_SAVEGAME) return;

	m_nMoveState = 1;
	m_nTurnState = 1;

	g_pLTServer->GetObjectPos(m_hObject, &m_vHome);
	m_vPos = m_vHome;
	m_vVel.Init(0.0f, 0.0f, 0.0f);

	m_fYaw = 0.0f;
	m_fYawRate = 0.0f;
	m_fYawBase = 0.0f;

	m_fSwayMass = g_fDHCopterScale * 100000.0f;
	m_vSwayVel.Init(0.0f, g_fDHCopterScale * -500.0f, 0.0f);
	m_fSwayLen = 300.0f * g_fDHCopterScale;
	m_vSway = m_vPos - g_vDHCopterUp * m_fSwayLen;

	m_nFiring = 0;
	m_nShots = 0;
	m_fNextShot = 0.0f;
	m_nMaxShots = 0;
	m_fSpread = 0.0f;
	m_fSpreadDecay = 0.0f;

	m_vRange.Init(750.0f, 1000.0f, 1250.0f);
	m_vHeight.Init(300.0f, 600.0f, 1900.0f);

	m_fLastThink = 0.0f;
	m_nAttackState = 0;
	m_fYawOffset = MATH_PI / 2.0f;

	m_vNoFlyMin.Init(-3488.0f, -2064.0f, -2400.0f);
	m_vNoFlyMax.Init(-104.0f, -1640.0f, 984.0f);
	m_vBoundsMin.Init(-4528.0f, -2064.0f, -3440.0f);
	m_vBoundsMax.Init(936.0f, -576.0f, 2024.0f);

	m_bLoaded = LTFALSE;
	m_hSpotTarget = LTNULL;
	m_nSpotMode = 0;

	m_afYawAccel[0] = m_afYawAccel[1] = m_afYawAccel[2] = 1.0f;
	m_afSpeed[0] = m_afSpeed[1] = m_afSpeed[2] = 1.0f;
	m_af1ac[0] = m_af1ac[1] = m_af1ac[2] = 30.0f;
	m_afThink[0] = m_afThink[1] = m_afThink[2] = 2.0f;
	m_afFireCone[0] = m_afFireCone[1] = m_afFireCone[2] = 20.0f;

	m_nDifficulty = DH_GetDifficulty();
	m_bHoldFire = LTTRUE;

	DH_AttachWeapon(m_pAttachments, "M60", 0x33);
	SendCreateMsg();
}

// Tells the client the copter is here
void CopterAI::SendCreateMsg()
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartSpecialEffectMessage(this);
	g_pLTServer->WriteToMessageByte(hMessage, 0x33);
	g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
}

// Turns the spotlight on (a CSimpleModel with spotlight.ltb and a lens-flare
// ScaleSprite, both on the "Spot_Light" socket) or off (both removed).
LTBOOL CopterAI::SetSpotlight(LTBOOL bOn)
{
	LTBOOL bWasOn = m_bSpotlightOn;
	m_bSpotlightOn = bOn;

	if (bWasOn)
	{
		if (!bOn)
		{
			if (m_pSpotlight)
			{
				g_pLTServer->RemoveObject(m_pSpotlight->m_hObject);
				m_pSpotlight = LTNULL;
			}

			if (m_pSpotlight2)
			{
				g_pLTServer->RemoveObject(m_pSpotlight2->m_hObject);
				m_pSpotlight2 = LTNULL;
			}

			m_bSpotlightOn = LTFALSE;
			DH_SendSFXString(m_hObject, 0x33, "SPOT OFF", LTNULL);
		}
	}
	else if (bOn)
	{
		LTVector vPos(0.0f, 0.0f, 0.0f);
		LTRotation rRot(0.0f, 0.0f, 0.0f, 1.0f);
		HATTACHMENT hAttachment;

		ObjectCreateStruct theStruct;

		HCLASS hClass = g_pLTServer->GetClass("CSimpleModel");

		INIT_OBJECTCREATESTRUCT(theStruct);
		theStruct.m_ObjectType = OT_MODEL;
		theStruct.m_Flags = 0x201;
		theStruct.m_Flags2 = 4;
		theStruct.m_Pos.Init(0.0f, 0.0f, 0.0f);
		theStruct.m_Scale.Init(0.7f, 0.5f, 0.7f);

		{
			DHPropListBuilder propList;
			propList.Add(DHPropValue("ModelFile", "Props\\Models\\spotlight\\spotlight.ltb", 0));
			propList.Add(DHPropValue("SkinFile", "Props\\Textures\\misc\\spotlight\\spotlight.dtx", 0));

			theStruct.m_UserData = (uint32)(uintptr_t)&propList;
			m_pSpotlight = g_pLTServer->CreateObject(hClass, &theStruct);
			if (!m_pSpotlight) return LTFALSE;

			g_pLTServer->SetObjectColor(m_pSpotlight->m_hObject, 1.0f, 1.0f, 1.0f, 0.5f);
			LTRESULT dRes = g_pLTServer->CreateAttachment(m_hObject, m_pSpotlight->m_hObject, "Spot_Light", &vPos, &rRot, &hAttachment);
			if (dRes != LT_OK)
			{
				return LTFALSE;
			}
		}

		hClass = g_pLTServer->GetClass("ScaleSprite");
		INIT_OBJECTCREATESTRUCT(theStruct);

		{
			DHPropListBuilder propList;
			propList.Add(DHPropValue("Filename", "Textures\\FX\\Sprites\\lensflare06.spr", 0));
			propList.Add(DHPropValue("ScaleX", 0.12f));
			propList.Add(DHPropValue("ScaleY", 0.1f));
			propList.Add(DHPropValue("Rotatable", 0));
			propList.Add(DHPropValue("Glow", 1));
			propList.Add(DHPropValue("ZBias", 0));
			propList.Add(DHPropValue("YRot", 0));
			propList.Add(DHPropValue("Multiply", 0));
			propList.Add(DHPropValue("Additive", 0));

			theStruct.m_UserData = (uint32)(uintptr_t)&propList;
			m_pSpotlight2 = g_pLTServer->CreateObject(hClass, &theStruct);
			if (!m_pSpotlight2) return LTFALSE;

			g_pLTServer->SetObjectColor(m_pSpotlight2->m_hObject, 1.0f, 1.0f, 1.0f, 0.99f);
			LTRESULT dRes = g_pLTServer->CreateAttachment(m_hObject, m_pSpotlight2->m_hObject, "Spot_Light", &vPos, &rRot, &hAttachment);
			if (dRes != LT_OK)
			{
				return LTFALSE;
			}

			DH_SendSFXString(m_hObject, 0x33, "SPOT ON", LTNULL);
		}
	}

	return LTTRUE;
}

LTBOOL CopterAI::CreateBlur()
{
	LTVector vPos(0.0f, 0.0f, 0.0f);
	LTRotation rRot(0.0f, 0.0f, 0.0f, 1.0f);

	ObjectCreateStruct theStruct;

	HCLASS hClass = g_pLTServer->GetClass("CProp");

	INIT_OBJECTCREATESTRUCT(theStruct);

	DHPropListBuilder propList;

	propList.Add(DHPropValue("Type", "Cine Rotorblade Blur", 0));

	theStruct.m_UserData = (uint32)(uintptr_t)&propList;
	m_pBlur = g_pLTServer->CreateObject(hClass, &theStruct);
	if (!m_pBlur) return LTFALSE;

	HATTACHMENT hAttachment;
	LTRESULT dRes = g_pLTServer->CreateAttachment(m_hObject, m_pBlur->m_hObject, "Blur", &vPos, &rRot, &hAttachment);
	if (dRes != LT_OK) return LTFALSE;

	return LTTRUE;
}

void CopterAI::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the 32-bit offsets move on x64
	hWrite->WriteRaw(m_b39, (uint8*)(m_Pad1d4) - (uint8*)(m_b39));
	hWrite->WriteObject(m_hSpotTarget);
}

void CopterAI::SendSpotState()
{
	if (m_nSpotMode == 0) DH_SendSFXString(m_hObject, 0x33, "SPOT IDLE", LTNULL);
	else if (m_nSpotMode == 1) DH_SendSFXString(m_hObject, 0x33, "SPOT TRACK", m_hSpotTarget);
	else if (m_nSpotMode == 2) DH_SendSFXString(m_hObject, 0x33, "SPOT TRACK FAST", m_hSpotTarget);
	else if (m_nSpotMode == 3) DH_SendSFXString(m_hObject, 0x33, "SPOT PAN LEFT RIGHT", LTNULL);
	else if (m_nSpotMode == 4) DH_SendSFXString(m_hObject, 0x33, "SPOT PAN UP DOWN", LTNULL);
	else if (m_nSpotMode == 5) DH_SendSFXString(m_hObject, 0x33, "SPOT PAN RANDOM", LTNULL);
}

void CopterAI::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the 32-bit offsets move on x64
	hRead->ReadRawFL(m_b39, (uint8*)(m_Pad1d4) - (uint8*)(m_b39));
	hRead->ReadObjectFL(m_hSpotTarget);
	m_bLoaded = LTTRUE;
}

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

void DH_AIDetach(CAttachments* pAttach, const char* szPosition);
LTRESULT FindNamedObject(const char* szName, HOBJECT& hObject, LTBOOL bMultipleOkay);

// The script's commands (slot 4): the first item names one. "goto" and
// "ygoto" fly and turn to a point or yaw (degrees), "stop" and "ystop" hold,
// "fire" starts a burst of n shots, "scripted" holds fire, the spot_ items
// switch and aim the spotlight, and the rest set the ranges, the boxes and
// the difficulty tables (each a vector: easy, medium, hard).
LTBOOL CopterAI::DH_SetProps(DHPropList* pPropList)
{
	DHPropItem* pItem = pPropList->GetItem(0);
	if (pItem)
	{
		char* szName = pItem->m_szName;

		if (!_stricmp(szName, "goto"))
		{
			FlyTo(&pItem->m_vVec);
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "ygoto"))
		{
			m_fYawTarget = DH_DEG2RAD(pItem->GetReal());
			m_nTurnState = 3;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "ystop"))
		{
			m_nTurnState = 0;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "stop"))
		{
			m_nMoveState = 0;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "dropweapon"))
		{
			DH_AIDetach(m_pAttachments, "RightHand");
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "scale"))
		{
			g_fDHCopterScale = pItem->GetReal();
			LTVector vScale(g_fDHCopterScale, g_fDHCopterScale, g_fDHCopterScale);
			g_pLTServer->ScaleObject(m_hObject, &vScale);
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "fire"))
		{
			int nShots = DH_ItemInt(pItem);
			m_nShots = 0;
			m_nFiring = 1;
			m_nMaxShots = nShots;
			m_fSpread = 200.0f;
			m_fNextShot = 0.0f;
			m_fSpreadDecay = 300.0f;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "horrange"))
		{
			m_vRange = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "spot_active"))
		{
			SetSpotlight(DH_ItemBool(pItem));
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "spot_idle"))
		{
			m_nSpotMode = 0;
			SendSpotState();
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "spot_track1"))
		{
			m_nSpotMode = 1;
			FindNamedObject(pItem->GetString(), m_hSpotTarget, LTTRUE);
			goto SendSpot;
		}
		if (!_stricmp(szName, "spot_track2"))
		{
			m_nSpotMode = 2;
			FindNamedObject(pItem->GetString(), m_hSpotTarget, LTTRUE);
SendSpot:
			SendSpotState();
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "spot_pan1"))
		{
			m_nSpotMode = 3;
			SendSpotState();
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "spot_pan2"))
		{
			m_nSpotMode = 4;
			SendSpotState();
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "spot_pan3"))
		{
			m_nSpotMode = 5;
			SendSpotState();
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "verrange"))
		{
			m_vHeight = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "world_in_min"))
		{
			m_vBoundsMin = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "world_in_max"))
		{
			m_vBoundsMax = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "world_out_min"))
		{
			m_vNoFlyMin = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "world_out_max"))
		{
			m_vNoFlyMax = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "scripted"))
		{
			m_bHoldFire = DH_ItemBool(pItem);
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "yaw_speed_factor"))
		{
			*(LTVector*)m_afYawAccel = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "pos_speed_factor"))
		{
			*(LTVector*)m_afSpeed = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "think_period"))
		{
			*(LTVector*)m_afThink = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "perturb"))
		{
			*(LTVector*)m_af1ac = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
		if (!_stricmp(szName, "can_fire_angle"))
		{
			*(LTVector*)m_afFireCone = pItem->m_vVec;
			return GameBase::DH_SetProps(pPropList);
		}
	}

	return GameBase::DH_SetProps(pPropList);
}

void CopterAI::PlayRotorSound()
{
	PlaySoundInfo playSoundInfo;
	PLAYSOUNDINFO_INIT(playSoundInfo);

	playSoundInfo.m_dwFlags = PLAYSOUND_3D | PLAYSOUND_LOOP | PLAYSOUND_ATTACHED;
	strcpy(playSoundInfo.m_szSoundName, "Props\\Sound\\heli2.wav");
	playSoundInfo.m_hObject = m_hObject;
	playSoundInfo.m_nPriority = 1;
	playSoundInfo.m_fOuterRadius = g_fDHCopterScale * 5000.0f;
	playSoundInfo.m_fInnerRadius = g_fDHCopterScale * 300.0f;

	DH_PlaySound(&playSoundInfo, 0);
	m_hRotorSound = playSoundInfo.m_hSound;
}

// ----------------------------------------------------------------------- //
// The update: flight, turning, the hanging sway that tilts the body, the gun and the attack decisions.
// g_vDHInvalidPos is what the copter circles, faces and shoots at, so here it is the player's position.

LTFLOAT GetRandom(LTFLOAT fMin, LTFLOAT fMax);
LTFLOAT DH_WrapAngle(LTFLOAT fAngle);
LTFLOAT DH_VectorYaw(LTVector* pvDir);
LTFLOAT DH_AngleDiff(LTFLOAT fA, LTFLOAT fB);
LTBOOL DH_AIHasWeapon(void* pAttachments);
int DH_AIFire(void* pAttachments, WFireInfo* pInfo, int bFire);
LTBOOL DH_AIFireDone(int nResult);
bool DH_SightFilterFn(HOBJECT hObj, void* pUserData);		// characterai_dh.cpp

extern LTVector g_vDHInvalidPos;
extern HOBJECT g_hDHPlayerObject;



// A vector times a scalar, through operator*
inline LTVector DH_Scaled(const LTVector& v, LTFLOAT f) { return v * f; }

void CopterAI::Update()
{
	LTFLOAT fTime = g_pLTServer->GetTime();
	LTFLOAT fFrameTime = g_pLTServer->GetFrameTime();

	if (m_nMoveState == 0)
	{
	}
	else if (m_nMoveState == 1)
	{
		LTFLOAT fRange = g_fDHCopterScale * 20.0f;
		// The draws in retail's order, last argument first, because Clang evaluates arguments left to right
		const LTFLOAT fDHArg3_z = (LTFLOAT)(GetRandom(-1.0f, 1.0f));
		const LTFLOAT fDHArg3_y = (LTFLOAT)(GetRandom(-1.0f, 1.0f));
		const LTFLOAT fDHArg3_x = (LTFLOAT)(GetRandom(-1.0f, 1.0f));
		LTVector vRand(fDHArg3_x, fDHArg3_y, fDHArg3_z);
		m_vDest = DH_Scaled(vRand, fRange) + m_vHome;
		m_nMoveState = 2;
	}
	else if (m_nMoveState == 2)
	{
		LTVector vDir = m_vDest - m_vPos;
		if (vDir.Mag() < g_fDHCopterScale)
		{
			m_nMoveState = 1;
		}
		else
		{
			m_vVel = m_vVel + vDir * 5.0f * g_fDHCopterScale * fFrameTime;

			LTFLOAT fMag = m_vVel.Mag();
			if (fMag > g_fDHCopterScale * 40.0f)
			{
				m_vVel /= fMag;
				m_vVel *= g_fDHCopterScale * 40.0f;
			}

			m_vPos = m_vPos + m_vVel * fFrameTime;
		}
	}
	else if (m_nMoveState == 3)
	{
		LTVector vDir = m_vDest - m_vPos;
		LTFLOAT fDist = vDir.Mag();
		LTFLOAT fBrake = 0.2f;
		if (fDist < g_fDHCopterScale * 100.0f)
		{
			fBrake = 1.2f;
			if (m_vVel.Mag() < g_fDHCopterScale * 50.0f && fDist < g_fDHCopterScale * 100.0f)
			{
				m_nMoveState = 1;
				m_vHome = m_vDest;
				goto Turn;
			}
		}

		{
			LTFLOAT fDamp = 1.0f - fBrake * fFrameTime;
			if (fDamp < 0.5f) fDamp = 0.5f;

			m_vVel = m_vVel * fDamp + vDir * 5.0f * m_afSpeed[m_nDifficulty] * g_fDHCopterScale * fFrameTime;

			LTFLOAT fMag = m_vVel.Mag();
			if (fMag > g_fDHCopterScale * m_afSpeed[m_nDifficulty] * 500.0f)
			{
				m_vVel /= fMag;
				m_vVel *= g_fDHCopterScale * m_afSpeed[m_nDifficulty] * 500.0f;
			}

			m_vPos += m_vVel * fFrameTime;
		}
	}

Turn:
	if (m_nTurnState == 0)
	{
	}
	else if (m_nTurnState == 1)
	{
		m_nTurnState = 2;
		m_fYawTarget = GetRandom(-1.0f, 1.0f) * DH_DEG2RAD(5.0f) + m_fYawBase;
	}
	else if (m_nTurnState == 2)
	{
		LTFLOAT fDiff = DH_AngleDiff(m_fYaw, m_fYawTarget);
		LTFLOAT fAbs = (LTFLOAT)fabs(fDiff);
		if (fAbs < DH_DEG2RAD(1.0f))
		{
			m_nTurnState = 1;
		}
		else
		{
			m_fYawRate += fDiff * fFrameTime * 0.3f;

			LTFLOAT fRate = (LTFLOAT)fabs(m_fYawRate);
			LTFLOAT fMax = DH_DEG2RAD(3.0f);
			if (fRate > fMax) m_fYawRate = m_fYawRate / fRate * fMax;

			m_fYaw += fFrameTime * m_fYawRate;
		}
	}
	else if (m_nTurnState == 3)
	{
		LTFLOAT fDiff = DH_AngleDiff(m_fYaw, m_fYawTarget);
		LTFLOAT fAbs = (LTFLOAT)fabs(fDiff);
		LTFLOAT fBrake = 0.2f;
		if (fAbs < DH_DEG2RAD(20.0f))
		{
			fBrake = 5.2f;
			LTFLOAT fRate = (LTFLOAT)fabs(m_fYawRate);
			if (fRate < DH_DEG2RAD(5.0f) && fAbs < DH_DEG2RAD(5.0f))
			{
				m_nTurnState = 1;
				m_fYawBase = DH_WrapAngle(m_fYawTarget);
				goto Sway;
			}
		}

		{
			LTFLOAT fDamp = 1.0f - fBrake * fFrameTime;
			if (fDamp < 0.5f) fDamp = 0.5f;

			m_fYawRate = fDiff * m_afYawAccel[m_nDifficulty] * fFrameTime + fDamp * m_fYawRate;

			LTFLOAT fRate = (LTFLOAT)fabs(m_fYawRate);
			if (fRate > m_afYawAccel[m_nDifficulty] * DH_DEG2RAD(60.0f))
			{
				m_fYawRate /= fRate;
				m_fYawRate *= DH_DEG2RAD(m_afYawAccel[m_nDifficulty] * 60.0f);
			}

			m_fYaw += fFrameTime * m_fYawRate;
		}
	}

Sway:
	// The sway: a point hangs below the copter on a rod of m_fSwayLen, pulled
	// down and dragged, and the body tilts towards it.
	LTVector vForce(0.0f, 0.0f, 0.0f);
	LTFLOAT fSpeed = m_vSwayVel.Mag();
	if (fSpeed != 0.0f)
	{
		vForce = -m_vSwayVel;
		vForce.Normalize();
		vForce *= fSpeed * fSpeed * 0.001f;
	}

	LTFLOAT fGrav = m_fSwayMass * -78.4f;
	LTFLOAT fDrag = m_fSwayMass * 0.1f;
	LTVector vRod = m_vSway - m_vPos;
	LTVector vPull = -vRod;
	LTVector vAccel = vForce + LTVector(0.0f, fGrav, 0.0f) + LTVector(vPull.x * fDrag, 0.0f, vPull.z * fDrag);

	LTVector vAlong = vRod;
	vAlong.Normalize();
	LTVector vStep = (vAccel - vAlong * vAlong.Dot(vAccel)) * fFrameTime * 0.2f;
	m_vSwayVel += vStep * (1.0f / m_fSwayMass);

	LTFLOAT fMaxFall = g_fDHCopterScale * m_afSpeed[m_nDifficulty] * -500.0f;
	if (fMaxFall > m_vSwayVel.y) m_vSwayVel.y = fMaxFall;

	m_vSway += m_vSwayVel * fFrameTime;

	// Dead code
	{ LTVector vDead; (void)vDead.Dot(vDead); }
	{ LTVector vDead; (void)vDead.Dot(vDead); }
	{ LTVector vDead; (void)vDead.Dot(vDead); }
	vRod = m_vSway - m_vPos;
	vRod.Normalize();
	m_vSway = vRod * m_fSwayLen + m_vPos;

	LTRotation rTilt(0.0f, 0.0f, 0.0f, 1.0f);
	LTFLOAT fCos = vRod.Dot(s_vDH_Down);
	if (fCos < 0.99999f)
	{
		LTFLOAT fAngle = (LTFLOAT)acos(fCos);
		LTVector vAxis = vRod.Cross(s_vDH_Down);
		g_pLTServer->GetMathLT()->RotateAroundAxis(rTilt, vAxis, fAngle);
	}

	g_pLTServer->SetObjectPos(m_hObject, &m_vPos);

	LTRotation rRot;
	g_pLTServer->SetupEuler(&rRot, 0.0f, m_fYaw, 0.0f);
	rRot = rTilt * rRot;
	g_pLTServer->SetObjectRotation(m_hObject, &rRot);

	// The gun: a burst of m_nMaxShots, one every 0.2 seconds.
	if (m_nFiring == 1)
	{
		if (DH_AIHasWeapon(m_pAttachments))
		{
			if (m_fSpread != 0.0f)
			{
				m_fSpread -= fFrameTime * m_fSpreadDecay;
				if (m_fSpread < 0.0f)
				{
					m_fSpread = 0.0f;
					m_fSpreadDecay = 0.0f;
				}
			}

			if (DH_AIFireDone(DH_AIFire(m_pAttachments, &m_FireInfo, 0)))
			{
				if (m_fNextShot <= fTime)
				{
					if (m_nShots < m_nMaxShots)
					{
						m_nShots++;
						FireShot();
						m_fNextShot = fTime + 0.2f;
					}
					else
					{
						m_nFiring = 0;
					}
				}
			}
		}
		else
		{
			m_nFiring = 0;
		}
	}

	if (m_bHoldFire) return;

	if (m_nAttackState == 0)
	{
		if (CanOpenFire() && m_nFiring != 1)
		{
			m_nShots = 0;
			m_nFiring = 1;
			m_nMaxShots = 10;
			m_fSpread = 200.0f;
			m_fNextShot = 0.0f;
			m_fSpreadDecay = 300.0f;
		}

		if (m_afThink[m_nDifficulty] + m_fLastThink < fTime)
		{
			m_fLastThink = fTime;
			if (HasLineOfFire(&m_vDest, LTTRUE))
			{
				FacePlayer();
			}
			else
			{
				if (!PickAttackPos())
				{
					m_nAttackState = 2;
					m_fLastThink = 0.0f;
				}

				m_nAttackState = 1;
				m_fLastThink = 0.0f;
			}
		}
	}
	else if (m_nAttackState == 1)
	{
		if (m_vPos.Dist(m_vDest) < g_fDHCopterScale * 100.0f)
		{
			if (m_fLastThink + 0.5f < fTime)
			{
				m_fLastThink = fTime;
				FacePlayer();
			}
		}

		if (m_nMoveState == 2)
		{
			m_nAttackState = 0;
			m_fLastThink = 0.0f;
		}
	}
	else if (m_nAttackState == 2)
	{
		if (m_afThink[m_nDifficulty] + m_fLastThink < fTime)
		{
			m_fLastThink = fTime;
			if (HasLineOfFire(&m_vDest, LTTRUE))
			{
				FacePlayer();
			}
			else if (PickAttackPos())
			{
				m_nAttackState = 1;
				m_fLastThink = 0.0f;
			}
		}
	}
}

// Ten tries at each of three widening rings round the player for a point
// inside the bounds, outside the no-fly box, on this side of the player and
// with a line of fire; flies to the first.
LTBOOL CopterAI::PickAttackPos()
{
	int i;
	LTVector vPos;
	for (i = 0; i < 10; i++)
	{
		vPos = g_vDHInvalidPos;
		LTFLOAT fAngle = GetRandom(0.0f, MATH_CIRCLE);
		LTFLOAT fDist = GetRandom(m_vRange.x, m_vRange.y);
		LTFLOAT fHeight = GetRandom(m_vHeight.x, m_vHeight.y);
		vPos.x += (LTFLOAT)sin(fAngle) * g_fDHCopterScale * fDist;
		vPos.z += (LTFLOAT)cos(fAngle) * g_fDHCopterScale * fDist;
		vPos.y += g_fDHCopterScale * fHeight;

		if ((vPos - g_vDHInvalidPos).Dot(m_vPos - g_vDHInvalidPos) < 0.0f) continue;
		if (vPos.y < m_vBoundsMin.y || vPos.y > m_vBoundsMax.y) continue;
		if (vPos.x < m_vBoundsMin.x || vPos.x > m_vBoundsMax.x) continue;
		if (vPos.z < m_vBoundsMin.z || vPos.z > m_vBoundsMax.z) continue;
		if (vPos.y > m_vNoFlyMin.y && vPos.y < m_vNoFlyMax.y &&
			vPos.x > m_vNoFlyMin.x && vPos.x < m_vNoFlyMax.x &&
			vPos.z > m_vNoFlyMin.z && vPos.z < m_vNoFlyMax.z) continue;
		if (HasLineOfFire(&vPos, LTFALSE))
		{
			FlyTo(&vPos);
			return LTTRUE;
		}
	}

	for (i = 0; i < 10; i++)
	{
		vPos = g_vDHInvalidPos;
		LTFLOAT fAngle = GetRandom(0.0f, MATH_CIRCLE);
		LTFLOAT fDist = GetRandom(m_vRange.x, m_vRange.y);
		LTFLOAT fHeight = GetRandom(m_vHeight.x, m_vHeight.y) * 2.0f;
		vPos.x += (LTFLOAT)sin(fAngle) * g_fDHCopterScale * fDist;
		vPos.z += (LTFLOAT)cos(fAngle) * g_fDHCopterScale * fDist;
		vPos.y += g_fDHCopterScale * fHeight;

		if ((vPos - g_vDHInvalidPos).Dot(m_vPos - g_vDHInvalidPos) < 0.0f) continue;
		if (vPos.y < m_vBoundsMin.y || vPos.y > m_vBoundsMax.y) continue;
		if (vPos.x < m_vBoundsMin.x || vPos.x > m_vBoundsMax.x) continue;
		if (vPos.z < m_vBoundsMin.z || vPos.z > m_vBoundsMax.z) continue;
		if (vPos.y > m_vNoFlyMin.y && vPos.y < m_vNoFlyMax.y &&
			vPos.x > m_vNoFlyMin.x && vPos.x < m_vNoFlyMax.x &&
			vPos.z > m_vNoFlyMin.z && vPos.z < m_vNoFlyMax.z) continue;
		if (HasLineOfFire(&vPos, LTTRUE))
		{
			FlyTo(&vPos);
			return LTTRUE;
		}
	}

	for (i = 0; i < 10; i++)
	{
		vPos = g_vDHInvalidPos;
		LTFLOAT fAngle = GetRandom(0.0f, MATH_CIRCLE);
		LTFLOAT fDist = GetRandom(m_vRange.x, m_vRange.y) * 3.0f;
		LTFLOAT fHeight = GetRandom(m_vHeight.x, m_vHeight.y) * 2.0f;
		vPos.x += (LTFLOAT)sin(fAngle) * g_fDHCopterScale * fDist;
		vPos.z += (LTFLOAT)cos(fAngle) * g_fDHCopterScale * fDist;
		vPos.y += g_fDHCopterScale * fHeight;

		if ((vPos - g_vDHInvalidPos).Dot(m_vPos - g_vDHInvalidPos) < 0.0f) continue;
		if (vPos.y < m_vBoundsMin.y || vPos.y > m_vBoundsMax.y) continue;
		if (vPos.x < m_vBoundsMin.x || vPos.x > m_vBoundsMax.x) continue;
		if (vPos.z < m_vBoundsMin.z || vPos.z > m_vBoundsMax.z) continue;
		if (vPos.y > m_vNoFlyMin.y && vPos.y < m_vNoFlyMax.y &&
			vPos.x > m_vNoFlyMin.x && vPos.x < m_vNoFlyMax.x &&
			vPos.z > m_vNoFlyMin.z && vPos.z < m_vNoFlyMax.z) continue;
		if (HasLineOfFire(&vPos, LTTRUE))
		{
			FlyTo(&vPos);
			return LTTRUE;
		}
	}

	return LTFALSE;
}

// Flies to a point (move state 3), turning to face along the way.
void CopterAI::FlyTo(LTVector* pvDest)
{
	m_vDest = *pvDest;
	m_nMoveState = 3;

	LTVector vDir = m_vDest - m_vPos;
	vDir.y = 0.0f;
	vDir.Normalize();

	if (vDir.Mag() != 0.0f) m_fYawTarget = DH_WrapAngle(DH_VectorYaw(&vDir) - MATH_HALFPI);
	else m_fYawTarget = DH_WrapAngle(-MATH_HALFPI);
	m_nTurnState = 3;
}

// Facing the player within the difficulty's cone, and the gun's target
// within 250 of the player.
LTBOOL CopterAI::CanOpenFire()
{
	LTVector vDir = g_vDHInvalidPos - m_vPos;
	vDir.y = 0.0f;
	vDir.Normalize();

	LTFLOAT fYaw = DH_WrapAngle(DH_VectorYaw(&vDir) - MATH_HALFPI) + m_fYawOffset;
	LTFLOAT fDiff = DH_AngleDiff(m_fYaw, fYaw);
	bool bFacing = (LTFLOAT)fabs(fDiff) < DH_DEG2RAD(m_afFireCone[m_nDifficulty]);
	bool bNear = m_vTarget.Dist(g_vDHInvalidPos) < 250.0f;
	return bFacing && bNear;
}

// Turns to face the player (turn state 3).
void CopterAI::FacePlayer()
{
	LTVector vDir = g_vDHInvalidPos - m_vPos;
	vDir.y = 0.0f;
	vDir.Normalize();

	m_fYawTarget = DH_WrapAngle(DH_VectorYaw(&vDir) - MATH_HALFPI) + m_fYawOffset;
	m_nTurnState = 3;
}

// From pvPos, do sight lines out of four corners of the copter's silhouette
// (300 across, square to the player) all reach the player, and is the player
// within range and below? bFar widens the far limits.
LTBOOL CopterAI::HasLineOfFire(LTVector* pvPos, LTBOOL bFar)
{
	IntersectQuery IQuery;
	IntersectInfo IInfo;

	LTVector vTo = g_vDHInvalidPos - *pvPos;
	LTVector vDir = vTo;
	vDir.Normalize();
	LTVector vRight = g_vDHCopterUp.Cross(vDir);
	LTVector vUp = g_vDHCopterUp;

	LTVector avCorner[4] =
	{
		DH_Scaled(vUp, -1.0f) + DH_Scaled(vRight, -1.0f),
		DH_Scaled(vUp, -1.0f) + DH_Scaled(vRight, 1.0f),
		DH_Scaled(vUp, 1.0f) + DH_Scaled(vRight, 1.0f),
		vRight * 1.0f + DH_Scaled(vUp, -1.0f),
	};

	IQuery.m_To = g_vDHInvalidPos;
	IQuery.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;
	IQuery.m_FilterFn = DH_SightFilterFn;

	for (int i = 0; i < 4; i++)
	{
		IQuery.m_From = avCorner[i] * (g_fDHCopterScale * 300.0f) + *pvPos;
		if (!g_pLTServer->IntersectSegment(&IQuery, &IInfo)) return LTFALSE;
		if (IInfo.m_hObject != g_hDHPlayerObject) return LTFALSE;
	}

	// Dead code
	{ LTVector vDead; (void)vDead.Dot(vDead); }
	{ LTVector vDead; (void)vDead.Dot(vDead); }
	{ LTVector vDead; (void)vDead.Dot(vDead); }
	LTFLOAT fBelow = -vTo.y;
	LTVector vFlat = vTo;
	vFlat.y = 0.0f;
	LTFLOAT fFlat = (LTFLOAT)sqrt(vFlat.Dot(vFlat));

	LTFLOAT fScale = g_fDHCopterScale;
	if (bFar)
	{
		if (fFlat < fScale * m_vRange.x) return LTFALSE;
		if (fFlat > fScale * m_vRange.z * 3.0f) return LTFALSE;
		if (fScale * m_vHeight.x > fBelow) return LTFALSE;
		if (fFlat > fScale * m_vHeight.z * 2.0f) return LTFALSE;
	}
	else
	{
		if (fFlat < fScale * m_vRange.x) return LTFALSE;
		if (fFlat > fScale * m_vRange.z) return LTFALSE;
		if (fScale * m_vHeight.x > fBelow) return LTFALSE;
		if (fFlat > fScale * m_vHeight.z) return LTFALSE;
	}

	return LTTRUE;
}


void CopterAI::SetTargetPos(LTVector* pvPos)
{
	m_vTarget = *pvPos;
}


#include "iltmodel.h"

void DH_AIFired(void* pAttachments);

// One round of the burst: from the gun's socket ("RightHand") at what the
// copter circles (g_vDHInvalidPos), scattered by the difficulty's perturb
// in each axis and lowered by the spread, which the update decays. The
// player's position is read and not used.
void CopterAI::FireShot()
{
	if (!DH_AIHasWeapon(m_pAttachments)) return;

	LTVector vPlayerPos;
	g_pLTServer->GetObjectPos(g_hDHPlayerObject, &vPlayerPos);

	HMODELSOCKET hSocket;
	g_pLTServer->GetModelLT()->GetSocket(m_hObject, "RightHand", hSocket);

	LTransform transform;
	g_pLTServer->GetModelLT()->GetSocketTransform(m_hObject, hSocket, transform, LTTRUE);

	LTVector vU, vR, vF;
	g_pLTServer->GetRotationVectors(&transform.m_Rot, &vU, &vR, &vF);

	LTVector vFirePos;
	vFirePos = transform.m_Pos;

	// Retail draws z's random first and x's last, and C++ leaves an argument order open
	LTFLOAT fScatterZ = GetRandom(-1.0f, 1.0f);
	LTFLOAT fScatterY = GetRandom(-1.0f, 1.0f);
	LTFLOAT fScatterX = GetRandom(-1.0f, 1.0f);
	LTVector vScatter = DH_Scaled(LTVector(fScatterX, fScatterY, fScatterZ), m_af1ac[m_nDifficulty]);

	LTVector vTarget = vScatter + g_vDHInvalidPos;
	vTarget.y -= m_fSpread;

	LTVector vDir;
	vDir = vTarget - vFirePos;
	vDir.Normalize();

	m_FireInfo.hFiredFrom = m_hObject;
	m_FireInfo.vPath = vDir;
	m_FireInfo.vFirePos = vFirePos;
	m_FireInfo.vFlashPos = vFirePos;
	m_FireInfo.nSeed = 0;
	m_FireInfo.bAltFire = LTFALSE;
	m_FireInfo.fPerturbU = m_FireInfo.fPerturbR = 0.001f;

	DH_AIFired(m_pAttachments);
}

