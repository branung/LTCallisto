// Die Hard's Explosion (dh/Explosion.cpp), for the units that call it

#ifndef __EXPLOSION_DH_H__
#define __EXPLOSION_DH_H__

#include "GameBase.h"
#include "DamageTypes.h"
#include "Timer_dh.h"

class Explosion : public GameBase
{
	public :

 		Explosion();
        void Setup(HOBJECT hFiredFrom, uint8 nAmmoId, int nWeaponId, LTVector* pPos);

	protected :

        uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT lData);
        uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
		{
			return GameBase::ObjectMessageFn(hSender, messageID, hRead);
		}
		virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
        virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

        virtual void Start(HOBJECT hFiredFrom=LTNULL);

		uint8			m_bSaveMark;
        LTFLOAT			m_fDamageRadius;
        LTFLOAT         m_fMaxDamage;
		DamageType		m_eDamageType;
		HOBJECT			m_hFiredFrom;
        LTVector        m_vPos;
        LTBOOL          m_bRemoveWhenDone;
        uint8           m_nImpactFXId;

        LTFLOAT         m_fProgDamage;
        LTFLOAT         m_fProgDamageLifetime;
        LTFLOAT         m_fProgDamageDuration;
        LTFLOAT         m_fProgDamageRadius;
		DamageType		m_eProgDamageType;

		CTimer			m_ProgDamageTimer;

		int				m_nWeaponId;
		LTVector		m_vSourcePos;
		uint32			m_dw80;				// the raw save block ends here

	private :

		void Update();
		void ReadProp(ObjectCreateStruct *pStruct);
		void AreaDamageObjectsInSphere();
		void AreaDamageObject(HOBJECT hObj);
		void ProgDamageObjectsInSphere();
		void ProgDamageObject(HOBJECT hObj);

		void CacheFiles();
};

#endif // __EXPLOSION_DH_H__
