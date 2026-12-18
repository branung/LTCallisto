// The client's FX bute manager on Die Hard's own bute manager: its constructor, destructor and Init,
// every record's Init and CreateScaleFX. NOLF's FXButeMgr.cpp with Die Hard's edits marked DIEHARD.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "mfcs_string_fx.h"
#include "DHButeMgr.h"
#include "DHTList.h"

#include "FXButeDefs_dh.h"

class CFXButeMgr;
extern CFXButeMgr* g_pFXButeMgr;

extern ILTClient* g_pLTClient;

#include "SpecialFX.h"

#include "BaseScaleFX.h"

#include "SpecialFX.h"


#include "SFXMgr_dh.h"

void*	DieHard_GetSFXMgr();	// MSVC's names carry the return type
#define DieHard_GetSFXMgr() ((CSFXMgr*)DieHard_GetSFXMgr())
HOBJECT		DieHard_GetCamera();

#define SFX_SCALE_ID	15	// Die Hard's id

#include "FXStructs_dh.h"

typedef CTList<CScaleFX*>		ScaleFXList;
typedef CTList<CPShowerFX*>		PShowerFXList;
typedef CTList<CPolyDebrisFX*>	PolyDebrisFXList;

LTBOOL BuildScaleFXList(ScaleFXList & list, CButeMgr & buteMgr, char* pTagBase);
LTBOOL BuildPShowerFXList(PShowerFXList & list, CButeMgr & buteMgr, char* pTagBase);
LTBOOL BuildPolyDebrisFXList(PolyDebrisFXList & list, CButeMgr & buteMgr, char* pTagBase);

#include "FXButeRecords_dh.h"

// ----------------------------------------------------------------------- //
// The manager
// ----------------------------------------------------------------------- //

#include "FXButeMgr_dh.h"

CFXButeMgr* g_pFXButeMgr = LTNULL;

static char s_aTagName[30];

static char s_aAttName[100];

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::CFXButeMgr()
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CFXButeMgr::CFXButeMgr()
{
    m_ProjectileFXList.Init(LTTRUE);
    m_ProjClassDataList.Init(LTTRUE);
    m_ImpactFXList.Init(LTTRUE);
    m_FireFXList.Init(LTTRUE);
    m_ScaleFXList.Init(LTTRUE);
    m_PShowerFXList.Init(LTTRUE);
    m_PolyDebrisFXList.Init(LTTRUE);
    m_PExplFXList.Init(LTTRUE);
    m_DLightFXList.Init(LTTRUE);
    m_SoundFXList.Init(LTTRUE);
    m_PusherFXList.Init(LTTRUE);
    m_PVFXList.Init(LTTRUE);
    m_PartMuzzleFXList.Init(LTTRUE);
    m_MuzzleFXList.Init(LTTRUE);
    m_TracerFXList.Init(LTTRUE);
    m_BeamFXList.Init(LTTRUE);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::~CFXButeMgr()
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CFXButeMgr::~CFXButeMgr()
{
	Term();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::Init()
//
//	PURPOSE:	Init mgr
//
// ----------------------------------------------------------------------- //

LTBOOL CFXButeMgr::Init(const char* szAttributeFile)
{
    if (g_pFXButeMgr || !szAttributeFile) return LTFALSE;

	// DIEHARD: the global is set before the file is parsed
	g_pFXButeMgr = this;

    if (!Parse(szAttributeFile)) return LTFALSE;

	// Build our lists...

	BuildScaleFXList(m_ScaleFXList, m_buteMgr, FXBMGR_SCALEFX_TAG);
	BuildPShowerFXList(m_PShowerFXList, m_buteMgr, FXBMGR_PSHOWERFX_TAG);
	BuildPolyDebrisFXList(m_PolyDebrisFXList, m_buteMgr, FXBMGR_POLYDEBRISFX_TAG);

	// Read in the properties for the ProxClassData record...

	if (m_buteMgr.Exist(FXBMGR_PROXCLASS_TAG))
	{
		PROJECTILECLASSDATA* pPCD = new PROXCLASSDATA;

		if (pPCD && pPCD->Init(m_buteMgr, FXBMGR_PROXCLASS_TAG))
		{
			m_ProjClassDataList.AddTail(pPCD);
		}
	}

	// Read in the properties for each projectile fx type...

	int nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_PROJECTILEFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		PROJECTILEFX* pPFX = new PROJECTILEFX;

		if (pPFX && pPFX->Init(m_buteMgr, s_aTagName))
		{
			pPFX->nId = nNum;
			m_ProjectileFXList.AddTail(pPFX);
		}
		else
		{
			delete pPFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_PROJECTILEFX_TAG, nNum);
	}

	// Read in the properties for each beam fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_BEAMFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		BEAMFX* pFX = new BEAMFX;

		if (pFX && pFX->Init(m_buteMgr, s_aTagName))
		{
			pFX->nId = nNum;
			m_BeamFXList.AddTail(pFX);
		}
		else
		{
			delete pFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_BEAMFX_TAG, nNum);
	}

	// Read in the properties for each fire fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_FIREFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		FIREFX* pFFX = new FIREFX;

		if (pFFX && pFFX->Init(m_buteMgr, s_aTagName))
		{
			pFFX->nId = nNum;
			m_FireFXList.AddTail(pFFX);
		}
		else
		{
			delete pFFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_FIREFX_TAG, nNum);
	}

	// Read in the properties for each particle explosion fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_PEXPLFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		PEXPLFX* pPEFX = new PEXPLFX;

		if (pPEFX && pPEFX->Init(m_buteMgr, s_aTagName))
		{
			pPEFX->nId = nNum;
			m_PExplFXList.AddTail(pPEFX);
		}
		else
		{
			delete pPEFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_PEXPLFX_TAG, nNum);
	}

	// Read in the properties for each dynamic light fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_DLIGHTFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		DLIGHTFX* pDLightFX = new DLIGHTFX;

		if (pDLightFX && pDLightFX->Init(m_buteMgr, s_aTagName))
		{
			pDLightFX->nId = nNum;
			m_DLightFXList.AddTail(pDLightFX);
		}
		else
		{
			delete pDLightFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_DLIGHTFX_TAG, nNum);
	}

	// Read in the properties for each sound fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_SOUNDFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		SOUNDFX* pFX = new SOUNDFX;

		if (pFX && pFX->Init(m_buteMgr, s_aTagName))
		{
			pFX->nId = nNum;
			m_SoundFXList.AddTail(pFX);
		}
		else
		{
			delete pFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_SOUNDFX_TAG, nNum);
	}

	// Read in the properties for each pusher fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_PUSHERFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		PUSHERFX* pFX = new PUSHERFX;

		if (pFX && pFX->Init(m_buteMgr, s_aTagName))
		{
			pFX->nId = nNum;
			m_PusherFXList.AddTail(pFX);
		}
		else
		{
			delete pFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_PUSHERFX_TAG, nNum);
	}

	// Read in the properties for each impact fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_IMPACTFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		IMPACTFX* pIFX = new IMPACTFX;

		if (pIFX && pIFX->Init(m_buteMgr, s_aTagName))
		{
			pIFX->nId = nNum;
			m_ImpactFXList.AddTail(pIFX);
		}
		else
		{
			delete pIFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_IMPACTFX_TAG, nNum);
	}

	// Read in the properties for each pv fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_PVFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		PVFX* pFX = new PVFX;

		if (pFX && pFX->Init(m_buteMgr, s_aTagName))
		{
			pFX->nId = nNum;
			m_PVFXList.AddTail(pFX);
		}
		else
		{
			delete pFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_PVFX_TAG, nNum);
	}

	// Read in the properties for each particle muzzle fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_PARTMUZZLEFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		CParticleMuzzleFX* pFX = new CParticleMuzzleFX;

		if (pFX && pFX->Init(m_buteMgr, s_aTagName))
		{
			pFX->nId = nNum;
			m_PartMuzzleFXList.AddTail(pFX);
		}
		else
		{
			delete pFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_PARTMUZZLEFX_TAG, nNum);
	}

	// Read in the properties for each muzzle fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_MUZZLEFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		CMuzzleFX* pFX = new CMuzzleFX;

		if (pFX && pFX->Init(m_buteMgr, s_aTagName))
		{
			pFX->nId = nNum;
			m_MuzzleFXList.AddTail(pFX);
		}
		else
		{
			delete pFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_MUZZLEFX_TAG, nNum);
	}

	// Read in the properties for each tracer fx type...

	nNum = 0;
	sprintf(s_aTagName, "%s%d", FXBMGR_TRACERFX_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		TRACERFX* pFX = new TRACERFX;

		if (pFX && pFX->Init(m_buteMgr, s_aTagName))
		{
			pFX->nId = nNum;
			m_TracerFXList.AddTail(pFX);
		}
		else
		{
			delete pFX;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", FXBMGR_TRACERFX_TAG, nNum);
	}

	// Free up the bute mgr's memory...

	m_buteMgr.Term();

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	IMPACTFX::IMPACTFX
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

IMPACTFX::IMPACTFX()
{
	nId		= FXBMGR_INVALID_ID;

	szName[0]	= '\0';
	szSound[0]	= '\0';
	szMark[0]	= '\0';

	nSoundRadius	= 0;
	nAISoundRadius	= 0;
	nFlags			= 0;
	fMarkScale		= 0.0f;
	fTintRampUp		= 0.0f;
	fTintRampDown	= 0.0f;
	fTintMaxTime	= 0.0f;
	fBlastTimeMin	= 0.0f;
	fBlastTimeMax	= 0.0f;
	fBlastFadeMin	= 0.0f;
	fBlastFadeMax	= 0.0f;
    bDoSurfaceFX    = LTFALSE;

	vTintColor.Init();
	vBlastColor.Init();

	pPusherFX		= LTNULL;

	nNumDebrisFXTypes = 0;
    int i;
    for (i=0; i < IMPACT_MAX_DEBRISFX_TYPES; i++)
	{
		aDebrisFXTypes[i] = FXBMGR_INVALID_ID;
	}

	nNumScaleFXTypes = 0;
	for (i=0; i < IMPACT_MAX_SCALEFX_TYPES; i++)
	{
		aScaleFXTypes[i] = FXBMGR_INVALID_ID;
	}

	nNumPExplFX = 0;
	for (i=0; i < IMPACT_MAX_PEXPLFX_TYPES; i++)
	{
		aPExplFXTypes[i] = FXBMGR_INVALID_ID;
	}

	nNumDLightFX = 0;
	for (i=0; i < IMPACT_MAX_DLIGHTFX_TYPES; i++)
	{
		aDLightFXTypes[i] = FXBMGR_INVALID_ID;
	}

	nNumPolyDebrisFX = 0;
	for (i=0; i < IMPACT_MAX_PDEBRISFX_TYPES; i++)
	{
		aPolyDebrisFXTypes[i] = FXBMGR_INVALID_ID;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	IMPACTFX::Init
//
//	PURPOSE:	Build the impact fx struct
//
// ----------------------------------------------------------------------- //

LTBOOL IMPACTFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_IMPACTFX_SOUND);
	if (!str.IsEmpty())
	{
		strncpy(szSound, (char*)(LPCSTR)str, ARRAY_LEN(szSound));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_IMPACTFX_MARK);
	if (!str.IsEmpty())
	{
		strncpy(szMark, (char*)(LPCSTR)str, ARRAY_LEN(szMark));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_IMPACTFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_IMPACTFX_PUSHERNAME);
	if (!str.IsEmpty())
	{
		pPusherFX = g_pFXButeMgr->GetPusherFX((char*)(LPCSTR)str);
	}

	nSoundRadius	= buteMgr.GetInt(aTagName, FXBMGR_IMPACTFX_SOUNDRADIUS);
	nAISoundRadius	= buteMgr.GetInt(aTagName, FXBMGR_IMPACTFX_AISOUNDRADIUS);

	// DIEHARD: GetFloat, not GetDouble
    fMarkScale      = buteMgr.GetFloat(aTagName, FXBMGR_IMPACTFX_MARKSCALE);
    fTintRampUp     = buteMgr.GetFloat(aTagName, FXBMGR_IMPACTFX_TINTRAMPUP);
    fTintRampDown   = buteMgr.GetFloat(aTagName, FXBMGR_IMPACTFX_TINTRAMPDOWN);
    fTintMaxTime    = buteMgr.GetFloat(aTagName, FXBMGR_IMPACTFX_TINTMAXTIME);
    fBlastTimeMin   = buteMgr.GetFloat(aTagName, FXBMGR_IMPACTFX_BLASTTIMEMIN);
    fBlastTimeMax   = buteMgr.GetFloat(aTagName, FXBMGR_IMPACTFX_BLASTTIMEMAX);
    fBlastFadeMin   = buteMgr.GetFloat(aTagName, FXBMGR_IMPACTFX_BLASTFADEMIN);
    fBlastFadeMax   = buteMgr.GetFloat(aTagName, FXBMGR_IMPACTFX_BLASTFADEMAX);

	vTintColor		= buteMgr.GetVector(aTagName, FXBMGR_IMPACTFX_TINTCOLOR);
	vTintColor /= 255.0f;

	vBlastColor		= buteMgr.GetVector(aTagName, FXBMGR_IMPACTFX_BLASTCOLOR);
	vBlastColor /= 255.0f;

    bDoSurfaceFX    = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_IMPACTFX_DOSURFACEFX);

	// DIEHARD: the debris names are counted from 0 and never read

	nNumDebrisFXTypes = 0;
	sprintf(s_aAttName, "%s%d", FXBMGR_IMPACTFX_DEBRISNAME, nNumDebrisFXTypes);

	// Build our scale fx types id array...

	nNumScaleFXTypes = 0;
	sprintf(s_aAttName, "%s%d", FXBMGR_IMPACTFX_SCALENAME, nNumScaleFXTypes);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumScaleFXTypes < IMPACT_MAX_SCALEFX_TYPES)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CScaleFX* pScaleFX = g_pFXButeMgr->GetScaleFX((char*)(LPCSTR)str);
			if (pScaleFX)
			{
				aScaleFXTypes[nNumScaleFXTypes] = pScaleFX->nId;
			}
		}

		nNumScaleFXTypes++;
		sprintf(s_aAttName, "%s%d", FXBMGR_IMPACTFX_SCALENAME, nNumScaleFXTypes);
	}

	// Build our particle explosion fx types id array...

	nNumPExplFX = 0;
	sprintf(s_aAttName, "%s%d", FXBMGR_IMPACTFX_PEXPLNAME, nNumPExplFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumPExplFX < IMPACT_MAX_PEXPLFX_TYPES)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			PEXPLFX* pPExplFX = g_pFXButeMgr->GetPExplFX((char*)(LPCSTR)str);
			if (pPExplFX)
			{
				aPExplFXTypes[nNumPExplFX] = pPExplFX->nId;
			}
		}

		nNumPExplFX++;
		sprintf(s_aAttName, "%s%d", FXBMGR_IMPACTFX_PEXPLNAME, nNumPExplFX);
	}

	// Build our dynamic light fx types id array...

	nNumDLightFX = 0;
	sprintf(s_aAttName, "%s%d", FXBMGR_IMPACTFX_DLIGHTNAME, nNumDLightFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumDLightFX < IMPACT_MAX_DLIGHTFX_TYPES)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			DLIGHTFX* pDLightFX = g_pFXButeMgr->GetDLightFX((char*)(LPCSTR)str);
			if (pDLightFX)
			{
				aDLightFXTypes[nNumDLightFX] = pDLightFX->nId;
			}
		}

		nNumDLightFX++;
		sprintf(s_aAttName, "%s%d", FXBMGR_IMPACTFX_DLIGHTNAME, nNumDLightFX);
	}

	// Build our poly debris fx types id array...

	nNumPolyDebrisFX = 0;
	sprintf(s_aAttName, "%s%d", FXBMGR_IMPACTFX_PDEBRISNAME, nNumPolyDebrisFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumPolyDebrisFX < IMPACT_MAX_PDEBRISFX_TYPES)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CPolyDebrisFX* pPolyDebrisFX = g_pFXButeMgr->GetPolyDebrisFX((char*)(LPCSTR)str);
			if (pPolyDebrisFX)
			{
				aPolyDebrisFXTypes[nNumPolyDebrisFX] = pPolyDebrisFX->nId;
			}
		}

		nNumPolyDebrisFX++;
		sprintf(s_aAttName, "%s%d", FXBMGR_IMPACTFX_PDEBRISNAME, nNumPolyDebrisFX);
	}

	nFlags = 0;

	if (buteMgr.GetInt(aTagName, FXBMGR_IMPACTFX_CREATEMARK))
	{
		nFlags |= WFX_MARK;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_IMPACTFX_SCREENTINT))
	{
		nFlags |= WFX_TINTSCREEN;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_IMPACTFX_BLASTMARK))
	{
		nFlags |= WFX_BLASTMARK;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_IMPACTFX_IMPACTONSKY))
	{
		nFlags |= WFX_IMPACTONSKY;
	}

    return LTTRUE;
}

LTBOOL PEXPLFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	nNumPerPuff		= buteMgr.GetInt(aTagName, FXBMGR_PEXPLFX_NUMPERPUFF);
	nNumEmitters	= buteMgr.GetInt(aTagName, FXBMGR_PEXPLFX_NUMEMITTERS);
	nNumSteps		= buteMgr.GetInt(aTagName, FXBMGR_PEXPLFX_NUMSTEPS);

    bCreateDebris   = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_PEXPLFX_CREATEDEBRIS);
    bRotateDebris   = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_PEXPLFX_ROTATEDEBRIS);
    bIgnoreWind     = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_PEXPLFX_IGNOREWIND);
    bDoBubbles      = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_PEXPLFX_DOBUBBLES);
    bAdditive       = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_PEXPLFX_ADDITIVE);
    bMultiply       = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_PEXPLFX_MULTIPLY);

    fLifeTime       = buteMgr.GetFloat(aTagName, FXBMGR_PEXPLFX_LIFETIME);
    fFadeTime       = buteMgr.GetFloat(aTagName, FXBMGR_PEXPLFX_FADETIME);
    fOffsetTime     = buteMgr.GetFloat(aTagName, FXBMGR_PEXPLFX_OFFSETTIME);
    fRadius         = buteMgr.GetFloat(aTagName, FXBMGR_PEXPLFX_RADIUS);
    fGravity        = buteMgr.GetFloat(aTagName, FXBMGR_PEXPLFX_GRAVITY);

	vPosOffset		= buteMgr.GetVector(aTagName, FXBMGR_PEXPLFX_POSOFFSET);
	vColor1			= buteMgr.GetVector(aTagName, FXBMGR_PEXPLFX_COLOR1);
	vColor2			= buteMgr.GetVector(aTagName, FXBMGR_PEXPLFX_COLOR2);
	vMinVel			= buteMgr.GetVector(aTagName, FXBMGR_PEXPLFX_MINVEL);
	vMaxVel			= buteMgr.GetVector(aTagName, FXBMGR_PEXPLFX_MAXVEL);
	vMinDriftVel	= buteMgr.GetVector(aTagName, FXBMGR_PEXPLFX_MINDRIFTVEL);
	vMaxDriftVel	= buteMgr.GetVector(aTagName, FXBMGR_PEXPLFX_MAXDRIFTVEL);

	CString str = buteMgr.GetString(aTagName, FXBMGR_PEXPLFX_FILE);
	if (!str.IsEmpty())
	{
		strncpy(szFile, (char*)(LPCSTR)str, ARRAY_LEN(szFile));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_PEXPLFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

    return LTTRUE;
}

LTBOOL DLIGHTFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

    fMinRadius      = buteMgr.GetFloat(aTagName, FXBMGR_DLIGHTFX_MINRADIUS);
    fMaxRadius      = buteMgr.GetFloat(aTagName, FXBMGR_DLIGHTFX_MAXRADIUS);
    fMinTime        = buteMgr.GetFloat(aTagName, FXBMGR_DLIGHTFX_MINTIME);
    fMaxTime        = buteMgr.GetFloat(aTagName, FXBMGR_DLIGHTFX_MAXTIME);
    fRampUpTime     = buteMgr.GetFloat(aTagName, FXBMGR_DLIGHTFX_RAMPUPTIME);
    fRampDownTime   = buteMgr.GetFloat(aTagName, FXBMGR_DLIGHTFX_RAMPDOWNTIME);

	vColor			= buteMgr.GetVector(aTagName, FXBMGR_DLIGHTFX_COLOR);
	vColor /= 255.0f;

	CString str = buteMgr.GetString(aTagName, FXBMGR_DLIGHTFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

    return LTTRUE;
}

LTBOOL FIREFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_FIREFX_SHELLMODEL);
	if (!str.IsEmpty())
	{
		strncpy(szShellModel, (char*)(LPCSTR)str, ARRAY_LEN(szShellModel));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_FIREFX_SHELLSKIN);
	if (!str.IsEmpty())
	{
		strncpy(szShellSkin, (char*)(LPCSTR)str, ARRAY_LEN(szShellSkin));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_FIREFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

	vShellScale = buteMgr.GetVector(aTagName, FXBMGR_FIREFX_SHELLSCALE);

	nFlags = 0;

	if (buteMgr.GetInt(aTagName, FXBMGR_FIREFX_MUZZLESMOKE))
	{
		nFlags |= WFX_MUZZLE;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_FIREFX_EJECTSHELLS))
	{
		nFlags |= WFX_SHELL;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_FIREFX_MUZZLELIGHT))
	{
		nFlags |= WFX_LIGHT;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_FIREFX_FIRESOUND))
	{
		nFlags |= WFX_FIRESOUND;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_FIREFX_EXITMARK))
	{
		nFlags |= WFX_EXITMARK;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_FIREFX_EXITDEBRIS))
	{
		nFlags |= WFX_EXITDEBRIS;
	}

	// Build our beam fx array...

	nNumBeamFX = 0;
	sprintf(s_aAttName, "%s%d", FXBMGR_FIREFX_BEAMFXNAME, nNumBeamFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumBeamFX < IMPACT_MAX_PDEBRISFX_TYPES)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			BEAMFX* pFX = g_pFXButeMgr->GetBeamFX((char*)(LPCSTR)str);
			if (pFX)
			{
				pBeamFX[nNumBeamFX] = pFX;
			}
		}

		nNumBeamFX++;
		sprintf(s_aAttName, "%s%d", FXBMGR_FIREFX_BEAMFXNAME, nNumBeamFX);
	}

    return LTTRUE;
}

// Die Hard's PROJECTILEFX constructor: NOLF's without nSmokeTrailType
PROJECTILEFX::PROJECTILEFX()
{
	nId		= FXBMGR_INVALID_ID;

	szName[0]			= '\0';
	szFlareSprite[0]	= '\0';
	szSound[0]			= '\0';
	szClass[0]			= '\0';
	szModel[0]			= '\0';
	szSkin[0]			= '\0';

	nAltVelocity	= 0;
	nVelocity		= 0;
	nFlags			= 0;
	nLightRadius	= 0;
	nSoundRadius	= 0;
	fLifeTime		= 0.0f;
	fFlareScale		= 0.0f;
	dwObjectFlags	= 0;

    pClassData      = LTNULL;

	vLightColor.Init();
	vModelScale.Init();
}

LTBOOL PROJECTILEFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_PROJECTILEFX_FLARESPRITE);
	if (!str.IsEmpty())
	{
		strncpy(szFlareSprite, (char*)(LPCSTR)str, ARRAY_LEN(szFlareSprite));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_PROJECTILEFX_SOUND);
	if (!str.IsEmpty())
	{
		strncpy(szSound, (char*)(LPCSTR)str, ARRAY_LEN(szSound));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_PROJECTILEFX_CLASS);
	if (!str.IsEmpty())
	{
		strncpy(szClass, (char*)(LPCSTR)str, ARRAY_LEN(szClass));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_PROJECTILEFX_CLASSDATA);
	if (!str.IsEmpty())
	{
		pClassData = g_pFXButeMgr->GetProjectileClassData((char*)(LPCSTR)str);
	}

	str = buteMgr.GetString(aTagName, FXBMGR_PROJECTILEFX_MODEL);
	if (!str.IsEmpty())
	{
		strncpy(szModel, (char*)(LPCSTR)str, ARRAY_LEN(szModel));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_PROJECTILEFX_SKIN);
	if (!str.IsEmpty())
	{
		strncpy(szSkin, (char*)(LPCSTR)str, ARRAY_LEN(szSkin));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_PROJECTILEFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

	nAltVelocity	= buteMgr.GetInt(aTagName, FXBMGR_PROJECTILEFX_ALTVELOCITY);
	nVelocity		= buteMgr.GetInt(aTagName, FXBMGR_PROJECTILEFX_VELOCITY);
	nLightRadius	= buteMgr.GetInt(aTagName, FXBMGR_PROJECTILEFX_LIGHTRADIUS);
	nSoundRadius	= buteMgr.GetInt(aTagName, FXBMGR_PROJECTILEFX_SOUNDRADIUS);
    fLifeTime       = buteMgr.GetFloat(aTagName, FXBMGR_PROJECTILEFX_LIFETIME);
    fFlareScale     = buteMgr.GetFloat(aTagName, FXBMGR_PROJECTILEFX_FLARESCALE);

	vLightColor	= buteMgr.GetVector(aTagName, FXBMGR_PROJECTILEFX_LIGHTCOLOR);
	vLightColor /= 255.0f;

	vModelScale	= buteMgr.GetVector(aTagName, FXBMGR_PROJECTILEFX_MODELSCALE);

	dwObjectFlags = 0;

	if (buteMgr.GetInt(aTagName, FXBMGR_PROJECTILEFX_GRAVITY))
	{
		dwObjectFlags |= FLAG_GRAVITY;
	}

	nFlags = 0;

	if (buteMgr.GetInt(aTagName, FXBMGR_PROJECTILEFX_SMOKETRAIL))
	{
		nFlags |= PFX_SMOKETRAIL;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_PROJECTILEFX_FLARE))
	{
		nFlags |= PFX_FLARE;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_PROJECTILEFX_LIGHT))
	{
		nFlags |= PFX_LIGHT;
	}

	if (buteMgr.GetInt(aTagName, FXBMGR_PROJECTILEFX_FLYSOUND))
	{
		nFlags |= PFX_FLYSOUND;
	}


    return LTTRUE;
}

LTBOOL PROXCLASSDATA::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;
    if (!PROJECTILECLASSDATA::Init(buteMgr, aTagName)) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_PROXCLASS_ARMSND);
	if (!str.IsEmpty())
	{
		strncpy(szArmSound, (char*)(LPCSTR)str, ARRAY_LEN(szArmSound));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_PROXCLASS_ACTSND);
	if (!str.IsEmpty())
	{
		strncpy(szActivateSound, (char*)(LPCSTR)str, ARRAY_LEN(szActivateSound));
	}

	nActivateRadius		= buteMgr.GetInt(aTagName, FXBMGR_PROXCLASS_ACTRADIUS);
	nArmSndRadius		= buteMgr.GetInt(aTagName, FXBMGR_PROXCLASS_ARMSNDRADIUS);
	nActivateSndRadius	= buteMgr.GetInt(aTagName, FXBMGR_PROXCLASS_ACTSNDRADIUS);

    fArmDelay       = buteMgr.GetFloat(aTagName, FXBMGR_PROXCLASS_ARMDELAY);
    fActivateDelay  = buteMgr.GetFloat(aTagName, FXBMGR_PROXCLASS_ACTDELAY);

    return LTTRUE;
}

LTBOOL PVFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_PVFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_PVFX_SOCKET);
	if (!str.IsEmpty())
	{
		strncpy(szSocket, (char*)(LPCSTR)str, ARRAY_LEN(szSocket));
	}


	// Build our scale fx types id array...

	nNumScaleFXTypes = 0;
	sprintf(s_aAttName, "%s%d", FXBMGR_PVFX_SCALENAME, nNumScaleFXTypes);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumScaleFXTypes < PV_MAX_SCALEFX_TYPES)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			CScaleFX* pScaleFX = g_pFXButeMgr->GetScaleFX((char*)(LPCSTR)str);
			if (pScaleFX)
			{
				aScaleFXTypes[nNumScaleFXTypes] = pScaleFX->nId;
			}
		}

		nNumScaleFXTypes++;
		sprintf(s_aAttName, "%s%d", FXBMGR_PVFX_SCALENAME, nNumScaleFXTypes);
	}


	// Build our dynamic light fx types id array...

	nNumDLightFX = 0;
	sprintf(s_aAttName, "%s%d", FXBMGR_PVFX_DLIGHTNAME, nNumDLightFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumDLightFX < PV_MAX_DLIGHTFX_TYPES)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			DLIGHTFX* pDLightFX = g_pFXButeMgr->GetDLightFX((char*)(LPCSTR)str);
			if (pDLightFX)
			{
				aDLightFXTypes[nNumDLightFX] = pDLightFX->nId;
			}
		}

		nNumDLightFX++;
		sprintf(s_aAttName, "%s%d", FXBMGR_PVFX_DLIGHTNAME, nNumDLightFX);
	}

	// Build our sound fx types id array...

	nNumSoundFX = 0;
	sprintf(s_aAttName, "%s%d", FXBMGR_PVFX_SOUNDNAME, nNumSoundFX);

	while (buteMgr.Exist(aTagName, s_aAttName) && nNumSoundFX < PV_MAX_SOUNDFX_TYPES)
	{
		str = buteMgr.GetString(aTagName, s_aAttName);
		if (!str.IsEmpty())
		{
			SOUNDFX* pFX = g_pFXButeMgr->GetSoundFX((char*)(LPCSTR)str);
			if (pFX)
			{
				aSoundFXTypes[nNumSoundFX] = pFX->nId;
			}
		}

		nNumSoundFX++;
		sprintf(s_aAttName, "%s%d", FXBMGR_PVFX_SOUNDNAME, nNumSoundFX);
	}

    return LTTRUE;
}

LTBOOL CParticleMuzzleFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_PARTMUZZLEFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_PARTMUZZLEFX_FILE);
	if (!str.IsEmpty())
	{
		strncpy(szFile, (char*)(LPCSTR)str, ARRAY_LEN(szFile));
	}

    fLength         = buteMgr.GetFloat(aTagName, FXBMGR_PARTMUZZLEFX_LENGTH);
    fDuration       = buteMgr.GetFloat(aTagName, FXBMGR_PARTMUZZLEFX_DURATION);
    fRadius         = buteMgr.GetFloat(aTagName, FXBMGR_PARTMUZZLEFX_RADIUS);
    fMaxScale       = buteMgr.GetFloat(aTagName, FXBMGR_PARTMUZZLEFX_MAXSCALE);
	nNumParticles	= buteMgr.GetInt(aTagName, FXBMGR_PARTMUZZLEFX_NUMBER);

    bAdditive       = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_PARTMUZZLEFX_ADDITIVE);
    bMultiply       = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_PARTMUZZLEFX_MULTIPLY);

	vColor1			= buteMgr.GetVector(aTagName, FXBMGR_PARTMUZZLEFX_COLOR1);
	vColor2			= buteMgr.GetVector(aTagName, FXBMGR_PARTMUZZLEFX_COLOR2);

    return LTTRUE;
}

LTBOOL CMuzzleFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_MUZZLEFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_MUZZLEFX_PMUZZLEFXNAME);
	if (!str.IsEmpty())
	{
		pPMuzzleFX = g_pFXButeMgr->GetParticleMuzzleFX((char*)(LPCSTR)str);
	}

	str = buteMgr.GetString(aTagName, FXBMGR_MUZZLEFX_SCALEFXNAME);
	if (!str.IsEmpty())
	{
		pScaleFX = g_pFXButeMgr->GetScaleFX((char*)(LPCSTR)str);
	}

	str = buteMgr.GetString(aTagName, FXBMGR_MUZZLEFX_DLIGHTFXNAME);
	if (!str.IsEmpty())
	{
		pDLightFX = g_pFXButeMgr->GetDLightFX((char*)(LPCSTR)str);
	}

    fDuration = buteMgr.GetFloat(aTagName, FXBMGR_MUZZLEFX_DURATION);

    return LTTRUE;
}

LTBOOL TRACERFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_TRACERFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_TRACERFX_TEXTURE);
	if (!str.IsEmpty())
	{
		strncpy(szTexture, (char*)(LPCSTR)str, ARRAY_LEN(szTexture));
	}

	nFrequency		= buteMgr.GetInt(aTagName, FXBMGR_TRACERFX_FREQUENCY);
    fVelocity       = buteMgr.GetFloat(aTagName, FXBMGR_TRACERFX_VELOCITY);
    fWidth          = buteMgr.GetFloat(aTagName, FXBMGR_TRACERFX_WIDTH);
    fInitialAlpha   = buteMgr.GetFloat(aTagName, FXBMGR_TRACERFX_INITIALALPHA);
    fFinalAlpha     = buteMgr.GetFloat(aTagName, FXBMGR_TRACERFX_FINALALPHA);
	vColor			= buteMgr.GetVector(aTagName, FXBMGR_TRACERFX_COLOR);

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	BEAMFX::Init
//
//	PURPOSE:	Build the beam fx struct
//
// ----------------------------------------------------------------------- //

LTBOOL BEAMFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_BEAMFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_BEAMFX_TEXTURE);
	if (!str.IsEmpty())
	{
		strncpy(szTexture, (char*)(LPCSTR)str, ARRAY_LEN(szTexture));
	}

	// DIEHARD: GetFloat, not GetDouble
    fDuration       = buteMgr.GetFloat(aTagName, FXBMGR_BEAMFX_DURATION);
    fWidth          = buteMgr.GetFloat(aTagName, FXBMGR_BEAMFX_WIDTH);
    fInitialAlpha   = buteMgr.GetFloat(aTagName, FXBMGR_BEAMFX_INITIALALPHA);
    fFinalAlpha     = buteMgr.GetFloat(aTagName, FXBMGR_BEAMFX_FINALALPHA);
	vColor			= buteMgr.GetVector(aTagName, FXBMGR_BEAMFX_COLOR);
    bAlignUp        = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_BEAMFX_ALIGNUP);
    bAlignFlat      = (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_BEAMFX_ALIGNFLAT);

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	SOUNDFX::Init
//
//	PURPOSE:	Build the sound fx struct
//
// ----------------------------------------------------------------------- //

LTBOOL SOUNDFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_SOUNDFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

	str = buteMgr.GetString(aTagName, FXBMGR_SOUNDFX_FILE);
	if (!str.IsEmpty())
	{
		strncpy(szFile, (char*)(LPCSTR)str, ARRAY_LEN(szFile));
	}

    fRadius     = buteMgr.GetFloat(aTagName, FXBMGR_SOUNDFX_RADIUS);
    fPitchShift	= buteMgr.GetFloat(aTagName, FXBMGR_SOUNDFX_PITCHSHIFT);
    bLoop		= (LTBOOL) buteMgr.GetInt(aTagName, FXBMGR_SOUNDFX_LOOP);

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PUSHERFX::Init
//
//	PURPOSE:	Build the pusher fx struct
//
// ----------------------------------------------------------------------- //

LTBOOL PUSHERFX::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	CString str = buteMgr.GetString(aTagName, FXBMGR_PUSHERFX_NAME);
	if (!str.IsEmpty())
	{
		strncpy(szName, (char*)(LPCSTR)str, ARRAY_LEN(szName));
	}

    fRadius		= buteMgr.GetFloat(aTagName, FXBMGR_PUSHERFX_RADIUS);
    fStartDelay = buteMgr.GetFloat(aTagName, FXBMGR_PUSHERFX_STARTDELAY);
    fDuration	= buteMgr.GetFloat(aTagName, FXBMGR_PUSHERFX_DURATION);
    fStrength	= buteMgr.GetFloat(aTagName, FXBMGR_PUSHERFX_STRENGTH);

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CFXButeMgr::CreateScaleFX()
//
//	PURPOSE:	Create a scale fx
//
// ----------------------------------------------------------------------- //

CSpecialFX* CFXButeMgr::CreateScaleFX(CScaleFX* pScaleFX, LTVector vPos,
                                     LTVector vDir, LTVector* pvSurfaceNormal,
                                     LTRotation* prRot, CBaseScaleFX* pFX)
{
    if (!pScaleFX || !pScaleFX->szFile[0]) return LTNULL;

	// Create scale fx...

	BSCREATESTRUCT scale;
	scale.dwFlags = FLAG_VISIBLE | FLAG_NOLIGHT; // | FLAG_NOGLOBALLIGHTSCALE;

	if (prRot)
	{
		scale.rRot = *prRot;
	}

	// Set up fx flags...

	if (pScaleFX->eType == SCALEFX_SPRITE)
	{
		if (pScaleFX->bAlignToSurface && pvSurfaceNormal)
		{
			scale.dwFlags |= FLAG_ROTATEABLESPRITE;
            g_pLTClient->AlignRotation(&(scale.rRot), pvSurfaceNormal, LTNULL);
		}
		else if (!pScaleFX->bReallyClose)
		{
			// We want FLAG_REALLYCLOSE to override the default
			// FLAG_SPRITEBIAS...

			scale.dwFlags |= FLAG_SPRITEBIAS;
		}

		if (pScaleFX->bNoZ)
		{
			scale.dwFlags |= FLAG_SPRITE_NOZ;
		}

		if (pScaleFX->bRotate)
		{
			scale.dwFlags |= FLAG_ROTATEABLESPRITE;
		}
	}
	else
	{
		scale.bChromakey = pScaleFX->bChromakey;
	}

	if (pScaleFX->bReallyClose)
	{
		scale.dwFlags |= FLAG_REALLYCLOSE;

		// Get the position into camera-relative space...

		// DIEHARD: the shell's camera, with no interface camera
		HOBJECT hCam = DieHard_GetCamera();

        LTVector vOffset;
        g_pLTClient->GetObjectPos(hCam, &vOffset);

		vPos -= vOffset;
	}

	// Adjust the position based on the offsets...

	scale.vPos = vPos + (vDir * pScaleFX->fDirOffset);

	if (pScaleFX->fDirROffset || pScaleFX->fDirUOffset)
	{
        LTRotation rTempRot;
		rTempRot.Init();
        LTVector vUp(0, 1, 0), vR, vF, vU;
        g_pLTClient->AlignRotation(&rTempRot, &vDir, &vUp);
        g_pLTClient->GetRotationVectors(&rTempRot, &vU, &vR, &vF);

		scale.vPos += (vR * pScaleFX->fDirROffset);
		scale.vPos += (vU * pScaleFX->fDirUOffset);
	}

	scale.pFilename			= pScaleFX->szFile;
	scale.pSkin				= pScaleFX->szSkin;
	scale.vVel				= pScaleFX->vVel;
	scale.vInitialScale		= pScaleFX->vInitialScale;
	scale.vFinalScale		= pScaleFX->vFinalScale;
	scale.vInitialColor		= pScaleFX->vInitialColor;
	scale.vFinalColor		= pScaleFX->vFinalColor;
	scale.bUseUserColors	= pScaleFX->bUseColors;
	scale.fLifeTime			= pScaleFX->fLifeTime;
	scale.fInitialAlpha		= pScaleFX->fInitialAlpha;
	scale.fFinalAlpha		= pScaleFX->fFinalAlpha;
	scale.bLoop				= pScaleFX->bLoop;
	scale.fDelayTime		= pScaleFX->fDelayTime;
	scale.bAdditive			= pScaleFX->bAdditive;
	scale.bMultiply			= pScaleFX->bMultiply;
	scale.nType				= (pScaleFX->eType == SCALEFX_MODEL) ? OT_MODEL : OT_SPRITE;
    scale.bUseUserColors    = LTTRUE;
	scale.bFaceCamera		= pScaleFX->bFaceCamera;
	scale.nRotationAxis		= pScaleFX->nRotationAxis;
	scale.bRotate			= pScaleFX->bRotate;
	scale.fMinRotateVel		= pScaleFX->fMinRotVel;
	scale.fMaxRotateVel		= pScaleFX->fMaxRotVel;

	if (!pFX)
	{
		CSFXMgr* psfxMgr = DieHard_GetSFXMgr();
		CSpecialFX* pNewFX = psfxMgr->CreateSFX(SFX_SCALE_ID, &scale, LTNULL, LTNULL);
		if (pNewFX)
		{
			pNewFX->Update();
		}

		return pNewFX;
	}
	else
	{
		pFX->Init(&scale);
        pFX->CreateObject(g_pLTClient);
	}

	return pFX;
}

