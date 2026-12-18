// Die Hard's Key, whose members the KeyFramer copies.
// It takes the include guard of NOLF's Key.h.

#ifndef __KEY_H__
#define __KEY_H__

#include "gamebase_dh.h"

class Key : public GameBase
{
public:
	Key();
	~Key();

	uint32		m_dw24;
	LTFLOAT		m_fTimeStamp;
	LTFLOAT		m_fSoundRadius;
	HSTRING		m_hstrSoundName;
	HSTRING		m_hstrMessageTarget;
	HSTRING		m_hstrMessageName;
	HSTRING		m_hstrBPrintMessage;
	LTVector	m_vPitchYawRoll;
	LTVector	m_BezierPrevTangent;
	LTVector	m_BezierNextTangent;
	uint32		m_LightFrames;
	uint32		m_dw68;

protected:
	uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

private:
	LTBOOL ReadProp(ObjectCreateStruct *pData);
	LTBOOL InitialUpdate(LTVector *pMovement)
	{
		ILTServer* pServerDE = g_pLTServer;
		if (!pServerDE) return LTFALSE;

		pServerDE->SetNextUpdate (m_hObject, 0.0f);

		return LTTRUE;
	}
};

#endif
