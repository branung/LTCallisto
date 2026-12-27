// Die Hard's PickupItem: NOLF's in outline, with no respawning, game types or team filter.
// It takes NOLF's include guard, so a unit that also reads NOLF's headers never sees NOLF's PickupItem.

#ifndef __PICKUPITEM_H__
#define __PICKUPITEM_H__

#include "gamebase_dh.h"

// HealthItem and WeaponItem save its members from m_nSaveMarker on as one raw block
class PickupItem : public GameBase
{
	public :

		PickupItem();
		~PickupItem();

	protected :

        uint32          EngineMessageFn (uint32 messageID, void *pData, LTFLOAT lData);
        uint32          ObjectMessageFn (HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);

		virtual void	PickedUp(HMESSAGEWRITE hMessage);
		virtual void	ObjectTouch (HOBJECT hObject) {}

        void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

		LTBOOL	ReadProp(ObjectCreateStruct *pStruct);
		LTBOOL	InitialUpdate();
		LTBOOL	Update();
		void	SetPlayerObj(HOBJECT hObj);
		void	CacheFiles();

		HOBJECT		m_hPlayerObj;
		HSTRING		m_hstrPickupTriggerTarget;
		HSTRING		m_hstrPickupTriggerMessage;
		HSTRING		m_hstrSoundFile;			// "PickupSound"
		HSTRING		m_hstrRespawnSoundFile;		// "RespawnSound"
		uint8		m_nSaveMarker;
        LTFLOAT		m_fRespawnDelay;            // "RespawnTime", 10.0
        LTBOOL		m_bRotate;
        LTBOOL		m_bBounce;
		uint32		m_dwFlags;
        uint32		m_dwUserFlags;              // 0x600
        LTBOOL		m_bMoveToFloor;				// 1
		uint32		m_dw54;
};

#endif
