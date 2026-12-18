// Die Hard's CSimpleWorldModel: a world model that can switch its second chroma key flag from
// the properties "UseCromakey2" and "Cromakey2", spelled so in retail where the ClassDef spells
// them "UseChromakey2" and "Chromakey2", and marks itself with user flags 0x701 when the flag is on.

#include "gamebase_dh.h"
#include "iltcommon.h"

// Points Die Hard's property reader at the create struct's data
void SetPropSource(uint32 dwUserData);
// Reads a named bool property
void DH_GetPropBool(const char* pName, LTBOOL* pVal);

class CSimpleWorldModel : public GameBase
{
public:
	CSimpleWorldModel() : GameBase(OT_WORLDMODEL) {}
	virtual ~CSimpleWorldModel() {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);

	LTBOOL		m_bUseChromakey2;
	LTBOOL		m_bChromakey2;
};

BEGIN_CLASS(CSimpleWorldModel)
	ADD_BOOLPROP(Visible, LTTRUE)
	ADD_BOOLPROP(Solid, LTTRUE)
	ADD_BOOLPROP(Chromakey, LTFALSE)
	ADD_BOOLPROP(Chromakey2, LTFALSE)
	ADD_BOOLPROP(UseChromakey2, LTFALSE)
END_CLASS_DEFAULT(CSimpleWorldModel, GameBase, LTNULL, LTNULL)

uint32 CSimpleWorldModel::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	if (messageID == MID_PRECREATE)
	{
		ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;

		pStruct->m_Flags |= 0x200000;
		pStruct->m_ObjectType = OT_WORLDMODEL;
		g_pLTServer->GetPropString("Name", pStruct->m_Filename, MAX_CS_FILENAME_LEN);

		if (pStruct->m_UserData)
		{
			SetPropSource(pStruct->m_UserData);
		}

		m_bUseChromakey2 = LTFALSE;
		m_bChromakey2 = LTFALSE;
		DH_GetPropBool("UseCromakey2", &m_bUseChromakey2);
		DH_GetPropBool("Cromakey2", &m_bChromakey2);

		if (pStruct->m_UserData)
		{
			SetPropSource(0);
		}
	}

	if (messageID == MID_INITIALUPDATE)
	{
		if (m_bUseChromakey2)
		{
			uint32 dwFlags2;
			g_pLTServer->Common()->GetObjectFlags(m_hObject, OFT_Flags2, dwFlags2);
			dwFlags2 = (dwFlags2 & ~2) | (m_bChromakey2 ? 2 : 0);
			g_pLTServer->Common()->SetObjectFlags(m_hObject, OFT_Flags2, dwFlags2);
		}

		uint32 dwFlags2;
		g_pLTServer->Common()->GetObjectFlags(m_hObject, OFT_Flags2, dwFlags2);
		if (dwFlags2 & 2)
		{
			uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
			g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags | 0x701);
		}

		SetNextUpdate(0.0f);
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}
