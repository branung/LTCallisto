// Die Hard's CSimpleModel, a model the scripts drive

#ifndef __SIMPLEMODEL_DH_H__
#define __SIMPLEMODEL_DH_H__

#include "gamebase_dh.h"

class CSimpleModel : public GameBase
{
public:
	CSimpleModel();
	virtual ~CSimpleModel();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	void ReadProp(ObjectCreateStruct* pStruct);
	void DH_Attach(char* szModel, char* szSkin, HOBJECT hFollow, LTBOOL bOn);

	HOBJECT		m_hFollow;	// Messages are passed on to it
	uint8		m_b28;
	uint8		m_b29[3];	// Saved raw from here
	LTBOOL		m_bMoveToFloor;
	char		m_szModel[_MAX_PATH];
	char		m_szSkin[_MAX_PATH];
	LTBOOL		m_bOn;
	uint32		m_dw23c;
};

#endif // __SIMPLEMODEL_DH_H__
