// The FX bute manager's records, which the FX units read through Die Hard's CFXButeMgr
#ifndef __FXBUTERECORDS_DH_H__
#define __FXBUTERECORDS_DH_H__

#include "ltbasedefs.h"
#include "DHButeMgr.h"
#include "DHTList.h"
#include "FXButeDefs_dh.h"
class CFXButeMgr;
struct CScaleFX;

struct PROJECTILECLASSDATA
{
	PROJECTILECLASSDATA()
	{
		szName[0] = '\0';
	}

	// DIEHARD: inline, as on the server
    virtual LTBOOL   Init(CButeMgr & buteMgr, char* aTagName)
	{
	    if (!aTagName) return LTFALSE;

		strncpy(szName, aTagName, FXBMGR_MAX_NAME_LENGTH);

	    return LTTRUE;
	}
	virtual void	Cache(CFXButeMgr* pFXButeMgr) {}

	char	szName[FXBMGR_MAX_NAME_LENGTH];
};

typedef CTList<PROJECTILECLASSDATA*> ProjClassDataList;

struct PROXCLASSDATA : public PROJECTILECLASSDATA
{
	PROXCLASSDATA();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);
	void	Cache(CFXButeMgr* pFXButeMgr);

	char	szArmSound[FXBMGR_MAX_FILE_PATH];
 	char	szActivateSound[FXBMGR_MAX_FILE_PATH];

	int		nActivateRadius;
	int		nArmSndRadius;
	int		nActivateSndRadius;

    LTFLOAT  fArmDelay;
    LTFLOAT  fActivateDelay;
};

// NOLF's layout without nSmokeTrailType, as on the server
struct PROJECTILEFX
{
	PROJECTILEFX();
    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;

	char		szName[FXBMGR_MAX_NAME_LENGTH];
	char		szFlareSprite[FXBMGR_MAX_FILE_PATH];
	char		szSound[FXBMGR_MAX_FILE_PATH];
	char		szClass[FXBMGR_MAX_FILE_PATH];
	char		szModel[FXBMGR_MAX_FILE_PATH];
	char		szSkin[FXBMGR_MAX_FILE_PATH];

	int			nAltVelocity;
	int			nVelocity;
    LTFLOAT     fLifeTime;
	int			nFlags;
    LTVector    vLightColor;
	int			nLightRadius;
	int			nSoundRadius;
    LTFLOAT     fFlareScale;
    uint32      dwObjectFlags;
    LTVector    vModelScale;

	PROJECTILECLASSDATA* pClassData;
};

typedef CTList<PROJECTILEFX*> ProjectileFXList;

struct BEAMFX;
struct FIREFX
{
	FIREFX();
    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;

	char		szName[FXBMGR_MAX_NAME_LENGTH];
	char		szShellModel[FXBMGR_MAX_FILE_PATH];
	char		szShellSkin[FXBMGR_MAX_FILE_PATH];

	int			nFlags;
    LTVector    vShellScale;

	int			nNumBeamFX;
	BEAMFX*		pBeamFX[FIRE_MAX_BEAMFX];
};

typedef CTList<FIREFX*> FireFXList;

struct PEXPLFX
{
	PEXPLFX();
    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;

	char		szName[FXBMGR_MAX_NAME_LENGTH];
	char		szFile[FXBMGR_MAX_FILE_PATH];
    LTVector     vPosOffset;
	int			nNumPerPuff;
	int			nNumEmitters;
	int			nNumSteps;
    LTBOOL       bCreateDebris;
    LTBOOL       bRotateDebris;
    LTBOOL       bIgnoreWind;
    LTBOOL       bDoBubbles;
    LTBOOL       bAdditive;
    LTBOOL       bMultiply;
    LTVector     vColor1;
    LTVector     vColor2;
    LTVector     vMinVel;
    LTVector     vMaxVel;
    LTVector     vMinDriftVel;
    LTVector     vMaxDriftVel;
    LTFLOAT      fLifeTime;
    LTFLOAT      fFadeTime;
    LTFLOAT      fOffsetTime;
    LTFLOAT      fRadius;
    LTFLOAT      fGravity;
};

typedef CTList<PEXPLFX*> PExplFXList;

struct DLIGHTFX
{
	DLIGHTFX();
    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int		nId;

	char	szName[FXBMGR_MAX_NAME_LENGTH];

    LTVector vColor;
    LTFLOAT  fMinRadius;
    LTFLOAT  fMaxRadius;
    LTFLOAT  fMinTime;
    LTFLOAT  fMaxTime;
    LTFLOAT  fRampUpTime;
    LTFLOAT  fRampDownTime;
};

typedef CTList<DLIGHTFX*> DLightFXList;

struct SOUNDFX
{
	SOUNDFX()
	{
		nId				= FXBMGR_INVALID_ID;
		szName[0]		= '\0';
		szFile[0]		= '\0';

		fRadius			= 0.0f;
		fPitchShift		= 1.0f;
		bLoop			= LTFALSE;
	}

    LTBOOL      Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;

	char		szName[FXBMGR_MAX_NAME_LENGTH];
	char		szFile[FXBMGR_MAX_FILE_PATH];

	LTBOOL		bLoop;
	LTFLOAT		fRadius;
	LTFLOAT		fPitchShift;
};

typedef CTList<SOUNDFX*> SoundFXList;

struct PUSHERFX
{
	PUSHERFX()
	{
		nId				= FXBMGR_INVALID_ID;
		szName[0]		= '\0';

		fRadius			= 0.0f;
		fStartDelay		= 0.0f;
		fDuration		= 0.0f;
		fStrength		= 0.0f;
	}

    LTBOOL      Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;

	char		szName[FXBMGR_MAX_NAME_LENGTH];

	LTFLOAT		fRadius;
	LTFLOAT		fStartDelay;
	LTFLOAT		fDuration;
	LTFLOAT		fStrength;
};

typedef CTList<PUSHERFX*> PusherFXList;

// DIEHARD: NOLF's bAIIgnoreSurface, bIgnoreFlesh and bIgnoreLiquid and the particle showers are gone
struct IMPACTFX
{
	IMPACTFX();

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;

	char		szName[FXBMGR_MAX_NAME_LENGTH];
	char		szSound[FXBMGR_MAX_FILE_PATH];
	char		szMark[FXBMGR_MAX_FILE_PATH];

	int			nSoundRadius;
	int			nAISoundRadius;
	int			nFlags;
    LTFLOAT     fMarkScale;
    LTVector    vTintColor;
    LTFLOAT     fTintRampUp;
    LTFLOAT     fTintRampDown;
    LTFLOAT     fTintMaxTime;
    LTVector    vBlastColor;
    LTFLOAT     fBlastTimeMin;
    LTFLOAT     fBlastTimeMax;
    LTFLOAT     fBlastFadeMin;
    LTFLOAT     fBlastFadeMax;
    LTBOOL      bDoSurfaceFX;

	PUSHERFX*	pPusherFX;

	int			nNumDebrisFXTypes;
	int			aDebrisFXTypes[IMPACT_MAX_DEBRISFX_TYPES];

	int			nNumScaleFXTypes;
	int			aScaleFXTypes[IMPACT_MAX_SCALEFX_TYPES];

	int			nNumPExplFX;
	int			aPExplFXTypes[IMPACT_MAX_PEXPLFX_TYPES];

	int			nNumDLightFX;
	int			aDLightFXTypes[IMPACT_MAX_DLIGHTFX_TYPES];

	int			nNumPolyDebrisFX;
	int			aPolyDebrisFXTypes[IMPACT_MAX_PDEBRISFX_TYPES];
};

typedef CTList<IMPACTFX*> ImpactFXList;

struct PVFX
{
	PVFX();
    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int		nId;

	char	szName[FXBMGR_MAX_NAME_LENGTH];
	char	szSocket[FXBMGR_MAX_NAME_LENGTH];

	int		nNumScaleFXTypes;
	int		aScaleFXTypes[PV_MAX_SCALEFX_TYPES];

	int		nNumDLightFX;
	int		aDLightFXTypes[PV_MAX_DLIGHTFX_TYPES];

	int		nNumSoundFX;
	int		aSoundFXTypes[PV_MAX_SOUNDFX_TYPES];
};

typedef CTList<PVFX*> PVFXList;

struct CParticleMuzzleFX
{
	CParticleMuzzleFX();
    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	char	szName[FXBMGR_MAX_NAME_LENGTH];
	int		nId;

    LTVector     vColor1;
    LTVector     vColor2;
    LTFLOAT      fLength;
    LTFLOAT      fDuration;
    LTFLOAT      fRadius;
    LTFLOAT      fMaxScale;
	int			 nNumParticles;
	char		 szFile[FXBMGR_MAX_FILE_PATH];
    LTBOOL       bAdditive;
    LTBOOL       bMultiply;
};

typedef CTList<CParticleMuzzleFX*> ParticleMuzzleFXList;

struct DLIGHTFX;

struct CMuzzleFX
{
	CMuzzleFX()
	{
		nId				= FXBMGR_INVALID_ID;
		szName[0]		= '\0';
		fDuration		= 0.0f;

		pPMuzzleFX      = LTNULL;
		pScaleFX        = LTNULL;
		pDLightFX       = LTNULL;
	}

    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	char	szName[FXBMGR_MAX_NAME_LENGTH];
	int		nId;

	float	fDuration;

	CParticleMuzzleFX*	pPMuzzleFX;
	CScaleFX*			pScaleFX;
	DLIGHTFX*			pDLightFX;
};

typedef CTList<CMuzzleFX*> MuzzleFXList;

struct TRACERFX
{
	TRACERFX();
    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;

	char		szName[FXBMGR_MAX_NAME_LENGTH];
	char		szTexture[FXBMGR_MAX_FILE_PATH];

	int			nFrequency;
	float		fVelocity;
	float		fWidth;
	float		fInitialAlpha;
	float		fFinalAlpha;
    LTVector    vColor;
};

typedef CTList<TRACERFX*> TracerFXList;

struct BEAMFX
{
	BEAMFX();
    LTBOOL   Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;

	char		szName[FXBMGR_MAX_NAME_LENGTH];
	char		szTexture[FXBMGR_MAX_FILE_PATH];

	LTFLOAT		fDuration;
	LTFLOAT		fWidth;
	LTFLOAT		fInitialAlpha;
	LTFLOAT		fFinalAlpha;
	LTVector	vColor;
	LTBOOL		bAlignUp;
	LTBOOL		bAlignFlat;
};

typedef CTList<BEAMFX*> BeamFXList;

#endif
