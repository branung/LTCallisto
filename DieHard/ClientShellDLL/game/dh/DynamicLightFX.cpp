// Die Hard's copy of NOLF's DynamicLightFX.cpp, edited where Die Hard differs (DIEHARD marks)
// ----------------------------------------------------------------------- //
//
// MODULE  : DynamicLightFX.cpp
//
// PURPOSE : Dynamic light special FX - Implementation
//
// CREATED : 2/25/98
//
// (c) 1998-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "DynamicLightFX.h"	// DIEHARD: this directory's copy, ahead of the one stdafx.h reaches
#include "stdafx.h"
#include "iltclient.h"
#include "VarTrack.h"

static VarTrack g_vtDLightOffsetX;
static VarTrack g_vtDLightOffsetY;
static VarTrack g_vtDLightOffsetZ;

// DIEHARD: the constructor is out of line here, and sets an update delta of 0.01
// (NOLF's is inline in the header and keeps CSpecialFX's 0.001 delta)
CDynamicLightFX::CDynamicLightFX() : CSpecialFX()
{
	VEC_SET(m_vColor, 1.0f, 1.0f, 1.0f);
	m_fMinRadius	= 100.0f;
	m_fMaxRadius	= 300.0f;
	m_fUpdateDelta	= 0.01f;
	VEC_INIT(m_vPos);
	m_fRampUpTime	= 1.0f;
	m_fMaxTime		= 1.0f;
	m_fMinTime		= 1.0f;
	m_fRampDownTime	= 1.0f;
	m_dwFlags		= 0;

	m_fStartTime	= 0.0f;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDynamicLightFX::Init
//
//	PURPOSE:	Init the dynamic light
//
// ----------------------------------------------------------------------- //

LTBOOL CDynamicLightFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	DLCREATESTRUCT* pDL = (DLCREATESTRUCT*)psfxCreateStruct;

	m_vColor		 = pDL->vColor;
	m_vPos			 = pDL->vPos;
	m_fMinRadius     = pDL->fMinRadius;
	m_fMaxRadius	 = pDL->fMaxRadius;
	m_fRampUpTime	 = pDL->fRampUpTime;
	m_fMaxTime		 = pDL->fMaxTime;
	m_fMinTime		 = pDL->fMinTime;
	m_fRampDownTime  = pDL->fRampDownTime;
	m_dwFlags		 = pDL->dwFlags;

    return LTTRUE;
}


// DIEHARD: NOLF's light takes only a create struct; Die Hard's also reads one from a message
LTBOOL CDynamicLightFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead)
{
	if (!CSpecialFX::Init(hServObj, hRead)) return LTFALSE;
	if (!hRead) return LTFALSE;

	m_vColor		 = hRead->ReadVector();
	m_vPos			 = hRead->ReadVector();
	m_fMinRadius	 = hRead->ReadFloat();
	m_fMaxRadius	 = hRead->ReadFloat();
	m_fRampUpTime	 = hRead->ReadFloat();
	m_fMaxTime		 = hRead->ReadFloat();
	m_fMinTime		 = hRead->ReadFloat();
	m_fRampDownTime  = hRead->ReadFloat();
	m_dwFlags		 = hRead->ReadDWord();

	return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDynamicLightFX::CreateObject
//
//	PURPOSE:	Create object associated the dynamic light.
//
// ----------------------------------------------------------------------- //

LTBOOL CDynamicLightFX::CreateObject(ILTClient *pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE)) return LTFALSE;

	if (!g_vtDLightOffsetX.IsInitted())
	{
		g_vtDLightOffsetX.Init(pClientDE, "DLightOffsetX", "", 0.0f);
	}

	if (!g_vtDLightOffsetY.IsInitted())
	{
		g_vtDLightOffsetY.Init(pClientDE, "DLightOffsetY", "", 0.0f);
	}

	if (!g_vtDLightOffsetZ.IsInitted())
	{
		g_vtDLightOffsetZ.Init(pClientDE, "DLightOffsetZ", "", 0.0f);
	}

	// Allow create object to be called to re-init object...

	if (m_hObject)
	{
		m_pClientDE->SetObjectFlags(m_hObject, m_dwFlags);
		m_pClientDE->SetObjectPos(m_hObject, &m_vPos);
	}
	else
	{
		ObjectCreateStruct createStruct;
		INIT_OBJECTCREATESTRUCT(createStruct);

		createStruct.m_ObjectType = OT_LIGHT;
		createStruct.m_Flags = m_dwFlags;
		createStruct.m_Pos = m_vPos;

		// TESTING FOR MUZZLE FLASH!!!!
		createStruct.m_Pos.x += g_vtDLightOffsetX.GetFloat();
		createStruct.m_Pos.y += g_vtDLightOffsetY.GetFloat();
		createStruct.m_Pos.z += g_vtDLightOffsetZ.GetFloat();
		// TESTING!!!!

		m_hObject = m_pClientDE->CreateObject(&createStruct);
        if (!m_hObject) return LTFALSE;
	}

	m_pClientDE->SetLightColor(m_hObject, m_vColor.x, m_vColor.y, m_vColor.z);
	m_pClientDE->SetLightRadius(m_hObject, m_fMinRadius);

	m_fStartTime = m_pClientDE->GetTime();

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDynamicLightFX::Update
//
//	PURPOSE:	Update the light
//
// ----------------------------------------------------------------------- //

LTBOOL CDynamicLightFX::Update()
{
	// DIEHARD: a light waiting for removal stops
    if(!m_hObject || !m_pClientDE || m_bWantRemove) return LTFALSE;

    LTFLOAT fTime   = m_pClientDE->GetTime();
    LTFLOAT fRadius = m_fMinRadius;

	// DIEHARD: the light follows its server object
	if (m_hServerObject && m_hObject)
	{
		LTVector vPos;
		g_pLTClient->GetObjectPos(m_hServerObject, &vPos);
		g_pLTClient->SetObjectPos(m_hObject, &vPos);
	}

	if (fTime < m_fStartTime + m_fMinTime)
	{
        return LTTRUE;
	}
	else if (fTime < m_fStartTime + m_fMinTime + m_fRampUpTime)
	{
		if (m_fRampUpTime > 0.0f)
		{
            LTFLOAT fDelta  = fTime - (m_fStartTime + m_fMinTime);
            LTFLOAT fOffset = fDelta * (m_fMaxRadius - m_fMinRadius)/m_fRampUpTime;
			fRadius += fOffset;
		}
	}
	else if (fTime < m_fStartTime + m_fMinTime + m_fRampUpTime + m_fMaxTime)
	{
		fRadius = m_fMaxRadius;
	}
	else if (fTime < m_fStartTime + m_fMinTime + m_fRampUpTime + m_fMaxTime + m_fRampDownTime)
	{
		if (m_fRampDownTime > 0.0f)
		{
            LTFLOAT fDelta  = fTime - (m_fStartTime + m_fMinTime + m_fRampUpTime + m_fMaxTime);
            LTFLOAT fOffset = fDelta * m_fMaxRadius/m_fRampDownTime;
			fRadius = m_fMaxRadius - fOffset;
		}
	}
	else
	{
        return LTFALSE;
	}

	m_pClientDE->SetLightRadius(m_hObject, fRadius);

    return LTTRUE;
}
