// Die Hard's Glass, a breakable world model pane. On MID_DAMAGE, if it can break and has not,
// it plays one of three "large_glass%i_impact" sounds, sends special effect 44 with its
// position, dims, rotation and the damage direction, and removes itself.

#include "gamebase_dh.h"
#include <stdio.h>
#include <string.h>

LTFLOAT GetRandom(LTFLOAT min, LTFLOAT max);
int GetRandom(int lo, int hi);
// Plays a sound described by a PlaySoundInfo
LTRESULT DH_PlaySound(PlaySoundInfo* pInfo, int bAlert);

class Glass : public GameBase
{
public:
	Glass() : GameBase(OT_WORLDMODEL)
	{
		m_fAlpha = 1.0f;
		m_fBroken = 0.0f;
	}
	virtual ~Glass() {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	uint32		m_dw24;
	LTFLOAT		m_fAlpha;	// 1.0, -10.0 once broken
	LTFLOAT		m_fBroken;	// 0.0, 1.0 once broken
	LTBOOL		m_bCanBreak;
	LTBOOL		m_bClipBrush;
	uint32		m_dw38;
};

BEGIN_CLASS(Glass)
	ADD_BOOLPROP(Visible, LTTRUE)
	ADD_BOOLPROP(Solid, LTTRUE)
	ADD_BOOLPROP(CanBreak, LTFALSE)
	ADD_BOOLPROP(ClipBrush, LTFALSE)
END_CLASS_DEFAULT(Glass, GameBase, LTNULL, LTNULL)

// The intersect filter: only the object asked about.
static bool GlassFilterFn(HOBJECT hTest, void *pUserData)
{
	return ((HOBJECT)pUserData == hTest);
}

void GetGlassPlane(HOBJECT hObj, LTVector vFrom, LTPlane* pPlane)
{
	static HCLASS hGlass = g_pLTServer->GetClass("Glass");
	HCLASS hClass = g_pLTServer->GetObjectClass(hObj);
	if (!g_pLTServer->IsKindOf(hClass, hGlass)) return;

	IntersectInfo iInfo;
	IntersectQuery qInfo;
	LTVector vPos;
	g_pLTServer->GetObjectPos(hObj, &vPos);

	qInfo.m_Flags		= INTERSECT_OBJECTS | INTERSECT_HPOLY;
	qInfo.m_From		= vFrom;
	qInfo.m_To			= vPos;
	qInfo.m_FilterFn	= GlassFilterFn;
	qInfo.m_pUserData	= hObj;

	if (g_pLTServer->IntersectSegment(&qInfo, &iInfo))
	{
		*pPlane = iInfo.m_Plane;
	}
}

// The m_bCanBreak test is written in both branches of the clip test, as retail tests it
uint32 Glass::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
			pStruct->m_Flags |= FLAG_GOTHRUWORLD;
			pStruct->m_ObjectType = OT_WORLDMODEL;
			g_pLTServer->GetPropString("Name", pStruct->m_Filename, 127);
			g_pLTServer->GetPropBool("CanBreak", &m_bCanBreak);
			g_pLTServer->GetPropBool("ClipBrush", &m_bClipBrush);
		}
		break;

		case MID_INITIALUPDATE:
		{
			uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
			if (!m_bClipBrush)
			{
				dwUsrFlags |= 0x204;
				if (m_bCanBreak)
				{
					dwUsrFlags |= 0x800000;
				}
			}
			else
			{
				dwUsrFlags |= 0x701;
				if (m_bCanBreak)
				{
					dwUsrFlags |= 0x800000;
				}
			}
			g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags);
			SetNextUpdate(0.0f, 0);
		}
		break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

// Where the damage message says the hit was, and how hard.
struct DHGlassHit
{
	LTVector	vPos;
	LTFLOAT		fImpulse;
};

// The impact point and impulse are read into one struct, as CProp's damage handler does
uint32 Glass::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	if (messageID == MID_DAMAGE && m_fBroken == 0.0f && m_bCanBreak)
	{
		DHGlassHit hit;
		LTVector vPos, vDims;
		LTRotation rRot;
		LTVector vDir;
		PlaySoundInfo playSoundInfo;
		char szSound[512];

		g_pLTServer->ReadFromMessageVector(hRead, &vDir);
		g_pLTServer->ReadFromMessageFloat(hRead);
		g_pLTServer->ReadFromMessageFloat(hRead);
		g_pLTServer->ReadFromMessageByte(hRead);
		g_pLTServer->ReadFromMessageObject(hRead);
		g_pLTServer->ReadFromMessageObject(hRead);
		g_pLTServer->ReadFromMessageVector(hRead, &hit.vPos);
		hit.fImpulse = g_pLTServer->ReadFromMessageFloat(hRead);

		GetRandom(0.0f, 2.0f);
		m_fAlpha = -10.0f;

		memset(&playSoundInfo, 0, sizeof(PlaySoundInfo));
		playSoundInfo.m_dwFlags = PLAYSOUND_ONCE;

		sprintf(szSound, "Sound\\Surface\\Glass\\large_glass%i_impact.wav", GetRandom(1, 3));
		strncpy(playSoundInfo.m_szSoundName, szSound, _MAX_PATH);
		playSoundInfo.m_hObject = m_hObject;
		playSoundInfo.m_nPriority = 2;
		DH_PlaySound(&playSoundInfo, 0);

		g_pLTServer->GetObjectPos(m_hObject, &vPos);
		g_pLTServer->GetObjectDims(m_hObject, &vDims);
		g_pLTServer->GetObjectRotation(m_hObject, &rRot);

		HMESSAGEWRITE hMessage = g_pLTServer->StartInstantSpecialEffectMessage(&vPos);
		g_pLTServer->WriteToMessageByte(hMessage, 44);
		g_pLTServer->WriteToMessageVector(hMessage, &vPos);
		g_pLTServer->WriteToMessageVector(hMessage, &vDims);
		g_pLTServer->WriteToMessageRotation(hMessage, &rRot);
		g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
		g_pLTServer->WriteToMessageVector(hMessage, &hit.vPos);
		g_pLTServer->WriteToMessageFloat(hMessage, hit.fImpulse);
		g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);

		Remove();
		m_fBroken = 1.0f;
	}

	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

void Glass::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the offsets differ on x64
	hWrite->WriteRaw((uint8*)&m_dw24 + 1, (uint8*)(&m_dw38) - (uint8*)((uint8*)&m_dw24 + 1));
}

void Glass::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the offsets differ on x64
	hRead->ReadRawFL((uint8*)&m_dw24 + 1, (uint8*)(&m_dw38) - (uint8*)((uint8*)&m_dw24 + 1));
}
