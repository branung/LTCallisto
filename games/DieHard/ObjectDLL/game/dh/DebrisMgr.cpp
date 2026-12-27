// Die Hard's copy of NOLF's DebrisMgr.cpp, with Die Hard's edits marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : DebrisMgr.cpp
//
// PURPOSE : DebrisMgr - Implementation
//
// CREATED : 3/17/2000
//
// (c) 2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhbute.h"	// DIEHARD: Die Hard's CButeMgr and CGameButeMgr (not stdafx.h)
#include <crtdbg.h>
#include "DebrisMgr.h"

// DIEHARD: from CommonUtilities.h, which reaches every NOLF manager header
#define ARRAY_LEN(array) (sizeof((array)) / sizeof((array)[0]))
int GetRandom(int lo, int hi);
float GetRandom(float min, float max);

#define DEBRISMGR_DEBRIS_TAG					"Debris"

#define DEBRISMGR_DEBRIS_NAME					"Name"
#define DEBRISMGR_DEBRIS_SURFACEID				"SurfaceId"
#define DEBRISMGR_DEBRIS_MINSCALE				"MinScale"
#define DEBRISMGR_DEBRIS_MAXSCALE				"MaxScale"
#define DEBRISMGR_DEBRIS_MINVEL					"MinVel"
#define DEBRISMGR_DEBRIS_MAXVEL					"MaxVel"
#define DEBRISMGR_DEBRIS_MINDOFFSET				"MinDebrisOffset"
#define DEBRISMGR_DEBRIS_MAXDOFFSET				"MaxDebrisOffset"
#define DEBRISMGR_DEBRIS_MINLIFETIME			"MinLifetime"
#define DEBRISMGR_DEBRIS_MAXLIFETIME			"MaxLifetime"
#define DEBRISMGR_DEBRIS_FADETIME				"Fadetime"
#define DEBRISMGR_DEBRIS_NUMBER					"Number"
#define DEBRISMGR_DEBRIS_ROTATE					"Rotate"
#define DEBRISMGR_DEBRIS_MINBOUNCE				"MinBounce"
#define DEBRISMGR_DEBRIS_MAXBOUNCE				"MaxBounce"
#define DEBRISMGR_DEBRIS_GRAVITYSCALE			"GravityScale"
#define DEBRISMGR_DEBRIS_MODEL					"Model"
#define DEBRISMGR_DEBRIS_SKIN					"Skin"
#define DEBRISMGR_DEBRIS_ALPHA					"Alpha"
#define DEBRISMGR_DEBRIS_BOUNCESND				"BounceSnd"
#define DEBRISMGR_DEBRIS_EXPLODESND				"ExplodeSnd"

static char s_aTagName[30];
static char s_aAttName[100];

// Global pointer to surface mgr...

CDebrisMgr* g_pDebrisMgr = LTNULL;


#ifndef _CLIENTBUILD

// Plugin statics
CDebrisMgr CDebrisMgrPlugin::sm_DebrisMgr;

#endif // _CLIENTBUILD


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgr::CDebrisMgr
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CDebrisMgr::CDebrisMgr()
{
    m_DebrisList.Init(LTTRUE);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgr::~CDebrisMgr
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CDebrisMgr::~CDebrisMgr()
{
	// DIEHARD: Term's body inline
    g_pDebrisMgr = LTNULL;

	m_DebrisList.Clear();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgr::Init()
//
//	PURPOSE:	Init mgr
//
// ----------------------------------------------------------------------- //

// DIEHARD: the file only, and g_pDebrisMgr is set before the parse
LTBOOL CDebrisMgr::Init(const char* szAttributeFile)
{
    if (g_pDebrisMgr || !szAttributeFile) return LTFALSE;

	g_pDebrisMgr = this;

    if (!Parse(szAttributeFile)) return LTFALSE;


	// Read in the properties for each debis record...

	int nNum = 0;
	sprintf(s_aTagName, "%s%d", DEBRISMGR_DEBRIS_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		DEBRIS* pDebris = new DEBRIS;

		if (pDebris && pDebris->Init(m_buteMgr, s_aTagName))
		{
			pDebris->nId = nNum;
			m_DebrisList.AddTail(pDebris);
		}
		else
		{
			delete pDebris;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, "%s%d", DEBRISMGR_DEBRIS_TAG, nNum);
	}

	// DIEHARD: the bute data is freed once read, as CAttachButeMgr::Init does
	m_buteMgr.Term();

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgr::GetDebris
//
//	PURPOSE:	Get the specified debris record
//
// ----------------------------------------------------------------------- //

DEBRIS* CDebrisMgr::GetDebris(uint8 nId)
{
    DEBRIS** pCur  = LTNULL;

	pCur = m_DebrisList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nId)
		{
			return *pCur;
		}

		pCur = m_DebrisList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgr::GetDebris
//
//	PURPOSE:	Get the specified debris record
//
// ----------------------------------------------------------------------- //

DEBRIS* CDebrisMgr::GetDebris(char* pName)
{
    if (!pName) return LTNULL;

    DEBRIS** pCur  = LTNULL;

	pCur = m_DebrisList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_DebrisList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgr::Term()
//
//	PURPOSE:	Clean up.
//
// ----------------------------------------------------------------------- //

void CDebrisMgr::Term()
{
    g_pDebrisMgr = LTNULL;

	m_DebrisList.Clear();
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgr::CacheAll
//
//	PURPOSE:	Cache all the debris related resources
//
// ----------------------------------------------------------------------- //

void CDebrisMgr::CacheAll()
{
#ifndef _CLIENTBUILD  // Server-side only

	// Cache all the debris data...

    DEBRIS** pCurDebris  = LTNULL;
	pCurDebris = m_DebrisList.GetItem(TLIT_FIRST);

	while (pCurDebris)
	{
		if (*pCurDebris)
		{
			(*pCurDebris)->Cache(this);
		}

		pCurDebris = m_DebrisList.GetItem(TLIT_NEXT);
	}

#endif
}


#if defined(_CLIENTBUILD)

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgr::CreateDebris
//
//	PURPOSE:	Create the specified debris object
//
// ----------------------------------------------------------------------- //

HOBJECT CDebrisMgr::CreateDebris(uint8 nDebrisId, LTVector vPos)
{
	DEBRIS* pDebris = GetDebris(nDebrisId);
    if (!pDebris) return LTNULL;

	if (pDebris->nNumModels < 1 || !pDebris->szModel[0][0] ||
        !pDebris->szSkin[0]) return LTNULL;

    LTVector vScale(1.0f, 1.0f, 1.0f);
	vScale *= GetRandom(pDebris->fMinScale, pDebris->fMaxScale);

	int nIndex = GetRandom(0, pDebris->nNumModels - 1);
	char* pFilename = pDebris->szModel[nIndex];

    if (!pFilename) return LTNULL;

	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

	createStruct.m_ObjectType = OT_MODEL;
	SAFE_STRCPY(createStruct.m_Filename, pFilename);
	SAFE_STRCPY(createStruct.m_SkinName, pDebris->szSkin);
	createStruct.m_Flags = FLAG_VISIBLE; // | FLAG_NOLIGHT;
	createStruct.m_Pos = vPos;

    HOBJECT hObj = g_pLTClient->CreateObject(&createStruct);

	//Add code to set alpha!!!!
	//TO DO!!!


    g_pLTClient->SetObjectScale(hObj, &vScale);

	return hObj;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgr::GetExplodeSound
//
//	PURPOSE:	Get an explode sound
//
// ----------------------------------------------------------------------- //

char* CDebrisMgr::GetExplodeSound(uint8 nDebrisId)
{
	DEBRIS* pDebris = GetDebris(nDebrisId);
    if (!pDebris || !pDebris->szExplodeSnd[0][0]) return LTNULL;

	int nIndex = GetRandom(0, pDebris->nNumExplodeSnds - 1);
	return pDebris->szExplodeSnd[nIndex];
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgr::GetBounceSound
//
//	PURPOSE:	Get a bounce sound
//
// ----------------------------------------------------------------------- //

char* CDebrisMgr::GetBounceSound(uint8 nDebrisId)
{
	DEBRIS* pDebris = GetDebris(nDebrisId);
    if (!pDebris || !pDebris->szBounceSnd[0][0]) return LTNULL;

	int nIndex = GetRandom(0, pDebris->nNumBounceSnds - 1);
	return pDebris->szBounceSnd[nIndex];
}


#endif  // _CLIENTBUILD




// ----------------------------------------------------------------------- //
//
//	ROUTINE:	DEBRIS::DEBRIS
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

DEBRIS::DEBRIS()
{
	nId				= 0;
	eSurfaceType	= ST_UNKNOWN;
	fMinScale		= 1.0f;
	fMaxScale		= 1.0f;
	fMinLifetime	= 0.0f;
	fMaxLifetime	= 0.0f;
	fFadetime		= 0.0f;
	fGravityScale	= 1.0f;
	fAlpha			= 1.0f;

	vMinVel.Init();
	vMaxVel.Init();
	vMinDOffset.Init();
	vMaxDOffset.Init();

	nNumber			= 0;
    bRotate         = LTFALSE;

	nNumModels		= 0;
    int i;
    for (i=0; i < DEBRIS_MAX_MODELS; i++)
	{
		szModel[i]	= LTNULL;
	}

	nNumBounceSnds	= 0;
	for (i=0; i < DEBRIS_MAX_BOUNCE_SNDS; i++)
	{
		szBounceSnd[i]	= LTNULL;
	}

	nNumExplodeSnds	= 0;
	for (i=0; i < DEBRIS_MAX_EXPLODE_SNDS; i++)
	{
		szExplodeSnd[i]	= LTNULL;
	}

	szName	= LTNULL;
	szSkin	= LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	DEBRIS::Init
//
//	PURPOSE:	Build the surface struct
//
// ----------------------------------------------------------------------- //

// DIEHARD: strings are the bute manager's pointers.
// A model slot is read only when its key exists, the sound slots always.
LTBOOL DEBRIS::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	fMinScale	 = buteMgr.GetFloat(aTagName, DEBRISMGR_DEBRIS_MINSCALE);
	fMaxScale	 = buteMgr.GetFloat(aTagName, DEBRISMGR_DEBRIS_MAXSCALE);
	fMinLifetime = buteMgr.GetFloat(aTagName, DEBRISMGR_DEBRIS_MINLIFETIME);
	fMaxLifetime = buteMgr.GetFloat(aTagName, DEBRISMGR_DEBRIS_MAXLIFETIME);
	fFadetime	 = buteMgr.GetFloat(aTagName, DEBRISMGR_DEBRIS_FADETIME);
	fGravityScale = buteMgr.GetFloat(aTagName, DEBRISMGR_DEBRIS_GRAVITYSCALE);
	fAlpha		  = buteMgr.GetFloat(aTagName, DEBRISMGR_DEBRIS_ALPHA);

	vMinVel		 = buteMgr.GetVector(aTagName, DEBRISMGR_DEBRIS_MINVEL);
	vMaxVel		 = buteMgr.GetVector(aTagName, DEBRISMGR_DEBRIS_MAXVEL);
	vMinDOffset	 = buteMgr.GetVector(aTagName, DEBRISMGR_DEBRIS_MINDOFFSET);
	vMaxDOffset	 = buteMgr.GetVector(aTagName, DEBRISMGR_DEBRIS_MAXDOFFSET);

	nNumber		 = buteMgr.GetInt(aTagName, DEBRISMGR_DEBRIS_NUMBER);
	nMinBounce	 = buteMgr.GetInt(aTagName, DEBRISMGR_DEBRIS_MINBOUNCE);
	nMaxBounce	 = buteMgr.GetInt(aTagName, DEBRISMGR_DEBRIS_MAXBOUNCE);

	eSurfaceType = (SurfaceType) buteMgr.GetInt(aTagName, DEBRISMGR_DEBRIS_SURFACEID);
    bRotate      = (LTBOOL) buteMgr.GetInt(aTagName, DEBRISMGR_DEBRIS_ROTATE);

	szName = (char*)buteMgr.GetString(aTagName, DEBRISMGR_DEBRIS_NAME);
	szSkin = (char*)buteMgr.GetString(aTagName, DEBRISMGR_DEBRIS_SKIN);

    int i;
    for (i=1; i <= DEBRIS_MAX_MODELS; i++)
	{
		sprintf(s_aAttName, "%s%d", DEBRISMGR_DEBRIS_MODEL, i);

		if (buteMgr.Exist(aTagName, s_aAttName))
		{
			szModel[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
			nNumModels++;
		}
	}

	for (i=1; i <= DEBRIS_MAX_BOUNCE_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", DEBRISMGR_DEBRIS_BOUNCESND, i);
		szBounceSnd[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
		nNumBounceSnds++;
	}

	for (i=1; i <= DEBRIS_MAX_EXPLODE_SNDS; i++)
	{
		sprintf(s_aAttName, "%s%d", DEBRISMGR_DEBRIS_EXPLODESND, i);
		szExplodeSnd[i-1] = (char*)buteMgr.GetString(aTagName, s_aAttName);
		nNumExplodeSnds++;
	}


    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	DEBRIS::Cache
//
//	PURPOSE:	Cache all the resources associated with the surface
//
// ----------------------------------------------------------------------- //

void DEBRIS::Cache(CDebrisMgr* pDebrisMgr)
{
#ifndef _CLIENTBUILD

	if (!pDebrisMgr) return;

	// Cache skin...

	if (szSkin[0])
	{
        g_pLTServer->CacheFile(FT_TEXTURE, szSkin);
	}

	// Cache models...
    int i;
    for (i=0; i < DEBRIS_MAX_MODELS; i++)
	{
		if (szModel[i][0])
		{
            g_pLTServer->CacheFile(FT_MODEL, szModel[i]);
		}
	}

	// Cache sounds...

	for (i=0; i < DEBRIS_MAX_BOUNCE_SNDS; i++)
	{
		if (szBounceSnd[i][0])
		{
            g_pLTServer->CacheFile(FT_SOUND, szBounceSnd[i]);
		}
	}

	for (i=0; i < DEBRIS_MAX_EXPLODE_SNDS; i++)
	{
		if (szExplodeSnd[i][0])
		{
            g_pLTServer->CacheFile(FT_SOUND, szExplodeSnd[i]);
		}
	}

#endif
}


#ifndef _CLIENTBUILD

////////////////////////////////////////////////////////////////////////////
//
// CDebrisMgrPlugin is used to help facilitate populating the DEdit object
// properties that use CDebrisMgr
//
////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgrPlugin::PreHook_EditStringList
//
//	PURPOSE:	Fill the string list
//
// ----------------------------------------------------------------------- //

LTRESULT CDebrisMgrPlugin::PreHook_EditStringList(
	const char* szRezPath,
	const char* szPropName,
	char** aszStrings,
    uint32* pcStrings,
    const uint32 cMaxStrings,
    const uint32 cMaxStringLength)
{
	if (!g_pDebrisMgr)
	{
		// This will set the g_pDebrisMgr...Since this could also be
		// set elsewhere, just check for the global bute mgr...

		char szFile[256];
		sprintf(szFile, "%s\\%s", szRezPath, DEBRISMGR_DEFAULT_FILE);
        sm_DebrisMgr.SetInRezFile(LTFALSE);
        sm_DebrisMgr.Init(szFile);
	}

	return LT_UNSUPPORTED;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDebrisMgrPlugin::PopulateStringList
//
//	PURPOSE:	Populate the list
//
// ----------------------------------------------------------------------- //

LTBOOL CDebrisMgrPlugin::PopulateStringList(char** aszStrings, uint32* pcStrings,
    const uint32 cMaxStrings, const uint32 cMaxStringLength)
{
	_ASSERT(aszStrings && pcStrings && g_pDebrisMgr);
    if (!aszStrings || !pcStrings || !g_pDebrisMgr) return LTFALSE;

	// Add an entry for each debris type

	int nNumDebris = g_pDebrisMgr->GetNumDebris();
	_ASSERT(nNumDebris > 0);

    DEBRIS* pDebris = LTNULL;

	for (int i=0; i < nNumDebris; i++)
	{
		_ASSERT(cMaxStrings > (*pcStrings) + 1);

		pDebris = g_pDebrisMgr->GetDebris(i);
		if (pDebris && pDebris->szName[0])
		{
            uint32 dwDebrisNameLen = strlen(pDebris->szName);

			if (dwDebrisNameLen < cMaxStringLength && ((*pcStrings) + 1) < cMaxStrings)
			{
				strcpy(aszStrings[(*pcStrings)++], pDebris->szName);
			}
		}
	}

    return LTTRUE;
}

#endif // #ifndef _CLIENTBUILD
