// Die Hard's Nail, which CSpear::HandleImpact spawns where a nail sticks in the world: a model
// on BaseClass, not GameBase, that removes itself once its lifetime is up, checking once a
// second. Its PostPropRead always takes the nails model and skin, whatever the spawn string said.

#include "gamebase_dh.h"
#include <string.h>

// Die Hard's property reader
void SetPropSource(uint32 dwUserData);
LTBOOL GetPropString(const char* szName, char* szBuf);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);

// The object flags a nail gets and its second flag word
#define NAIL_FLAGS		0x8012101
#define NAIL_FLAGS2		0x21

class Nail : public BaseClass
{
public:
	Nail();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return BaseClass::ObjectMessageFn(hSender, messageID, hRead);
	}

	LTBOOL ReadProp(ObjectCreateStruct *pStruct);
	void PostPropRead(ObjectCreateStruct *pStruct);
	void InitialUpdate();
	void Update();
	void Remove();

	LTFLOAT		m_fLifeTime;	// "LifeTime", 15
	LTFLOAT		m_fStartTime;
	uint32		m_dw18;
	LTBOOL		m_bRemoved;
	uint32		m_dwFlags;	// OR'd into the object's flags
	char		m_szFilename[256];	// "Filename"
	char		m_szSkin[256];	// "Skin"
};

BEGIN_CLASS(Nail)
END_CLASS_DEFAULT(Nail, BaseClass, NULL, NULL)	// Class flags 0

Nail::Nail() : BaseClass(OT_MODEL)
{
	m_fLifeTime = 15.0f;
	m_fStartTime = 0.0f;
	m_bRemoved = LTFALSE;
	m_dwFlags = 0;
}

uint32 Nail::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			ReadProp((ObjectCreateStruct*)pData);
			uint32 dwRet = BaseClass::EngineMessageFn(MID_PRECREATE, pData, fData);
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

	return BaseClass::EngineMessageFn(messageID, pData, fData);
}

LTBOOL Nail::ReadProp(ObjectCreateStruct *pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropReal("LifeTime", &m_fLifeTime);
	GetPropString("Filename", m_szFilename);
	GetPropString("Skin", m_szSkin);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}

	return LTTRUE;
}

void Nail::PostPropRead(ObjectCreateStruct *pStruct)
{
	if (!pStruct) return;

	char* pDst = m_szFilename;
	strncpy(pDst, "SFX\\Projectiles\\Models\\nails.ltb", 255);
	pDst[255] = '\0';
	pDst = m_szSkin;
	strncpy(pDst, "SFX\\Projectiles\\Textures\\nails.dtx", 255);
	pDst[255] = '\0';

	pStruct->m_Flags |= NAIL_FLAGS;
	pStruct->m_ObjectType = OT_MODEL;
	m_dwFlags |= pStruct->m_Flags;
	pStruct->m_Flags2 |= NAIL_FLAGS2;
}

void Nail::InitialUpdate()
{
	uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
	g_pLTServer->SetObjectFlags(m_hObject, m_dwFlags | dwFlags);

	LTVector vDims;
	g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, g_pLTServer->GetModelAnimation(m_hObject));
	g_pLTServer->SetObjectDims(m_hObject, &vDims);

	m_fStartTime = g_pLTServer->GetTime();
	g_pLTServer->SetNextUpdate(m_hObject, 1.0f);
}

void Nail::Update()
{
	g_pLTServer->SetNextUpdate(m_hObject, 1.0f);

	LTFLOAT fTime = g_pLTServer->GetTime();
	if (fTime - m_fStartTime > m_fLifeTime)
	{
		Remove();
	}
}

void Nail::Remove()
{
	if (!m_bRemoved)
	{
		g_pLTServer->RemoveObject(m_hObject);
		m_bRemoved = LTTRUE;
	}
}
