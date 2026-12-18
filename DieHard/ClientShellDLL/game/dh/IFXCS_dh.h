// The impact effect's create struct, NOLF's FXButeMgr.h text, in one definition for WeaponFX_dh.cpp,
// which builds it, and FXButeMgrClient_dh.cpp, which reads it
#ifndef __IFXCS_DH_H__
#define __IFXCS_DH_H__
#include "ltbasedefs.h"
#include "SurfaceDefs.h"
#include "ContainerCodes.h"

struct IFXCS
{
	IFXCS()
	{
		vPos.Init();
		vDir.Init();
		vSurfNormal.Init();
		rSurfRot.Init();
		eSurfType		= ST_UNKNOWN;
		eCode			= CC_NO_CONTAINER;
        bPlaySound      = LTFALSE;
		fBlastRadius	= 0.0f;
		fTintRange		= 0.0f;
	}

    LTVector         vPos;           // Position of FX
    LTVector         vDir;           // Direction for scale fx
    LTVector         vSurfNormal;    // Normal of surface of impact
    LTRotation       rSurfRot;       // Rotation aligned with surface normal
	SurfaceType		 eSurfType;		// Type of surface impacting on
	ContainerCode	 eCode;			// Container code fx is currently in
    LTBOOL           bPlaySound;     // Should the sound be played
    LTFLOAT          fBlastRadius;   // Radius for blast mark
    LTFLOAT          fTintRange;     // Max range for screen tints
};
#endif
