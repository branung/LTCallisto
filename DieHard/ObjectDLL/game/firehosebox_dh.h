// FireHoseBox (firehosebox_dh.cpp)

#ifndef __FIREHOSEBOX_DH_H__
#define __FIREHOSEBOX_DH_H__

#include "gamebase_dh.h"

#define FIREHOSEBOX_MAX_POINTS	10

class FireHoseBox : public GameBase
{
public:
	FireHoseBox() : GameBase(OT_MODEL)
	{
		m_hstrModel = LTNULL;
		m_hstrSkin = LTNULL;
		m_bActive = LTFALSE;
		m_nPoints = 0;
		m_bCanJumpOff = LTTRUE;
	}
	virtual ~FireHoseBox() {}

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return GameBase::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	void SetPoints(LTVector* pPoints, int nPoints);

	void ReadProp(ObjectCreateStruct* pStruct);
	void PostPropRead(ObjectCreateStruct* pStruct);
	void Activate(HOBJECT hSender);
	void Deactivate();

	HSTRING		m_hstrModel;		// "ModelFile"
	HSTRING		m_hstrSkin;			// "SkinFile"
	uint32		m_dw2c;
	LTBOOL		m_bActive;
	LTBOOL		m_bCanJumpOff;		// "CanJumpOff"
	LTVector	m_avPoints[FIREHOSEBOX_MAX_POINTS];
	int			m_nPoints;
	uint32		m_dwb4;	// never saved
};

#endif // __FIREHOSEBOX_DH_H__
