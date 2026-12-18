// Die Hard's copy of NOLF's VolumeBrush.h, with changes marked DIEHARD:

#ifndef __VOLUME_BRUSH_H__
#define __VOLUME_BRUSH_H__

#include "GameBase.h"
#include "ContainerCodes_dh.h"	// DIEHARD: Die Hard's container codes
#include "DamageTypes.h"
#include "SoundFilterMgr.h"	// DIEHARD: the plugin's member

class VolumeBrush : public GameBase
{
	public :

		VolumeBrush();
		~VolumeBrush();

        LTFLOAT			GetGravity()    const { return m_fGravity; }
        LTFLOAT			GetFriction()   const { return m_fFriction; }
        LTFLOAT			GetViscosity()  const { return m_fViscosity; }
		ContainerCode	GetCode()		const { return m_eContainerCode; }
        LTVector		GetCurrent()    const { return m_vCurrent; }
        LTBOOL			GetHidden()     const { return m_bHidden; }
		// Read by the player's container scan
		LTVector		DHPort_LadderDir() const { return m_vLadderDir; }
		uint32			DHPort_UsedFlags() { return GetUsedFlags(); }

	protected :

        uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT lData);
		// DIEHARD: trigger messages come through TriggerMsg, and this only forwards
        uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
		{
			return GameBase::ObjectMessageFn(hSender, messageID, hRead);
		}

		// DIEHARD: NOLF's HandleTrigger is GameBase's TriggerMsg here, and Save and Load are GameBase's virtuals
		virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
        virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

		// DIEHARD: new. ElevatorVB answers its UsedForAI and UsedForPlayer bits, and every other volume 0.
		virtual uint32 GetUsedFlags() { return 0; }

		virtual void ReadProp(ObjectCreateStruct *pStruct);
		virtual void UpdatePhysics(ContainerPhysics* pCPStruct);
		// DIEHARD: empty, because liquid gravity is gone
		virtual void UpdateLiquidPhysics(ContainerPhysics* pCPStruct) {}

		virtual void WriteSFXMsg(HMESSAGEWRITE hMessage);

		HSTRING			m_hstrSurfaceSprite;
		HOBJECT			m_hSurfaceObj;
		uint8			m_b2c;					// DIEHARD: the raw save block begins after it

        LTVector        m_vCurrent;
        LTVector        m_vSurfaceColor1;
        LTVector        m_vSurfaceColor2;
        LTVector        m_vLastPos;
        LTVector        m_vFogColor;
        LTVector        m_vTintColor;
        LTVector        m_vLightAdd;
        LTFLOAT         m_fViscosity;
        LTFLOAT         m_fFriction;
        LTFLOAT         m_fDamage;
        LTFLOAT         m_fSurfaceHeight;
        LTFLOAT         m_fGravity;
        LTFLOAT         m_fXScaleMin;
        LTFLOAT         m_fXScaleMax;
        LTFLOAT         m_fYScaleMin;
        LTFLOAT         m_fYScaleMax;
        LTFLOAT         m_fXScaleDuration;
        LTFLOAT         m_fYScaleDuration;
        LTFLOAT         m_fFogFarZ;
        LTFLOAT         m_fFogNearZ;
        LTFLOAT         m_fSurfAlpha;
        uint32			m_dwNumSurfPolies;
        uint32          m_dwFlags;
        uint32          m_dwSaveFlags;

		DamageType		m_eDamageType;
		ContainerCode	m_eContainerCode;
        LTBOOL          m_bShowSurface;
        LTBOOL          m_bFogEnable;
        LTBOOL          m_bHidden;
        LTBOOL          m_bAdditive;
        LTBOOL          m_bMultiply;
		// DIEHARD: no m_bCanPlayMoveSnds

        uint8           m_nSfxMsgId;
		uint8			m_nSoundFilterId;

		// DIEHARD: new. A ladder's facing, the side along its thinner axis with the nearer wall.
		LTVector		m_vLadderDir;
		uint32			m_dwf4;

	private :

		void CreateSurface();
		void CreateSpecialFXMsg();

		void CacheFiles();

		void PostPropRead(ObjectCreateStruct *pStruct);
		void InitialUpdate();
		void Update();

		// DIEHARD: new. Sets the user flags, also again on a load.
		void SetUserFlags();
};

class CVolumePlugin : public IObjectPlugin
{
	public:

        virtual LTRESULT PreHook_EditStringList(
			const char* szRezPath,
			const char* szPropName,
			char** aszStrings,
            uint32* pcStrings,
            const uint32 cMaxStrings,
            const uint32 cMaxStringLength);

  protected :

	  CSoundFilterMgrPlugin m_SoundFilterMgrPlugin;
};

#endif // __VOLUME_BRUSH_H__
