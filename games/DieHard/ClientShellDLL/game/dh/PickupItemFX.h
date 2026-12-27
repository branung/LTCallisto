// Die Hard's copy of NOLF's PickupItemFX.h, with its changes marked DIEHARD
// ----------------------------------------------------------------------- //
//
// MODULE  : PickupItem.h
//
// PURPOSE : PickupItem - Definition
//
// CREATED : 8/20/98
//
// ----------------------------------------------------------------------- //

#ifndef __PICKUPITEM_FX_H__
#define __PICKUPITEM_FX_H__

#include "SpecialFX.h"

struct PICKUPITEMCREATESTRUCT : public SFXCREATESTRUCT
{
    PICKUPITEMCREATESTRUCT();

    LTBOOL   bRotate;
    LTBOOL   bBounce;
};

inline PICKUPITEMCREATESTRUCT::PICKUPITEMCREATESTRUCT()
{
    bRotate = LTFALSE;
    bBounce = LTFALSE;
}

class CPickupItemFX : public CSpecialFX
{
	public :

        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL CreateObject(ILTClient* pClientDE);
        virtual LTBOOL Update();

		// DIEHARD: no GetSFXID, because Die Hard's CSpecialFX has no such virtual

	private :

        LTBOOL m_bRotate;
        LTBOOL m_bBounce;
};

#endif // __PICKUPITEM_FX_H__