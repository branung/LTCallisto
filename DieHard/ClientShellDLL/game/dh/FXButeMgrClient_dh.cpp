// The client side helpers of the FX bute manager: NOLF's text with Die Hard's edits marked DIEHARD

#include "dhfx.h"
#include "DebrisFX_dh.h"
#include <windows.h>
#include "ltbasedefs.h"
#include "iltclient.h"

extern ILTClient* g_pLTClient;

// Whether a vector is zero, because LTVector has no operator== and Equals takes a variance
inline bool DH_IsZero(const LTVector& v)
{
	return 0.0f == v.x && 0.0f == v.y && 0.0f == v.z;
}

int		GetRandom(int lo, int hi);
float	GetRandom(float min, float max);


#include "SpecialFX.h"


#define WFX_TINTSCREEN		(1<<2)
#define WFX_BLASTMARK		(1<<3)

#define FXBMGR_MIN_BLASTMARK_RADIUS	100.0f

#include "SurfaceDefs.h"
#include "ContainerCodes.h"

#include "IFXCS_dh.h"

struct CScaleFX;
class CBaseScaleFX;

LTBOOL		ShowsMark(SurfaceType eSurfType);
HLTSOUND	DieHard_PlaySoundFromPos(LTVector* pPos, char* pName, float fRadius, int nPriority,
				uint32 dwFlags, int nVolume, float fPitch);
void		DieHard_FlashBang(LTVector* pA, LTVector* pB, float f1, float f2, float f3, float f4,
				int n1, int n2, int n3);	// the shell's FlashScreen

LTBOOL	IsLiquid(ContainerCode code);
LTBOOL	GetLiquidColorRange(ContainerCode eCode, LTVector* pvC1, LTVector* pvC2);

#define DEFAULT_BUBBLE_TEXTURE	"SFX\\Particle\\GreySphere_1.dtx"

#include "SpecialFX.h"


#include "SFXMgr_dh.h"

void*	DieHard_GetSFXMgr();	// MSVC's names carry the return type
#define DieHard_GetSFXMgr() ((CSFXMgr*)DieHard_GetSFXMgr())

// Die Hard's ids
#define SFX_PARTICLESHOWER_ID	4
#define SFX_POLYDEBRIS_ID		34
#define SFX_BEAM_ID				41
#define SFX_DYNAMICLIGHT_ID		7
#define SFX_DEBRIS_ID			16
#define SFX_PARTICLEEXPLOSION_ID	14
#define SFX_SOUND_ID			43

#include "FXButeMgr_dh.h"

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::CreatePShowerFX()
//
//	PURPOSE:	Create a particle shower fx
//
// ----------------------------------------------------------------------- //

CSpecialFX* CFXButeMgr::CreatePShowerFX(CPShowerFX* pPShowerFX, LTVector vPos,
                                        LTVector vDir, LTVector vSurfaceNormal)
{
    if (!pPShowerFX || !pPShowerFX->szTexture[0]) return LTNULL;

	// Create particle shower fx...

	PARTICLESHOWERCREATESTRUCT ps;

	ps.vPos				= vPos + (vDir * pPShowerFX->fDirOffset);
	ps.vDir				= (vSurfaceNormal * GetRandom(pPShowerFX->fMinVel, pPShowerFX->fMaxVel));
	ps.vColor1			= pPShowerFX->vColor1;
	ps.vColor2			= pPShowerFX->vColor2;
	ps.pTexture			= pPShowerFX->szTexture;
	ps.nParticles		= GetRandom(pPShowerFX->nMinParticles, pPShowerFX->nMaxParticles);
	ps.fDuration		= GetRandom(pPShowerFX->fMinDuration, pPShowerFX->fMaxDuration);
	ps.fEmissionRadius	= pPShowerFX->fEmissionRadius;
	ps.fRadius			= pPShowerFX->fRadius;
	ps.fGravity			= pPShowerFX->fGravity;
	ps.bAdditive		= pPShowerFX->bAdditive;
	ps.bMultiply		= pPShowerFX->bMultiply;

	// DIEHARD: the manager is fetched before the arguments are pushed
	CSFXMgr* psfxMgr = DieHard_GetSFXMgr();
	return psfxMgr->CreateSFX(SFX_PARTICLESHOWER_ID, &ps, LTNULL, LTNULL);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::CreatePolyDebrisFX()
//
//	PURPOSE:	Create a poly debris fx
//
// ----------------------------------------------------------------------- //

CSpecialFX* CFXButeMgr::CreatePolyDebrisFX(CPolyDebrisFX* pPolyDebrisFX, LTVector vPos,
                                          LTVector vDir, LTVector vSurfaceNormal)
{
    if (!pPolyDebrisFX) return LTNULL;

	POLYDEBRISCREATESTRUCT pdebris;

	pdebris.vNormal			= vSurfaceNormal;
	pdebris.vPos			= vPos;
	pdebris.vDir			= vDir;
	pdebris.PolyDebrisFX	= *pPolyDebrisFX;

	// DIEHARD: the manager is fetched before the arguments are pushed
	CSFXMgr* psfxMgr = DieHard_GetSFXMgr();
	return psfxMgr->CreateSFX(SFX_POLYDEBRIS_ID, &pdebris, LTNULL, LTNULL);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::CreateBeamFX()
//
//	PURPOSE:	Create a beam fx
//
// ----------------------------------------------------------------------- //

CSpecialFX* CFXButeMgr::CreateBeamFX(BEAMFX* pBeamFX, LTVector vStartPos,
                                     LTVector vEndPos)
{
    if (!pBeamFX) return LTNULL;

	BEAMCREATESTRUCT beam;

	beam.vStartPos		= vStartPos;
	beam.vEndPos		= vEndPos;
	beam.pBeamFX		= pBeamFX;

	CSFXMgr* psfxMgr = DieHard_GetSFXMgr();
	return psfxMgr->CreateSFX(SFX_BEAM_ID, &beam, LTNULL, LTNULL);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::CreateSoundFX()
//
//	PURPOSE:	Create a sound fx
//
// ----------------------------------------------------------------------- //

CSpecialFX* CFXButeMgr::CreateSoundFX(SOUNDFX* pSoundFX, LTVector vPos,
                                     CSoundFX* pFX)
{
    if (!pSoundFX) return LTNULL;

	SNDCREATESTRUCT snd;

	// DIEHARD: an exact test, where NOLF calls Equals
	snd.bLocal		= DH_IsZero(vPos) ? LTTRUE : LTFALSE;
	snd.bLoop		= pSoundFX->bLoop;
	snd.fPitchShift	= pSoundFX->fPitchShift;
	snd.fRadius		= pSoundFX->fRadius;
	snd.pSndName	= pSoundFX->szFile;

	CSFXMgr* psfxMgr = DieHard_GetSFXMgr();
    if (!psfxMgr) return LTNULL;

	if (pFX)
	{
		pFX->Init(&snd);
        pFX->CreateObject(g_pLTClient);

		return pFX;
	}

	return psfxMgr->CreateSFX(SFX_SOUND_ID, &snd, LTNULL, LTNULL);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::CreatePExplFX()
//
//	PURPOSE:	Create a paritlce explosion specific fx
//
// ----------------------------------------------------------------------- //

CSpecialFX* CFXButeMgr::CreatePExplFX(PEXPLFX* pPExplFX, LTRotation rSurfaceRot,
                                     SurfaceType eSurfaceType, LTVector vPos,
									 ContainerCode eCode)
{
    if (!pPExplFX) return LTNULL;

	// Create a particle explosion...

	PESCREATESTRUCT pe;
    pe.rSurfaceRot = rSurfaceRot;

	pe.nSurfaceType		= eSurfaceType;
	pe.vPos				= vPos + pPExplFX->vPosOffset;
	pe.bCreateDebris	= pPExplFX->bCreateDebris;
	pe.bRotateDebris	= pPExplFX->bRotateDebris;
	pe.bIgnoreWind		= pPExplFX->bIgnoreWind;
	pe.vColor1			= pPExplFX->vColor1;
	pe.vColor2			= pPExplFX->vColor2;
	pe.vMinVel			= pPExplFX->vMinVel;
	pe.vMaxVel			= pPExplFX->vMaxVel;
	pe.vMinDriftVel		= pPExplFX->vMinDriftVel;
	pe.vMaxDriftVel		= pPExplFX->vMaxDriftVel;
	pe.fLifeTime		= pPExplFX->fLifeTime;
	pe.fFadeTime		= pPExplFX->fFadeTime;
	pe.fOffsetTime		= pPExplFX->fOffsetTime;
	pe.fRadius			= pPExplFX->fRadius;
	pe.fGravity			= pPExplFX->fGravity;
	pe.nNumPerPuff		= pPExplFX->nNumPerPuff;
	pe.nNumEmitters		= pPExplFX->nNumEmitters;
	pe.nNumSteps		= pPExplFX->nNumSteps;
	pe.pFilename		= pPExplFX->szFile;
	pe.bAdditive		= pPExplFX->bAdditive;
	pe.bMultiply		= pPExplFX->bMultiply;

	if (IsLiquid(eCode) && pPExplFX->bDoBubbles)
	{
		GetLiquidColorRange(eCode, &pe.vColor1, &pe.vColor2);
		pe.pFilename = DEFAULT_BUBBLE_TEXTURE;
	}

	CSFXMgr* psfxMgr = DieHard_GetSFXMgr();
	CSpecialFX* pFX = psfxMgr->CreateSFX(SFX_PARTICLEEXPLOSION_ID, &pe, LTNULL, LTNULL);
	if (pFX) pFX->Update();

	return pFX;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::CreateDLightFX()
//
//	PURPOSE:	Create a dynamic light specific fx
//
// ----------------------------------------------------------------------- //

CSpecialFX* CFXButeMgr::CreateDLightFX(DLIGHTFX* pDLightFX, LTVector vPos,
									   CDynamicLightFX* pFX)
{
    if (!pDLightFX) return LTNULL;

	DLCREATESTRUCT dl;
	dl.vPos			 = vPos;
	dl.vColor		 = pDLightFX->vColor;
	dl.fMinRadius    = pDLightFX->fMinRadius;
	dl.fMaxRadius	 = pDLightFX->fMaxRadius;
	dl.fRampUpTime	 = pDLightFX->fRampUpTime;
	dl.fMaxTime		 = pDLightFX->fMaxTime;
	dl.fMinTime		 = pDLightFX->fMinTime;
	dl.fRampDownTime = pDLightFX->fRampDownTime;
	dl.dwFlags		 = FLAG_VISIBLE | FLAG_DONTLIGHTBACKFACING;

	CSFXMgr* psfxMgr = DieHard_GetSFXMgr();
    if (!psfxMgr) return LTNULL;

	if (pFX)
	{
		pFX->Init(&dl);
        pFX->CreateObject(g_pLTClient);

		return pFX;
	}

	return psfxMgr->CreateSFX(SFX_DYNAMICLIGHT_ID, &dl, LTNULL, LTNULL);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::CreateImpactFX()
//
//	PURPOSE:	Create the specified impact fx
//
// ----------------------------------------------------------------------- //

// DIEHARD: no settings and no detail level, no pusher, no particle showers and no ignored surfaces.
// The debris is Die Hard's, the sound is played after the effects, the screen tint passes its own
// flags, and the shake is gone but for the player's distance, which is still computed.
void CFXButeMgr::CreateImpactFX(IMPACTFX* pImpactFX, IFXCS & cs)
{
	// Sanity checks...

	if (!pImpactFX) return;

	CSFXMgr* psfxMgr = DieHard_GetSFXMgr();
	if (!psfxMgr) return;

	// Create any debris fx...

    int i;
    for (i=0; i < pImpactFX->nNumDebrisFXTypes; i++)
	{
		DHDEBRISCREATESTRUCT debris;
		debris.rRot			= cs.rSurfRot;
		debris.vPos			= cs.vPos;
		debris.nDebrisId	= pImpactFX->aDebrisFXTypes[i];

		psfxMgr->CreateSFX(SFX_DEBRIS_ID, &debris, LTNULL, LTNULL);
	}

	// Create any scale fx...

	for (i=0; i < pImpactFX->nNumScaleFXTypes; i++)
	{
		CScaleFX* pScaleFX = GetScaleFX(pImpactFX->aScaleFXTypes[i]);
		if (pScaleFX)
		{
			CreateScaleFX(pScaleFX, cs.vPos, cs.vDir, &(cs.vSurfNormal), &(cs.rSurfRot), LTNULL);
		}
	}

	// Create the particle explosion fx...

	for (i=0; i < pImpactFX->nNumPExplFX; i++)
	{
		PEXPLFX* pPExplFX = GetPExplFX(pImpactFX->aPExplFXTypes[i]);
		if (pPExplFX)
		{
			CreatePExplFX(pPExplFX, cs.rSurfRot, cs.eSurfType, cs.vPos, cs.eCode);
		}
	}

	// Create the poly debris fx...

	for (i=0; i < pImpactFX->nNumPolyDebrisFX; i++)
	{
		CPolyDebrisFX* pPolyDebrisFX = GetPolyDebrisFX(pImpactFX->aPolyDebrisFXTypes[i]);
		if (pPolyDebrisFX)
		{
			CreatePolyDebrisFX(pPolyDebrisFX, cs.vPos, cs.vDir, cs.vSurfNormal);
		}
	}

	// Create the dynamic light fx...

	for (i=0; i < pImpactFX->nNumDLightFX; i++)
	{
		DLIGHTFX* pDLightFX = GetDLightFX(pImpactFX->aDLightFXTypes[i]);
		if (pDLightFX)
		{
			CreateDLightFX(pDLightFX, cs.vPos, LTNULL);
		}
	}

	// Play the impact sound if appropriate...

	if (cs.bPlaySound && pImpactFX->szSound[0])
	{
        LTFLOAT fSndRadius = (LTFLOAT) pImpactFX->nSoundRadius;

		DieHard_PlaySoundFromPos(&cs.vPos, pImpactFX->szSound, fSndRadius, 1, 0, 100, 1.0f);
	}

	// Create blast mark if appropriate...

	if ((pImpactFX->nFlags & WFX_BLASTMARK) && ShowsMark(cs.eSurfType) &&
		cs.fBlastRadius >= FXBMGR_MIN_BLASTMARK_RADIUS)
	{
		// Create a dynamic light for the blast mark...

		DLCREATESTRUCT dl;

		dl.vPos			 = cs.vPos;
		dl.vColor		 = pImpactFX->vBlastColor;
		dl.fMinRadius    = cs.fBlastRadius / 2.0f;
		dl.fMaxRadius	 = cs.fBlastRadius / 4.0f;
		dl.fRampUpTime	 = 0.0f;
		dl.fMaxTime		 = GetRandom(pImpactFX->fBlastTimeMin, pImpactFX->fBlastTimeMax);
		dl.fMinTime		 = 0.0f;
		dl.fRampDownTime = GetRandom(pImpactFX->fBlastFadeMin, pImpactFX->fBlastFadeMax);
		dl.dwFlags		 = FLAG_VISIBLE | FLAG_ONLYLIGHTWORLD | FLAG_DONTLIGHTBACKFACING;

		psfxMgr->CreateSFX(SFX_DYNAMICLIGHT_ID, &dl, LTNULL, LTNULL);
	}

	// Tint screen if appropriate...

	if ((pImpactFX->nFlags & WFX_TINTSCREEN))
	{
        LTVector vTintColor  = pImpactFX->vTintColor;
        LTFLOAT fRampUp      = pImpactFX->fTintRampUp;
        LTFLOAT fRampDown    = pImpactFX->fTintRampDown;
        LTFLOAT fTintTime    = pImpactFX->fTintMaxTime;

		// DIEHARD: the shell's FlashScreen (FlashBang) with three flags of its own,
		// set one way for the largest range and the other for the rest.
		if (cs.fTintRange == 5000000.0f)
		{
			DieHard_FlashBang(&vTintColor, &cs.vPos, cs.fTintRange,
				fTintTime, fRampUp, fRampDown, 1, 1, 0);
		}
		else
		{
			DieHard_FlashBang(&vTintColor, &cs.vPos, cs.fTintRange,
				fTintTime, fRampUp, fRampDown, 0, 0, 1);
		}

		// If close enough, shake the screen...

        HLOCALOBJ hPlayerObj = g_pLTClient->GetClientObject();
		if (hPlayerObj)
		{
            LTVector vPlayerPos, vDir;
            g_pLTClient->GetObjectPos(hPlayerObj, &vPlayerPos);

			vDir = vPlayerPos - cs.vPos;
            LTFLOAT fDist = vDir.Mag();
		}
	}
}

