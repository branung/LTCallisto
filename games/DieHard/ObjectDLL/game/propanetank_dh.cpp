// Die Hard's PropaneTank, SecurityMonitor's shape without the trigger: a model placed on the
// floor at its first update, solid and ray hit. Its property array is generated in
// props_dh.cpp and repeated here for the class macros.

#include "gamebase_dh.h"
#include "iltphysics.h"
#include <string.h>

// Points Die Hard's property reader at the create struct's data
void SetPropSource(uint32 dwUserData);
// Reads a named string property into an HSTRING
void DH_GetPropHString(const char* pName, HSTRING* phStr);
LTBOOL MoveObjectToFloor(HOBJECT hObj);

class PropaneTank : public GameBase
{
public:
	PropaneTank() : GameBase(OT_MODEL)
	{
		m_hstrModel = LTNULL;
		m_hstrSkin = LTNULL;
	}
	virtual ~PropaneTank() {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);

	void ReadProp(ObjectCreateStruct* pStruct);
	void PostPropRead(ObjectCreateStruct* pStruct);

	char		m_szModel[256];
	char		m_szSkin[256];
	HSTRING		m_hstrModel;	// "ModelFile"
	HSTRING		m_hstrSkin;	// "SkinFile"
};

BEGIN_CLASS(PropaneTank)
	ADD_STRINGPROP_FLAG(ModelFile, "Props\\Models\\Misc\\propane\\propane.ltb", 0x4014)
	ADD_STRINGPROP_FLAG(SkinFile, "Props\\Textures\\Misc\\invalid.dtx", 0x4000)
	ADD_BOOLPROP(Visible, LTTRUE)
	ADD_BOOLPROP(Solid, LTTRUE)
END_CLASS_DEFAULT(PropaneTank, GameBase, LTNULL, LTNULL)

// MID_UPDATE runs into MID_INITIALUPDATE's code, as SecurityMonitor's
uint32 PropaneTank::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_UPDATE:
		{
			g_pLTServer->SetNextUpdate(m_hObject, 0.1f);
		}

		case MID_INITIALUPDATE:
		{
			LTVector vDims;
			g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, g_pLTServer->GetModelAnimation(m_hObject));

			LTVector vMin(1.0f, 1.0f, 1.0f);
			g_pLTServer->Physics()->SetObjectDims(m_hObject, &vMin, 0);
			g_pLTServer->Physics()->SetObjectDims(m_hObject, &vDims, 1);
			g_pLTServer->SetNextUpdate(m_hObject, 0.1f);
			MoveObjectToFloor(m_hObject);
		}
		break;

		case MID_PRECREATE:
		{
			uint32 dwRet = GameBase::EngineMessageFn(messageID, pData, fData);
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;

			if (fData == PRECREATE_WORLDFILE || fData == PRECREATE_STRINGPROP)
			{
				ReadProp(pStruct);
			}

			if (fData == PRECREATE_NORMAL)
			{
				ReadProp(pStruct);
			}

			if (fData != PRECREATE_SAVEGAME)
			{
				PostPropRead(pStruct);
			}

			return dwRet;
		}
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

void PropaneTank::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropHString("ModelFile", &m_hstrModel);
	DH_GetPropHString("SkinFile", &m_hstrSkin);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}
}

void PropaneTank::PostPropRead(ObjectCreateStruct* pStruct)
{
	const char* szModel = g_pLTServer->GetStringData(m_hstrModel);
	const char* szSkin = g_pLTServer->GetStringData(m_hstrSkin);

	char* pModel = m_szModel;
	strncpy(pModel, szModel, 255);
	pModel[255] = '\0';
	char* pSkin = m_szSkin;
	strncpy(pSkin, szSkin, 255);
	pSkin[255] = '\0';

	char* pDst = pStruct->m_Filename;
	strncpy(pDst, pModel, MAX_CS_FILENAME_LEN);
	pDst[MAX_CS_FILENAME_LEN] = '\0';
	pDst = pStruct->m_SkinName;
	strncpy(pDst, pSkin, MAX_CS_FILENAME_LEN);
	pDst[MAX_CS_FILENAME_LEN] = '\0';

	pStruct->m_Flags |= 0x13000;
	pStruct->m_ObjectType = OT_MODEL;
}
