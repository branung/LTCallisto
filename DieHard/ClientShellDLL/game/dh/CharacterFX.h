// Die Hard's CCharacterFX, written over NOLF's CharacterFX.h, edited where Die Hard differs (DIEHARD marks).
// It keeps only NOLF's create struct, anim trackers, footstep state, node controller and dialogue sound;
// the flashlight, cigarette, smoke, Zzz, heart, laser, zip cord, vehicle, marker and ding members are gone.

#ifndef __CHARACTER_FX_H__
#define __CHARACTER_FX_H__

#include "SpecialFX.h"
#include "SurfaceMgr.h"
#include "NodeController.h"
#include "ModelButeMgr.h"
#include "iltmodel.h"
#include "SharedFXStructs.h"
#include "LaserBeam.h"
#include "PolyLineFX.h"
#include "Timer.h"
#include "BloodPoolFX.h"

#define MAX_DINGS	5

class CCharacterFX : public CSpecialFX
{
	public :

		CCharacterFX() : CSpecialFX()
		{
            m_bLeftFoot             = LTTRUE;
            m_eLastSurface			= ST_UNKNOWN;
			m_hDialogueSnd			= LTNULL;
		}

		~CCharacterFX();

		enum eMarkerState
		{
			MS_UNKNOWN = 0,
			MS_TEAM,
			MS_CHAT,
			MS_NUM_STATES,		// must be last state

		};

		void DoFootStep()
		{
			// Alternate feet...
			m_bLeftFoot = !m_bLeftFoot;
            DoFootStepKey(m_hServerObject, LTTRUE);
		}

		// DIEHARD: declared for NOLF units that still call them; Die Hard defines none
		void PlayDingSound();
		void ResetMarkerState();
		void PlayTaunt(uint32 nTauntId, LTBOOL bForce=LTTRUE);

        void PlayMovementSound(LTVector vPos, SurfaceType eSurface,
			LTBOOL bLeftFoot, PlayerPhysicsModel eModel=PPM_NORMAL);

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL CreateObject(ILTClient* pClientDE);
        virtual LTBOOL Update();
		virtual void  OnModelKey(HLOCALOBJ hObj, ArgList *pArgs);
        virtual LTBOOL OnServerMessage(HMESSAGEREAD hMessage);

		// DIEHARD: removes the blood pool, then this
		virtual void DieHard_RemoveWithBloodPool();

		// DIEHARD: Die Hard's CSpecialFX has no such slot
		virtual uint32 GetSFXID() { return SFX_CHARACTER_ID; }

		// DIEHARD: called by the blood pool's destructor
		void DieHard_ClearBloodPool(CBloodPoolFX* pFX);

		ModelId			GetModelId() const { return m_cs.eModelId; }
		ModelSkeleton	GetModelSkeleton() const { return m_cs.eModelSkeleton; }
		ModelType		GetModelType() const { return m_cs.eModelType; }
		ModelStyle		GetModelStyle() const { return m_cs.eModelStyle; }

        HLTSOUND        PlayLipSyncSound(char* szSound, LTFLOAT fRadius, LTBOOL & bSubtitle);
		LTBOOL			IsPlayingTaunt() { return m_NodeController.IsLipSynching(); }

        SurfaceType     GetLastSurface() const { return m_eLastSurface; }

		CHARCREATESTRUCT	m_cs;

		enum Constants
		{
			kMaxAnimTrackers = 10,	// DIEHARD: ten; NOLF has 5
		};

        LTAnimTracker         m_aAnimTrackers[kMaxAnimTrackers];              // Our pre-allocated anim trackers

	protected :

		void UpdateSounds();
		void HandleDialogueMsg(HMESSAGEREAD hMessage);

        void    DoFootStepKey(HLOCALOBJ hObj, LTBOOL bForceSound=LTFALSE);
		void	CreateFootprint(SurfaceType eType, IntersectInfo & iInfo);

        LTBOOL              m_bLeftFoot;
        SurfaceType         m_eLastSurface;

		CNodeController		m_NodeController;

		CBloodPoolFX*		m_pBloodPool;	// DIEHARD: new
		HLTSOUND			m_hDialogueSnd;
};

#endif // __CHARACTER_FX_H__
