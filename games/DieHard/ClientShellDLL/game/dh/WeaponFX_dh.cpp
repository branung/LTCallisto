// Die Hard's copy of NOLF's WeaponFX.cpp, with its changes marked DIEHARD.
// The create struct carries four more fields and the effect five, thirteen of NOLF's
// twenty three console variables are kept, and CreateMark takes a fifth argument.
// ----------------------------------------------------------------------- //
//
// MODULE  : WeaponFX.cpp
//
// PURPOSE : Weapon special FX - Implementation
//
// CREATED : 2/22/98
//
// (c) 1998-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhfx.h"	// DIEHARD: this directory's effect headers and Die Hard's USRFLG_VISIBLE
#include "stdafx.h"
#include "SurfaceMgr.h"
#include "WeaponMgr.h"
#include "DHWeapon.h"
#include "ContainerCodes.h"
#include "GameSettings.h"

// intptr_t: an int in retail that carries a pointer (a font, a surface, a string, a sound, an object).
// It is pointer sized here, because an int truncates it on x64.
#ifndef intptr_t
#include <stdint.h>
#endif
// uintptr_t: a uint32 in retail that carries a pointer (an HOBJECT), pointer sized here as intptr_t is
#ifndef uintptr_t
#include <stdint.h>
#endif

// The class is WeaponFX.h's, which dhfx.h includes

#include "iltclient.h"
#include "ClientUtilities.h"
#include "SurfaceFunctions.h"
#include "VarTrack.h"
#include "WeaponFXTypes.h"
#include "SFXMsgIds.h"

// DIEHARD: NOLF's first thirteen console variables, without the other ten
VarTrack	g_cvarShowFirePath;
VarTrack	g_cvarLightBeamColorDelta;
VarTrack	g_cvarImpactPitchShift;
VarTrack	g_cvarFlyByRadius;
VarTrack	g_cvarFlyBySoundRadius;
VarTrack	g_vtBloodSplatsMinNum;
VarTrack	g_vtBloodSplatsMaxNum;
VarTrack	g_vtBloodSplatsMinLifetime;
VarTrack	g_vtBloodSplatsMaxLifetime;
VarTrack	g_vtBloodSplatsMinScale;
VarTrack	g_vtBloodSplatsMaxScale;
VarTrack	g_vtBloodSplatsRange;
VarTrack	g_vtBloodSplatsPerturb;

CWeaponFX::CWeaponFX() : CSpecialFX()
{
    m_hFiredFrom    = LTNULL;
	m_hDieHardfc	= LTNULL;
	m_hUserFlagsObj	= LTNULL;
	m_nWeaponId		= WMGR_INVALID_ID;
	m_nAmmoId		= WMGR_INVALID_ID;
	m_eSurfaceType	= ST_UNKNOWN;
	m_eExitSurface	= ST_UNKNOWN;
	m_wImpactFX		= 0;
	m_wFireFX		= 0;
	m_wIgnoreFX		= 0;
	m_fInstDamage	= 0;
	m_fAreaDamage	= 0;
	m_nShooterId	= -1;
	m_nLocalId		= -1;
    m_bLocal        = LTFALSE;
	m_bDieHard8c	= LTFALSE;

	m_vFirePos.Init();
	m_vPos.Init();
	m_vDir.Init();
	m_vSurfaceNormal.Init();
	m_vExitPos.Init();
	m_vExitNormal.Init();

    m_rSurfaceRot.Init();
    m_rDirRot.Init();

	m_eExitCode		= CC_NO_CONTAINER;
	m_eCode			= CC_NO_CONTAINER;
	m_eFirePosCode	= CC_NO_CONTAINER;
	m_fFireDistance	= 100.0f;
	m_nDetailLevel	= RS_HIGH;

    m_pWeapon       = LTNULL;
    m_pAmmo         = LTNULL;
	m_dwDieHardf8	= 0;
}

WCREATESTRUCT::WCREATESTRUCT()
{
	hDieHard4c		= LTNULL;	// DIEHARD: first
	vFirePos.Init();
	vPos.Init();
	vSurfaceNormal.Init();
	nShooterId		= -1;
    hFiredFrom      = LTNULL;
	hUserFlagsObj	= LTNULL;
	nWeaponId		= 0;
	nAmmoId			= 0;
	nSurfaceType	= 0;
	wIgnoreFX		= 0;
    bLocal          = LTFALSE;
	bDieHard44		= LTFALSE;
	dwDieHard48		= 0;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::Init
//
//	PURPOSE:	Init the weapon fx
//
// DIEHARD: a second object after the first, and a dword and a third object
// after the vectors
// ----------------------------------------------------------------------- //

LTBOOL CWeaponFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage)
{
    if (!CSpecialFX::Init(hServObj, hMessage)) return LTFALSE;
    if (!hMessage) return LTFALSE;

	WCREATESTRUCT w;

	w.hServerObj	= hServObj;
    w.hFiredFrom    = g_pLTClient->ReadFromMessageObject(hMessage);
    w.hUserFlagsObj = g_pLTClient->ReadFromMessageObject(hMessage);
    w.nWeaponId     = g_pLTClient->ReadFromMessageByte(hMessage);
    w.nAmmoId       = g_pLTClient->ReadFromMessageByte(hMessage);
    w.nSurfaceType  = g_pLTClient->ReadFromMessageByte(hMessage);
    w.wIgnoreFX     = g_pLTClient->ReadFromMessageWord(hMessage);
    w.nShooterId    = g_pLTClient->ReadFromMessageByte(hMessage);
    g_pLTClient->ReadFromMessageVector(hMessage, &(w.vFirePos));
    g_pLTClient->ReadFromMessageVector(hMessage, &(w.vPos));
    g_pLTClient->ReadFromMessageVector(hMessage, &(w.vSurfaceNormal));
    w.dwDieHard48   = g_pLTClient->ReadFromMessageDWord(hMessage);
    w.hDieHard4c    = g_pLTClient->ReadFromMessageObject(hMessage);

	return Init(&w);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::Init
//
//	PURPOSE:	Init the weapon fx
//
// ----------------------------------------------------------------------- //

LTBOOL CWeaponFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	WCREATESTRUCT* pCS = (WCREATESTRUCT*)psfxCreateStruct;

	m_dwDieHardf8	= pCS->dwDieHard48;
	m_nWeaponId		= pCS->nWeaponId;
	m_nAmmoId		= pCS->nAmmoId;
	m_eSurfaceType	= (SurfaceType)pCS->nSurfaceType;
	m_wIgnoreFX		= pCS->wIgnoreFX;
	m_bDieHard8c	= pCS->bDieHard44;

    m_hFiredFrom     = pCS->hFiredFrom; // LTNULL
	m_hDieHardfc	 = pCS->hDieHard4c;
	m_hUserFlagsObj	 = pCS->hUserFlagsObj;
	m_vFirePos		 = pCS->vFirePos;
	m_vPos			 = pCS->vPos;
	m_vSurfaceNormal = pCS->vSurfaceNormal;
	m_vSurfaceNormal.Norm();

	m_eCode			= CC_NO_CONTAINER;
	m_eFirePosCode	= CC_NO_CONTAINER;

	m_pAmmo = (DHAMMO*)g_pWeaponMgr->GetAmmo(m_nAmmoId);
    if (!m_pAmmo) return LTFALSE;

	m_pWeapon = (DHWEAPON*)g_pWeaponMgr->GetWeapon(m_nWeaponId);
    if (!m_pWeapon) return LTFALSE;

    m_fInstDamage   = (LTFLOAT) m_pAmmo->nInstDamage;
    m_fAreaDamage   = (LTFLOAT) m_pAmmo->nAreaDamage;

	m_nShooterId	= pCS->nShooterId;
	m_bLocal		= pCS->bLocal;

	if (!g_cvarShowFirePath.IsInitted())
	{
		g_cvarShowFirePath.Init(g_pLTClient, "ShowFirePath", NULL, -1.0f);
    }

	if (!g_cvarLightBeamColorDelta.IsInitted())
	{
		g_cvarLightBeamColorDelta.Init(g_pLTClient, "LightBeamColorDelta", NULL, 50.0f);
	}

	if (!g_cvarImpactPitchShift.IsInitted())
	{
		g_cvarImpactPitchShift.Init(g_pLTClient, "PitchShiftImpact", NULL, -1.0f);
	}

	if (!g_cvarFlyByRadius.IsInitted())
	{
		g_cvarFlyByRadius.Init(g_pLTClient, "FlyByRadius", NULL, 300.0f);
	}

	if (!g_cvarFlyBySoundRadius.IsInitted())
	{
		g_cvarFlyBySoundRadius.Init(g_pLTClient, "FlyBySoundRadius", NULL, 500.0f);
	}

	if (!g_vtBloodSplatsMinNum.IsInitted())
	{
		g_vtBloodSplatsMinNum.Init(g_pLTClient, "BloodSplatsMinNum", NULL, 3.0f);
	}

	if (!g_vtBloodSplatsMaxNum.IsInitted())
	{
		g_vtBloodSplatsMaxNum.Init(g_pLTClient, "BloodSplatsMaxNum", NULL, 10.0f);
	}

	if (!g_vtBloodSplatsMinLifetime.IsInitted())
	{
		g_vtBloodSplatsMinLifetime.Init(g_pLTClient, "BloodSplatsMinLifetime", NULL, 5.0f);
	}

	if (!g_vtBloodSplatsMaxLifetime.IsInitted())
	{
		g_vtBloodSplatsMaxLifetime.Init(g_pLTClient, "BloodSplatsMaxLifetime", NULL, 10.0f);
	}

	if (!g_vtBloodSplatsMinScale.IsInitted())
	{
		g_vtBloodSplatsMinScale.Init(g_pLTClient, "BloodSplatsMinScale", NULL, 0.01f);
	}

	if (!g_vtBloodSplatsMaxScale.IsInitted())
	{
		g_vtBloodSplatsMaxScale.Init(g_pLTClient, "BloodSplatsMaxScale", NULL, 0.05f);
	}

	if (!g_vtBloodSplatsRange.IsInitted())
	{
		g_vtBloodSplatsRange.Init(g_pLTClient, "BloodSplatsRange", NULL, 500.0f);
	}

	if (!g_vtBloodSplatsPerturb.IsInitted())
	{
		g_vtBloodSplatsPerturb.Init(g_pLTClient, "BloodSplatsPerturb", NULL, 100.0f);
	}

    return LTTRUE;
}

// Die Hard's IMPACTFX as this unit reads it: the flags, 4 bytes before NOLF's, and the surface effect flag
struct DHIMPACTFXVIEW2
{
	char		aDieHard00[0xac];
	int			nFlags;
	char		aDieHardb0[0xe8 - 0xb0];
	LTBOOL		bDoSurfaceFX;
};

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateObject
//
//	PURPOSE:	Create the various fx
//
// DIEHARD: no settings object, so the detail level is RS_HIGH. There is no
// field of view performance test and no multiplayer redundancy test. The impact
// ding bit is set only when the create struct's flag is, and then CreateDieHardMark
// draws after the normal mark. The sky test reads the surface as a byte against
// Die Hard's sky (6), MarkShow, Tracers and ShellCasings are not read, the fire
// position block is gated on the detail level, the impact sound comes before the
// surface effects, and the fly by sound is not gated here.
// ----------------------------------------------------------------------- //

LTBOOL CWeaponFX::CreateObject(ILTClient* pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE) || !g_pWeaponMgr) return LTFALSE;

	// Set up our data members...

	// Set the local client id...

    uint32 dwId;
    g_pLTClient->GetLocalClientID(&dwId);
    m_nLocalId = (uint8)dwId;


	m_nDetailLevel = RS_HIGH;

	// Fire pos may get tweaked a little...

	m_vFirePos = CalcFirePos(m_vFirePos);

	m_vDir = m_vPos - m_vFirePos;
	m_fFireDistance = m_vDir.Mag();
	m_vDir.Norm();

    g_pLTClient->AlignRotation(&m_rSurfaceRot, &m_vSurfaceNormal, LTNULL);
    g_pLTClient->AlignRotation(&m_rDirRot, &m_vDir, LTNULL);

	SetupExitInfo();


	// Determine what container the sfx is in...

	HLOCALOBJ objList[1];
    LTVector vTestPos;
    vTestPos = m_vPos + m_vSurfaceNormal;  // Test a little closer...
    uint32 dwNum = g_pLTClient->GetPointContainers(&vTestPos, objList, 1);

	if (dwNum > 0 && objList[0])
	{
        uint32 dwUserFlags;
        g_pLTClient->GetObjectUserFlags(objList[0], &dwUserFlags);

		if (dwUserFlags & USRFLG_VISIBLE)
		{
            uint16 dwCode;
            if (g_pLTClient->GetContainerCode(objList[0], &dwCode))
			{
				m_eCode = (ContainerCode)dwCode;
			}
		}
	}

	// Determine if the fire point is in liquid

	vTestPos = m_vDir + m_vFirePos;  // Test a little further in...
    dwNum = g_pLTClient->GetPointContainers(&vTestPos, objList, 1);

	if (dwNum > 0 && objList[0])
	{
        uint32 dwUserFlags;
        g_pLTClient->GetObjectUserFlags(objList[0], &dwUserFlags);

		if (dwUserFlags & USRFLG_VISIBLE)
		{
            uint16 dwCode;
            if (g_pLTClient->GetContainerCode(objList[0], &dwCode))
			{
				m_eFirePosCode = (ContainerCode)dwCode;
			}
		}
	}


	if (IsLiquid(m_eCode))
	{
		m_wImpactFX	= m_pAmmo->pUWImpactFX ? ((DHIMPACTFXVIEW2*)m_pAmmo->pUWImpactFX)->nFlags : 0;
	}
	else
	{
		m_wImpactFX	= m_pAmmo->pImpactFX ? ((DHIMPACTFXVIEW2*)m_pAmmo->pImpactFX)->nFlags : 0;
	}

	m_wFireFX = m_pAmmo->pFireFX ? m_pAmmo->pFireFX->nFlags : 0;

	// Assume alt-fire, silenced, and tracer...these will be cleared by
	// IgnoreFX if not used...

	m_wFireFX |= WFX_ALTFIRESND | WFX_SILENCED | WFX_TRACER;

	// DIEHARD: the impact ding bit only when the create struct asks

	if (m_bDieHard8c)
	{
		m_wImpactFX |= WFX_IMPACTDING;
	}

	// Clear all the fire fx we want to ignore...

	m_wFireFX &= ~m_wIgnoreFX;
	m_wImpactFX &= ~m_wIgnoreFX;


	// Show the fire path...(debugging...)

	if (g_cvarShowFirePath.GetFloat() > 0)
	{
		PLFXCREATESTRUCT pls;

		pls.vStartPos			= m_vFirePos;
		pls.vEndPos				= m_vPos;
        // Drawn last argument first, as retail does, because Clang evaluates arguments left to right
        const LTFLOAT fDHArg4_z = (LTFLOAT)(GetRandom(127.0f, 255.0f));
        const LTFLOAT fDHArg4_y = (LTFLOAT)(GetRandom(127.0f, 255.0f));
        const LTFLOAT fDHArg4_x = (LTFLOAT)(GetRandom(127.0f, 255.0f));
        pls.vInnerColorStart    = LTVector(fDHArg4_x, fDHArg4_y, fDHArg4_z);
		pls.vInnerColorEnd		= pls.vInnerColorStart;
        pls.vOuterColorStart    = LTVector(0, 0, 0);
        pls.vOuterColorEnd      = LTVector(0, 0, 0);
		pls.fAlphaStart			= 1.0f;
		pls.fAlphaEnd			= 1.0f;
		pls.fMinWidth			= 0;
		pls.fMaxWidth			= 10;
		pls.fMinDistMult		= 1.0f;
		pls.fMaxDistMult		= 1.0f;
		pls.fLifeTime			= 10.0f;
		pls.fAlphaLifeTime		= 10.0f;
		pls.fPerturb			= 0.0f;
        pls.bAdditive           = LTFALSE;
		pls.nWidthStyle			= PLWS_CONSTANT;
		pls.nNumSegments		= 2;

		CSFXMgr* psfxMgr = (CSFXMgr*)DieHard_GetSFXMgr();
		CSpecialFX* pFX = psfxMgr->CreateSFX(SFX_POLYLINE_ID, &pls, 0, 0);
		if (pFX) pFX->Update();
	}


	// If the surface is the sky, don't create any impact related fx...

	if ((uint8)m_eSurfaceType != 6 || (m_wImpactFX & WFX_IMPACTONSKY))	// DIEHARD: sky is 6
	{
		CreateWeaponSpecificFX();

		if ((m_wImpactFX & WFX_MARK) && ShowsMark(m_eSurfaceType))
		{
			CreateMark(m_vPos, m_vSurfaceNormal, m_rSurfaceRot, m_eSurfaceType, (intptr_t)m_hUserFlagsObj);
		}

		if (m_wImpactFX & WFX_IMPACTDING)
		{
			CreateDieHardMark(m_vPos, m_vSurfaceNormal, m_rSurfaceRot, (uintptr_t)m_hUserFlagsObj);
		}

		PlayImpactSound();
		CreateSurfaceSpecificFX();
	}


	if (m_nWeaponId != 7 && m_pAmmo->eType == VECTOR)
	{
		if (IsLiquid(m_eFirePosCode))
		{
			if (m_nDetailLevel != RS_LOW)
			{
				CreateBulletTrail(&m_vFirePos);
			}
		}
	}

	if (m_nDetailLevel != RS_LOW)
	{
		// No tracers under water...

		if ((m_wFireFX & WFX_TRACER) && !IsLiquid(m_eCode))
		{
			CreateTracer();
		}

		if (m_wFireFX & WFX_MUZZLE)
		{
			CreateMuzzleFX();
		}

		if (m_wFireFX & WFX_SHELL)
		{
			CreateShell();
		}

		if ((m_wFireFX & WFX_LIGHT))
		{
			CreateMuzzleLight();
		}
	}

	if ((m_wFireFX & WFX_FIRESOUND) || (m_wFireFX & WFX_ALTFIRESND) || (m_wFireFX & WFX_SILENCED))
	{
		PlayFireSound();
	}

	PlayBulletFlyBySound();


    return LTFALSE;  // Just delete me, I'm done :)
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::SetupExitInfo
//
//	PURPOSE:	Setup our exit info
//
// DIEHARD: no low detail early out. The segment runs from 100000 units along
// the direction back to 10 units along it, where NOLF's runs one unit either
// side of the fire position.
// ----------------------------------------------------------------------- //

void CWeaponFX::SetupExitInfo()
{
	m_eExitSurface	= ST_UNKNOWN;
	m_vExitPos		= m_vFirePos;
	m_vExitNormal	= m_vDir;
	m_eExitCode		= CC_NO_CONTAINER;

	// Determine if there is an "exit" surface...

	IntersectQuery qInfo;
	IntersectInfo iInfo;

	qInfo.m_From = m_vFirePos + (m_vDir * 100000.0f);
	qInfo.m_To   = m_vFirePos + (m_vDir * 10.0f);

	qInfo.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;

    if (g_pLTClient->IntersectSegment(&qInfo, &iInfo))
	{
		m_eExitSurface	= GetSurfaceType(iInfo);
		m_vExitNormal	= iInfo.m_Plane.m_Normal;
		m_vExitPos		= iInfo.m_Point + m_vDir;

		// Determine what container the sfx is in...

		HLOCALOBJ objList[1];
        LTVector vTestPos = m_vExitPos + m_vExitNormal;  // Test a little closer...
        uint32 dwNum = g_pLTClient->GetPointContainers(&vTestPos, objList, 1);

		if (dwNum > 0 && objList[0])
		{
            uint32 dwUserFlags;
            g_pLTClient->GetObjectUserFlags(objList[0], &dwUserFlags);

			if (dwUserFlags & USRFLG_VISIBLE)
			{
                uint16 dwCode;
                if (g_pLTClient->GetContainerCode(objList[0], &dwCode))
				{
					m_eExitCode = (ContainerCode)dwCode;
				}
			}
		}
	}
}


// Die Hard's surface record, where NOLF's SurfaceMgr.h, which this unit includes, has NOLF's layout
typedef SURFACE DHSURFACEVIEW;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateExitDebris
//
//	PURPOSE:	Create any exit debris
//
// DIEHARD: the fx records come from the FX bute manager by id, not through the
// surface manager, and there is no light beam at the end
// ----------------------------------------------------------------------- //

void CWeaponFX::CreateExitDebris()
{
	int i;

	// Create the surface specific exit fx...

	DHSURFACEVIEW* pSurf = (DHSURFACEVIEW*)g_pSurfaceMgr->GetSurface(m_eExitSurface);
	if (!pSurf || !pSurf->bCanShootThrough) return;

	if (IsLiquid(m_eExitCode))
	{
		// Create underwater fx...

		// Create any exit particle shower fx associated with this surface...

		for (i=0; i < pSurf->nNumUWExitPShowerFX; i++)
		{
			CPShowerFX* pPShowerFX = g_pFXButeMgr->GetPShowerFX(pSurf->aUWExitPShowerFXIds[i]);
			g_pFXButeMgr->CreatePShowerFX(pPShowerFX, m_vExitPos, m_vExitNormal, m_vSurfaceNormal);
		}
	}
	else
	{
		// Create normal fx...

		// Create any exit scale fx associated with this surface...

		for (i=0; i < pSurf->nNumExitScaleFX; i++)
		{
			CScaleFX* pScaleFX = g_pFXButeMgr->GetScaleFX(pSurf->aExitScaleFXIds[i]);
			g_pFXButeMgr->CreateScaleFX(pScaleFX, m_vExitPos, m_vExitNormal, &m_vExitNormal, &m_rSurfaceRot);
		}

		// Create any exit particle shower fx associated with this surface...

		for (i=0; i < pSurf->nNumExitPShowerFX; i++)
		{
			CPShowerFX* pPShowerFX = g_pFXButeMgr->GetPShowerFX(pSurf->aExitPShowerFXIds[i]);
			g_pFXButeMgr->CreatePShowerFX(pPShowerFX, m_vExitPos, m_vExitNormal, m_vSurfaceNormal);
		}

		// Create any exit poly debris fx associated with this surface...

		for (i=0; i < pSurf->nNumExitPolyDebrisFX; i++)
		{
			CPolyDebrisFX* pPolyDebrisFX = g_pFXButeMgr->GetPolyDebrisFX(pSurf->aExitPolyDebrisFXIds[i]);
			g_pFXButeMgr->CreatePolyDebrisFX(pPolyDebrisFX, m_vExitPos, m_vExitNormal, m_vExitNormal);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateExitMark
//
//	PURPOSE:	Create any exit surface marks
//
// ----------------------------------------------------------------------- //

void CWeaponFX::CreateExitMark()
{
	if (m_eExitSurface != ST_UNKNOWN && ShowsMark(m_eExitSurface))
	{
        LTRotation rNormRot;
        g_pLTClient->AlignRotation(&rNormRot, &m_vExitNormal, LTNULL);

		CreateMark(m_vExitPos, m_vExitNormal, rNormRot, m_eExitSurface, 0);	// DIEHARD: a fifth argument
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateDieHardMark
//
//	PURPOSE:	Create a mark fx of a fixed size and surface
//
// DIEHARD: not in NOLF. CreateMark's body with the scale 0.15, the surface
// 2 and two more fields of Die Hard's mark create struct fixed.
// ----------------------------------------------------------------------- //

// Die Hard's mark create struct, MarkSFX.h's MARKCREATESTRUCT: NOLF's, then two more dwords

void CWeaponFX::CreateDieHardMark(LTVector vPos, LTVector vNorm, LTRotation rRot, uintptr_t dwDieHard)
{
	CSFXMgr* psfxMgr = (CSFXMgr*)DieHard_GetSFXMgr();
	if (!psfxMgr) return;

	MARKCREATESTRUCT mark;

	mark.m_vPos = vPos;
	mark.m_Rotation = rRot;

	// Randomly rotate the bullet hole...

    g_pLTClient->RotateAroundAxis(&mark.m_Rotation, &vNorm, GetRandom(0.0f, MATH_CIRCLE));

	mark.m_fScale		= 0.15f;
	mark.nAmmoId		= m_nAmmoId;
	mark.nSurfaceType   = 2;
	mark.dwDieHard2c	= 1;
	mark.dwDieHard30	= dwDieHard;

	psfxMgr->CreateSFX(SFX_MARK_ID, &mark, 0, 0);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateMark
//
//	PURPOSE:	Create a mark fx
//
// DIEHARD: weapon 8's mark is turned to face along its surface's forward
// vector, and on a floor, where normal.y is above 0.75, first aligned toward the camera
// from the player. The surface comes from the caller, a fifth argument goes
// into the create struct, and CreateSFX takes two more.
// ----------------------------------------------------------------------- //

// Die Hard's IMPACTFX keeps the mark scale four bytes earlier than NOLF's, and one of NOLF's dwords ahead of it is gone
struct DHIMPACTFXVIEW
{
	char		aDieHard00[0xb0];
	LTFLOAT		fMarkScale;
};

HOBJECT DieHard_GetCamera();					// in ShellGlue.cpp
void DieHard_GetCameraRotation(LTRotation* pRot);		// in ShellGlue.cpp

void CWeaponFX::CreateMark(LTVector vPos, LTVector vNorm, LTRotation rRot,
						   SurfaceType eType, intptr_t nDieHard)
{
	IMPACTFX* pImpactFX = m_pAmmo->pImpactFX;

	if (IsLiquid(m_eCode))
	{
		pImpactFX = m_pAmmo->pUWImpactFX;
	}

	if (!pImpactFX) return;

	CSFXMgr* psfxMgr = (CSFXMgr*)DieHard_GetSFXMgr();
	if (!psfxMgr) return;

	MARKCREATESTRUCT mark;

	mark.m_vPos = vPos;
	mark.m_Rotation = rRot;

	HOBJECT hPlayer = g_pLTClient->GetClientObject();

	if (m_nWeaponId == 8)
	{
		LTVector vU, vR, vF;
		g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

		LTRotation rCam;
		DieHard_GetCameraRotation(&rCam);

		LTVector vCamU, vCamR, vCamF;
		g_pLTClient->GetRotationVectors(&rCam, &vCamU, &vCamR, &vCamF);

		if (vNorm.y > 0.75f)
		{
			HOBJECT hCamera = DieHard_GetCamera();
			if (hCamera)
			{
				LTVector vCamPos, vPlayerPos;
				g_pLTClient->GetObjectPos(hCamera, &vCamPos);
				g_pLTClient->GetObjectPos(hPlayer, &vPlayerPos);

				vCamF = vCamPos - vPlayerPos;
				g_pLTClient->AlignRotation(&mark.m_Rotation, &vCamF, &vCamU);
				g_pLTClient->RotateAroundAxis(&mark.m_Rotation, &vF, -0.6108652353286743f);
			}
		}
		else
		{
			g_pLTClient->RotateAroundAxis(&mark.m_Rotation, &vF, -0.6108652353286743f);
		}
	}

	mark.m_fScale		= ((DHIMPACTFXVIEW*)pImpactFX)->fMarkScale;
	mark.nAmmoId		= m_nAmmoId;
	mark.nSurfaceType   = eType;
	mark.dwDieHard30	= nDieHard;

	psfxMgr->CreateSFX(SFX_MARK_ID, &mark, 0, 0);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateBulletTrail
//
//	PURPOSE:	Create a bullet trail fx
//
// DIEHARD: none when the ignore mask's top bit is set
// ----------------------------------------------------------------------- //

void CWeaponFX::CreateBulletTrail(LTVector *pvStartPos)
{
	if (m_wIgnoreFX & 0x8000) return;

	CSFXMgr* psfxMgr = (CSFXMgr*)DieHard_GetSFXMgr();
	if (!psfxMgr || !pvStartPos) return;

    LTVector vColor1, vColor2;
	vColor1.Init(200.0f, 200.0f, 200.0f);
	vColor2.Init(255.0f, 255.0f, 255.0f);

	BTCREATESTRUCT bt;

	bt.vStartPos		= *pvStartPos;
	bt.vDir				= m_vDir;
	bt.vColor1			= vColor1;
	bt.vColor2			= vColor2;
	bt.fLifeTime		= 0.5f;
	bt.fFadeTime		= 0.3f;
	bt.fRadius			= 400.0f;
	bt.fGravity			= 0.0f;
	bt.fNumParticles	= (m_nDetailLevel == RS_MED) ? 15.0f : 30.0f;

	CSpecialFX* pFX = psfxMgr->CreateSFX(SFX_BULLETTRAIL_ID, &bt, 0, 0);

	// Let each bullet trail do its initial update...

	if (pFX) pFX->Update();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateTracer
//
//	PURPOSE:	Create a tracer fx
//
// ----------------------------------------------------------------------- //

void CWeaponFX::CreateTracer()
{
	if (!m_pAmmo || !m_pAmmo->pTracerFX) return;

	CSFXMgr* psfxMgr = (CSFXMgr*)DieHard_GetSFXMgr();
	if (!psfxMgr) return;

	if (m_nDetailLevel != RS_HIGH && GetRandom(1, 2) == 1) return;

	// Create tracer...

	if (m_fFireDistance > 100.0f)
	{
		TRCREATESTRUCT tracer;

		// Make tracer start in front of gun a little ways...

		tracer.vStartPos	= m_vFirePos; // + (m_vDir * 25.0f);
		tracer.vEndPos		= m_vPos;
		tracer.pTracerFX	= m_pAmmo->pTracerFX;

		CSpecialFX* pFX = psfxMgr->CreateSFX(SFX_TRACER_ID, &tracer, 0, 0);
		if (pFX) pFX->Update();
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateWeaponSpecificFX()
//
//	PURPOSE:	Create weapon specific fx
//
// DIEHARD: the impact effects are made whether or not the impact position is
// visible
// ----------------------------------------------------------------------- //

void CWeaponFX::CreateWeaponSpecificFX()
{
	// Do fire fx beam fx...

	if (m_pAmmo->pFireFX && m_pAmmo->pFireFX->nNumBeamFX > 0)
	{
		for (int i=0; i < m_pAmmo->pFireFX->nNumBeamFX; i++)
		{
			g_pFXButeMgr->CreateBeamFX(m_pAmmo->pFireFX->pBeamFX[i],
				m_vFirePos, m_vPos);
		}
	}

	if (IsLiquid(m_eCode))
	{
		// Create underwater weapon fx...

		IFXCS cs;
		cs.eCode		= m_eCode;
		cs.eSurfType	= m_eSurfaceType;
		cs.rSurfRot		= m_rSurfaceRot;
		cs.vDir			= m_vDir;
		cs.vPos			= m_vPos;
		cs.vSurfNormal	= m_vSurfaceNormal;
		cs.fBlastRadius = (LTFLOAT) m_pAmmo->nAreaDamageRadius;
		cs.fTintRange   = (LTFLOAT) (m_pAmmo->nAreaDamageRadius * 5);

		g_pFXButeMgr->CreateImpactFX(m_pAmmo->pUWImpactFX, cs);
	}
	else
	{
		IFXCS cs;
		cs.eCode		= m_eCode;
		cs.eSurfType	= m_eSurfaceType;
		cs.rSurfRot		= m_rSurfaceRot;
		cs.vDir			= m_vDir;
		cs.vPos			= m_vPos;
		cs.vSurfNormal	= m_vSurfaceNormal;
		cs.fBlastRadius = (LTFLOAT) m_pAmmo->nAreaDamageRadius;
		cs.fTintRange   = (LTFLOAT) (m_pAmmo->nAreaDamageRadius * 5);

		g_pFXButeMgr->CreateImpactFX(m_pAmmo->pImpactFX, cs);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateSurfaceSpecificFX
//
//	PURPOSE:	Create any surface specific fx
//
// DIEHARD: no settings, gore or blood splat block at the top and no poly
// debris console variable. The records come from the FX bute manager by id.
// ----------------------------------------------------------------------- //

void CWeaponFX::CreateSurfaceSpecificFX()
{
	if ((m_wFireFX & WFX_EXITMARK) && ShowsMark(m_eExitSurface))
	{
		CreateExitMark();
	}

	if (m_wFireFX & WFX_EXITDEBRIS)
	{
		CreateExitDebris();
	}

	if (!m_pAmmo || !m_pAmmo->pImpactFX) return;
	if (!((DHIMPACTFXVIEW2*)m_pAmmo->pImpactFX)->bDoSurfaceFX) return;


	// Create the surface specific fx...

	int i;
	DHSURFACEVIEW* pSurf = (DHSURFACEVIEW*)g_pSurfaceMgr->GetSurface(m_eSurfaceType);
	if (pSurf)
	{
		if (IsLiquid(m_eCode))
		{
			// Create underwater fx...

			// Create any impact particle shower fx associated with this surface...

			for (i=0; i < pSurf->nNumUWImpactPShowerFX; i++)
			{
				CPShowerFX* pPShowerFX = g_pFXButeMgr->GetPShowerFX(pSurf->aUWImpactPShowerFXIds[i]);
				g_pFXButeMgr->CreatePShowerFX(pPShowerFX, m_vPos, m_vDir, m_vSurfaceNormal);
			}
		}
		else
		{
			// Create normal fx...

			// Create any impact scale fx associated with this surface...

			for (i=0; i < pSurf->nNumImpactScaleFX; i++)
			{
				CScaleFX* pScaleFX = g_pFXButeMgr->GetScaleFX(pSurf->aImpactScaleFXIds[i]);
				g_pFXButeMgr->CreateScaleFX(pScaleFX, m_vPos, m_vDir, &m_vSurfaceNormal, &m_rSurfaceRot);
			}

			// Create any impact particle shower fx associated with this surface...

			for (i=0; i < pSurf->nNumImpactPShowerFX; i++)
			{
				CPShowerFX* pPShowerFX = g_pFXButeMgr->GetPShowerFX(pSurf->aImpactPShowerFXIds[i]);
				g_pFXButeMgr->CreatePShowerFX(pPShowerFX, m_vPos, m_vDir, m_vSurfaceNormal);
			}

			// Create any impact poly debris fx associated with this surface...

			for (i=0; i < pSurf->nNumImpactPolyDebrisFX; i++)
			{
				CPolyDebrisFX* pPolyDebrisFX = g_pFXButeMgr->GetPolyDebrisFX(pSurf->aImpactPolyDebrisFXIds[i]);
				g_pFXButeMgr->CreatePolyDebrisFX(pPolyDebrisFX, m_vPos, m_vDir, m_vSurfaceNormal);
			}
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateMuzzleLight()
//
//	PURPOSE:	Create a muzzle light associated with this fx
//
// DIEHARD: no muzzle flash for weapon 9. The create struct's extra dword takes
// m_hDieHardfc, the shooter test comes after the manager, with no first person
// test, and CreateSFX takes two more arguments.
// ----------------------------------------------------------------------- //

// The muzzle flash's create struct is MuzzleFlashFX.h's.
// Its pWeapon is NOLF's WEAPON*, and this unit's weapon is Die Hard's record, so the assignment casts.

void CWeaponFX::CreateMuzzleLight()
{
	if (m_pWeapon->nId == 9) return;

	// Check to see if we have the silencer...

	if (m_wFireFX & WFX_SILENCED) return;

	MUZZLEFLASHCREATESTRUCT mf;

	mf.pWeapon	= (WEAPON*)m_pWeapon;
	mf.hParent	= m_hFiredFrom;
	mf.vPos		= m_vFirePos;
	mf.rRot		= m_rDirRot;
	mf.nDieHard10 = (uintptr_t)m_hDieHardfc;

	CSFXMgr* psfxMgr = (CSFXMgr*)DieHard_GetSFXMgr();
	if (!psfxMgr) return;

	if (m_nShooterId != m_nLocalId)
	{
		psfxMgr->CreateSFX(SFX_MUZZLEFLASH_ID, &mf, 0, 0);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::PlayImpactSound
//
//	PURPOSE:	Play a surface impact sound if appropriate
//
// DIEHARD: after playing the sound, sends the server message 0xd0 with the
// byte 12 and the impact position
// ----------------------------------------------------------------------- //

void CWeaponFX::PlayImpactSound()
{
	IMPACTFX* pImpactFX = m_pAmmo->pImpactFX;

	if (IsLiquid(m_eCode))
	{
		pImpactFX = m_pAmmo->pUWImpactFX;
	}

	if (!pImpactFX) return;


	if (m_pAmmo->eType == VECTOR)
	{
		if ((m_nDetailLevel == RS_LOW) && GetRandom(1, 2) != 1) return;
		else if ((m_nDetailLevel == RS_MED) && GetRandom(1, 3) == 1) return;
	}

	char* pSnd = GetImpactSound(m_eSurfaceType, m_nAmmoId);
    LTFLOAT fSndRadius = (LTFLOAT) pImpactFX->nSoundRadius;

	if (pSnd)
	{
		uint32 dwFlags = 0;
		float fPitchShift = 1.0f;
		if (g_cvarImpactPitchShift.GetFloat() > 0.0f)
		{
			dwFlags |= PLAYSOUND_CTRL_PITCH;
		}

        uint8 nVolume = IsLiquid(m_eCode) ? 50 : 100;
		g_pClientSoundMgr->PlaySoundFromPos(m_vPos, pSnd, fSndRadius,
			SOUNDPRIORITY_MISC_LOW, dwFlags, nVolume, fPitchShift);

		HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xd0);
		g_pLTClient->WriteToMessageByte(hMessage, 12);
		g_pLTClient->WriteToMessageVector(hMessage, &m_vPos);
		g_pLTClient->EndMessage(hMessage);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::PlayFireSound
//
//	PURPOSE:	Play the fire sound
//
// DIEHARD: passes m_bLocal
// ----------------------------------------------------------------------- //

void CWeaponFX::PlayFireSound()
{
	if (m_nLocalId >= 0 && m_nLocalId == m_nShooterId)
	{
		return;  // This client already heard the sound ;)
	}

	PlayerSoundId eSoundId = PSI_FIRE;

	if (m_wFireFX & WFX_SILENCED)
	{
		eSoundId = PSI_SILENCED_FIRE;
	}
	else if (m_wFireFX & WFX_ALTFIRESND)
	{
		eSoundId = PSI_ALT_FIRE;
	}

	::PlayWeaponSound((WEAPON*)m_pWeapon, m_vFirePos, eSoundId, m_bLocal);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateMuzzleFX()
//
//	PURPOSE:	Create muzzle specific fx
//
// DIEHARD: none for weapon 9, and CreateSFX takes two more arguments
// ----------------------------------------------------------------------- //

void CWeaponFX::CreateMuzzleFX()
{
	if (m_pWeapon->nId == 9) return;

	CSFXMgr* psfxMgr = (CSFXMgr*)DieHard_GetSFXMgr();
	if (!psfxMgr) return;


	char* pTexture = "SFX\\Impact\\Spr\\Smoke.spr";

	if (IsLiquid(m_eFirePosCode))
	{
		pTexture = DEFAULT_BUBBLE_TEXTURE;
	}

	PARTICLESHOWERCREATESTRUCT sp;

	sp.vPos				= m_vFirePos;
	sp.vDir				= m_vSurfaceNormal * 10.0f;
	sp.pTexture			= pTexture;
	sp.nParticles		= 1;
	sp.fRadius			= 400.0f;
	sp.fDuration		= 1.0f;
	sp.fEmissionRadius	= 0.05f;
	sp.fRadius			= 800.0f;
	sp.fGravity			= 0.0f;

	sp.vColor1.Init(100.0f, 100.0f, 100.0f);
	sp.vColor2.Init(125.0f, 125.0f, 125.0f);

	if (IsLiquid(m_eFirePosCode))
	{
		GetLiquidColorRange(m_eFirePosCode, &sp.vColor1, &sp.vColor2);
		sp.fRadius		= 600.0f;
		sp.fGravity		= 50.0f;
	}

	psfxMgr->CreateSFX(SFX_PARTICLESHOWER_ID, &sp, 0, 0);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CreateShell()
//
//	PURPOSE:	Create shell casing
//
// DIEHARD: the shooter test alone decides first or third person, so the local
// shooter's assignment is LTFALSE. The eject position and the player object come
// through the shell's glue, and CreateSFX takes two more arguments.
// ----------------------------------------------------------------------- //

LTVector DieHard_GetShellEjectPos(LTVector & vOriginalPos);
// The shell's move manager, whose first field is the player's client object
class CMoveMgr;
CMoveMgr* DieHard_GetMoveMgr();						// in ShellGlue.cpp

void CWeaponFX::CreateShell()
{
	CSFXMgr* psfxMgr = (CSFXMgr*)DieHard_GetSFXMgr();
	if (!psfxMgr) return;

	SHELLCREATESTRUCT sc;
	sc.rRot		 = m_rDirRot;
	sc.vStartPos = m_vFirePos;
	sc.nWeaponId = m_nWeaponId;
	sc.nAmmoId	 = m_nAmmoId;

    sc.b3rdPerson = LTFALSE;

	// See if this is our local client who fired...

	if (m_nLocalId == m_nShooterId)
	{
		sc.b3rdPerson = LTFALSE;
	}
	else
	{
        sc.b3rdPerson = LTTRUE;
	}

	// Adjust the shell position based on the hand-held breach offset...

	if (sc.b3rdPerson)
	{
		sc.vStartPos += (m_vDir * m_pWeapon->fHHBreachOffset);
	}
	else  // Get the shell eject pos...
	{
		sc.vStartPos = DieHard_GetShellEjectPos(sc.vStartPos);

		// Add on the player's velocity...

		HOBJECT hObj = *(HOBJECT*)DieHard_GetMoveMgr();
		if (hObj)
		{
            g_pLTClient->Physics()->GetVelocity(hObj, &sc.vStartVel);
		}
	}

	psfxMgr->CreateSFX(SFX_SHELLCASING_ID, &sc, 0, 0);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::CalcFirePos
//
//	PURPOSE:	Calculate the fire position based on the FireFrom object
//
// DIEHARD: no first person test, and a flag in m_dwDieHardf8 keeps the fire position
// ----------------------------------------------------------------------- //

LTVector CWeaponFX::CalcFirePos(LTVector vFirePos)
{
	if (m_hFiredFrom && m_nLocalId != m_nShooterId && !(m_dwDieHardf8 & 1))
	{
	    LTVector vPos;
	    LTRotation rRot;
		if (!GetAttachmentSocketTransform(m_hFiredFrom, "Flash", vPos, rRot))
		{
			vPos = vFirePos;
		}

		return vPos;
	}

	return vFirePos;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeaponFX::PlayBulletFlyBySound()
//
//	PURPOSE:	Play bullet fly by sound (if appropriate)
//
// DIEHARD: never for the local shooter, and no fire or impact radius tests. One of
// five fly by sounds, on a draw of 0 to 4 from 0 to 20, plays through the shell's glue.
// ----------------------------------------------------------------------- //

HLTSOUND DieHard_PlaySoundFromPos(LTVector* pPos, char* pName, float fRadius, int nPriority,
								uint32 dwFlags, int nVolume, float fPitch);

// DIEHARD: the fly by sounds, Flyby1 to Flyby5, in retail's order
char* g_aDieHardFlyBySounds[] =
{
	"Weapons\\Sound\\Flyby1.wav",
	"Weapons\\Sound\\Flyby2.wav",
	"Weapons\\Sound\\Flyby3.wav",
	"Weapons\\Sound\\Flyby4.wav",
	"Weapons\\Sound\\Flyby5.wav",
};

void CWeaponFX::PlayBulletFlyBySound()
{
	if (!m_pWeapon || !m_pAmmo) return;

	if (m_nShooterId == m_nLocalId) return;

	if (m_pAmmo->eType != VECTOR) return;

	// Camera pos

	HOBJECT hCamera = DieHard_GetCamera();
    LTVector vBulletDir;
    LTVector vPos;
    g_pLTClient->GetObjectPos(hCamera, &vPos);

	// See if the camera is close enough to the bullet path to hear the
	// bullet...

	LTFLOAT fRadius = g_cvarFlyByRadius.GetFloat();

	LTVector vDir = m_vDir;

	const LTVector vRelativePos = vPos - m_vFirePos;
    const LTFLOAT fRayDist = vDir.Dot(vRelativePos);
	vBulletDir = (vDir*fRayDist - vRelativePos);

    const LTFLOAT fDistSqr = VEC_MAGSQR(vBulletDir);

	if (fDistSqr < fRadius*fRadius)
	{
		VEC_ADD(vPos, vBulletDir, vPos);

		int nSound = GetRandom(0, 20);
		if (nSound < 5)
		{
			DieHard_PlaySoundFromPos(&vPos, g_aDieHardFlyBySounds[nSound],
				g_cvarFlyBySoundRadius.GetFloat(), SOUNDPRIORITY_MISC_LOW, 0, 100, 1.0f);
		}
	}
}

