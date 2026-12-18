// The members of NOLF's VolumeBrushFX.h, inline there and out of line here, with Die Hard's changes marked DIEHARD.
// Neither the create struct nor the effect has bCanPlayMoveSnds, and the create struct has no Read of its own.
// ----------------------------------------------------------------------- //
//
// MODULE  : VolumeBrushFX.h
//
// PURPOSE : VolumeBrush special fx class - Definition
//
// CREATED : 4/1/98
//
// ----------------------------------------------------------------------- //

// The class is VolumeBrushFX.h's, which dhfx.h includes
#include "dhfx.h"	// DIEHARD: this directory's effect headers and Die Hard's USRFLG_VISIBLE
#include "stdafx.h"
#include "ClientUtilities.h"

VBCREATESTRUCT::VBCREATESTRUCT()
{
    bFogEnable		= LTFALSE;
	fFogFarZ		= 0.0f;
	fFogNearZ		= 0.0f;
	nSoundFilterId	= 0;
	vFogColor.Init();
	vTintColor.Init();
	vLightAdd.Init();
}

CVolumeBrushFX::CVolumeBrushFX() : CSpecialFX()
{
	m_vFogColor.Init();
	m_vTintColor.Init(255.0f, 255.0f, 255.0f);
	m_vLightAdd.Init();

    m_bFogEnable		= LTFALSE;
	m_fFogFarZ			= 0.0f;
	m_fFogNearZ			= 0.0f;
	m_nSoundFilterId	= 0;
}

// The vtable's Update slot
LTBOOL CVolumeBrushFX::Update()
{
	return !m_bWantRemove;
}

LTBOOL CVolumeBrushFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	VBCREATESTRUCT* pVB = (VBCREATESTRUCT*)psfxCreateStruct;

	m_bFogEnable		= pVB->bFogEnable;
	m_fFogFarZ			= pVB->fFogFarZ;
	m_fFogNearZ			= pVB->fFogNearZ;
	m_vFogColor			= pVB->vFogColor;
	m_vTintColor		= pVB->vTintColor;
	m_vLightAdd			= pVB->vLightAdd;
	m_nSoundFilterId	= pVB->nSoundFilterId;

    return LTTRUE;
}

LTBOOL CVolumeBrushFX::CreateObject(ILTClient* pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE)) return LTFALSE;

	// Special case for liquid volume brushes, set the FLAG_RAYHIT
	// flag...

    uint16 code;
	if (m_hServerObject && pClientDE->GetContainerCode(m_hServerObject, &code))
	{
		if (IsLiquid((ContainerCode)code))
		{
            uint32 dwFlags = pClientDE->GetObjectFlags(m_hServerObject);
			pClientDE->SetObjectFlags(m_hServerObject, dwFlags | FLAG_RAYHIT);
		}
	}

    return LTTRUE;
}

LTBOOL CVolumeBrushFX::IsFogEnable() const { return m_bFogEnable; }

LTVector CVolumeBrushFX::GetFogColor() const { return m_vFogColor; }

LTFLOAT CVolumeBrushFX::GetFogFarZ() const { return m_fFogFarZ; }

LTFLOAT CVolumeBrushFX::GetFogNearZ() const { return m_fFogNearZ; }

LTVector CVolumeBrushFX::GetTintColor() const { return m_vTintColor; }

LTVector CVolumeBrushFX::GetLightAdd() const { return m_vLightAdd; }

uint8 CVolumeBrushFX::GetSoundFilterId() const { return m_nSoundFilterId; }

