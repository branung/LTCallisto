// Clip, a world model NOLF does not have, on BaseClass with the properties Visible, Solid and Chromakey.
// It only adds object flags at MID_PRECREATE and user flags at MID_INITIALUPDATE.

#include "gamebase_dh.h"

class Clip : public BaseClass
{
public:
	Clip() : BaseClass(OT_WORLDMODEL) {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return BaseClass::ObjectMessageFn(hSender, messageID, hRead);
	}
};

BEGIN_CLASS(Clip)
	ADD_BOOLPROP(Visible, LTFALSE)
	ADD_BOOLPROP(Solid, LTTRUE)
	ADD_BOOLPROP(Chromakey, LTFALSE)
END_CLASS_DEFAULT(Clip, BaseClass, NULL, NULL)	// class flags 0

uint32 Clip::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
			pStruct->m_Flags |= 0x202000;
			pStruct->m_ObjectType = OT_WORLDMODEL;
		}
		break;

		case MID_INITIALUPDATE:
		{
			uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
			g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags | 0x701);
		}
		break;
	}

	return BaseClass::EngineMessageFn(messageID, pData, fData);
}

