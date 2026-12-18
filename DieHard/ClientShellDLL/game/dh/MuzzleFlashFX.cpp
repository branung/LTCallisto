// Die Hard's copy of NOLF's MuzzleFlashFX.cpp, with Die Hard's edits marked DIEHARD
// ----------------------------------------------------------------------- //
//
// MODULE  : MuzzleFlashFX.cpp
//
// PURPOSE : MuzzleFlash special FX - Implementation
//
// CREATED : 12/17/99
//
// (c) 1999-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhfx.h"	// DIEHARD: Die Hard's special FX headers and USRFLG_VISIBLE
#include "stdafx.h"
#include "MuzzleFlashFX.h"
#include "iltclient.h"
#include "ClientUtilities.h"
#include "iltmodel.h"
#include "ilttransform.h"
#include "iltcustomdraw.h"
#include "VarTrack.h"

VarTrack	g_vtReallyClose;

// DIEHARD: the three WEAPON fields this unit reads
#define DH_WEAPON_ROLLTYPE(p)	(*(int*)(p))						// 2: no roll; 3: quarter turns
#define DH_WEAPON_PVMUZZLEFX(p)	(((WEAPON*)(p))->pPVMuzzleFX)
#define DH_WEAPON_HHMUZZLEFX(p)	(((WEAPON*)(p))->pHHMuzzleFX)

// DIEHARD: the quarter turn counter DieHard_NewRoll steps through
static int s_nQuarterTurn;

// DIEHARD: both constructors are out of line, where NOLF's are inline in the header.
// Each zeroes Die Hard's extra member.
MUZZLEFLASHCREATESTRUCT::MUZZLEFLASHCREATESTRUCT()
{
    rRot.Init();
	vPos.Init();
    hParent     = LTNULL;
    pWeapon     = LTNULL;
    bPlayerView = LTFALSE;
	nDieHard10	= 0;	// DIEHARD
}

CMuzzleFlashFX::CMuzzleFlashFX() : CSpecialFX()
{
    m_bUsingParticles   = LTFALSE;
    m_bUsingScale       = LTFALSE;
    m_bUsingLight       = LTFALSE;
    m_bHidden           = LTFALSE;
	m_fRoll				= 0.0f;	// DIEHARD
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::Init
//
//	PURPOSE:	Init the MuzzleFlash
//
// ----------------------------------------------------------------------- //

LTBOOL CMuzzleFlashFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage)
{
	// DIEHARD: no GOTY flash from the server
	CSpecialFX::Init(hServObj, hMessage);
	return LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::Init
//
//	PURPOSE:	Init the MuzzleFlash
//
// ----------------------------------------------------------------------- //

LTBOOL CMuzzleFlashFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	MUZZLEFLASHCREATESTRUCT* pMF = (MUZZLEFLASHCREATESTRUCT*)psfxCreateStruct;

	m_cs = *((MUZZLEFLASHCREATESTRUCT*)pMF);

    if (!m_cs.pWeapon) return LTFALSE;

	// Set our server object to our hParent so we get notified when
	// the hParent goes away...

	if (!m_hServerObject)
	{
		m_hServerObject = m_cs.hParent;
	}

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::CreateObject
//
//	PURPOSE:	Create fx objects
//
// ----------------------------------------------------------------------- //

LTBOOL CMuzzleFlashFX::CreateObject(ILTClient *pClientDE)
{
    if (!pClientDE || !CSpecialFX::CreateObject(pClientDE)) return LTFALSE;

	if (!g_vtReallyClose.IsInitted())
	{
	    g_vtReallyClose.Init(g_pLTClient, "MFReallyClose", NULL, 1.0f);	// DIEHARD: g_pLTClient
	}

	return ResetFX();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::Setup
//
//	PURPOSE:	Create fx objects
//
// ----------------------------------------------------------------------- //

LTBOOL CMuzzleFlashFX::Setup(MUZZLEFLASHCREATESTRUCT & cs)
{
    LTBOOL bRet = LTFALSE;

	if (!m_pClientDE)
	{
		if (Init(&cs))
		{
            bRet = CreateObject(g_pLTClient);
		}
	}
	else
	{
		bRet = Reset(cs);
	}

	return bRet;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::ResetFX
//
//	PURPOSE:	Reset all the fx...
//
// ----------------------------------------------------------------------- //

LTBOOL CMuzzleFlashFX::ResetFX()
{
	// DIEHARD: no m_pClientDE test, every engine call goes through g_pLTClient, and the update
	// delta is set here
	m_fUpdateDelta = 0.01f;

    m_bUsingParticles = LTFALSE;
    m_bUsingLight     = LTFALSE;
    m_bUsingScale     = LTFALSE;

	// Create/Reset the fx specified by the weapon...

    CMuzzleFX* pMuzzleFX = LTNULL;
	if (m_cs.pWeapon)
	{
		if (m_cs.bPlayerView)
		{
			pMuzzleFX = DH_WEAPON_PVMUZZLEFX(m_cs.pWeapon);
		}
		else
		{
			pMuzzleFX = DH_WEAPON_HHMUZZLEFX(m_cs.pWeapon);
		}
	}

	if (!pMuzzleFX) return LTFALSE;


	// Create/Update the dynamic light...

	if (pMuzzleFX->pDLightFX)
	{
		// DIEHARD: no "MuzzleLight" console test
		m_bUsingLight = (LTBOOL) !!(g_pFXButeMgr->CreateDLightFX(
			pMuzzleFX->pDLightFX, m_cs.vPos, &m_Light));
	}


	// Create/Update the scale fx...

	if (pMuzzleFX->pScaleFX)
	{
        LTVector vU, vR, vF;
        g_pLTClient->GetRotationVectors(&(m_cs.rRot), &vU, &vR, &vF);

        m_bUsingScale = (LTBOOL) !!(g_pFXButeMgr->CreateScaleFX(pMuzzleFX->pScaleFX,
			m_cs.vPos, vF, LTNULL, &(m_cs.rRot), &m_Scale));

		// DIEHARD: sets a FLAG2_ bit NOLF does not define, 0x400
		uint32 dwFlags2;
		g_pLTClient->Common()->GetObjectFlags(m_Scale.GetObject(), OFT_Flags2, dwFlags2);
		// Die Hard's 0x400 is Jupiter's FLAG2_USEMODELOBBS, so it maps to this bit
		dwFlags2 |= FLAG2_LT2_5BLEND;
		g_pLTClient->Common()->SetObjectFlags(m_Scale.GetObject(), OFT_Flags2, dwFlags2);

		// Make camera-relative if player view...

		if (m_bUsingScale && m_cs.bPlayerView)
		{
			if (m_Scale.GetObject())
			{
				uint32 dwFlags = g_pLTClient->GetObjectFlags(m_Scale.GetObject());
				g_pLTClient->SetObjectFlags(m_Scale.GetObject(), dwFlags | FLAG_REALLYCLOSE);
			}
		}
	}

	// Create/Update the particle muzzle fx...

	if (pMuzzleFX->pPMuzzleFX)
	{
		MFPCREATESTRUCT mfpcs;
		mfpcs.pPMuzzleFX		= pMuzzleFX->pPMuzzleFX;
		mfpcs.bPlayerView		= m_cs.bPlayerView;
		mfpcs.vPos				= m_cs.vPos;
		mfpcs.rRot				= m_cs.rRot;
        mfpcs.hFiredFrom        = m_cs.bPlayerView ? LTNULL : m_cs.hParent;

		if (!m_Particle.GetObject())
		{
			if (m_Particle.Init(&mfpcs))
			{
                m_Particle.CreateObject(g_pLTClient);

				// Make camera-relative if player view...

				if (m_cs.bPlayerView)
				{
					if (m_Particle.GetObject())
					{
						uint32 dwFlags = g_pLTClient->GetObjectFlags(m_Particle.GetObject());

						if (g_vtReallyClose.GetFloat())
						{
							g_pLTClient->SetObjectFlags(m_Particle.GetObject(), dwFlags | FLAG_REALLYCLOSE);
						}
						else
						{
							g_pLTClient->SetObjectFlags(m_Particle.GetObject(), dwFlags & ~FLAG_REALLYCLOSE);
						}
					}
				}
			}
		}
		else
		{
			m_Particle.Reset(mfpcs);
		}

        m_bUsingParticles = LTTRUE;
	}

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::Update
//
//	PURPOSE:	Update the fx
//
// ----------------------------------------------------------------------- //

LTBOOL CMuzzleFlashFX::Update()
{
    if (!g_pLTClient || m_bHidden) return LTFALSE;

	// If we we're not a player-view muzzle fx,  If our
	// server object has been removed, we should go away...

    if (!m_cs.bPlayerView && !m_hServerObject) return LTFALSE;

	// Set/Clear the FLAG_REALLYCLOSE

	if (m_bUsingParticles && m_Particle.GetObject())
	{
		uint32 dwFlags = g_pLTClient->GetObjectFlags(m_Particle.GetObject());

		if (m_cs.bPlayerView)
		{
			if (g_vtReallyClose.GetFloat())
			{
				g_pLTClient->SetObjectFlags(m_Particle.GetObject(), dwFlags | FLAG_REALLYCLOSE);
			}
			else
			{
				g_pLTClient->SetObjectFlags(m_Particle.GetObject(), dwFlags & ~FLAG_REALLYCLOSE);
			}
		}
		else
		{
			g_pLTClient->SetObjectFlags(m_Particle.GetObject(), dwFlags & ~FLAG_REALLYCLOSE);
		}
	}

	if (m_bUsingScale && m_Scale.GetObject())
	{
		uint32 dwFlags = g_pLTClient->GetObjectFlags(m_Scale.GetObject());

		if (m_cs.bPlayerView)
		{
			g_pLTClient->SetObjectFlags(m_Scale.GetObject(), dwFlags | FLAG_REALLYCLOSE);
		}
		else
		{
			g_pLTClient->SetObjectFlags(m_Scale.GetObject(), dwFlags & ~FLAG_REALLYCLOSE);
		}
	}


	// Update all the fx, and see if we're done...

    LTBOOL bParticleDone = m_bUsingParticles ? !m_Particle.Update()  : LTTRUE;
    LTBOOL bLightDone    = m_bUsingLight     ? !m_Light.Update()     : LTTRUE;
    LTBOOL bScaleDone    = m_bUsingScale     ? !m_Scale.Update()     : LTTRUE;


	// Keep the objects in the correct place...

	if (!m_cs.bPlayerView && m_cs.hParent)
	{
		HOBJECT hObj;
        LTRotation rRot;
        LTVector vPos;

		GetAttachmentSocketTransform(m_cs.hParent, "Flash", vPos, rRot);

		if (m_bUsingScale)
		{
			hObj = m_Scale.GetObject();
			if (hObj)
			{
                g_pLTClient->SetObjectPos(hObj, &vPos);
                g_pLTClient->SetObjectRotation(hObj, &rRot);
			}
		}

		if (m_bUsingParticles)
		{
			hObj = m_Particle.GetObject();
			if (hObj)
			{
                g_pLTClient->SetObjectPos(hObj, &vPos);
                g_pLTClient->SetObjectRotation(hObj, &rRot);
			}
		}

		if (m_bUsingLight)
		{
			hObj = m_Light.GetObject();
			if (hObj)
			{
                g_pLTClient->SetObjectPos(hObj, &vPos);
			}
		}
	}

	return !(bParticleDone && bLightDone && bScaleDone);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::Hide
//
//	PURPOSE:	Hide the fx
//
// ----------------------------------------------------------------------- //

void CMuzzleFlashFX::Hide()
{
    m_bHidden = LTTRUE;
	ReallyHide();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::ReallyHide
//
//	PURPOSE:	Hide the fx
//
// ----------------------------------------------------------------------- //

void CMuzzleFlashFX::ReallyHide()
{
	HOBJECT hObj;
    uint32 dwFlags;

	// Hide particles...

	hObj = m_Particle.GetObject();
	if (hObj)
	{
        dwFlags = g_pLTClient->GetObjectFlags(hObj);
        g_pLTClient->SetObjectFlags(hObj, dwFlags & ~FLAG_VISIBLE);
	}

	// Hide light...

	hObj = m_Light.GetObject();
	if (hObj)
	{
        dwFlags = g_pLTClient->GetObjectFlags(hObj);
        g_pLTClient->SetObjectFlags(hObj, dwFlags & ~FLAG_VISIBLE);
	}

	// Hide scale fx...

	hObj = m_Scale.GetObject();
	if (hObj)
	{
        dwFlags = g_pLTClient->GetObjectFlags(hObj);
        g_pLTClient->SetObjectFlags(hObj, dwFlags & ~FLAG_VISIBLE);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::Show
//
//	PURPOSE:	Show the fx
//
// ----------------------------------------------------------------------- //

void CMuzzleFlashFX::Show()
{
	HOBJECT hObj;
    uint32 dwFlags;

    m_bHidden = LTFALSE;

	// Show particles...

	if (m_bUsingParticles)
	{
		hObj = m_Particle.GetObject();
		if (hObj)
		{
            dwFlags = g_pLTClient->GetObjectFlags(hObj);
            g_pLTClient->SetObjectFlags(hObj, dwFlags | FLAG_VISIBLE);
		}
	}

	// Show light...

	if (m_bUsingLight)	// DIEHARD: no "MuzzleLight" console test
	{
		hObj = m_Light.GetObject();
		if (hObj)
		{
            dwFlags = g_pLTClient->GetObjectFlags(hObj);
            g_pLTClient->SetObjectFlags(hObj, dwFlags | FLAG_VISIBLE);
		}
	}

	// Show scale fx...

	if (m_bUsingScale)
	{
		hObj = m_Scale.GetObject();
		if (hObj)
		{
            dwFlags = g_pLTClient->GetObjectFlags(hObj);
            g_pLTClient->SetObjectFlags(hObj, dwFlags | FLAG_VISIBLE);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::SetPos
//
//	PURPOSE:	Set the fx positions
//
// ----------------------------------------------------------------------- //

void CMuzzleFlashFX::SetPos(LTVector vWorldPos, LTVector vCamRelPos)
{
	HOBJECT hObj;

	if (m_bUsingParticles)
	{
		hObj = m_Particle.GetObject();
		if (hObj)
		{
			if (g_vtReallyClose.GetFloat())
			{
				g_pLTClient->SetObjectPos(hObj, &vCamRelPos, LTTRUE);
			}
			else
			{
				g_pLTClient->SetObjectPos(hObj, &vWorldPos, LTTRUE);
			}
		}
	}

	if (m_bUsingLight)
	{
		hObj = m_Light.GetObject();
		if (hObj)
		{
            g_pLTClient->SetObjectPos(hObj, &vWorldPos, LTTRUE);
		}
	}

	if (m_bUsingScale)
	{
		hObj = m_Scale.GetObject();
		if (hObj)
		{
            g_pLTClient->SetObjectPos(hObj, &vCamRelPos, LTTRUE);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::SetRot
//
//	PURPOSE:	Set the fx rotations
//
// ----------------------------------------------------------------------- //

void CMuzzleFlashFX::SetRot(LTRotation rRot)
{
	HOBJECT hObj;

	if (m_bUsingParticles)
	{
		hObj = m_Particle.GetObject();
		if (hObj)
		{
			if (g_vtReallyClose.GetFloat())
			{
				LTRotation rInitRot;
				rInitRot.Init();
				g_pLTClient->SetObjectRotation(hObj, &rInitRot);
			}
			else
			{
				g_pLTClient->SetObjectRotation(hObj, &rRot);
			}
		}
	}

	if (m_bUsingLight)
	{
		hObj = m_Light.GetObject();
		if (hObj)
		{
            g_pLTClient->SetObjectRotation(hObj, &rRot);
		}
	}

	if (m_bUsingScale)
	{
		hObj = m_Scale.GetObject();
		if (hObj)
		{
			LTRotation rTempRot = rRot;

			// Camera relative rotation...
			if (m_cs.bPlayerView)
			{
				rTempRot.Init();
			}

			// DIEHARD: the scale fx is rolled about its forward axis by m_fRoll unless the
			// weapon's roll type is 2
			LTVector vU, vR, vF;
			g_pLTClient->GetRotationVectors(&rTempRot, &vU, &vR, &vF);

			if (DH_WEAPON_ROLLTYPE(m_cs.pWeapon) != 2)
			{
				g_pLTClient->RotateAroundAxis(&rTempRot, &vF, m_fRoll);
			}

            g_pLTClient->SetObjectRotation(hObj, &rTempRot);
		}
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMuzzleFlashFX::DieHard_NewRoll
//
//	PURPOSE:	DIEHARD: picks the scale fx's roll for the next flash: a
//				quarter turn more each time for a weapon of roll type 3, a
//				random angle otherwise. The weapon model calls it when it fires.
//
// ----------------------------------------------------------------------- //

void CMuzzleFlashFX::DieHard_NewRoll()
{
	if (DH_WEAPON_ROLLTYPE(m_cs.pWeapon) == 3)
	{
		m_fRoll = (LTFLOAT)s_nQuarterTurn * MATH_HALFPI;
		s_nQuarterTurn = (s_nQuarterTurn + 1) % 4;
	}
	else
	{
		m_fRoll = GetRandom(0.0f, MATH_CIRCLE);
	}
}


