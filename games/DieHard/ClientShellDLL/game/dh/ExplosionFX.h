// Die Hard's copy of NOLF's ExplosionFX.h, with Die Hard's edits marked DIEHARD
// ----------------------------------------------------------------------- //
//
// MODULE  : ExplosionFX.h
//
// PURPOSE : Explosion special fx class - Definition
//
// CREATED : 12/29/99
//
// (c) 1999-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __EXPLOSION_FX_H__
#define __EXPLOSION_FX_H__

#include "SpecialFX.h"
#include "SharedFXStructs.h"

class CExplosionFX : public CSpecialFX
{
	public :

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL CreateObject(ILTClient* pClientDE);

		// DIEHARD: no GetSFXID, which Die Hard's CSpecialFX does not have

	protected :

		// Creation data...

		EXPLOSIONCREATESTRUCT	m_cs;		// Holds all initialization data
};

#endif // __EXPLOSION_FX_H__