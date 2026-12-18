// Die Hard's CDoor, the base of CRotatingDoor and CHingedDoor. The class is NOLF's Door cut down and
// rearranged, so NOLF's names are kept where the code is NOLF's. The differences from NOLF:
//  * it derives from Die Hard's GameBase, with no CDestructibleModel or CEditable aggregate and no
//    light animations;
//  * the virtuals are in another order, TouchNotify first and empty, SetLightAnimOpen and Closed are gone,
//    and a TRIGGEROPEN handler and a move to the open position are new;
//  * a controller object, when set, opens and closes the door through its own methods;
//  * open portals are counted in a global map, so a portal two doors share stays open until both close;
//  * "Trigger", "TiggerObject" and "TriggerMessage" send a trigger message when the door is activated.

#ifndef __DH_DOOR_H__
#define __DH_DOOR_H__

#include "gamebase_dh.h"

#define DF_ACTIVATETRIGGER		(1<<0)
#define DF_STARTOPEN			(1<<1)
#define DF_TRIGGERCLOSE			(1<<2)
#define DF_REMAINSOPEN			(1<<3)
#define DF_FORCEMOVE			(1<<4)

#define DOORSTATE_CLOSED		1
#define DOORSTATE_CLOSING		2
#define DOORSTATE_OPEN			3
#define DOORSTATE_OPENING		4

enum DoorWaveTypes
{
	DOORWAVE_LINEAR,
	DOORWAVE_SINE,
	DOORWAVE_SLOWOFF,
	DOORWAVE_SLOWON
};

LTFLOAT GetDoorWaveValue(LTFLOAT fSpeed, LTFLOAT fPercent, uint32 nWaveType);

// The door's controller, from another unit. It opens or closes the door through CDoor::HandleCommand
// when it allows it, and is told every state change. Names are placeholders.
class CDoorController
{
public:
	bool	RequestOpen(int nSource, HOBJECT hActivateObj);
	bool	RequestClose(int nSource, HOBJECT hActivateObj);
	void	SetDoorState(uint32 dwState, bool bFlag);
};

class CDoor : public GameBase
{
	public:

		CDoor();
		virtual ~CDoor();

		LTFLOAT	GetMoveDist()		const { return m_fMoveDist; }
		uint32	GetState()			const { return m_dwDoorState; }
		LTBOOL	IsLocked()			const { return m_bLocked; }

		// Sets the controller and tells it the state
		void	SetController(CDoorController* pController);
		// The controller's way in
		void	HandleCommand(int nCmd, HOBJECT hActivateObj);

	protected:

		uint32	EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
		uint32	ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);

		virtual void	TriggerMsg(HOBJECT hSender, const char* szMsg);
		virtual void	Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
		virtual void	Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

		virtual void	TouchNotify(HOBJECT hObj) {}
		virtual void	Open();
		virtual void	Opening();
		virtual void	Closed() {}
		virtual void	Closing();
		virtual void	SetClosing();
		virtual void	SetOpen(LTBOOL bInitialize=LTFALSE);
		virtual void	SetOpening(LTBOOL bChangeDir=LTFALSE);
		virtual void	SetClosed(LTBOOL bInitialize=LTFALSE);
		virtual void	TriggerHandler(LTBOOL bTriggerLink=LTTRUE);
		virtual void	TriggerClose();
		virtual void	TriggerOpen();
		virtual void	TriggerLink(HOBJECT hActivateObj);
		virtual void	HandleLinkBroken(HOBJECT hObj);
		virtual void	Activate(HOBJECT hObj);
		virtual void	SetActivateObj(HOBJECT hObj);
		virtual LTBOOL	GetMoveTestPosRot(LTVector & vTestPos, LTRotation & rTestRot);
		virtual LTBOOL	TestObjectCollision(HOBJECT hTest, LTVector vTestPos,
							LTRotation rTestRot, HOBJECT* pCollisionObj=LTNULL);
		virtual void	SetOpenPosition();

		inline LTBOOL ActivateObjectCollision(LTVector vTestPos, LTRotation rTestRot)
		{
			if (!m_hActivateObj) return LTFALSE;
			return TestObjectCollision(m_hActivateObj, vTestPos, rTestRot);
		}

		void	DetachObject(HOBJECT hObj, LTBOOL bBreakLink=LTTRUE);
		HOBJECT	AttachObject(HOBJECT hObj, LTBOOL bAddToList=LTTRUE);
		void	RemoveAttachments();
		void	StartSound(HSTRING hstrSoundName, LTBOOL bLoop);
		void	StopSound()
		{
			if (m_sndLastSound)
			{
				g_pLTServer->KillSoundLoop(m_sndLastSound);
				m_sndLastSound = LTNULL;
			}
		}
		void	ChangeMoveDir();
		void	CalculateNewPos(LTVector & vNewPos, LTVector vFinalPos, LTFLOAT fSpeed, LTFLOAT *pPercent=NULL);
		void	PlayDoorKnobAni(char* pAniName);
		void	SendTriggerMessage();

		uint32		m_dw24;
		uint32		m_dw28;
		HSTRING		m_hstrOpenSound;
		HSTRING		m_hstrCloseSound;
		HSTRING		m_hstrLockedSound;
		HSTRING		m_hstrOpenCmd;			// fetched by SetOpen and not used
		HSTRING		m_hstrCloseCmd;			// fetched by SetClosed and not used
		HSTRING		m_hstrPortalName;
		HSTRING		m_hstrDoorLink;
		HSTRING		m_hstrAttachments;
		HSTRING		m_hstrTriggerObject;	// "TiggerObject", or a TARGET message
		HSTRING		m_hstrTriggerMessage;
		HLTSOUND	m_sndLastSound;
		HOBJECT		m_hActivateObj;
		HOBJECT		m_hDoorLink;
		ObjectList*	m_pAttachmentList;
		CDoorController* m_pController;		// not saved; cleared by InitialUpdate
		uint8		m_nSaveMarker;			// Save and Load write the raw block after it
		LTBOOL		m_bTrigger;				// "Trigger"
		LTBOOL		m_bFirstUpdate;
		LTBOOL		m_bLocked;
		uint32		m_dw78;
		LTBOOL		m_bLoopSounds;
		LTBOOL		m_bBoxPhysics;
		LTBOOL		m_bRemoveAttachments;
		LTFLOAT		m_fMoveStartTime;
		LTFLOAT		m_fMoveDelay;
		LTFLOAT		m_fSpeed;
		LTFLOAT		m_fClosingSpeed;
		LTFLOAT		m_fDoorStopTime;
		LTFLOAT		m_fOpenWaitTime;
		LTFLOAT		m_fMoveDist;
		LTFLOAT		m_fCloseWaitTime;
		LTFLOAT		m_fSoundRadius;
		LTVector	m_vOpenPos;
		LTVector	m_vClosedPos;
		LTVector	m_vMoveDir;
		LTVector	m_vSoundPos;
		uint32		m_dwDoorState;
		uint32		m_dwStateFlags;
		uint32		m_dwWaveform;
		LTVector	m_vAttachDir;			// not read by this unit
		uint32		m_dwF4;
		LTFLOAT		m_fF8;
		uint32		m_dwFC;
		LTBOOL		m_bDestroying;			// set first by the destructor
		uint32		m_dw104;
		LTBOOL		m_bOpeningNormal;		// CHingedDoor's side; passed to the controller
		uint32		m_dw10C;

	private:

		LTBOOL	ReadProp(ObjectCreateStruct *pStruct);
		void	PostPropRead(ObjectCreateStruct *pStruct);
		LTBOOL	InitialUpdate(int nInfo);
		LTBOOL	Update();
		void	FirstUpdate();
		void	CacheFiles();
};

#endif
