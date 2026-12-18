// Die Hard's projectile classes, NOLF's ProjectileTypes.h rewritten to Die Hard's layout.
// Same include guard as NOLF's. Only CGrenade and CSpear remain.

#ifndef __PROJECTILE_TYPES_H__
#define __PROJECTILE_TYPES_H__

#include "Projectile_dh.h"
#include "Timer.h"

extern CTList<class CGrenade*> g_lstGrenades;

class CGrenade : public CProjectile
{
	public :

		CGrenade();
		~CGrenade();

	protected :

        uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
		virtual void HandleImpact(HOBJECT hObj);
		virtual void UpdateGrenade();
        virtual void ResetRotationVel(LTVector* pvNewVel=LTNULL, SURFACE* pSurf=LTNULL);
		virtual void RotateToRest();
		virtual void Detonate(HOBJECT hObj);

        virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

		virtual LTBOOL ShouldPlayBounceSound(SURFACE* pSurface);
		virtual const char* GetBounceSound(SURFACE* pSurface);

		// DIEHARD: Save and Load write the members after this marker byte as one block
		uint8	 m_nSaveMarker;
        LTBOOL   m_bSpinGrenade;     // Should the grenade spin
        LTBOOL   m_bUpdating;        // Are we updating the grenade

		ContainerCode m_eContainerCode;
		SurfaceType	  m_eLastHitSurface;

        LTFLOAT  m_fPitch;
        LTFLOAT  m_fYaw;
        LTFLOAT  m_fRoll;
        LTFLOAT  m_fPitchVel;
        LTFLOAT  m_fYawVel;
        LTFLOAT  m_fRollVel;
		LTBOOL	 m_bRotatedToRest;
		uint32	 m_cBounces;

		// DIEHARD: outside the save block and unused, where NOLF kept its bounce sound
		uint32	 m_dwDH72c;
};


class CSpear : public CProjectile
{
	public :

		CSpear() : CProjectile() {}
		~CSpear();

		virtual LTBOOL CanTestImpact() const { return LTTRUE; }

	protected :

		virtual void HandleImpact(HOBJECT hObj);
};

#endif //  __PROJECTILE_TYPES_H__
