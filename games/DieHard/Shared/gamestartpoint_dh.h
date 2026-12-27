// Die Hard's GameStartPoint, declared here so the server shell reads the start point's members by name

#ifndef __DH_GAMESTARTPOINT_H__
#define __DH_GAMESTARTPOINT_H__

#include "gamebase_dh.h"

class GameStartPoint : public GameBase
{
public:
	GameStartPoint();
	virtual ~GameStartPoint();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	LTBOOL		ReadProp(ObjectCreateStruct *pStruct);
	LTVector	GetPos();
	LTRotation	GetRotation();

	HSTRING		m_hstrName;
	HSTRING		m_hstrTriggerTarget;
	HSTRING		m_hstrTriggerMessage;
	uint32		m_dw30;
	uint32		m_dw34;
	uint32		m_dw38;					// 0xff
	LTVector	m_vPitchYawRoll;		// the "Rotation" property
	uint8		m_b48;
	uint32		m_dw4C;
	uint32		m_dw50;
};

#endif // __DH_GAMESTARTPOINT_H__
