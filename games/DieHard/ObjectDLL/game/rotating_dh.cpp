// Die Hard's CRotating: a world model that spins about its RotateDir axes when "TRIGGER"ed,
// speeding up by 1.015 a second to seven times RotateDir, and that winds down to rest on
// a multiple of 90 degrees (plus 45) when triggered again or when its Health runs out.
// It then sends "ON" to its FXObjectName and fires the "Stopping" auto event. Crushing
// something hurts it by ten times the sum of the spin rates (damage type 5).

#include "gamebase_dh.h"
#include "iltcommon.h"
#include <math.h>
#include <string.h>

#define MID_DH_CRUSH		1008	// Sent with the object being crushed

void SendTriggerMsgToObject(LPBASECLASS pSender, HOBJECT hObj, HSTRING hMsg);

#include "dh/Destructible.h"

static char*	s_szTrigger		= "TRIGGER";
LTFLOAT			g_fRotatingStopTime		= 5.0f;
LTFLOAT			g_fRotatingStopAngle	= 45.0f;

// The angle (radians) a spin at fRate comes to rest on, starting from
// fAngle: a multiple of 90 degrees plus g_fRotatingStopAngle.
// The casts stop the compiler folding the constants, as retail multiplies by each separately
static LTFLOAT CalcRestAngle(LTFLOAT fAngle, LTFLOAT fRate)
{
	int nStop = (int)((LTFLOAT)((LTFLOAT)((LTFLOAT)(g_fRotatingStopTime * fRate * 180.0f) / MATH_PI) * 0.5f) / -90.0f);
	int nStart = (int)((LTFLOAT)((LTFLOAT)(fAngle * 180.0f) / MATH_PI) / 90.0f);
	return (LTFLOAT)(((nStart - nStop + 3) * 90.0f + g_fRotatingStopAngle) * MATH_PI) / 180.0f;
}

// One axis winding down at a constant deceleration.
class CRotatingSpin
{
public:
	void Setup(LTFLOAT fValue, LTFLOAT fRate);
	void Get(LTFLOAT* pfValue, LTFLOAT* pfRate);

	LTFLOAT		m_fStartTime;
	LTFLOAT		m_fEndTime;
	LTFLOAT		m_fDuration;
	LTFLOAT		m_fValue;	// The rest value
	LTFLOAT		m_fAccel;
	LTBOOL		m_bActive;
};

void CRotatingSpin::Setup(LTFLOAT fValue, LTFLOAT fRate)
{
	LTFLOAT fAbs = (LTFLOAT)fabs(fRate);
	if (fAbs < 0.0001f)
	{
		m_fValue = fValue;
		m_bActive = LTFALSE;
		return;
	}

	m_fValue = CalcRestAngle(fValue, fRate);
	LTFLOAT fTime = g_pLTServer->GetTime();
	m_fStartTime = fTime;
	m_bActive = LTTRUE;

	LTFLOAT fDur = -((fValue - m_fValue) * 2.0f / fRate);
	m_fDuration = fDur;
	m_fEndTime = fDur + fTime;
	m_fAccel = -(fRate / (fDur * 2.0f));
}

void CRotatingSpin::Get(LTFLOAT* pfValue, LTFLOAT* pfRate)
{
	if (!m_bActive)
	{
		*pfValue = m_fValue;
		*pfRate = 0.0f;
		return;
	}

	LTFLOAT fTime = g_pLTServer->GetTime();
	LTFLOAT fLeft = m_fDuration - (fTime > m_fEndTime ? m_fDuration : fTime - m_fStartTime);

	*pfValue = m_fAccel * fLeft * fLeft + m_fValue;
	*pfRate = m_fAccel * fLeft * 2.0f;
}

// The three axes.
class CRotatingSpin3
{
public:
	void Setup(LTVector vValue, LTVector vRate);
	void Get(LTVector* pvValue, LTVector* pvRate);

	CRotatingSpin	m_X;
	CRotatingSpin	m_Y;
	CRotatingSpin	m_Z;
};

void CRotatingSpin3::Setup(LTVector vValue, LTVector vRate)
{
	m_X.Setup(vValue.x, vRate.x);
	m_Y.Setup(vValue.y, vRate.y);
	m_Z.Setup(vValue.z, vRate.z);
}

void CRotatingSpin3::Get(LTVector* pvValue, LTVector* pvRate)
{
	m_X.Get(&pvValue->x, &pvRate->x);
	m_Y.Get(&pvValue->y, &pvRate->y);
	m_Z.Get(&pvValue->z, &pvRate->z);
}

class CRotating : public GameBase
{
public:
	CRotating();
	virtual ~CRotating() {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	LTBOOL	ReadProp(ObjectCreateStruct* pStruct);
	void	InitialUpdate(int nInfo);
	void	PostPropRead(ObjectCreateStruct* pStruct);
	void	StartStopping();
	LTBOOL	Update();
	void	HandleCrush(HOBJECT hSender, HOBJECT hObj);
	void	Toggle(LTBOOL bTrigger);
	void	HandleDamage(HMESSAGEREAD hRead);

	uint32		m_dw24;
	HSTRING		m_hstrFXObjectName;	// "FXObjectName"
	uint8		m_nSaveMarker;	// The raw block starts after it
	uint8		m_pad2d[7];
	LTFLOAT		m_f34;
	LTFLOAT		m_f38;
	LTFLOAT		m_f3c;
	LTFLOAT		m_fHealth;	// "Health"
	LTVector	m_vRotateDir;	// "RotateDir"
	LTVector	m_v50;
	LTBOOL		m_bStartOn;	// "StartOn"
	LTBOOL		m_bOn;
	LTBOOL		m_bOff;
	LTBOOL		m_bDestroyed;
	uint32		m_dw6c[4];
	LTVector	m_vAngles;
	LTVector	m_vMaxRate;	// Times RotateDir
	LTVector	m_vRate;
	uint32		m_dwA0;
	uint32		m_dwA4;
	CRotatingSpin3	m_Spin;
	uint32		m_dwF0;
};

BEGIN_CLASS(CRotating)
	ADD_BOOLPROP(Visible, LTTRUE)
	ADD_BOOLPROP(Solid, LTTRUE)
	ADD_BOOLPROP(Chromakey, LTFALSE)
	ADD_VECTORPROP_VAL(RotateDir, 0.0f, 0.1f, 0.0f)
	ADD_BOOLPROP(StartOn, LTFALSE)
	ADD_REALPROP(Health, 30.0f)
	ADD_STRINGPROP_FLAG(FXObjectName, "", PF_OBJECTLINK)
END_CLASS_DEFAULT(CRotating, GameBase, LTNULL, LTNULL)

CRotating::CRotating() : GameBase(OT_WORLDMODEL)
{
	m_vRotateDir.Init();
	m_v50.Init();
	m_bStartOn = LTFALSE;
	m_bOn = LTFALSE;
	m_f34 = 0.0f;
	m_bDestroyed = LTFALSE;
	m_hstrFXObjectName = LTNULL;
	m_f38 = 0.0f;
	m_dwA0 = 0;
	m_bOff = LTTRUE;
	m_f3c = 0.0f;
	m_fHealth = 0.0f;
	m_vAngles.z = 0.0f;
	m_vAngles.y = 0.0f;
	m_vAngles.x = 0.0f;
	m_vRate.z = 0.0f;
	m_vRate.y = 0.0f;
	m_vRate.x = 0.0f;
	m_vMaxRate.x = m_vMaxRate.y = m_vMaxRate.z = 7.0f;
}

uint32 CRotating::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_UPDATE:
		{
			Update();
		}
		break;

		case MID_INITIALUPDATE:
		{
			InitialUpdate((int)fData);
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
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

uint32 CRotating::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	switch (messageID)
	{
		case MID_DAMAGE:
		{
			HandleDamage(hRead);
		}
		break;

		case MID_DH_CRUSH:
		{
			HandleCrush(hSender, g_pLTServer->ReadFromMessageObject(hRead));
		}
		break;
	}

	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

LTBOOL CRotating::ReadProp(ObjectCreateStruct* pStruct)
{
	g_pLTServer->GetPropVector("RotateDir", &m_vRotateDir);
	g_pLTServer->GetPropBool("StartOn", &m_bStartOn);
	g_pLTServer->GetPropReal("Health", &m_fHealth);

	char szName[128];
	szName[0] = '\0';
	g_pLTServer->GetPropString("FXObjectName", szName, 127);
	if (szName[0])
	{
		m_hstrFXObjectName = g_pLTServer->CreateString(szName);
	}

	return LTTRUE;
}

void CRotating::InitialUpdate(int nInfo)
{
	LTVector vAngles, vRate;
	m_Spin.Get(&vAngles, &vRate);

	LTRotation rRot;
	g_pLTServer->SetupEuler(&rRot, vAngles.x, vAngles.y, vAngles.z);
	g_pLTServer->SetObjectRotation(m_hObject, &rRot);

	if (m_bStartOn)
	{
		m_bOn = LTTRUE;
		m_bOff = LTFALSE;
	}
	else
	{
		m_bOn = LTFALSE;
		m_bOff = LTTRUE;
	}

	m_Spin.Setup(LTVector(m_vAngles.x, m_vAngles.y, m_vAngles.z), LTVector(m_vRate.x, m_vRate.y, m_vRate.z));

	uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
	g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags | 0x20000);
	g_pLTServer->SetForceIgnoreLimit(m_hObject, 1.0f);
	SetNextUpdate(0.0001f);
}

void CRotating::PostPropRead(ObjectCreateStruct* pStruct)
{
	char* pDst = pStruct->m_Filename;
	strncpy(pDst, pStruct->m_Name, MAX_CS_FILENAME_LEN);
	pDst[MAX_CS_FILENAME_LEN] = '\0';
	pStruct->m_SkinName[0] = '\0';

	pStruct->m_Flags |= 0xa10100;
	pStruct->m_ObjectType = OT_WORLDMODEL;
}

void CRotating::StartStopping()
{
	m_Spin.Setup(LTVector(m_vAngles.x, m_vAngles.y, m_vAngles.z), LTVector(m_vRate.x, m_vRate.y, m_vRate.z));
}

LTBOOL CRotating::Update()
{
	if (m_bOn)
	{
		LTRotation rRot;
		LTFLOAT fFrameTime = g_pLTServer->GetFrameTime();

		if (m_vRotateDir.x != 0.0f)
		{
			m_vRate.x += fFrameTime * 1.015f;
			LTFLOAT fMax = m_vMaxRate.x * m_vRotateDir.x;
			if (m_vRate.x > fMax) m_vRate.x = fMax;
			m_vAngles.x += fFrameTime * m_vRate.x;
		}

		if (m_vRotateDir.y != 0.0f)
		{
			m_vRate.y += fFrameTime * 1.015f;
			LTFLOAT fMax = m_vMaxRate.y * m_vRotateDir.y;
			if (m_vRate.y > fMax) m_vRate.y = fMax;
			m_vAngles.y += fFrameTime * m_vRate.y;
		}

		if (m_vRotateDir.z != 0.0f)
		{
			m_vRate.z += fFrameTime * 1.015f;
			LTFLOAT fMax = m_vMaxRate.z * m_vRotateDir.z;
			if (m_vRate.z > fMax) m_vRate.z = fMax;
			m_vAngles.z += fFrameTime * m_vRate.z;
		}

		g_pLTServer->SetupEuler(&rRot, m_vAngles.x, m_vAngles.y, m_vAngles.z);
		g_pLTServer->SetObjectRotation(m_hObject, &rRot);
	}
	else
	{
		LTVector vAngles, vRate;
		m_Spin.Get(&vAngles, &vRate);

		LTRotation rRot;
		g_pLTServer->SetupEuler(&rRot, vAngles.x, vAngles.y, vAngles.z);
		g_pLTServer->SetObjectRotation(m_hObject, &rRot);

		m_vAngles.x = vAngles.x;
		m_vAngles.y = vAngles.y;
		m_vAngles.z = vAngles.z;
		m_vRate.x = vRate.x;
		m_vRate.y = vRate.y;
		m_vRate.z = vRate.z;
	}

	SetNextUpdate(0.01f);
	return LTTRUE;
}

void CRotating::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	ConParse parse;
	parse.Init((char*)szMsg);
	ILTCommon* pCommon = g_pLTServer->Common();

	if (!pCommon) return;

	while (pCommon->Parse(&parse) == LT_OK)
	{
		if (parse.m_nArgs > 0 && parse.m_Args[0])
		{
			if (_stricmp(parse.m_Args[0], s_szTrigger) == 0)
			{
				Toggle(LTTRUE);
			}
		}
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

void CRotating::HandleCrush(HOBJECT hSender, HOBJECT hObj)
{
	LTFLOAT fDamage = (m_vRate.z + m_vRate.y + m_vRate.x) * 10.0f;
	if (fDamage < 0.1f) return;

	DamageStruct damage;
	damage.eType = (DamageType)5;
	damage.fDamage = fDamage;
	damage.DoDamage(this, hObj);
}

void CRotating::Toggle(LTBOOL bTrigger)
{
	if (m_bDestroyed) return;

	if (m_bOn)
	{
		m_bOn = LTFALSE;
		m_bOff = LTTRUE;
		StartStopping();
	}
	else
	{
		m_bOn = LTTRUE;
		m_bOff = LTFALSE;
	}

	SetNextUpdate(0.0001f);
}

// The hit point and the float after it are read into one 16 byte local
void CRotating::HandleDamage(HMESSAGEREAD hRead)
{
	LTVector vDir;
	LTVector vDir2;
	LTPlane plane;

	g_pLTServer->ReadFromMessageVector(hRead, &vDir);
	g_pLTServer->ReadFromMessageFloat(hRead);
	LTFLOAT fDamage = g_pLTServer->ReadFromMessageFloat(hRead);
	int nType = g_pLTServer->ReadFromMessageByte(hRead);
	g_pLTServer->ReadFromMessageObject(hRead);
	g_pLTServer->ReadFromMessageObject(hRead);
	g_pLTServer->ReadFromMessageVector(hRead, &plane.m_Normal);
	plane.m_Dist = g_pLTServer->ReadFromMessageFloat(hRead);
	g_pLTServer->ReadFromMessageVector(hRead, &vDir2);

	if (m_fHealth <= 0.0f || nType == 2) return;

	m_fHealth -= fDamage;
	if (m_fHealth > 0.0f) return;

	m_fHealth = 0.0f;
	if (!m_bOn) return;

	StartStopping();
	m_bOn = LTFALSE;
	m_bOff = LTTRUE;
	m_bDestroyed = LTTRUE;

	char* szName = g_pLTServer->GetStringData(m_hstrFXObjectName);
	ObjArray<HOBJECT, 1> objArray;
	g_pLTServer->FindNamedObjects(szName, objArray);
	if (!objArray.NumObjects()) return;

	HOBJECT hObj = objArray.GetObject(0);
	HSTRING hMsg = g_pLTServer->CreateString("ON");
	SendTriggerMsgToObject(this, hObj, hMsg);
	g_pLTServer->FreeString(hMsg);

	SendAutoEvent("Stopping");
	SetNextUpdate(0.0001f);
}

void CRotating::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the offsets differ on x64
	hWrite->WriteRaw(&m_nSaveMarker + 1, (uint8*)(&m_dwF0) - (uint8*)(&m_nSaveMarker + 1));
	hWrite->WriteHString(m_hstrFXObjectName);
}

void CRotating::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the offsets differ on x64
	hRead->ReadRawFL(&m_nSaveMarker + 1, (uint8*)(&m_dwF0) - (uint8*)(&m_nSaveMarker + 1));
	hRead->ReadHStringFL(m_hstrFXObjectName);

	LTVector vAngles, vRate;
	m_Spin.Get(&vAngles, &vRate);

	LTRotation rRot;
	g_pLTServer->SetupEuler(&rRot, vAngles.x, vAngles.y, vAngles.z);
	g_pLTServer->SetObjectRotation(m_hObject, &rRot);
}
