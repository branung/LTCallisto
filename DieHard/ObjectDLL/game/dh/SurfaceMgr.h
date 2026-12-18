// Die Hard's copy of NOLF's SurfaceMgr.h, with changes marked DIEHARD:
// ----------------------------------------------------------------------- //
//
// MODULE  : SurfaceMgr.h
//
// PURPOSE : Definition of surface mgr
//
// CREATED : 7/06/99
//
// (c) 1999-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __SURFACE_MGR_H__
#define __SURFACE_MGR_H__

#include "GameButeMgr.h"
#include "TemplateList.h"
#include "FXButeMgr.h"
#include "SurfaceDefs.h"

class CSurfaceMgr;
extern CSurfaceMgr* g_pSurfaceMgr;

#define SRFMGR_DEFAULT_FILE		"Attributes\\Surface.txt"

#define SRF_MAX_FILE_PATH			64
#define SRF_MAX_NAME_LENGTH			32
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

// DIEHARD: text fields are the bute manager's pooled strings, where NOLF copies into arrays.
// The melee impact sprite and its scales, "Ter" footstep sounds and axe impact sounds are new.
struct SURFACE
{
	SURFACE();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);
	void	Cache(CSurfaceMgr* pSurfaceMgr);

	char*	szName;

	SurfaceType	eType;

    LTBOOL   bCanSeeThrough;

	// Shoot through info...

    LTBOOL   bCanShootThrough;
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
	char*	szMeleeImpactSpr;
	float	fMeleeMinScale;
	float	fMeleeMaxScale;
	char*	szBulletImpactSnds[SRF_MAX_IMPACT_SNDS];
	char*	szProjectileImpactSnds[SRF_MAX_IMPACT_SNDS];
	char*	szMeleeImpactSnds[SRF_MAX_IMPACT_SNDS];
	char*	szAxeImpactSnds[SRF_MAX_IMPACT_SNDS];

	// Shell info...

	float	fShellSndRadius;
	char*	szShellImpactSnds[SRF_MAX_SHELL_SNDS];

	// Movement info...

	char*	szRtFootPrintSpr;
	char*	szLtFootPrintSpr;
	char*	szRtFootStepSnds[SRF_MAX_FOOTSTEP_SNDS];
	char*	szLtFootStepSnds[SRF_MAX_FOOTSTEP_SNDS];
	char*	szRtFootStepTerSnds[SRF_MAX_FOOTSTEP_SNDS];
	char*	szLtFootStepTerSnds[SRF_MAX_FOOTSTEP_SNDS];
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

		void			CacheAll();
        void            Reload() { Term(); m_buteMgr.Term(); Init(); }

        LTBOOL           Init(const char* szAttributeFile=SRFMGR_DEFAULT_FILE);	// DIEHARD: the file name only
		void			Term();

		SURFACE*		GetSurface(SurfaceType eId);
		SURFACE*		GetSurface(char* pName);

		int				GetNumSurface() const { return m_SurfaceList.GetLength(); }

		// Helper functions...
        CScaleFX*        GetScaleFX(int nScaleFXId) const { return g_pFXButeMgr->GetScaleFX(nScaleFXId); }
        CPShowerFX*      GetPShowerFX(int nPShowerFXId) const { return g_pFXButeMgr->GetPShowerFX(nPShowerFXId); }
        CPolyDebrisFX*   GetPolyDebrisFX(int nPolyDebrisFXId) const { return g_pFXButeMgr->GetPolyDebrisFX(nPolyDebrisFXId); }

		SurfaceList*	GetSurfaceList()	{ return &m_SurfaceList; }

	private :

		SurfaceList		m_SurfaceList;
};

////////////////////////////////////////////////////////////////////////////
//
// CSurfaceMgrPlugin is used to help facilitate populating the DEdit object
// properties that use CSurfaceMgr
//
////////////////////////////////////////////////////////////////////////////
#ifndef _CLIENTBUILD

#include "iobjectplugin.h"

class CSurfaceMgrPlugin : public IObjectPlugin
{
	public:

        virtual LTRESULT PreHook_EditStringList(
			const char* szRezPath,
			const char* szPropName,
			char** aszStrings,
            uint32* pcStrings,
            const uint32 cMaxStrings,
            const uint32 cMaxStringLength);

        LTBOOL PopulateStringList(char** aszStrings, uint32* pcStrings,
            const uint32 cMaxStrings, const uint32 cMaxStringLength);

	protected :

		static CSurfaceMgr		sm_SurfaceMgr;
};

#endif // _CLIENTBUILD

#endif // __SURFACE_FUNCTIONS_H__
