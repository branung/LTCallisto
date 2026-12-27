// The client's copy of NOLF's surface functions, on the client's surface record, ammo and impact effect, with changes marked DIEHARD

#include <windows.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "SurfaceDefs.h"

extern ILTClient* g_pLTClient;

#define SRF_MAX_IMPACT_SNDS		2
#define SRF_MAX_FOOTSTEP_SNDS	2

#include "SurfaceMgr_dh.h"

#include "FXButeRecords_dh.h"	// IMPACTFX

#include "WeaponMgr_dh.h"

extern CSurfaceMgr* g_pSurfaceMgr;
extern CWeaponMgr* g_pWeaponMgr;
extern char s_FileBuffer[MAX_CS_FILENAME_LEN];

int GetRandom(int min, int max);
float GetRandom(float min, float max);

#define VECTOR					0
#define PROJECTILE				1
#define DT_MELEE				13
#define DH_DT_AXE				16		// DIEHARD: the axe's impact sounds
#define DH_MELEE_AMMO_ID		14		// DIEHARD: as the server's
#define DH_USRFLG_MOVEABLE		(1<<17)	// DIEHARD: as the server's

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ShowsMark
//
//	PURPOSE:	Does this type of surface show marks
//
// ----------------------------------------------------------------------- //

LTBOOL ShowsMark(SurfaceType eSurfType)	// other units call these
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
// DIEHARD: the melee ammo takes the surface's melee sprite and scales
// ----------------------------------------------------------------------- //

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

	if (_stricmp(pBuf, "SURFACE") == 0)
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
//	ROUTINE:	GetMovementSound()
//
//	PURPOSE:	Get movement sounds associated with this surface
//
// DIEHARD: no vehicle models. The third argument, whether the stepping
// character is the local player, picks the ordinary footsteps, and otherwise the "Ter" set.
// ----------------------------------------------------------------------- //

char* GetMovementSound(SurfaceType eSurfType, LTBOOL bLeftFoot,
					   LTBOOL bIsLocalClient)
{
	SURFACE* pSurf = g_pSurfaceMgr->GetSurface(eSurfType);
    if (!pSurf) return LTNULL;

	int nIndex = GetRandom(0, SRF_MAX_FOOTSTEP_SNDS-1);

	if (bIsLocalClient)
	{
		return (bLeftFoot ? pSurf->szLtFootStepSnds[nIndex] :
			pSurf->szRtFootStepSnds[nIndex]);
	}

	return (bLeftFoot ? pSurf->szLtFootStepTerSnds[nIndex] :
		pSurf->szRtFootStepTerSnds[nIndex]);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	GetImpactSound()
//
//	PURPOSE:	Get impact sounds associated with this surface
//
// DIEHARD: a vector ammo of damage type 16 takes the surface's fourth set
// ----------------------------------------------------------------------- //

char* GetImpactSound(SurfaceType eSurfType, int nAmmoId)
{
	AMMO* pAmmo = g_pWeaponMgr->GetAmmo(nAmmoId);
    if (!pAmmo) return LTNULL;

    if (!(pAmmo->pImpactFX->szSound[0])) return LTNULL;
	SAFE_STRCPY(s_FileBuffer, pAmmo->pImpactFX->szSound);

	if (_stricmp(s_FileBuffer, "SURFACE") == 0)
	{
		SURFACE* pSurf = g_pSurfaceMgr->GetSurface(eSurfType);
        if (!pSurf) return LTNULL;

		if (pAmmo->eType == VECTOR)
		{
			if (pAmmo->eInstDamageType == DT_MELEE)
			{
				return pSurf->szMeleeImpactSnds[GetRandom(0, SRF_MAX_IMPACT_SNDS-1)];
			}
			else if (pAmmo->eInstDamageType == DH_DT_AXE)
			{
				return pSurf->szAxeImpactSnds[GetRandom(0, SRF_MAX_IMPACT_SNDS-1)];
			}
			else
			{
				return pSurf->szBulletImpactSnds[GetRandom(0, SRF_MAX_IMPACT_SNDS-1)];
			}
		}
		else if (pAmmo->eType == PROJECTILE)
		{
			return pSurf->szProjectileImpactSnds[GetRandom(0, SRF_MAX_IMPACT_SNDS-1)];
		}
	}

	return s_FileBuffer;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	IsMoveable()
//
//	PURPOSE:	Determine if the passed in object is moveable
//
// DIEHARD: inline here
// ----------------------------------------------------------------------- //

inline LTBOOL IsMoveable(HOBJECT hObj)
{
    if (!hObj) return LTFALSE;

    uint32 dwUserFlags;

    g_pLTClient->GetObjectUserFlags(hObj, &dwUserFlags);

	return (dwUserFlags & DH_USRFLG_MOVEABLE);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CanMarkObject()
//
//	PURPOSE:	Determine if the passed in object can be marked
//
// ----------------------------------------------------------------------- //

LTBOOL CanMarkObject(HOBJECT hObj)
{
    if (!hObj) return LTFALSE;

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
// DIEHARD: the surface is the low byte
// ----------------------------------------------------------------------- //

inline SurfaceType UserFlagToSurface(uint32 dwUserFlag)
{
	return (SurfaceType) (dwUserFlag & 0xff);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	GetSurfaceType()
//
//	PURPOSE:	Determine the type of surface associated with a poly
//
// ----------------------------------------------------------------------- //

SurfaceType GetSurfaceType(HPOLY hPoly)
{
	SurfaceType eType = ST_UNKNOWN;

	if (hPoly != INVALID_HPOLY)
	{
		// Get the flags associated with the poly...

        uint32 dwTextureFlags;

        g_pLTClient->GetPolyTextureFlags(hPoly, &dwTextureFlags);

		eType = (SurfaceType)dwTextureFlags;
	}

	return eType;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	GetSurfaceType()
//
//	PURPOSE:	Determine the type of surface associated with an object
//
// DIEHARD: no main world, character or container cases
// ----------------------------------------------------------------------- //

SurfaceType GetSurfaceType(HOBJECT hObj)
{
	if (!hObj) return ST_UNKNOWN;

    uint32 dwUserFlags;

    g_pLTClient->GetObjectUserFlags(hObj, &dwUserFlags);

	return UserFlagToSurface(dwUserFlags);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	GetSurfaceType()
//
//	PURPOSE:	Determine the type of surface associated with the info
//				returned from an intersection...
//
// ----------------------------------------------------------------------- //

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



char	s_FileBuffer[MAX_CS_FILENAME_LEN];
