// Die Hard's CTrigger, NOLF's Trigger renamed and cut down. CMultiTrigger derives from it.
// Its differences from NOLF's Trigger:
//  * No virtuals beyond GameBase's twelve. Trigger text comes in through GameBase's slot 9
//    and only "TRIGGER" is understood.
//  * No touch message, AI or body names, weighted trigger, team filter, or
//    AttachToObject. "RotatingObject1" names objects that are sent message
//    0x3f0 with the toucher when "AttachedToRotating" is set.
//  * Only the player can trigger it by touch, and only when PlayerTriggerable is set.
//  * DoTrigger never stores its object argument.
//  * The destructor frees nothing, and Save/Load write a raw block and the strings,
//    without GameBase's Save.

#ifndef __DH_TRIGGER_H__
#define __DH_TRIGGER_H__

#include "gamebase_dh.h"

#define MAX_NUM_MESSAGES 10

class CTrigger : public GameBase
{
public:
	CTrigger();
	virtual ~CTrigger();	// Out of line, because ~CMultiTrigger calls it

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	// Out of line, because CMultiTrigger's calls it
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	LTBOOL	InitialUpdate();
	LTBOOL	Update();
	void	ObjectTouch(HOBJECT hObj);
	void	CacheFiles();
	void	DoTrigger(HOBJECT hObj, LTBOOL bTouchNotify);
	void	UpdateDelayingActivate();
	LTBOOL	Activate();
	LTBOOL	ReadProp(ObjectCreateStruct *pData);
	void	RequestActivate();

	HSTRING		m_hstrActivationSound;
	HSTRING		m_hstrTargetName[MAX_NUM_MESSAGES];
	HSTRING		m_hstrMessageName[MAX_NUM_MESSAGES];
	HSTRING		m_hstrRotatingObject;	// "RotatingObject1"
	HOBJECT		m_hTouchObject;
	uint8		m_bSaveMark;	// The raw save block starts after it
	LTVector	m_vDims;
	uint32		m_dwFlags;
	uint32		m_nCurrentActivation;
	uint32		m_nActivationCount;
	int			m_nNumActivations;
	int			m_nNumTimesActivated;
	LTBOOL		m_bTimedTrigger;
	LTBOOL		m_bA8;	// Cleared, never read here
	LTBOOL		m_bDelayingActivate;
	LTBOOL		m_bActive;
	LTBOOL		m_bTouchNotifyActivation;
	LTBOOL		m_bLocked;
	LTFLOAT		m_fNextTriggerTime;
	LTFLOAT		m_fMinTriggerTime;
	LTFLOAT		m_fMaxTriggerTime;
	LTFLOAT		m_fLastTouchTime;
	LTFLOAT		m_fTriggerDelay;
	LTFLOAT		m_fStartDelayTime;
	LTFLOAT		m_fSendDelay;
	LTFLOAT		m_fSoundRadius;
	LTBOOL		m_bAttached;	// "AttachedToRotating"
	LTBOOL		m_bAITriggerable;
	LTBOOL		m_bPlayerTriggerable;
	uint32		m_dwE8;	// The raw save block ends here
};

#endif
