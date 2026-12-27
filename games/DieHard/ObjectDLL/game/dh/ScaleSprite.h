// Die Hard's copy of NOLF's ScaleSprite.h, with changes marked DIEHARD:
// ----------------------------------------------------------------------- //
//
// MODULE  : ScaleSprite.cpp
//
// PURPOSE : ScaleSprite class - implementation
//
// CREATED : 12/07/97
//
// ----------------------------------------------------------------------- //

#ifndef __SCALE_SPRITE_H__
#define __SCALE_SPRITE_H__

#include "GameBase.h"
#include "Destructible.h"
#include "SFXFuncs_dh.h"	// DIEHARD: the lens flare without NOLF's ServerUtilities.h

class ScaleSprite : public GameBase
{
	public :

		ScaleSprite();
		~ScaleSprite();

	protected :

        virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT lData);
        // DIEHARD: overrides ObjectMessageFn, DH_SetProps, TriggerMsg, Save and Load
        uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
        virtual LTBOOL DH_SetProps(DHPropList* pPropList);
        virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);	// DIEHARD: replaces ObjectMessageFn

	private :

        LTBOOL InitialUpdate();
        LTBOOL Update();
		void  ReadProp(ObjectCreateStruct *pStruct);
		void  PostPropRead(ObjectCreateStruct *pStruct);

        void    Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        void    Load(HMESSAGEREAD hRead, uint32 dwSaveFlags);
		void	CacheFiles();

		// DIEHARD: the two strings come first, then the lens flare, and two members follow m_bStartOn
		HSTRING	m_hstrDamagedFile;
		HSTRING	m_hstrDestroyedFile;
		LENSFLARE	m_LensInfo;
		uint8		m_bSaveMark;		// the raw save block starts after it
        LTVector m_vScale;
        LTVector m_vColor;
        LTFLOAT  m_fAlpha;
        LTBOOL   m_bFlushWithWorld;
        LTBOOL   m_bRotatable;
        uint32  m_dwAdditionalFlags;
        LTBOOL   m_bStartOn;
        LTBOOL  m_bYRot;
        LTFLOAT m_fYRotUpdate;
        uint32  m_dwDH_a8;

		void SetDestroyed();
		void SetDamaged();

	public :

		void DH_SetAlpha(LTFLOAT fAlpha);	// DIEHARD: the fire's (fire_dh.cpp)
};

#endif // __SCALE_SPRITE_H__