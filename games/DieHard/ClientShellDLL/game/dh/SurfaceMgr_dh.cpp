// The client's surface manager and its record: Die Hard's copy of NOLF's SurfaceMgr.cpp, on the client's own bute manager and list, with changes marked DIEHARD

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "mfcs_string.h"
#include "DHButeMgr.h"
#include "DHTList.h"

#define SRFMGR_SURFACE_TAG		"Surface"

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

#include "FXStructs_dh.h"	// the FX bute manager's records

#include "FXButeMgr_dh.h"

extern CFXButeMgr* g_pFXButeMgr;

#define SRFMGR_SURFACE_NAME						"Name"
#define SRFMGR_SURFACE_ID						"Id"
#define SRFMGR_SURFACE_SHOWSMARK				"ShowsMark"
#define SRFMGR_SURFACE_CANSEETHROUGH			"CanSeeThrough"
#define SRFMGR_SURFACE_CANSHOOTTHROUGH			"CanShootThrough"
#define SRFMGR_SURFACE_SHOWBREATH				"ShowBreath"
#define SRFMGR_SURFACE_MAXSHOOTTHROUGHPERTURB	"MaxShootThroughPerturb"
#define SRFMGR_SURFACE_MAXSHOOTTHROUGHTHICKNESS	"MaxShootThroughThickness"
#define SRFMGR_SURFACE_BULLETHOLESPR			"BulletHoleSpr"
#define SRFMGR_SURFACE_BULLETHOLEMINSCALE		"BulletHoleMinScale"
#define SRFMGR_SURFACE_BULLETHOLEMAXSCALE		"BulletHoleMaxScale"
#define SRFMGR_SURFACE_BULLETRANGEDAMPEN		"BulletRangeDampen"
#define SRFMGR_SURFACE_BULLETDAMAGEDAMPEN		"BulletDamageDampen"
#define SRFMGR_SURFACE_BULLETIMPACTSND			"BulletImpactSnd"
#define SRFMGR_SURFACE_PROJIMPACTSND			"ProjectileImpactSnd"
#define SRFMGR_SURFACE_MELEEIMPACTSND			"MeleeImpactSnd"
#define SRFMGR_SURFACE_AXEIMPACTSND				"AxeImpactSnd"	// DIEHARD: new
#define SRFMGR_SURFACE_MELEEIMPACTSPR			"MeleeImpactSpr"	// DIEHARD: new
#define SRFMGR_SURFACE_MELEEMINSCALE			"MeleeMinScale"	// DIEHARD: new
#define SRFMGR_SURFACE_MELEEMAXSCALE			"MeleeMaxScale"	// DIEHARD: new
#define SRFMGR_SURFACE_RTFOOTSNDTER				"RtFootSndTer"	// DIEHARD: new
#define SRFMGR_SURFACE_LTFOOTSNDTER				"LtFootSndTer"	// DIEHARD: new
#define SRFMGR_SURFACE_SHELLSNDRADIUS			"ShellSndRadius"
#define SRFMGR_SURFACE_SHELLIMPACTSND			"ShellImpactSnd"
#define SRFMGR_SURFACE_GRENADESNDRADIUS			"GrenadeSndRadius"
#define SRFMGR_SURFACE_GRENADEIMPACTSND			"GrenadeImpactSnd"
#define SRFMGR_SURFACE_RTFOOTPRINTSPR			"RtFootPrintSpr"
#define SRFMGR_SURFACE_LTFOOTPRINTSPR			"LtFootPrintSpr"
#define SRFMGR_SURFACE_FOOTPRINTSCALE			"FootPrintScale"
#define SRFMGR_SURFACE_FOOTPRINTLIFETIME		"FootPrintLifetime"
#define SRFMGR_SURFACE_MOTOVELMULTIPLIER		"MotorcycleVelMult"
#define SRFMGR_SURFACE_SNOWVELMULTIPLIER		"SnowmobileVelMult"
#define SRFMGR_SURFACE_RTFOOTSND				"RtFootSnd"
#define SRFMGR_SURFACE_LTFOOTSND				"LtFootSnd"
#define SRFMGR_SURFACE_MOTORCYCLESND			"MotorcycleSnd"
#define SRFMGR_SURFACE_SNOWMOBILESND			"SnowmobileSnd"
#define SRFMGR_SURFACE_BODYFALLSND				"BodyFallSnd"
#define SRFMGR_SURFACE_BODYFALLSNDRADIUS		"BodyFallSndRadius"
#define SRFMGR_SURFACE_BODYLEDGEFALLSND			"BodyLedgeFallSnd"
#define SRFMGR_SURFACE_BODYLEDGEFALLSNDRADIUS	"BodyLedgeFallSndRadius"
#define SRFMGR_SURFACE_ACTIVATIONSND			"ActivationSnd"
#define SRFMGR_SURFACE_ACTIVATIONSNDRADIUS		"ActivationSndRadius"
#define SRFMGR_SURFACE_DEATHNOISEMOD			"DeathNoiseMod"
#define SRFMGR_SURFACE_MOVENOISEMOD				"MoveNoiseMod"
#define SRFMGR_SURFACE_IMPACTNOISEMOD			"ImpactNoiseMod"
#define SRFMGR_SURFACE_HARDNESS					"Hardness"
#define SRFMGR_SURFACE_MAGNETIC					"Magnetic"
#define SRFMGR_SURFACE_IMPACTSCALENAME			"ImpactScaleName"
#define SRFMGR_SURFACE_IMPACTPSHOWERNAME		"ImpactPShowerName"
#define SRFMGR_SURFACE_IMPACTPOLYDEBRISNAME		"ImpactPolyDebrisName"
#define SRFMGR_SURFACE_UWIMPACTPSHOWERNAME		"UWImpactPShowerName"
#define SRFMGR_SURFACE_EXITSCALENAME			"ExitScaleName"
#define SRFMGR_SURFACE_EXITPSHOWERNAME			"ExitPShowerName"
#define SRFMGR_SURFACE_EXITPOLYDEBRISNAME		"ExitPolyDebrisName"
#define SRFMGR_SURFACE_UWEXITPSHOWERNAME		"UWExitPShowerName"


#include "SurfaceMgr_dh.h"

CSurfaceMgr*    g_pSurfaceMgr = LTNULL;

static char s_aTagName[30];

static char s_aAttName[100];

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSurfaceMgr::CSurfaceMgr
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CSurfaceMgr::CSurfaceMgr()
{
    m_SurfaceList.Init(LTTRUE);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSurfaceMgr::~CSurfaceMgr
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CSurfaceMgr::~CSurfaceMgr()
{
	Term();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSurfaceMgr::Init()
//
//	PURPOSE:	Init mgr
//
// ----------------------------------------------------------------------- //

// DIEHARD: the file only, and g_pSurfaceMgr is set before the parse
LTBOOL CSurfaceMgr::Init(const char* szAttributeFile)
{
    if (g_pSurfaceMgr || !szAttributeFile) return LTFALSE;

	g_pSurfaceMgr = this;

    if (!Parse(szAttributeFile)) return LTFALSE;


	// Read in the properties for each surface...

	int nNum = 0;
	sprintf(s_aTagName, "%s%d", SRFMGR_SURFACE_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		SURFACE* pSurf = new SURFACE;

		if (pSurf && pSurf->Init(m_buteMgr, s_aTagName))
		{
			m_SurfaceList.AddTail(pSurf);
		}
		else
		{
			delete pSurf;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", SRFMGR_SURFACE_TAG, nNum);
	}


    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSurfaceMgr::GetSurface
//
//	PURPOSE:	Get the specified surface
//
// ----------------------------------------------------------------------- //

SURFACE* CSurfaceMgr::GetSurface(int eType)
{
	// DIEHARD: the id masked to a byte once, before the walk
	int nType = eType & 0xff;

    SURFACE** pCur  = LTNULL;

	pCur = m_SurfaceList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->eType == nType)
		{
			return *pCur;
		}

		pCur = m_SurfaceList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSurfaceMgr::Term()
//
//	PURPOSE:	Clean up.
//
// ----------------------------------------------------------------------- //

void CSurfaceMgr::Term()
{
    g_pSurfaceMgr = LTNULL;

	m_SurfaceList.Clear();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	SURFACE::SURFACE
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

SURFACE::SURFACE()
{
	// DIEHARD: pointers cleared where NOLF clears arrays' first characters
	eType						= 0;	// ST_UNKNOWN
    bShowsMark                  = LTFALSE;
    bCanSeeThrough              = LTFALSE;
    bCanSeeThrough              = LTFALSE;
	nMaxShootThroughPerturb		= 0;
	nMaxShootThroughThickness	= 0;
	szBulletHoleSpr				= LTNULL;
	fBulletHoleMinScale			= 1.0f;
	fBulletHoleMaxScale			= 1.0f;
	fShellSndRadius				= 0.0f;

	szMeleeImpactSpr			= LTNULL;
	fMeleeMinScale				= 1.0f;
	fMeleeMaxScale				= 1.0f;

	vFootPrintScale.Init(1, 1, 1);

    int i;
    for (i=0; i < SRF_MAX_IMPACT_SNDS; i++)
	{
		szBulletImpactSnds[i]	= LTNULL;
	}

	for (i=0; i < SRF_MAX_IMPACT_SNDS; i++)
	{
		szProjectileImpactSnds[i]	= LTNULL;
	}

	for (i=0; i < SRF_MAX_IMPACT_SNDS; i++)
	{
		szMeleeImpactSnds[i]	= LTNULL;
	}

	for (i=0; i < SRF_MAX_IMPACT_SNDS; i++)
	{
		szAxeImpactSnds[i]	= LTNULL;
	}

	for (i=0; i < SRF_MAX_SHELL_SNDS; i++)
	{
		szShellImpactSnds[i]	= LTNULL;
	}

	szRtFootPrintSpr	= LTNULL;
	szLtFootPrintSpr	= LTNULL;

	for (i=0; i < SRF_MAX_FOOTSTEP_SNDS; i++)
	{
		szRtFootStepSnds[i]		= LTNULL;
		szLtFootStepSnds[i]		= LTNULL;
		szRtFootStepTerSnds[i]	= LTNULL;
		szLtFootStepTerSnds[i]	= LTNULL;
	}

	for (i=0; i < SRF_MAX_MOTORCYCLE_SNDS; i++)
	{
		szMotorcycleSnds[i]	= LTNULL;
	}

	for (i=0; i < SRF_MAX_SNOWMOBILE_SNDS; i++)
	{
		szSnowmobileSnds[i]	= LTNULL;
	}

	szName					= LTNULL;
	szBodyFallSnd			= LTNULL;
	fBodyFallSndRadius		= 800.0f;
	szBodyLedgeFallSnd		= LTNULL;
	fBodyLedgeFallSndRadius	= 1200.0f;
	fDeathNoiseModifier		= 1.0f;
	fMovementNoiseModifier	= 1.0f;
	fImpactNoiseModifier	= 1.0f;
	fFootPrintLifetime		= 1.0f;
	fMotoVelMult			= 1.0f;
	fSnowVelMult			= 1.0f;

	szActivationSnd			= LTNULL;
	fActivationSndRadius	= 0;

	szGrenadeImpactSnd		= LTNULL;
	fGrenadeSndRadius		= 0;

	fHardness				= 0.0f;
    bMagnetic               = LTFALSE;

	nNumImpactScaleFX			= 0;
	aImpactScaleFXIds[0]		= -1;

	nNumImpactPShowerFX			= 0;
	aImpactPShowerFXIds[0]		= -1;

	nNumImpactPolyDebrisFX		= 0;
	aImpactPolyDebrisFXIds[0]	= -1;

	nNumUWImpactPShowerFX		= 0;
	aUWImpactPShowerFXIds[0]	= -1;


	nNumExitScaleFX			= 0;
	aExitScaleFXIds[0]		= -1;

	nNumExitPShowerFX		= 0;
	aExitPShowerFXIds[0]	= -1;

	nNumExitPolyDebrisFX	= 0;
	aExitPolyDebrisFXIds[0]	= -1;

	nNumUWExitPShowerFX		= 0;
	aUWExitPShowerFXIds[0]	= -1;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	SURFACE::Init
//
//	PURPOSE:	Build the surface struct
//
// ----------------------------------------------------------------------- //

// DIEHARD: the strings are stored as GetString answers them.
// The melee sprite and scales, the "Ter" footstep sounds and the axe impact sounds are new, and the CString is only for the effect names.
LTBOOL SURFACE::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	eType					= buteMgr.GetInt(aTagName, SRFMGR_SURFACE_ID);
    bShowsMark              = (LTBOOL) buteMgr.GetInt(aTagName, SRFMGR_SURFACE_SHOWSMARK);
    bCanSeeThrough          = (LTBOOL) buteMgr.GetInt(aTagName, SRFMGR_SURFACE_CANSEETHROUGH);
    bCanShootThrough        = (LTBOOL) buteMgr.GetInt(aTagName, SRFMGR_SURFACE_CANSHOOTTHROUGH);
    bShowBreath             = (LTBOOL) buteMgr.GetInt(aTagName, SRFMGR_SURFACE_SHOWBREATH);
	nMaxShootThroughPerturb	= buteMgr.GetInt(aTagName, SRFMGR_SURFACE_MAXSHOOTTHROUGHPERTURB);
	nMaxShootThroughThickness= buteMgr.GetInt(aTagName, SRFMGR_SURFACE_MAXSHOOTTHROUGHTHICKNESS);
    fDeathNoiseModifier     = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_DEATHNOISEMOD);
    fMovementNoiseModifier  = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_MOVENOISEMOD);
    fImpactNoiseModifier    = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_IMPACTNOISEMOD);
    fBodyFallSndRadius      = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_BODYFALLSNDRADIUS);
    fBodyLedgeFallSndRadius = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_BODYLEDGEFALLSNDRADIUS);
    fBulletHoleMinScale     = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_BULLETHOLEMINSCALE);
    fBulletHoleMaxScale     = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_BULLETHOLEMAXSCALE);
    fMeleeMinScale          = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_MELEEMINSCALE);
    fMeleeMaxScale          = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_MELEEMAXSCALE);
    fBulletRangeDampen      = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_BULLETRANGEDAMPEN);
    fBulletDamageDampen     = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_BULLETDAMAGEDAMPEN);
    fActivationSndRadius    = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_ACTIVATIONSNDRADIUS);
    fShellSndRadius         = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_SHELLSNDRADIUS);
    fGrenadeSndRadius       = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_GRENADESNDRADIUS);
    fHardness               = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_HARDNESS);
    fFootPrintLifetime      = buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_FOOTPRINTLIFETIME);
    fMotoVelMult			= buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_MOTOVELMULTIPLIER);
    fSnowVelMult			= buteMgr.GetFloat(aTagName, SRFMGR_SURFACE_SNOWVELMULTIPLIER);
    bMagnetic               = (LTBOOL) buteMgr.GetInt(aTagName, SRFMGR_SURFACE_MAGNETIC);

	vFootPrintScale			= buteMgr.GetVector(aTagName, SRFMGR_SURFACE_FOOTPRINTSCALE);

	szName					= (char*)buteMgr.GetString(aTagName, SRFMGR_SURFACE_NAME);
	szBulletHoleSpr			= (char*)buteMgr.GetString(aTagName, SRFMGR_SURFACE_BULLETHOLESPR);
	szMeleeImpactSpr		= (char*)buteMgr.GetString(aTagName, SRFMGR_SURFACE_MELEEIMPACTSPR);
	szRtFootPrintSpr		= (char*)buteMgr.GetString(aTagName, SRFMGR_SURFACE_RTFOOTPRINTSPR);
	szLtFootPrintSpr		= (char*)buteMgr.GetString(aTagName, SRFMGR_SURFACE_LTFOOTPRINTSPR);

    int i;
    for (i=1; i <= SRF_MAX_FOOTSTEP_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_RTFOOTSND, i);
		szRtFootStepSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	for (i=1; i <= SRF_MAX_FOOTSTEP_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_LTFOOTSND, i);
		szLtFootStepSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	for (i=1; i <= SRF_MAX_FOOTSTEP_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_RTFOOTSNDTER, i);
		szRtFootStepTerSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	for (i=1; i <= SRF_MAX_FOOTSTEP_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_LTFOOTSNDTER, i);
		szLtFootStepTerSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	for (i=1; i <= SRF_MAX_MOTORCYCLE_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_MOTORCYCLESND, i);
		szMotorcycleSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	for (i=1; i <= SRF_MAX_SNOWMOBILE_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_SNOWMOBILESND, i);
		szSnowmobileSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	szBodyFallSnd			= (char*)buteMgr.GetString(aTagName, SRFMGR_SURFACE_BODYFALLSND);
	szBodyLedgeFallSnd		= (char*)buteMgr.GetString(aTagName, SRFMGR_SURFACE_BODYLEDGEFALLSND);
	szActivationSnd			= (char*)buteMgr.GetString(aTagName, SRFMGR_SURFACE_ACTIVATIONSND);
	szGrenadeImpactSnd		= (char*)buteMgr.GetString(aTagName, SRFMGR_SURFACE_GRENADEIMPACTSND);

	for (i=1; i <= SRF_MAX_IMPACT_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_BULLETIMPACTSND, i);
		szBulletImpactSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	for (i=1; i <= SRF_MAX_IMPACT_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_PROJIMPACTSND, i);
		szProjectileImpactSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	for (i=1; i <= SRF_MAX_IMPACT_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_MELEEIMPACTSND, i);
		szMeleeImpactSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	for (i=1; i <= SRF_MAX_SHELL_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_SHELLIMPACTSND, i);
		szShellImpactSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	for (i=1; i <= SRF_MAX_IMPACT_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_AXEIMPACTSND, i);
		szAxeImpactSnds[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
	}

	CString str;

	// Impact specific scale fx...

	// Build our impact scale fx id list...

	nNumImpactScaleFX = 0;
	sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_IMPACTSCALENAME, nNumImpactScaleFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumImpactScaleFX < SRF_MAX_IMPACT_SCALEFX)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CScaleFX* pScaleFX = g_pFXButeMgr->GetScaleFX((char*)(LPCSTR)str);
			if (pScaleFX)
			{
				aImpactScaleFXIds[nNumImpactScaleFX] = pScaleFX->nId;
			}
		}

		nNumImpactScaleFX++;
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_IMPACTSCALENAME, nNumImpactScaleFX);
	}

	// Build our impact particle shower fx id list...

	nNumImpactPShowerFX = 0;
	sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_IMPACTPSHOWERNAME, nNumImpactPShowerFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumImpactPShowerFX < SRF_MAX_IMPACT_PSHOWERFX)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CPShowerFX* pPShowerFX = g_pFXButeMgr->GetPShowerFX((char*)(LPCSTR)str);
			if (pPShowerFX)
			{
				aImpactPShowerFXIds[nNumImpactPShowerFX] = pPShowerFX->nId;
			}
		}

		nNumImpactPShowerFX++;
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_IMPACTPSHOWERNAME, nNumImpactPShowerFX);
	}

	// Build our impact poly debris fx id list...

	nNumImpactPolyDebrisFX = 0;
	sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_IMPACTPOLYDEBRISNAME, nNumImpactPolyDebrisFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumImpactPolyDebrisFX < SRF_MAX_IMPACT_PSHOWERFX)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CPolyDebrisFX* pPolyDebrisFX = g_pFXButeMgr->GetPolyDebrisFX((char*)(LPCSTR)str);
			if (pPolyDebrisFX)
			{
				aImpactPolyDebrisFXIds[nNumImpactPolyDebrisFX] = pPolyDebrisFX->nId;
			}
		}

		nNumImpactPolyDebrisFX++;
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_IMPACTPOLYDEBRISNAME, nNumImpactPolyDebrisFX);
	}

	// Build our under water impact particle shower fx id list...


	nNumUWImpactPShowerFX = 0;
	sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_UWIMPACTPSHOWERNAME, nNumUWImpactPShowerFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumUWImpactPShowerFX < SRF_MAX_IMPACT_PSHOWERFX)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CPShowerFX* pPShowerFX = g_pFXButeMgr->GetPShowerFX((char*)(LPCSTR)str);
			if (pPShowerFX)
			{
				aUWImpactPShowerFXIds[nNumUWImpactPShowerFX] = pPShowerFX->nId;
			}
		}

		nNumUWImpactPShowerFX++;
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_UWIMPACTPSHOWERNAME, nNumUWImpactPShowerFX);
	}



	// Exit specific scale fx...

	// Build our exit scale fx id list...

	nNumExitScaleFX = 0;
	sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_EXITSCALENAME, nNumExitScaleFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumExitScaleFX < SRF_MAX_IMPACT_SCALEFX)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CScaleFX* pScaleFX = g_pFXButeMgr->GetScaleFX((char*)(LPCSTR)str);
			if (pScaleFX)
			{
				aExitScaleFXIds[nNumExitScaleFX]  = pScaleFX->nId;
			}
		}

		nNumExitScaleFX++;
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_EXITSCALENAME, nNumExitScaleFX);
	}

	// Build our exit particle shower fx id list...

	nNumExitPShowerFX = 0;
	sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_EXITPSHOWERNAME, nNumExitPShowerFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumExitPShowerFX < SRF_MAX_IMPACT_PSHOWERFX)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CPShowerFX* pPShowerFX = g_pFXButeMgr->GetPShowerFX((char*)(LPCSTR)str);
			if (pPShowerFX)
			{
				aExitPShowerFXIds[nNumExitPShowerFX] = pPShowerFX->nId;
			}
		}

		nNumExitPShowerFX++;
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_EXITPSHOWERNAME, nNumExitPShowerFX);
	}

	// Build our exit poly debris fx id list...

	nNumExitPolyDebrisFX = 0;
	sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_EXITPOLYDEBRISNAME, nNumExitPolyDebrisFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumExitPolyDebrisFX < SRF_MAX_IMPACT_PSHOWERFX)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CPolyDebrisFX* pPolyDebrisFX = g_pFXButeMgr->GetPolyDebrisFX((char*)(LPCSTR)str);
			if (pPolyDebrisFX)
			{
				aExitPolyDebrisFXIds[nNumExitPolyDebrisFX] = pPolyDebrisFX->nId;
			}
		}

		nNumExitPolyDebrisFX++;
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_EXITPOLYDEBRISNAME, nNumExitPolyDebrisFX);
	}

	// Build our under water exit particle shower fx id list...

	nNumUWExitPShowerFX = 0;
	sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_UWIMPACTPSHOWERNAME, nNumUWExitPShowerFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumUWExitPShowerFX < SRF_MAX_IMPACT_PSHOWERFX)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CPShowerFX* pPShowerFX = g_pFXButeMgr->GetPShowerFX((char*)(LPCSTR)str);
			if (pPShowerFX)
			{
				aUWExitPShowerFXIds[nNumUWExitPShowerFX] = pPShowerFX->nId;
			}
		}

		nNumUWExitPShowerFX++;
		sprintf(s_aAttName, "%s%d", SRFMGR_SURFACE_UWIMPACTPSHOWERNAME, nNumUWExitPShowerFX);
	}

    return LTTRUE;
}
