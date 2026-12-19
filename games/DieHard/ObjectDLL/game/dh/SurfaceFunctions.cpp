// Die Hard's copy of NOLF's SurfaceFunctions.cpp on its bute managers, with changes marked DIEHARD:.
// Only the functions other units call remain.

// ----------------------------------------------------------------------- //
//
// MODULE  : SurfaceFunctions.cpp
//
// PURPOSE : Implementation of shared surface functions
//
// CREATED : 7/13/98
//
// (c) 1998-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhbute.h"	// DIEHARD: Die Hard's CButeMgr and CGameButeMgr (not stdafx.h)
#include "WeaponMgr_dh.h"
#include "SurfaceMgr.h"


// DIEHARD: CommonUtilities.h's and ServerUtilities.h's, which reach every NOLF manager header
float GetRandom(float min, float max);
LTBOOL IsKindOf(HOBJECT hObj, const char* szClass);
LTBOOL IsCharacter(HOBJECT hObj);

// DIEHARD: Die Hard's movable user flag is bit 17
#define DH_USRFLG_MOVEABLE		(1<<17)

LTBOOL ShowsMark(SurfaceType eSurfType);
LTBOOL GetImpactSprite(SurfaceType eSurfType, LTFLOAT & fScale, int nAmmoId,
					  char* pBuf, int nBufLen);
LTBOOL IsMoveable(HOBJECT hObj);
LTBOOL CanMarkObject(HOBJECT hObj);
SurfaceType GetSurfaceType(CollisionInfo & iInfo);
SurfaceType GetSurfaceType(IntersectInfo & iInfo);
SurfaceType GetSurfaceType(HPOLY hPoly);
SurfaceType GetSurfaceType(HOBJECT hObj);

// DIEHARD: the ammo id of the melee weapons' impact sprite
#define DH_MELEE_AMMO_ID		14

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ShowsMark()
//
//	PURPOSE:	Does the surface show marks
//
// ----------------------------------------------------------------------- //

LTBOOL ShowsMark(SurfaceType eSurfType)
{
	SURFACE* pSurf = g_pSurfaceMgr->GetSurface(eSurfType);
	if (pSurf)
	{
		return pSurf->bShowsMark;
	}

    return LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	GetImpactSprite()
//
//	PURPOSE:	Get the impact sprite with this surface
//
// ----------------------------------------------------------------------- //

// DIEHARD: the melee ammo takes the surface's melee sprite and scales
LTBOOL GetImpactSprite(SurfaceType eSurfType, LTFLOAT & fScale, int nAmmoId,
					  char* pBuf, int nBufLen)
{
	if (!g_pWeaponMgr || !ShowsMark(eSurfType) || !pBuf)
	{
        return LTFALSE;
	}

	AMMO* pAmmo = g_pWeaponMgr->GetAmmo(nAmmoId);
    if (!pAmmo || !pAmmo->pImpactFX) return LTFALSE;

	// Get the impact mark filename...

	strncpy(pBuf, pAmmo->pImpactFX->szMark, nBufLen);

    if (!pBuf[0]) return LTFALSE;

	if (stricmp(pBuf, "SURFACE") == 0)
	{
		// Use the surface to dtermine the bullet hole...

		SURFACE* pSurf = g_pSurfaceMgr->GetSurface(eSurfType);

		if (nAmmoId == DH_MELEE_AMMO_ID)
		{
			if (pSurf && pSurf->szMeleeImpactSpr)
			{
				strcpy(pBuf, pSurf->szMeleeImpactSpr);
				fScale = GetRandom(pSurf->fMeleeMinScale,
								   pSurf->fMeleeMaxScale);
			}
			else
			{
				return LTFALSE;
			}
		}
		else if (pSurf && pSurf->szBulletHoleSpr[0])
		{
			strcpy(pBuf, pSurf->szBulletHoleSpr);
			fScale = GetRandom(pSurf->fBulletHoleMinScale,
							   pSurf->fBulletHoleMaxScale);
		}
		else
		{
            return LTFALSE;
		}
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	IsMoveable()
//
//	PURPOSE:	Can this object move
//
// ----------------------------------------------------------------------- //

LTBOOL IsMoveable(HOBJECT hObj)
{
    if (!hObj) return LTFALSE;

    uint32 dwUserFlags = g_pLTServer->GetObjectUserFlags(hObj);

	return (dwUserFlags & DH_USRFLG_MOVEABLE);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CanMarkObject()
//
//	PURPOSE:	Can this object be marked
//
// ----------------------------------------------------------------------- //

// DIEHARD: props and characters are never marked, and world models always are
LTBOOL CanMarkObject(HOBJECT hObj)
{
    if (!hObj) return LTFALSE;

	if (IsKindOf(hObj, "CProp")) return LTFALSE;

	// Can mark world models...

    if (g_pLTServer->GetObjectType(hObj) == OT_WORLDMODEL)
	{
        return LTTRUE;
	}

	if (IsCharacter(hObj)) return LTFALSE;

	// Objects that don't move can be marked...

    if (!IsMoveable(hObj)) return LTTRUE;

    return LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	UserFlagToSurface()
//
//	PURPOSE:	Convert a user flag to a surface type
//
// ----------------------------------------------------------------------- //

// DIEHARD: the surface is the low byte
inline SurfaceType UserFlagToSurface(uint32 dwUserFlag)
{
	return (SurfaceType) (dwUserFlag & 0xff);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	GetSurfaceType()
//
//	PURPOSE:	Determine the type of surface associated with an object
//
// ----------------------------------------------------------------------- //

// DIEHARD: no main world, character or container cases
SurfaceType GetSurfaceType(HOBJECT hObj)
{
	if (!hObj) return ST_UNKNOWN;

    uint32 dwUserFlags = g_pLTServer->GetObjectUserFlags(hObj);

	return UserFlagToSurface(dwUserFlags);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	GetSurfaceType()
//
//	PURPOSE:	Determine the type of surface associated with a collision
//
// ----------------------------------------------------------------------- //

SurfaceType GetSurfaceType(CollisionInfo & iInfo)
{
	SurfaceType eType = ST_UNKNOWN;

	if (iInfo.m_hPoly != INVALID_HPOLY)
	{
		eType = GetSurfaceType(iInfo.m_hPoly);
	}

	// Try the object...

	if (eType == ST_UNKNOWN && iInfo.m_hObject)
	{
		eType = GetSurfaceType(iInfo.m_hObject);
	}

	return eType;
}

SurfaceType GetSurfaceType(IntersectInfo & iInfo)
{
	SurfaceType eType = ST_UNKNOWN;

	if (iInfo.m_hPoly != INVALID_HPOLY)
	{
		eType = GetSurfaceType(iInfo.m_hPoly);
	}

	// Try the object...

	if (eType == ST_UNKNOWN && iInfo.m_hObject)
	{
		eType = GetSurfaceType(iInfo.m_hObject);
	}

	return eType;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	GetSurfaceType()
//
//	PURPOSE:	Determine the type of surface associated with a poly
//
// ----------------------------------------------------------------------- //

// DIEHARD: a null poly is no surface either
SurfaceType GetSurfaceType(HPOLY hPoly)
{
	SurfaceType eType = ST_UNKNOWN;

	if (hPoly != INVALID_HPOLY)
	{
		// Get the flags associated with the poly...

        uint32 dwTextureFlags;

        g_pLTServer->GetPolyTextureFlags(hPoly, &dwTextureFlags);

		eType = (SurfaceType)dwTextureFlags;
	}

	return eType;
}
