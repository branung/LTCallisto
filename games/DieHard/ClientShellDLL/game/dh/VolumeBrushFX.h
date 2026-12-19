// Die Hard's volume brush effect, NOLF's VolumeBrushFX.h as Die Hard has it
// ----------------------------------------------------------------------- //
//
// MODULE  : VolumeBrushFX.h
//
// PURPOSE : VolumeBrush special fx class - Definition
//
// CREATED : 4/1/98
//
// ----------------------------------------------------------------------- //

#ifndef __VOLUME_BRUSH_FX_H__
#define __VOLUME_BRUSH_FX_H__

#include "SpecialFX.h"
#include "ContainerCodes.h"

struct VBCREATESTRUCT : public SFXCREATESTRUCT
{
    VBCREATESTRUCT();

    LTBOOL      bFogEnable;
    LTFLOAT     fFogFarZ;
    LTFLOAT     fFogNearZ;
    LTVector    vFogColor;
    LTVector    vTintColor;
    LTVector    vLightAdd;
	uint8		nSoundFilterId;
};

class CVolumeBrushFX : public CSpecialFX
{
	public :

		CVolumeBrushFX();
		// DIEHARD: no destructor declared, so the compiler's own does not store the vtable

        virtual LTBOOL Update();

        LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        LTBOOL CreateObject(ILTClient* pClientDE);

        LTBOOL		IsFogEnable()			const;
        LTVector	GetFogColor()			const;
        LTFLOAT		GetFogFarZ()			const;
        LTFLOAT		GetFogNearZ()			const;
        LTVector	GetTintColor()			const;
        LTVector	GetLightAdd()			const;
		uint8		GetSoundFilterId()		const;

	protected :

        LTBOOL      m_bFogEnable;
        LTFLOAT     m_fFogFarZ;
        LTFLOAT     m_fFogNearZ;
        LTVector    m_vFogColor;
        LTVector    m_vTintColor;
        LTVector    m_vLightAdd;
		uint8		m_nSoundFilterId;
};

#endif // __VOLUME_BRUSH_FX_H__