// The NOLF half of the client effect bute manager: Term, the getters and eight record constructors,
// NOLF's FXButeMgr.cpp text against Die Hard's class and records. NOLF's own unit would give the classes a
// second layout. IMPACTFX and PROJECTILEFX, whose layouts are Die Hard's own, are built in FXButeMgr_dh.cpp.

#include "dhfx.h"
#include "FXButeMgr_dh.h"
#include "FXButeRecords_dh.h"
#include <string.h>

void CFXButeMgr::Term()
{
    g_pFXButeMgr = LTNULL;

	m_ProjectileFXList.Clear();
	m_ProjClassDataList.Clear();
	m_ImpactFXList.Clear();
	m_FireFXList.Clear();
	m_ScaleFXList.Clear();
	m_PShowerFXList.Clear();
	m_PolyDebrisFXList.Clear();
	m_PExplFXList.Clear();
	m_DLightFXList.Clear();
	m_PVFXList.Clear();
}

BEAMFX* CFXButeMgr::GetBeamFX(char* pName)
{
    if (!pName) return LTNULL;

    BEAMFX** pCur  = LTNULL;

	pCur = m_BeamFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_BeamFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

DLIGHTFX* CFXButeMgr::GetDLightFX(char* pName)
{
    if (!pName) return LTNULL;

    DLIGHTFX** pCur  = LTNULL;

	pCur = m_DLightFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_DLightFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

DLIGHTFX* CFXButeMgr::GetDLightFX(int nDLightFXId)
{
    DLIGHTFX** pCur  = LTNULL;

	pCur = m_DLightFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nDLightFXId)
		{
			return *pCur;
		}

		pCur = m_DLightFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

FIREFX* CFXButeMgr::GetFireFX(char* pName)
{
    if (!pName) return LTNULL;

    FIREFX** pCur  = LTNULL;

	pCur = m_FireFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_FireFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

IMPACTFX* CFXButeMgr::GetImpactFX(char* pName)
{
    if (!pName) return LTNULL;

    IMPACTFX** pCur  = LTNULL;

	pCur = m_ImpactFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_ImpactFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

CMuzzleFX* CFXButeMgr::GetMuzzleFX(char* pName)
{
    if (!pName) return LTNULL;

    CMuzzleFX** pCur  = LTNULL;

	pCur = m_MuzzleFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_MuzzleFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

PEXPLFX* CFXButeMgr::GetPExplFX(char* pName)
{
    if (!pName) return LTNULL;

    PEXPLFX** pCur  = LTNULL;

	pCur = m_PExplFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_PExplFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

PEXPLFX* CFXButeMgr::GetPExplFX(int nPExpFXId)
{
    PEXPLFX** pCur  = LTNULL;

	pCur = m_PExplFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nPExpFXId)
		{
			return *pCur;
		}

		pCur = m_PExplFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

CPShowerFX* CFXButeMgr::GetPShowerFX(char* pName)
{
    if (!pName) return LTNULL;

	CPShowerFX** pCur = m_PShowerFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_PShowerFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

PVFX* CFXButeMgr::GetPVFX(char* pName)
{
    if (!pName) return LTNULL;

    PVFX** pCur  = LTNULL;

	pCur = m_PVFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_PVFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

CParticleMuzzleFX* CFXButeMgr::GetParticleMuzzleFX(char* pName)
{
    if (!pName) return LTNULL;

    CParticleMuzzleFX** pCur  = LTNULL;

	pCur = m_PartMuzzleFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_PartMuzzleFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

CPolyDebrisFX* CFXButeMgr::GetPolyDebrisFX(char* pName)
{
    if (!pName) return LTNULL;

	CPolyDebrisFX** pCur = m_PolyDebrisFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_PolyDebrisFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

CPolyDebrisFX* CFXButeMgr::GetPolyDebrisFX(int nPolyDebrisFXId)
{
    if (nPolyDebrisFXId < 0 || nPolyDebrisFXId > m_PolyDebrisFXList.GetLength()) return LTNULL;

	CPolyDebrisFX** pCur = m_PolyDebrisFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nPolyDebrisFXId)
		{
			return *pCur;
		}

		pCur = m_PolyDebrisFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

PROJECTILECLASSDATA* CFXButeMgr::GetProjectileClassData(char* pName)
{
    if (!pName) return LTNULL;

    PROJECTILECLASSDATA** pCur  = LTNULL;

	pCur = m_ProjClassDataList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_ProjClassDataList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

PROJECTILEFX* CFXButeMgr::GetProjectileFX(char* pName)
{
    if (!pName) return LTNULL;

    PROJECTILEFX** pCur  = LTNULL;

	pCur = m_ProjectileFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_ProjectileFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

PUSHERFX* CFXButeMgr::GetPusherFX(char* pName)
{
    if (!pName) return LTNULL;

    PUSHERFX** pCur  = LTNULL;

	pCur = m_PusherFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_PusherFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

CScaleFX* CFXButeMgr::GetScaleFX(char* pName)
{
    if (!pName) return LTNULL;

    CScaleFX** pCur  = LTNULL;

	pCur = m_ScaleFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_ScaleFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

CScaleFX* CFXButeMgr::GetScaleFX(int nScaleFXId)
{
    CScaleFX** pCur  = LTNULL;

	pCur = m_ScaleFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nScaleFXId)
		{
			return *pCur;
		}

		pCur = m_ScaleFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

SOUNDFX* CFXButeMgr::GetSoundFX(char* pName)
{
    if (!pName) return LTNULL;

    SOUNDFX** pCur  = LTNULL;

	pCur = m_SoundFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_SoundFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

TRACERFX* CFXButeMgr::GetTracerFX(char* pName)
{
    if (!pName) return LTNULL;

    TRACERFX** pCur  = LTNULL;

	pCur = m_TracerFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_TracerFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

PEXPLFX::PEXPLFX()
{
	nId				= FXBMGR_INVALID_ID;

	szName[0]		= '\0';
	szFile[0]		= '\0';

	nNumPerPuff		= 0;
	nNumEmitters	= 0;
	nNumSteps		= 0;
    bCreateDebris   = LTFALSE;
    bRotateDebris   = LTFALSE;
    bIgnoreWind     = LTFALSE;
    bDoBubbles      = LTFALSE;
    bAdditive       = LTFALSE;
    bMultiply       = LTFALSE;
	fLifeTime		= 0.0f;
	fFadeTime		= 0.0f;
	fOffsetTime		= 0.0f;
	fRadius			= 0.0f;
	fGravity		= 0.0f;

	vPosOffset.Init();
	vColor1.Init();
	vColor2.Init();
	vMinVel.Init();
	vMaxVel.Init();
	vMinDriftVel.Init();
	vMaxDriftVel.Init();
}

DLIGHTFX::DLIGHTFX()
{
	nId		= FXBMGR_INVALID_ID;

	szName[0]		= '\0';

	vColor.Init();

	fMinRadius		= 0.0f;
	fMaxRadius		= 0.0f;
	fMinTime		= 0.0f;
	fMaxTime		= 0.0f;
	fRampUpTime		= 0.0f;
	fRampDownTime	= 0.0f;
}

FIREFX::FIREFX()
{
	nId		= FXBMGR_INVALID_ID;

	szName[0]		= '\0';
	szShellModel[0] = '\0';
	szShellSkin[0]	= '\0';

	nFlags = 0;
	vShellScale.Init(1, 1, 1);

	nNumBeamFX = 0;

	for (int i=0; i < FIRE_MAX_BEAMFX; i++)
	{
		pBeamFX[i] = LTNULL;
	}
}

PROXCLASSDATA::PROXCLASSDATA()
{
	nActivateRadius		= 0;
	nArmSndRadius		= 0;
	nActivateSndRadius	= 0;

	fArmDelay		= 0.0f;
	fActivateDelay	= 0.0f;

	szArmSound[0]		= '\0';
	szActivateSound[0]	= '\0';
}

PVFX::PVFX()
{
	nId		= FXBMGR_INVALID_ID;

	szName[0]	= '\0';
	szSocket[0] = '\0';

	nNumScaleFXTypes = 0;
    int i;
    for (i=0; i < PV_MAX_SCALEFX_TYPES; i++)
	{
		aScaleFXTypes[i] = FXBMGR_INVALID_ID;
	}

	nNumDLightFX = 0;
	for (i=0; i < PV_MAX_DLIGHTFX_TYPES; i++)
	{
		aDLightFXTypes[i] = FXBMGR_INVALID_ID;
	}

	nNumSoundFX = 0;
	for (i=0; i < PV_MAX_DLIGHTFX_TYPES; i++)
	{
		aSoundFXTypes[i] = FXBMGR_INVALID_ID;
	}
}

CParticleMuzzleFX::CParticleMuzzleFX()
{
	nId				= FXBMGR_INVALID_ID;
	szName[0]		= '\0';
	szFile[0]		= '\0';
	fLength			= 0.0f;
	fDuration		= 0.0f;
	fRadius			= 0.0f;
	fMaxScale		= 0.0f;
	nNumParticles	= 0;

    bAdditive       = LTFALSE;
    bMultiply       = LTFALSE;

	vColor1.Init();
	vColor2.Init();
}

TRACERFX::TRACERFX()
{
	nId				= FXBMGR_INVALID_ID;
	szName[0]		= '\0';
	szTexture[0]	= '\0';

	nFrequency		= 1;
	fVelocity		= 0.0f;
	fWidth			= 0.0f;
	fInitialAlpha	= 0.0f;
	fFinalAlpha		= 0.0f;
	vColor.Init();
}

BEAMFX::BEAMFX()
{
	nId				= FXBMGR_INVALID_ID;
	szName[0]		= '\0';
	szTexture[0]	= '\0';

	fDuration		= 0.0f;
	fWidth			= 0.0f;
	fInitialAlpha	= 0.0f;
	fFinalAlpha		= 0.0f;
	vColor.Init();
	bAlignUp		= LTFALSE;
	bAlignFlat		= LTFALSE;
}

// NOLF's PROXCLASSDATA::Cache, whose whole body is server only, so the client's is empty
void PROXCLASSDATA::Cache(CFXButeMgr* pFXButeMgr)
{
}

// The getters by id, NOLF's text as the ones above

CPShowerFX* CFXButeMgr::GetPShowerFX(int nPShowerFXId)
{
    if (nPShowerFXId < 0 || nPShowerFXId > m_PShowerFXList.GetLength()) return LTNULL;

	CPShowerFX** pCur = m_PShowerFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nPShowerFXId)
		{
			return *pCur;
		}

		pCur = m_PShowerFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

IMPACTFX* CFXButeMgr::GetImpactFX(int nImpactFXId)
{
    IMPACTFX** pCur  = LTNULL;

	pCur = m_ImpactFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nImpactFXId)
		{
			return *pCur;
		}

		pCur = m_ImpactFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

SOUNDFX* CFXButeMgr::GetSoundFX(int nSoundFXId)
{
    SOUNDFX** pCur  = LTNULL;

	pCur = m_SoundFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nSoundFXId)
		{
			return *pCur;
		}

		pCur = m_SoundFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

PVFX* CFXButeMgr::GetPVFX(int nPVFXId)
{
    PVFX** pCur = LTNULL;

	pCur = m_PVFXList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nPVFXId)
		{
			return *pCur;
		}

		pCur = m_PVFXList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}
