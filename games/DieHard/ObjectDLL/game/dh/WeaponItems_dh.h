// Die Hard's WeaponItem, and its PickupItem as far as WeaponItem uses it, with NOLF's include guards.
// Include it after dhweapon.h, ahead of stdafx.h.

// Die Hard's PickupItem, whose header keeps NOLF's include guard
#include "pickupitem_dh.h"

#ifndef __WEAPON_ITEMS_H__
#define __WEAPON_ITEMS_H__

#include "WeaponMgr_dh.h"

// DIEHARD: pickup goes through TriggerMsg ("ACTIVATE", or "TOUCHNOTIFY" in one game mode), not ObjectTouch.
// The item can carry a velocity, gravity and a settling rotation ("FixRotation").
// Save and Load write the members after a marker byte as one block.
class WeaponItem : public PickupItem
{
	public :

		WeaponItem();

        uint8 GetWeaponId() const { return m_nWeaponId; }
        uint8 GetAmmoId()	const { return m_nAmmoId; }

	protected :

        uint32          EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
        uint32          ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
		void			TriggerMsg(HOBJECT hSender, const char* szMsg);

		uint8			m_nSaveMarker2;
        uint8           m_nWeaponId;
        uint8           m_nAmmoId;
		int				m_nAmmo;
		LTBOOL			m_bGravity;
		LTVector		m_vVelocity;
		LTBOOL			m_bFixRotation;
		LTFLOAT			m_fRotStartTime;
		LTFLOAT			m_fRotDuration;
		LTRotation		m_rRotStart;
		LTRotation		m_rRotEnd;
		uint32			m_dw9c;

		virtual void	ObjectTouch (HOBJECT hObject);

	private :

		void ReadProp(ObjectCreateStruct *pStruct);
		void PostPropRead(ObjectCreateStruct *pStruct);
		void InitialUpdate();

        void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
};

class CWeaponItemPlugin : public IObjectPlugin
{
	public:

        virtual LTRESULT PreHook_EditStringList(
			const char* szRezPath,
			const char* szPropName,
			char** aszStrings,
            uint32* pcStrings,
            const uint32 cMaxStrings,
            const uint32 cMaxStringLength);

	private:

		CWeaponMgrPlugin m_WeaponMgrPlugin;
};

#endif //  __WEAPON_ITEMS_H__
