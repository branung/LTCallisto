// Die Hard's CProjectile, NOLF's Projectile.h rewritten to Die Hard's layout.
// Same include guard as NOLF's. Save and Load write the members from the save marker on as one block.

#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include "GameBase.h"
#include "DamageTypes.h"
#include "SurfaceMgr.h"
#include "WeaponMgr_dh.h"
#include "Destructible.h"
#include "ModelButeMgr.h"
#include "Weapon_dh.h"

class CCharacter;

class CProjectile : public GameBase
{
	public :

		CProjectile();

		void			Setup(CWeapon* pWeapon, WFireInfo & info);
        void			SetLifeTime(LTFLOAT fTime) { m_fLifeTime = fTime; }

        void			AdjustDamage(LTFLOAT fModifier) { m_fInstDamage *= fModifier; }
        LTFLOAT			GetInstDamage() { return m_fInstDamage; }

		HOBJECT			GetFiredFrom() const { return m_hFiredFrom; }
		const LTVector&	GetFirePos() const { return m_vFirePos; }
		const LTVector& GetFireDir() const { return m_vDir; }

		virtual LTBOOL	CanTestImpact() const { return LTTRUE; /*LTFALSE;*/ }

	protected :

        uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT lData);
        uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);

		virtual void HandleTouch(HOBJECT hObj);

        virtual void AddImpact(HOBJECT hObj, LTVector vFirePos, LTVector vImpactPos, LTVector vNormal, SurfaceType eSurfaceType=ST_UNKNOWN);
        virtual void AddExplosion(LTVector vPos, LTVector vNormal);

		virtual void AddSpecialFX();
		virtual void Remove();

		virtual void HandleImpact(HOBJECT hObj);
		virtual void ImpactDamageObject(HOBJECT hDamager, HOBJECT hObj, uint32 dwDH);
		// DIEHARD: the worker the three argument form calls. The two pointers fill DamageStruct fields NOLF's lacks.
		void ImpactDamageObject(HOBJECT hDamager, HOBJECT hObj, LTRotation* pRot, LTVector* pPos, uint32 dwDH);

        virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

		virtual LTBOOL CanSetLastFireInfo() { return LTTRUE; }
		virtual void Detonate(HOBJECT hObj);

		void RemoveObject() { Remove(); }

		uint32			m_dwDH24;
		uint32			m_dwDH28;

		// Member Variables

		CDestructible	m_damage;				// Handle damage

		WFireInfo*		m_pFireInfo;			// DIEHARD: Setup stores &info
		HOBJECT			m_hFiredFrom;			// Who fired us

		WEAPON*			m_pWeaponData;
		AMMO*			m_pAmmoData;

		uint32			m_dwSaveStart;			// DIEHARD: the raw save block starts one byte in
		uint32			m_dwDH64c;				// DIEHARD: from WFireInfo

        LTVector         m_vFlashPos;            // Where the fired from special fx should be created
        LTVector         m_vFirePos;             // Where were we fired from
        LTVector         m_vDir;                 // What direction our we moving

        LTBOOL           m_bSilenced;            // This weapon silenced?
        LTBOOL           m_bRemoveFromWorld;     // Should we be removed?
        LTBOOL           m_bObjectRemoved;       // Have we been removed?
        LTBOOL           m_bDetonated;           // Have we detonated yet?
		LTBOOL			m_bDH684;				// DIEHARD: from WFireInfo

		int				m_nWeaponId;			// Type of weapon
		int				m_nAmmoId;				// Type of ammo
		AmmoType		m_eType;				// Type of ammo
		DamageType		m_eInstDamageType;		// Instant damage type - DT_XXX
		DamageType		m_eProgDamageType;		// Progressive damage type - DT_XXX

        LTFLOAT			m_fRadius;              // What is our damage radius
        LTFLOAT         m_fStartTime;           // When did we start
        LTFLOAT         m_fInstDamage;          // How much instant damage do we do
        LTFLOAT         m_fProgDamage;          // How much progressive damage do we do
        LTFLOAT         m_fLifeTime;            // How long do we stay around
        LTFLOAT         m_fExplosionDuration;   // How long explosion lasts
        LTFLOAT         m_fVelocity;            // What is our velocity
        LTFLOAT         m_fMass;                // What is our mass
        LTFLOAT         m_fRange;               // Vector weapon range

		LTBOOL			m_bNumCallsToAddImpact;

		// These are used to move through invisible brushes...

		LTBOOL			m_bProcessInvImpact;
		LTVector		m_vInvisVel;
		LTVector		m_vInvisNewPos;

        LTVector         m_vDims;                // Model dimensions

        uint32          m_dwFlags;              // Model flags
        uint32          m_dwCantDamageTypes;    // What type of damage can't damage us...

		uint32			m_dwDH6f4;

		// A copy of the fire info m_pFireInfo points at, outside the saved block.
		// Retail keeps the caller's, which is gone by the time a grenade goes off.
		WFireInfo		m_FireInfoCopy;

	private :

		void InitialUpdate(int nInfo);
		void Update();

		void DoProjectile();
		void DoVector();

        LTBOOL TestInsideObject(HOBJECT hTestObj, AmmoType eAmmoType);

        LTBOOL HandleVectorImpact(IntersectInfo & iInfo, LTVector & vFrom, LTVector & vTo);
		// DIEHARD: sends "Axed" to a GameBase the vector hit when the weapon is 8
		void DH_SendAxed(HOBJECT hObj);
        LTBOOL HandlePotentialHitBoxImpact(IntersectInfo & iInfo, LTVector & vFrom);
        LTBOOL DoLocationBasedImpact(IntersectInfo & iInfo, LTVector & vFrom,
									ModelSkeleton eModelSkeleton, ModelNode& eModelNode);

        LTBOOL UpdateDoVectorValues(SURFACE & surf, LTFLOAT fThickness, LTVector vImpactPos,
                                   LTVector & vFrom, LTVector & vTo);

        LTBOOL CalcInvisibleImpact(IntersectInfo & iInfo, SurfaceType & eSurfType);
};

#endif
