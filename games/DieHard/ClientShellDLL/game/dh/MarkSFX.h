// Die Hard's copy of NOLF's MarkSFX.h, with Die Hard's edits marked DIEHARD
 // ----------------------------------------------------------------------- //
//
// MODULE  : MarkSFX.h
//
// PURPOSE : Mark special fx class - Definition
//
// CREATED : 11/6/97
//
// ----------------------------------------------------------------------- //

#ifndef __MARKSFX_H__
#define __MARKSFX_H__

#include "SpecialFX.h"
#include "ltlink.h"

// A uint32 in retail that carries a pointer, so pointer sized here
#ifndef uintptr_t
#include <stdint.h>
#endif

// DIEHARD: two more fields than NOLF's, and the constructor is out of line
struct MARKCREATESTRUCT : public SFXCREATESTRUCT
{
    MARKCREATESTRUCT();

    LTRotation   m_Rotation;
    LTVector     m_vPos;
    LTFLOAT      m_fScale;
    uint8       nAmmoId;
    uint8       nSurfaceType;
	// Each field carries both names its two units use
	union
	{
		uint32	m_dwDieHard2c;	// the mark is blood
		uint32	dwDieHard2c;
	};
	union
	{
		HOBJECT	m_hDieHardObj;	// an object the mark sits on
		uintptr_t	dwDieHard30;
	};
};


// DIEHARD: Die Hard's mark keeps the create struct's two extra fields and no start time, and does not fade
class CMarkSFX : public CSpecialFX
{
	public :

		CMarkSFX();

        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();
        virtual LTBOOL CreateObject(ILTClient* pClientDE);

        virtual void WantRemove(LTBOOL bRemove=LTTRUE);

		// DIEHARD: no GetSFXID, which Die Hard's CSpecialFX does not have

	private :
		// CSFXMgr reads m_hDieHardObj
		friend class CSFXMgr;

        LTRotation	m_Rotation;
        LTVector	m_vPos;
        LTFLOAT		m_fScale;
        uint8		m_nAmmoId;
        uint8		m_nSurfaceType;
		HOBJECT		m_hDieHardObj;	// the create struct's object
		LTBOOL		m_bBlood;	// picks a blood sprite
};

#endif // __MARKSFX_H__
