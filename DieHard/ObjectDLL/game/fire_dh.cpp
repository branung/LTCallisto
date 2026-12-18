// CFire, a fire NOLF does not have: made at run time from a property list, it grows, burns, spreads and dies down,
// and the extinguisher puts it out. The fire manager keeps every fire, plays the fire sound and marks burning AI nodes.

#include "gamebase_dh.h"
#include "proplist_dh.h"
#include <windows.h>
#include "dh/TemplateList.h"
#include "fire_dh.h"
#include "iltphysics.h"
#include <string.h>
#include <math.h>

// ----------------------------------------------------------------------- //
// What the unit calls and does not define.

void SetPropSource(uint32 dwSource);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);

// serverutilities_dh.cpp's name: what the fire sound's volume is measured from.
extern LTVector g_vDHInvalidPos;

#include "dh/ScaleSprite.h"	// DH_SetAlpha

class CFire;

// commonutilities_dh.cpp's (NOLF CommonUtilities).
LTFLOAT GetRandom(LTFLOAT fMin, LTFLOAT fMax);
int GetRandom(int nMin, int nMax);

// The AI's node manager and AI manager, which the fire manager's update, spread search and damage read
#include "characterai_dh.h"


void DH_FindGround(LTVector* pvPos, LTFLOAT fDist);
LTFLOAT DH_GetWeapon9Range();									// aiglue_dh.cpp

#include "dh/Destructible.h"	// DamageStruct

// The player (playerobj_dh.cpp's): its object and its BaseClass.
extern HOBJECT g_hDHPlayerObject;
class CPlayerObj;
extern CPlayerObj* g_pDHPlayerObj;

// How many fires each AI volume and each AI node holds, counted by
// CFireMgr::Update.
uint8 g_abDHVolumeFires[120];
uint8 g_abDHNodeFires[504];

// ----------------------------------------------------------------------- //
// The fire manager: every fire, and the fire sound. The class is fire_dh.h's.


CFireMgr g_FireMgr;

// ----------------------------------------------------------------------- //

class CFire : public GameBase
{
public:
	CFire();
	virtual ~CFire();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	// Slot 9 passes the message to GameBase::TriggerMsg
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg) { GameBase::TriggerMsg(hSender, szMsg); }
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	LTBOOL	IsInRange(LTVector* pvPos);
	void	OnLinkBroken(HOBJECT hObj);
	void	ReadProp(ObjectCreateStruct* pStruct);
	void	Spread();
	void	InitialUpdate();
	void	HandleDamage(HMESSAGEREAD hRead);
	void	SetState(int nState);
	void	SetSize(LTFLOAT fSize);
	void	Update(LTFLOAT fFrameTime);

	LPBASECLASS	m_pFlame;			// flame2b.spr
	LPBASECLASS	m_pFlame2;			// flame3a.spr, lying flat
	LPBASECLASS	m_pScorch;			// firescorch.spr, lying flat
	uint8		m_b30;
	uint8		m_b31[3];	// saved raw from here
	LTFLOAT		m_fStartTime;
	LTFLOAT		m_fStateTime;
	LTFLOAT		m_fNextSpread;		// the age it next spreads at
	int			m_nState;
	LTFLOAT		m_fPutOutTime;
	LTFLOAT		m_fSize;
	int			m_nNode;			// the AI node it burns on, -1 none
	LTFLOAT		m_fScorchRate;
	LTFLOAT		m_fScorchAlpha;
	LTFLOAT		m_fMaxSize;
	LTFLOAT		m_fSizeStart;
	LTFLOAT		m_fSizeEnd;
	LTFLOAT		m_fTimeToSize;
	LTFLOAT		m_fTimeUpdate;
	LTFLOAT		m_fTimeLife;
	LTFLOAT		m_fTimeStartSpread;
	LTFLOAT		m_fTimeSpread;
	LTFLOAT		m_fDistSpread;
	LTFLOAT		m_fSpreadFailed;
	LTFLOAT		m_fNextDamage;
	uint32		m_dw84;
};

BEGIN_CLASS(CFire)
END_CLASS_DEFAULT(CFire, GameBase, LTNULL, LTNULL)

// ----------------------------------------------------------------------- //
// CFireMgr

void CFireMgr::RemoveAll()
{
	m_bRemoving = LTTRUE;

	CFire** ppFire = m_Fires.GetItem(TLIT_FIRST);
	int nCount = 0;
	while (ppFire && nCount++ <= 1000)
	{
		CFire* pFire = *ppFire;
		ppFire = m_Fires.GetItem(TLIT_NEXT);
		g_pLTServer->RemoveObject(pFire->m_hObject);
	}

	m_bRemoving = LTFALSE;
}

CFireMgr::CFireMgr()
{
	m_Fires.Init();
	m_fLastUpdate = 0.0f;
	m_fLastSound = m_f28 = -99999997952.0f;
	m_n20 = 100;
	m_fVolume = 0.0f;
	m_fVolumeDir = 0.0f;
	m_fVolumeTarget = 0.0f;
}

void CFireMgr::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	hWrite->WriteRaw(m_b19, 0x23);
	hWrite->WriteWord(m_Fires.GetLength());

	CFire** ppFire = m_Fires.GetItem(TLIT_FIRST);
	int nCount = 0;
	while (ppFire && nCount++ <= 1000)
	{
		CFire* pFire = *ppFire;
		ppFire = m_Fires.GetItem(TLIT_NEXT);
		hWrite->WriteObject(pFire->m_hObject);
	}
}

void CFireMgr::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	hRead->ReadRawFL(m_b19, 0x23);
	m_Fires.Clear();

	uint16 nFires;
	hRead->ReadWordFL(nFires);

	int nCount = 0;
	for (int i = 0; i < nFires && nCount++ <= 1000; i++)
	{
		HOBJECT hObj;
		hRead->ReadObjectFL(hObj);
		m_Fires.AddTail((CFire*)g_pLTServer->HandleToObject(hObj));
	}
}

CFireMgr::~CFireMgr()
{
	m_Fires.Clear();
}

// Whether the object's surface (its user flags' surface byte) is not 9: the
// extinguisher's IntersectQuery filter (CFireMgr::Spray).
bool DH_CanBurn(HOBJECT hObj, void* pUserData)
{
	return (g_pLTServer->GetObjectUserFlags(hObj) & 0xff00) != 0x900;
}

void CFireMgr::StartSound()
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0xd0);
	if (hMessage)
	{
		g_pLTServer->WriteToMessageByte(hMessage, 4);
		g_pLTServer->WriteToMessageByte(hMessage, 0);
		g_pLTServer->WriteToMessageFloat(hMessage, m_fVolume);
		g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED);
	}
}

void CFireMgr::StopSound()
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0xd0);
	if (hMessage)
	{
		g_pLTServer->WriteToMessageByte(hMessage, 4);
		g_pLTServer->WriteToMessageByte(hMessage, 1);
		g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED);
	}

	m_fVolumeDir = 0.0f;
	m_fVolume = 0.0f;
	m_fVolumeTarget = 0.0f;
}

void CFireMgr::SetVolume()
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0xd0);
	if (hMessage)
	{
		g_pLTServer->WriteToMessageByte(hMessage, 4);
		g_pLTServer->WriteToMessageByte(hMessage, 2);
		g_pLTServer->WriteToMessageFloat(hMessage, m_fVolume);
		g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED);
	}
}

// Moves the volume towards its target, tells the client, and twice a second
// sets a new target from the nearest burning fire: full within 100 units of
// its edge, nothing past 400.
void CFireMgr::UpdateSound()
{
	LTFLOAT fOldVolume = m_fVolume;

	if (m_fVolumeDir != 0.0f)
	{
		m_fVolume += g_pLTServer->GetFrameTime() * m_fVolumeDir;

		if ((m_fVolumeDir > 0.0f && m_fVolume >= m_fVolumeTarget) ||
			(m_fVolumeDir < 0.0f && m_fVolume <= m_fVolumeTarget))
		{
			m_fVolume = m_fVolumeTarget;
			m_fVolumeDir = 0.0f;
		}
	}

	if (fOldVolume == 0.0f && m_fVolume != 0.0f)
	{
		StartSound();
	}
	else if (fOldVolume != 0.0f && m_fVolume == 0.0f)
	{
		StopSound();
	}
	else if (fOldVolume != m_fVolume)
	{
		SetVolume();
	}

	// Retail times this against the manager's update and stores a time nothing else reads
	LTFLOAT fTime = g_pLTServer->GetTime();
	if (fTime - m_f28 < 0.5f) return;
	m_fLastSound = fTime;

	CFire** ppFire = m_Fires.GetItem(TLIT_FIRST);
	int nCount = 0;
	LTFLOAT fMinDist = 1.0e11f;
	while (ppFire && nCount++ <= 1000)
	{
		CFire* pFire = *ppFire;
		ppFire = m_Fires.GetItem(TLIT_NEXT);

		LTVector vPos;
		g_pLTServer->GetObjectPos(pFire->m_hObject, &vPos);

		if (pFire->m_nState == 5) continue;

		LTFLOAT fRadius = pFire->m_fSize * 256.0f;
		if (fRadius == 0.0f) continue;

		LTFLOAT fDist = vPos.DistSqr(g_vDHInvalidPos) * (1.0f / (fRadius * 0.00390625f + 1.0e-7f));
		if (fDist < fMinDist)
		{
			fMinDist = fDist;
		}
	}

	LTFLOAT fDist = (LTFLOAT)sqrt(fMinDist);
	LTFLOAT fVolume;
	if (fDist < 100.0f)
	{
		fVolume = 1.0f;
	}
	else if (fDist > 400.0f)
	{
		fVolume = 0.0f;
	}
	else
	{
		fVolume = 1.0f - (fDist - 100.0f) * 0.0033333334f;
	}

	if (fVolume != m_fVolume)
	{
		m_fVolumeTarget = fVolume;
		if (fVolume > m_fVolume)
		{
			m_fVolumeDir = 1.0f;
		}
		else
		{
			m_fVolumeDir = -1.0f;
		}
	}
}

// Whether any fire reaches the point.
LTBOOL CFireMgr::IsInFire(LTVector* pvPos)
{
	CFire** ppFire = m_Fires.GetItem(TLIT_FIRST);
	int nCount = 0;
	while (ppFire && nCount++ <= 1000)
	{
		CFire* pFire = *ppFire;
		ppFire = m_Fires.GetItem(TLIT_NEXT);
		if (pFire->IsInRange(pvPos)) return LTTRUE;
	}

	return LTFALSE;
}

// ----------------------------------------------------------------------- //
// CFire

CFire::CFire() : GameBase(OT_NORMAL)
{
	m_nNode = -1;
	m_fSizeStart = 0.0f;
	m_fSizeEnd = 1.0f;
	m_pFlame = LTNULL;
	m_fDistSpread = m_fTimeLife = 100.0f;
	m_pFlame2 = LTNULL;
	m_pScorch = LTNULL;
	m_fSpreadFailed = 0.0f;
	m_fTimeToSize = 20.0f;
	m_fTimeUpdate = 0.1f;
	m_fScorchAlpha = 0.0f;
	m_fTimeStartSpread = 15.0f;
	m_fTimeSpread = 10.0f;
	m_fScorchRate = 0.0f;
	m_fMaxSize = 0.0f;

	g_FireMgr.m_Fires.AddTail(this);
}

CFire::~CFire()
{
	if (m_pFlame)
	{
		g_pLTServer->RemoveObject(m_pFlame->m_hObject);
		g_pLTServer->RemoveObject(m_pFlame2->m_hObject);
		g_pLTServer->RemoveObject(m_pScorch->m_hObject);
		m_pFlame = LTNULL;
		m_pFlame2 = LTNULL;
		m_pScorch = LTNULL;
	}

	if (!g_FireMgr.m_bRemoving)
	{
		g_FireMgr.m_Fires.Remove(this);
		if (g_FireMgr.m_Fires.GetLength() < 1)
		{
			g_FireMgr.StopSound();
		}
	}
}

// Whether the point is within the fire's radius (its size times 256).
LTBOOL CFire::IsInRange(LTVector* pvPos)
{
	if (m_nState == 5) return LTFALSE;

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	LTFLOAT fA = m_fSize * 256.0f;
	LTFLOAT fB = m_fSize * 256.0f;
	LTFLOAT fDist = vPos.DistSqr(*pvPos);
	LTFLOAT fA2 = fA;
	if (fDist < fA2 * fB)
	{
		return LTTRUE;
	}

	return LTFALSE;
}

void CFire::OnLinkBroken(HOBJECT hObj)
{
	if (m_pFlame && m_pFlame->m_hObject == hObj)
	{
		g_pLTServer->RemoveObject(m_pFlame->m_hObject);
		g_pLTServer->RemoveObject(m_pFlame2->m_hObject);
		g_pLTServer->RemoveObject(m_pScorch->m_hObject);
		m_pFlame = LTNULL;
		m_pFlame2 = LTNULL;
		m_pScorch = LTNULL;
	}
}

uint32 CFire::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			if (fData != PRECREATE_SAVEGAME)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}
		}
		break;

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				InitialUpdate();
			}
		}
		break;

		case MID_UPDATE:
		{
			Update(g_pLTServer->GetFrameTime());
		}
		break;

		case MID_LINKBROKEN:
		{
			OnLinkBroken((HOBJECT)pData);
		}
		break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

uint32 CFire::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	if (messageID == MID_DAMAGE)
	{
		HandleDamage(hRead);
	}

	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

void CFire::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData) SetPropSource(pStruct->m_UserData);

	DH_GetPropReal("SizeStart", &m_fSizeStart);
	DH_GetPropReal("SizeEnd", &m_fSizeEnd);
	DH_GetPropReal("TimeToSize", &m_fTimeToSize);
	DH_GetPropReal("TimeUpdate", &m_fTimeUpdate);
	DH_GetPropReal("TimeLife", &m_fTimeLife);
	DH_GetPropReal("TimeStartSpread", &m_fTimeStartSpread);
	DH_GetPropReal("TimeSpread", &m_fTimeSpread);
	DH_GetPropReal("DistSpread", &m_fDistSpread);

	if (pStruct->m_UserData) SetPropSource(0);
}

void CFire::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the 32-bit offsets move on x64
	hWrite->WriteRaw(m_b31, (uint8*)(&m_dw84) - (uint8*)(m_b31));

	// Retail tests the first sprite each time round, not the one it saves.
	LPBASECLASS* ppSprite = &m_pFlame;
	for (int i = 0; i < 3; i++)
	{
		hWrite->WriteObject(m_pFlame ? ppSprite[i]->m_hObject : LTNULL);
	}
}

void CFire::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the 32-bit offsets move on x64
	hRead->ReadRawFL(m_b31, (uint8*)(&m_dw84) - (uint8*)(m_b31));

	HOBJECT hObjs[3];
	for (int i = 0; i < 3; i++)
	{
		hRead->ReadObjectFL(hObjs[i]);
		(&m_pFlame)[i] = g_pLTServer->HandleToObject(hObjs[i]);
	}
}

// Starts a new fire where the manager finds room, with this one's settings.
void CFire::Spread()
{
	m_fNextSpread += m_fTimeSpread;

	int nNode = -1;
	LTVector vPos;
	LTBOOL bFound = g_FireMgr.FindSpreadPos(this, &vPos, &nNode, m_fDistSpread);
	if (!bFound)
	{
		m_fSpreadFailed = g_pLTServer->GetTime() - m_fStartTime;
		return;
	}

	HCLASS hClass = g_pLTServer->GetClass("CFire");

	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);

	DHPropListBuilder propList;

	theStruct.m_Pos = vPos;
	strcmp(theStruct.m_Name, g_pLTServer->GetObjectName(m_hObject));

	propList.Add(DHPropValue("SizeStart", m_fSizeStart));
	propList.Add(DHPropValue("SizeEnd", m_fSizeEnd));
	propList.Add(DHPropValue("TimeToSize", m_fTimeToSize));
	propList.Add(DHPropValue("TimeUpdate", m_fTimeUpdate));
	propList.Add(DHPropValue("TimeLife", m_fTimeLife));
	propList.Add(DHPropValue("TimeStartSpread", m_fTimeStartSpread));
	propList.Add(DHPropValue("TimeSpread", m_fTimeSpread));
	propList.Add(DHPropValue("DistSpread", m_fDistSpread));

	theStruct.m_UserData = (uint32)(uintptr_t)&propList;
	CFire* pFire = (CFire*)g_pLTServer->CreateObject(hClass, &theStruct);
	pFire->m_nNode = nNode;

	g_pLTServer->SetNextUpdate(m_hObject, m_fTimeUpdate);
}

void CFire::InitialUpdate()
{
	m_fNextDamage = -100.0f;
	m_fStateTime = m_fStartTime = g_pLTServer->GetTime();
	m_fNextSpread = m_fTimeStartSpread;
	m_nState = 1;

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	HCLASS hClass = g_pLTServer->GetClass("ScaleSprite");

	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);

	DHPropListBuilder propList;

	// The flame, standing.
	LTFLOAT fHalf = m_fSizeStart * 0.5f;
	theStruct.m_Scale.x = m_fSizeStart;
	theStruct.m_Pos.x = vPos.x;
	theStruct.m_Scale.y = fHalf;
	theStruct.m_Scale.z = 1.0f;
	theStruct.m_Pos.z = vPos.z;
	theStruct.m_Flags = 0;
	theStruct.m_Pos.y = fHalf * 256.0f + vPos.y;
	strcpy(theStruct.m_Filename, "SFX\\Fire\\Sprites\\flame2b.spr");

	propList.Add(DHPropValue("YRot", 1));
	propList.Add(DHPropValue("YRotUpdate", 0.05f));

	theStruct.m_UserData = (uint32)(uintptr_t)&propList;
	m_pFlame = g_pLTServer->CreateObject(hClass, &theStruct);
	g_pLTServer->CreateInterObjectLink(m_hObject, m_pFlame->m_hObject);

	// The flame, lying flat.
	theStruct.m_Flags = 0;
	LTFLOAT fScale = m_fSizeStart * 0.5f;
	theStruct.m_Scale.x = m_fSizeStart * 0.5f;
	theStruct.m_Scale.z = 1.0f;
	theStruct.m_Pos.y = vPos.y + 3.0f;
	theStruct.m_Scale.y = fScale;
	theStruct.m_Pos.x = vPos.x;
	theStruct.m_Pos.z = vPos.z;
	g_pLTServer->SetupEuler(&theStruct.m_Rotation, 1.5707964f, 0.0f, 0.0f);
	strcpy(theStruct.m_Filename, "SFX\\Fire\\Sprites\\flame3a.spr");

	propList.Add(DHPropValue("YRot", 0));
	propList.Add(DHPropValue("Rotatable", 1));

	theStruct.m_UserData = (uint32)(uintptr_t)&propList;
	m_pFlame2 = g_pLTServer->CreateObject(hClass, &theStruct);

	// The scorch mark, invisible until the fire has burned a while.
	theStruct.m_Scale.x = 0.0f;
	theStruct.m_Scale.y = 0.0f;
	theStruct.m_Pos.x = vPos.x;
	theStruct.m_Scale.z = 0.0f;
	theStruct.m_Flags = 0;
	theStruct.m_Pos.y = vPos.y + 4.0f;
	theStruct.m_Pos.z = vPos.z;
	g_pLTServer->SetupEuler(&theStruct.m_Rotation, 1.5707964f, 0.0f, 0.0f);
	strcpy(theStruct.m_Filename, "SFX\\Fire\\Sprites\\firescorch.spr");

	propList.Add(DHPropValue("YRot", 0));
	propList.Add(DHPropValue("Rotatable", 1));

	theStruct.m_UserData = (uint32)(uintptr_t)&propList;
	m_pScorch = g_pLTServer->CreateObject(hClass, &theStruct);

	m_fScorchAlpha = 0.0f;
	((ScaleSprite*)m_pScorch)->DH_SetAlpha(0.0f);

	if (m_nNode == -1)
	{
		m_nNode = g_pDHAINodeMgr->DH_FindNode(&vPos);
	}

	g_pLTServer->SetNextUpdate(m_hObject, m_fTimeUpdate);
}

// MID_DAMAGE: the extinguisher (damage type 14) starts putting the fire out.
void CFire::HandleDamage(HMESSAGEREAD hRead)
{
	LTVector vDir;
	g_pLTServer->ReadFromMessageVector(hRead, &vDir);
	g_pLTServer->ReadFromMessageFloat(hRead);
	g_pLTServer->ReadFromMessageFloat(hRead);
	uint8 nType = g_pLTServer->ReadFromMessageByte(hRead);

	if (nType == 14)
	{
		if (m_nState != 4)
		{
			SetState(4);
		}

		m_fScorchRate = 3.0f;
		m_fPutOutTime = m_fStateTime;
	}
}

void CFire::SetState(int nState)
{
	m_nState = nState;
	m_fStateTime = g_pLTServer->GetTime();
	g_pLTServer->SetNextUpdate(m_hObject, 0.001f);
}

// Scales the flames to the size and grows the scorch mark with the largest
// size so far; the fire's dims follow the flame.
void CFire::SetSize(LTFLOAT fSize)
{
	m_fSize = fSize;
	LTFLOAT fHalf = fSize * 0.5f;
	LTVector vScale(fSize, fSize * 0.5f, 1.0f);

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);

	vPos.y += vScale.y * 256.0f;
	g_pLTServer->SetObjectPos(m_pFlame->m_hObject, &vPos);
	g_pLTServer->ScaleObject(m_pFlame->m_hObject, &vScale);

	vScale.y = vScale.x = fHalf;
	vScale.z = 1.0f;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	g_pLTServer->ScaleObject(m_pFlame2->m_hObject, &vScale);

	if (fSize > m_fMaxSize || m_fScorchAlpha != 0.0f)
	{
		if (fSize > m_fMaxSize)
		{
			m_fMaxSize = fSize;
		}

		vPos.y += m_fMaxSize * 256.0f + 3.0f;
		vScale.y = vScale.x = m_fMaxSize * 0.5f;
		vScale.z = 1.0f;
		g_pLTServer->ScaleObject(m_pScorch->m_hObject, &vScale);
	}

	vScale *= 256.0f;
	g_pLTServer->Physics()->SetObjectDims(m_hObject, &vScale, 0);
}

// The state machine: grow (1), burn and spread (2), die down (3), be put out
// (4); the scorch mark's fade; and, every half second or so, damage to every
// AI source standing in the fire.
void CFire::Update(LTFLOAT fFrameTime)
{
	LTFLOAT fFrame = g_pLTServer->GetFrameTime();
	LTFLOAT fTime = g_pLTServer->GetTime();

	if (fFrame > 0.01f)
	{
		fTime -= fFrame - 0.01f;
		fFrame = 0.01f;
	}

	LTFLOAT fAge = fTime - m_fStartTime;
	LTFLOAT fStateAge = fTime - m_fStateTime;

	switch (m_nState)
	{
		case 1:
		{
			LTFLOAT f = fStateAge / m_fTimeToSize;
			SetSize((1.0f - f) * m_fSizeStart + f * m_fSizeEnd);
			if (fStateAge > m_fTimeToSize)
			{
				m_fScorchRate = -3.0f;
				SetState(2);
			}
		}
		break;

		case 2:
		{
			if (m_fSpreadFailed > 0.0f)
			{
				if (fAge > m_fSpreadFailed + 2.0f)
				{
					m_fSpreadFailed = 0.0f;
				}
			}
			else if (fAge > m_fNextSpread)
			{
				Spread();
			}

			if (fStateAge >= m_fTimeLife)
			{
				SetState(3);
			}
		}
		break;

		case 3:
		{
			LTFLOAT f = fStateAge / m_fTimeToSize;
			SetSize((1.0f - f) * m_fSizeEnd + f * m_fSizeStart);
			if (fStateAge > m_fTimeToSize)
			{
				Remove();
			}
		}
		break;

		case 4:
		{
			SetSize(m_fSize - m_fTimeUpdate * 0.5f);
			if (m_fSize <= 0.0f)
			{
				m_fSize = 0.0f;
				SetSize(0.0f);
				SetState(5);
				SendAutoEvent("Die");
			}

			if (g_pLTServer->GetTime() - m_fPutOutTime > 1.0f)
			{
				SetState(1);
				LTFLOAT f = (m_fSize - m_fSizeStart) / (m_fSizeEnd + m_fSizeStart);
				m_fStateTime = g_pLTServer->GetTime() - f * m_fTimeToSize;
			}
		}
		break;
	}

	if (m_fScorchRate != 0.0f)
	{
		m_fScorchAlpha += fFrame * m_fScorchRate;
		if (m_fScorchAlpha > 1.0f)
		{
			m_fScorchAlpha = 1.0f;
			m_fScorchRate = 0.0f;
		}
		else if (m_fScorchAlpha < 0.0f)
		{
			m_fScorchAlpha = 0.0f;
			m_fScorchRate = 0.0f;
		}

		((ScaleSprite*)m_pScorch)->DH_SetAlpha(m_fScorchAlpha);
		SetSize(m_fSize);
	}

	if (fTime - m_fNextDamage > 0.5f && m_fSize > m_fSizeEnd * 0.5f)
	{
		m_fNextDamage = fTime + GetRandom(-0.2f, 0.2f);

		LTVector vPos;
		g_pLTServer->GetObjectPos(m_hObject, &vPos);

		LTFLOAT fOuter = m_fSize * 320.0f;
		LTFLOAT fOuterSqr = fOuter * fOuter;
		LTFLOAT fInner = m_fSize * 160.0f;
		LTFLOAT fInnerSqr = fInner * fInner;

		DHAISoundSource* pSources = g_pDHAIMgr->GetSource(0);
		int nCount = 0;
		for (int i = 0; i < g_pDHAIMgr->GetNumSources() && nCount++ <= 1000; i++)
		{
			if (!pSources[i].m_hObj) continue;

			LTVector vSrc;
			g_pLTServer->GetObjectPos(pSources[i].m_hObj, &vSrc);
			if (vPos.y - 40.0f > vSrc.y) continue;

			LTFLOAT fDistSqr = vSrc.DistSqr(vPos);
			// Retail tests for source 0 (the player) and then does the same either way
			LTFLOAT fDamage;
			if (i == 0)
			{
				if (fDistSqr < fInnerSqr)
				{
					fDamage = 5.0f;
				}
				else if (fDistSqr < fOuterSqr)
				{
					fDamage = 1.0f;
				}
				else
				{
					continue;
				}
			}
			else
			{
				if (fDistSqr < fInnerSqr)
				{
					fDamage = 5.0f;
				}
				else if (fDistSqr < fOuterSqr)
				{
					fDamage = 1.0f;
				}
				else
				{
					continue;
				}
			}

			LTVector vDir = vSrc - vPos;

			DamageStruct damage;
			damage.eType = (DamageType)3;
			damage.fDamage = fDamage;
			damage.hDamager = m_hObject;
			damage.vDir = vDir;
			damage.DoDamage(this, pSources[i].m_hObj);
		}
	}

	g_pLTServer->SetNextUpdate(m_hObject, m_fTimeUpdate);
}

// Every three seconds: counts the fires in each AI volume and near each node,
// and marks the volumes (DHAIVolume::SetFlag2) and nodes (SetOnFire) that
// hold more than their size allows. The sound is updated on every call.
void CFireMgr::Update()
{
	UpdateSound();

	LTFLOAT fTime = g_pLTServer->GetTime();
	if (fTime - m_f28 < 3.0f) return;
	m_f28 = fTime;

	int i, nCount;

	nCount = 0;
	for (i = 0; i < g_pDHAINodeMgr->m_nVolumes && nCount++ <= 1000; i++)
	{
		g_abDHVolumeFires[i] = 0;
	}

	nCount = 0;
	for (i = 0; i < g_pDHAINodeMgr->m_dw114 && nCount++ <= 1000; i++)
	{
		g_abDHNodeFires[i] = 0;
	}

	CFire** ppFire = m_Fires.GetItem(TLIT_FIRST);
	nCount = 0;
	while (ppFire && nCount++ <= 1000)
	{
		CFire* pFire = *ppFire;
		ppFire = m_Fires.GetItem(TLIT_NEXT);

		if (pFire->m_nState == 5) continue;

		if (pFire->m_nNode != -1)
		{
			g_abDHVolumeFires[pFire->m_nNode]++;
		}

		LTVector vPos;
		g_pLTServer->GetObjectPos(pFire->m_hObject, &vPos);

		DHAINode* pNode = g_pDHAINodeMgr->FindNearestNodeTo(&vPos);
		if (pNode && (pFire->IsInRange(&pNode->m_vPos) ||
			pFire->IsInRange(&pNode->m_vDoorA) || pFire->IsInRange(&pNode->m_vDoorB)))
		{
			g_abDHNodeFires[pNode->m_nId]++;
		}
	}

	nCount = 0;
	for (i = 0; i < g_pDHAINodeMgr->m_nVolumes && nCount++ <= 1000; i++)
	{
		DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(i);
		LTFLOAT fArea = (pVolume->m_Poly.m_vMax.y - pVolume->m_Poly.m_vMin.y) *
			(pVolume->m_Poly.m_vMax.x - pVolume->m_Poly.m_vMin.x);

		uint8 nMax;
		if (fArea < 2500.0f) nMax = 0;
		else if (fArea < 40000.0f) nMax = 10;
		else if (fArea < 360000.0f) nMax = 20;
		else if (fArea < 25000000.0f) nMax = 50;
		else continue;

		pVolume->SetFlag2(nMax < g_abDHVolumeFires[i]);
	}

	nCount = 0;
	for (i = 0; i < g_pDHAINodeMgr->m_dw114 && nCount++ <= 1000; i++)
	{
		DHAINode* pNode = g_pDHAINodeMgr->GetNode(i);
		LTFLOAT fSize = pNode->m_f74;

		uint8 nMax;
		if (fSize < 150.0f) nMax = 0;
		else if (fSize < 400.0f) nMax = 3;
		else continue;

		pNode->SetOnFire(nMax < g_abDHNodeFires[i]);
	}
}

// Where a fire could spread to: eight directions around it, starting at a
// random angle, fDist away and dropped to the ground; not within fDist - 20
// of another fire; and into another AI volume only through a crossing, and
// through a usable door only when GetRandom(0, 10) <= 2. *pnIndex gets the
// volume.
LTBOOL CFireMgr::FindSpreadPos(CFire* pFire, LTVector* pvPos, int* pnIndex, LTFLOAT fDist)
{
	if (pFire->m_nNode == -1) return LTFALSE;
	if (m_Fires.GetLength() >= m_n20) return LTFALSE;

	LTFLOAT fMin = fDist - 20.0f;
	LTFLOAT fMinSqr = fMin * fMin;

	LTVector vFirePos;
	g_pLTServer->GetObjectPos(pFire->m_hObject, &vFirePos);

	LTFLOAT fStart = (GetRandom(0.0f, 360.0f) * MATH_PI) / 180.0f;

	LTBOOL bRet;
	for (int i = 0; i < 8; i++)
	{
		LTVector vDir;
		vDir.x = (LTFLOAT)cos(i * 0.78539819f + fStart);
		vDir.z = (LTFLOAT)sin(i * 0.78539819f + fStart);
		vDir.y = 0.0f;
		vDir.Normalize();

		*pvPos = vFirePos + vDir * fDist;

		int nNode = g_pDHAINodeMgr->DH_FindNode(pvPos);
		if (nNode != -1)
		{
			LTFLOAT fY = pvPos->y;
			pvPos->y += fDist;
			DH_FindGround(pvPos, -10000.0f);
			if (fY - pvPos->y <= 100.0f)
			{
				CFire** ppFire = m_Fires.GetItem(TLIT_FIRST);

				bRet = LTTRUE;
				int nCount = 0;
				while (ppFire && nCount++ <= 1000)
				{
					CFire* pOther = *ppFire;
					ppFire = m_Fires.GetItem(TLIT_NEXT);

					LTVector vPos;
					g_pLTServer->GetObjectPos(pOther->m_hObject, &vPos);
					if (vPos.DistSqr(*pvPos) < fMinSqr)
					{
						bRet = LTFALSE;
						break;
					}
				}

				if (bRet && pFire->m_nNode != nNode)
				{
					DHAINode* pNode;
					if (!g_pDHAINodeMgr->FindCrossing(vFirePos, pFire->m_nNode, *pvPos, nNode, &pNode, 0x40))
					{
						bRet = LTFALSE;
					}
					else
					{
						if (!pNode)
						{
							bRet = LTFALSE;
						}
						else if ((pNode->m_dwFlags & 4) && pNode->m_pRegion->CanUse(pNode->m_nDoorCmd) &&
							GetRandom(0, 10) > 2)
						{
							bRet = LTFALSE;
						}
					}
				}

				if (bRet)
				{
					*pnIndex = nNode;
					break;
				}
			}
			else
			{
				bRet = LTFALSE;
			}
		}
		else
		{
			bRet = LTFALSE;
		}
	}

	return bRet;
}

// The extinguisher's spray (CPlayerObj::HandleFireMsg): at most every 0.3 s, damage type 14 to each
// fire ahead of pvPos along pvDir, within 128 of the line and the weapon's range, that nothing solid hides.
static inline LTVector DH_Vec3(LTFLOAT x, LTFLOAT y, LTFLOAT z) { return LTVector(x, y, z); }
static inline void DH_Set(LTVector& d, const LTVector& v) { d = v; }
void CFireMgr::Spray(LTVector* pvPos, LTVector* pvDir)
{
	LTFLOAT fTime = g_pLTServer->GetTime();
	if (fTime - m_fLastUpdate < 0.3f) return;
	m_fLastUpdate = fTime;

	CFire** ppFire = m_Fires.GetItem(TLIT_FIRST);
	int nCount = 0;
	LTVector vPos, vDir;
	vPos = *pvPos;
	vDir = *pvDir;
	while (ppFire && nCount++ <= 1000)
	{
		CFire* pFire = *ppFire;
		ppFire = m_Fires.GetItem(TLIT_NEXT);

		LTVector vFire;
		g_pLTServer->GetObjectPos(pFire->m_hObject, &vFire);

		LTVector vRel = vFire - vPos;
		LTFLOAT fDot = vRel.Dot(vDir);
		if (fDot < 0.0f) continue;

		LTVector vClosest;
		vClosest = vDir * fDot + vPos;

		LTFLOAT fDist = Max(vClosest.Dist(vFire), 1.0f);
		if (fDist > 128.0f) continue;

		if (vClosest.Dist(vPos) > DH_GetWeapon9Range()) continue;

		IntersectQuery iQuery;
		IntersectInfo iInfo;
		iQuery.m_From = vPos;
		LTVector vBack = DH_Vec3(vDir.x * 50.0f, vDir.y * 50.0f, vDir.z * 50.0f);
		LTVector vTo = DH_Vec3(vFire.x - vBack.x, vFire.y - vBack.y, vFire.z - vBack.z);
		iQuery.m_To = vTo;
		iQuery.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;
		iQuery.m_FilterFn = DH_CanBurn;
		if (g_pLTServer->IntersectSegment(&iQuery, &iInfo)) continue;

		DamageStruct damage;
		damage.eType = (DamageType)14;
		damage.hDamager = g_hDHPlayerObject;
		DH_Set(damage.vPos, g_vDHInvalidPos);
		damage.DoDamage((LPBASECLASS)g_pDHPlayerObj, pFire->m_hObject);
	}
}

