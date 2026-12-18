// The client's surface manager and its record, the class SurfaceMgr_dh.cpp implements

#ifndef __SURFACEMGR_DH_H__
#define __SURFACEMGR_DH_H__

#include "ltbasedefs.h"
#include "DHButeMgr.h"
#include "DHTList.h"
#define SRF_MAX_FOOTSTEP_SNDS		2
#define SRF_MAX_MOTORCYCLE_SNDS		2
#define SRF_MAX_SNOWMOBILE_SNDS		2
#define SRF_MAX_IMPACT_SNDS			2
#define SRF_MAX_SHELL_SNDS			1
#define SRF_MAX_IMPACT_SCALEFX		5
#define SRF_MAX_IMPACT_PSHOWERFX	5
#define SRF_MAX_IMPACT_POLYDEBRISFX	5
#define SRF_MAX_EXIT_SCALEFX		5
#define SRF_MAX_EXIT_PSHOWERFX		5
#define SRF_MAX_EXIT_POLYDEBRISFX	5
class CSurfaceMgr;
extern CSurfaceMgr* g_pSurfaceMgr;

struct SURFACE
{
	SURFACE();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	char*	szName;						// "Name"

	int		eType;					// "Id"

    LTBOOL   bCanSeeThrough;			// "CanSeeThrough"

	// Shoot through info...

    LTBOOL   bCanShootThrough;			// "CanShootThrough"
	int		nMaxShootThroughPerturb;
	int		nMaxShootThroughThickness;

	// Show cold breath when standing on this surface...

    LTBOOL   bShowBreath;

	// Bullet info...

    LTBOOL  bShowsMark;
	char*	szBulletHoleSpr;
	float	fBulletHoleMinScale;
	float	fBulletHoleMaxScale;
	float	fBulletRangeDampen;
	float	fBulletDamageDampen;
	char*	szMeleeImpactSpr;			// "MeleeImpactSpr"
	float	fMeleeMinScale;				// "MeleeMinScale"
	float	fMeleeMaxScale;				// "MeleeMaxScale"
	char*	szBulletImpactSnds[SRF_MAX_IMPACT_SNDS];
	char*	szProjectileImpactSnds[SRF_MAX_IMPACT_SNDS];
	char*	szMeleeImpactSnds[SRF_MAX_IMPACT_SNDS];
	char*	szAxeImpactSnds[SRF_MAX_IMPACT_SNDS];			// "AxeImpactSnd%d"

	// Shell info...

	float	fShellSndRadius;
	char*	szShellImpactSnds[SRF_MAX_SHELL_SNDS];

	// Movement info...

	char*	szRtFootPrintSpr;
	char*	szLtFootPrintSpr;
	char*	szRtFootStepSnds[SRF_MAX_FOOTSTEP_SNDS];
	char*	szLtFootStepSnds[SRF_MAX_FOOTSTEP_SNDS];
	char*	szRtFootStepTerSnds[SRF_MAX_FOOTSTEP_SNDS];	// "RtFootSndTer%d"
	char*	szLtFootStepTerSnds[SRF_MAX_FOOTSTEP_SNDS];	// "LtFootSndTer%d"
	char*	szMotorcycleSnds[SRF_MAX_MOTORCYCLE_SNDS];
	char*	szSnowmobileSnds[SRF_MAX_SNOWMOBILE_SNDS];

	LTFLOAT	fMotoVelMult;
	LTFLOAT	fSnowVelMult;

    LTFLOAT  fFootPrintLifetime;
    LTVector vFootPrintScale;

	// Death noise info...

	char*	szBodyFallSnd;
	float	fBodyFallSndRadius;
	char*	szBodyLedgeFallSnd;
	float	fBodyLedgeFallSndRadius;
	float	fDeathNoiseModifier;
	float	fMovementNoiseModifier;
	float	fImpactNoiseModifier;

	// Object Impact info...

	float	fHardness;
    LTBOOL   bMagnetic;

	// Activation info...

	char*	szActivationSnd;
	float	fActivationSndRadius;

	// Grenade impact info...

	char*	szGrenadeImpactSnd;
	float	fGrenadeSndRadius;

	// Normal impact members...

	// Impact scale fx
	int		nNumImpactScaleFX;
	int		aImpactScaleFXIds[SRF_MAX_IMPACT_SCALEFX];

	// Impact particle shower fx
	int		nNumImpactPShowerFX;
	int		aImpactPShowerFXIds[SRF_MAX_IMPACT_PSHOWERFX];

	// Impact poly debris fx
	int		nNumImpactPolyDebrisFX;
	int		aImpactPolyDebrisFXIds[SRF_MAX_IMPACT_POLYDEBRISFX];


	// Under water impact members...

	// Under water Impact particle shower fx
	int		nNumUWImpactPShowerFX;
	int		aUWImpactPShowerFXIds[SRF_MAX_IMPACT_PSHOWERFX];


	// Normal exit members...

	// Exit scale fx
	int		nNumExitScaleFX;
	int		aExitScaleFXIds[SRF_MAX_EXIT_SCALEFX];

	// Exit particle shower fx
	int		nNumExitPShowerFX;
	int		aExitPShowerFXIds[SRF_MAX_EXIT_PSHOWERFX];

	// Exit poly debris fx
	int		nNumExitPolyDebrisFX;
	int		aExitPolyDebrisFXIds[SRF_MAX_EXIT_POLYDEBRISFX];


	// Under water exit members...

	// Under water Exit particle shower fx
	int		nNumUWExitPShowerFX;
	int		aUWExitPShowerFXIds[SRF_MAX_EXIT_PSHOWERFX];
};

typedef CTList<SURFACE*> SurfaceList;

class CSurfaceMgr : public CGameButeMgr
{
	public :

		CSurfaceMgr();
		~CSurfaceMgr();

		LTBOOL		Init(const char* szAttributeFile);	// DIEHARD: the file only
		void		Term();

		SURFACE*	GetSurface(int eType);	// DIEHARD: compared as a byte
		// the list's length, which DHCtrls_dh.cpp's view reads as a field
		int			GetNumSurfaces() const { return m_SurfaceList.GetLength(); }

	protected :

		SurfaceList		m_SurfaceList;
};

#endif // __SURFACEMGR_DH_H__
