// Die Hard's blood pool special effect (SFX id 0x32), which NOLF does not have.
// A character creates one from its message 0x16 and the effect keeps a pointer back to
// that character, which its destructor clears. Once the model it watches stops animating
// it drops a bloodpool01.spr sprite under the model's BloodHead or BloodTorso socket,
// grows it to full size and fades it out.

#ifndef __DH_BLOODPOOL_FX_H__
#define __DH_BLOODPOOL_FX_H__

#include "SpecialFX.h"

class CCharacterFX;

#define SFX_DH_BLOODPOOL_ID		0x32

struct BLOODPOOLCREATESTRUCT : public SFXCREATESTRUCT
{
	// Out of line at the end of BloodPoolFX.cpp
	BLOODPOOLCREATESTRUCT();

	HOBJECT		hObj;	// Read as an object
	uint32		nType;	// Read as a byte
	char		szSprite[100];	// From an HSTRING
};

// The shell's special FX manager, NOLF's declaration of CSFXMgr, whose CreateSFX and RemoveSpecialFX the effects call
#include "SFXMgr.h"

void* DieHard_GetSFXMgr();
LTBOOL DieHard_HaveClientShell();

class CBloodPoolFX : public CSpecialFX
{
	public :

		CBloodPoolFX();
		~CBloodPoolFX();

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL CreateObject(ILTClient* pClientDE);
        virtual LTBOOL Update();

		// A body several Die Hard effects share: remove the effect's object as well
		virtual void WantRemove(LTBOOL bRemove=LTTRUE)
		{
			CSpecialFX::WantRemove(bRemove);

			if (DieHard_HaveClientShell())
			{
				CSFXMgr* pMgr = (CSFXMgr*)DieHard_GetSFXMgr();
				if (pMgr && m_hObject)
				{
					pMgr->RemoveSpecialFX(m_hObject);
				}
			}
		}

		// Make the sprite under the socket position
		virtual LTBOOL CreateBloodPool();

		BLOODPOOLCREATESTRUCT	m_cs;	// Constructed, never filled
		HOBJECT			m_hObj;	// The model to watch
		uint32			m_nType;	// Nonzero for the head socket
		LTVector		m_vPos;
		LTVector		m_vDieHardBC;	// Cleared, not read here
		uint32			m_dwDieHardC8;	// Cleared, not read here
		LTFLOAT			m_fScale;
		LTFLOAT			m_fAlpha;
		LTBOOL			m_bCreated;
		LTFLOAT			m_fStartTime;
		char			m_szSprite[100];
		CCharacterFX*	m_pCharacterFX;
};

#endif // __DH_BLOODPOOL_FX_H__
