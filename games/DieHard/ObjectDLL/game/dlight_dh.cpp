// DLight, a dynamic light NOLF does not have. Its properties come from Die Hard's property reader and go to the client
// in a special effect; a "fakeattach" property attaches it to an object's socket. Its messages go to BaseClass, not GameBase.

#include "gamebase_dh.h"
#include "iltmodel.h"
#include <string.h>

// NOLF's ServerUtilities FindNamedObject
LTRESULT FindNamedObject(const char* szName, HOBJECT & hObj, LTBOOL bMultipleOkay);

// Die Hard's property reader
void SetPropSource(uint32 dwUserData);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
LTBOOL DH_GetPropVector(const char* pName, LTVector* pVal);

#define DLIGHT_FAKEATTACH	0x10000000

// A property list item's value as a truth value
inline LTBOOL DH_PropItemBool(DHPropItem* pItem)
{
	switch (pItem->m_eType)
	{
		case 5: return pItem->m_nInt != 0;
		case 6: return pItem->m_fReal != 0.0f;
		case 7: return pItem->m_dwUint;
	}
	return LTFALSE;
}

class DLight : public GameBase
{
public:
	DLight();
	virtual ~DLight() {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return BaseClass::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual LTBOOL DH_SetProps(DHPropList* pPropList);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	void SendFX();
	void ReadProp(ObjectCreateStruct *pStruct);

	uint8			m_bSaveMark;		// the raw save block starts after it
	uint32			m_dwLightFlags;		// DLIGHT_FAKEATTACH
	HOBJECT			m_hAttach;			// "object"
	HMODELSOCKET	m_hSocket;			// "socket"
	LTVector		m_vColor;			// "Color"
	LTVector		m_vPos;				// "Pos"
	LTFLOAT			m_fMinRadius;
	LTFLOAT			m_fMaxRadius;
	LTFLOAT			m_fRampUpTime;
	LTFLOAT			m_fMaxTime;
	LTFLOAT			m_fMinTime;
	LTFLOAT			m_fRampDownTime;
	uint32			m_dw64;				// the raw save block ends here
};

BEGIN_CLASS(DLight)
END_CLASS_DEFAULT(DLight, GameBase, NULL, NULL)

DLight::DLight() : GameBase()
{
	m_dwLightFlags	= 0;
	m_hAttach		= LTNULL;
	m_hSocket		= LTNULL;
	m_vColor.Init(1.0f, 1.0f, 1.0f);
	m_vPos.Init();
	m_fMinRadius	= 100.0f;
	m_fMaxRadius	= 200.0f;
	m_fRampUpTime	= 1.0f;
	m_fMaxTime		= 5.0f;
	m_fMinTime		= 3.0f;
	m_fRampDownTime	= 1.0f;
}

uint32 DLight::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_PRECREATE:
		{
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
			if (fData != PRECREATE_SAVEGAME)
			{
				pStruct->m_ObjectType = OT_NORMAL;
				pStruct->m_Flags |= FLAG_VISIBLE | FLAG_DONTLIGHTBACKFACING;
				ReadProp(pStruct);
			}
		}
		break;

		case MID_UPDATE:
		{
			LTransform transform;
			g_pLTServer->GetModelLT()->GetSocketTransform(m_hAttach, m_hSocket, transform, LTTRUE);
			g_pLTServer->SetObjectPos(m_hObject, &transform.m_Pos);
			g_pLTServer->SetObjectRotation(m_hObject, &transform.m_Rot);
			SetNextUpdate(0.01f);
		}
		break;

		case MID_INITIALUPDATE:
		{
			SendFX();
			SetNextUpdate(0.0f);
		}
		break;

		default : break;
	}

	return BaseClass::EngineMessageFn(messageID, pData, fData);
}

void DLight::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the 32-bit offsets move on x64
	hWrite->WriteRaw(&m_bSaveMark + 1, (uint8*)(&m_dw64) - (uint8*)(&m_bSaveMark + 1));
	hWrite->WriteObject(m_hAttach);
}

void DLight::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the 32-bit offsets move on x64
	hRead->ReadRawFL(&m_bSaveMark + 1, (uint8*)(&m_dw64) - (uint8*)(&m_bSaveMark + 1));
	hRead->ReadObjectFL(m_hAttach);
}

void DLight::SendFX()
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartSpecialEffectMessage(this);
	hMessage->WriteByte(7);
	hMessage->WriteVector(m_vColor);
	hMessage->WriteVector(m_vPos);
	hMessage->WriteFloat(m_fMinRadius);
	hMessage->WriteFloat(m_fMaxRadius);
	hMessage->WriteFloat(m_fRampUpTime);
	hMessage->WriteFloat(m_fMaxTime);
	hMessage->WriteFloat(m_fMinTime);
	hMessage->WriteFloat(m_fRampDownTime);
	uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
	hMessage->WriteDWord(dwFlags);
	g_pLTServer->EndMessage(hMessage);
}

void DLight::ReadProp(ObjectCreateStruct *pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropVector("Color", &m_vColor);
	DH_GetPropVector("Pos", &m_vPos);
	DH_GetPropReal("MinRadius", &m_fMinRadius);
	DH_GetPropReal("MaxRadius", &m_fMaxRadius);
	DH_GetPropReal("RampUpTime", &m_fRampUpTime);
	DH_GetPropReal("MaxTime", &m_fMaxTime);
	DH_GetPropReal("MinTime", &m_fMinTime);
	DH_GetPropReal("RampDownTime", &m_fRampDownTime);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}
}

LTBOOL DLight::DH_SetProps(DHPropList* pPropList)
{
	int nCount = pPropList->GetCount();
	for (int i=0; i < nCount; i++)
	{
		DHPropItem* pItem = pPropList->GetItem(i);
		if (!pItem) continue;
		const char* szName = pItem->m_szName;
		if (_stricmp(szName, "fakeattach") != 0) continue;

		m_dwLightFlags &= ~DLIGHT_FAKEATTACH;
		m_dwLightFlags |= (DH_PropItemBool(pItem) ? DLIGHT_FAKEATTACH : 0);

		if (DH_PropItemBool(pItem))
		{
			DHPropItem* pObject = pPropList->Find("object");
			if (!pObject)
			{
				m_dwLightFlags &= ~DLIGHT_FAKEATTACH;
				break;
			}

			DHPropItem* pSocket = pPropList->Find("socket");
			if (!pSocket)
			{
				m_dwLightFlags &= ~DLIGHT_FAKEATTACH;
				break;
			}

			if (FindNamedObject(pObject->GetString(), m_hAttach, LTFALSE) != LT_OK)
			{
				m_dwLightFlags &= ~DLIGHT_FAKEATTACH;
				break;
			}

			if (g_pLTServer->GetModelLT()->GetSocket(m_hAttach, (char*)pSocket->GetString(), m_hSocket) != LT_OK)
			{
				m_dwLightFlags &= ~DLIGHT_FAKEATTACH;
				break;
			}
		}

		SetNextUpdate(0.01f);
	}

	return GameBase::DH_SetProps(pPropList);
}

