// Die Hard's copy of NOLF's BeamFX.h, edited where Die Hard differs (DIEHARD marks)
// ----------------------------------------------------------------------- //
//
// MODULE  : BeamFX.h
//
// PURPOSE : Tracer special fx class - Definition
//
// CREATED : 5/15/00
//
// (c) 2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __BEAM_FX_H__
#define __BEAM_FX_H__

#include "SpecialFX.h"
#include "PolyLineFX.h"
#include "FXButeMgr.h"

struct BEAMCREATESTRUCT : public SFXCREATESTRUCT
{
	BEAMCREATESTRUCT();

    LTVector     vStartPos;
    LTVector     vEndPos;
	BEAMFX*		pBeamFX;
};

// DIEHARD: out of line, in BeamFX.cpp


class CBeamFX : public CSpecialFX
{
	public :

		// DIEHARD: the beam is a CPolyLineFX made with new in CBeamFX::Update;
		// the constructor and destructor are out of line in BeamFX.cpp.
		CBeamFX();
		~CBeamFX();

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();

		// DIEHARD: no GetSFXID, because Die Hard's CSpecialFX has no such virtual

	protected :

		BEAMCREATESTRUCT	m_cs;

        LTBOOL           m_bFirstUpdate;
        LTFLOAT          m_fStartTime;

		CPolyLineFX*	m_pBeam;	// DIEHARD: a pointer, not NOLF's embedded m_Beam
};

#endif // __BEAM_FX_H__