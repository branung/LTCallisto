// Die Hard's copy of NOLF's PropTypeMgr.cpp, with changes marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : PropTypeMgr.cpp
//
// PURPOSE : PropTypeMgr - Implementation
//
// CREATED : 4/27/2000
//
// (c) 2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhbute.h"	// DIEHARD: Die Hard's CButeMgr and CGameButeMgr (not stdafx.h)
#include <crtdbg.h>
#include "PropTypeMgr.h"
// DIEHARD: CommonUtilities.h's, which reaches every NOLF manager header
#define ARRAY_LEN(array) (sizeof((array)) / sizeof((array)[0]))
int GetRandom(int lo, int hi);
float GetRandom(float min, float max);
#include "DebrisMgr.h"

#define PTMGR_TAG					"PropType%d"	// DIEHARD: the format itself
#define PTMGR_SOUNDCAT_TAG			"SoundCat%d"

#define PTMGR_SCALE					"Scale"
#define PTMGR_OBJECTCOLOR			"ObjectColor"
#define PTMGR_ALPHA					"Alpha"
#define PTMGR_VISIBLE				"Visible"
#define PTMGR_SOLID					"Solid"
#define PTMGR_SHADOW				"Shadow"
#define PTMGR_GRAVITY				"Gravity"
#define PTMGR_MOVETOFLOOR			"MoveToFloor"
#define PTMGR_DETAILTEXTURE			"DetailTexture"
#define PTMGR_CHROME				"Chrome"
#define PTMGR_CHROMAKEY				"Chromakey"
#define PTMGR_ADDITIVE				"Additive"
#define PTMGR_MULTIPLY				"Multiply"
#define PTMGR_RAYHIT				"RayHit"
#define PTMGR_TOUCHSOUNDRADIUS		"TouchSoundRadius"
#define PTMGR_HITPOINTS				"HitPoints"
#define PTMGR_TOUCHSOUND			"TouchSound"

static char s_aTagName[30];
static char s_aAttName[100];

// Global pointer to surface mgr...

CPropTypeMgr*   g_pPropTypeMgr = LTNULL;

// Plugin statics

CPropTypeMgr CPropTypeMgrPlugin::sm_PropTypeMgr;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPropTypeMgr::CPropTypeMgr
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CPropTypeMgr::CPropTypeMgr()
{
    m_PropTypeList.Init(LTTRUE);
    m_SoundCatList.Init(LTTRUE);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PROPSOUNDCAT::Init
//
//	PURPOSE:	Build a sound category
//
// ----------------------------------------------------------------------- //

LTBOOL PROPSOUNDCAT::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	char szKey[100];

	szName = (char*)buteMgr.GetString(aTagName, "name");
	fRadius = buteMgr.GetFloat(aTagName, "radius");

	for (nNumSounds = 0; nNumSounds < PROPSOUNDCAT_MAX_SOUNDS; nNumSounds++)
	{
		sprintf(szKey, "Sound%d", nNumSounds);
		if (!buteMgr.Exist(aTagName, szKey)) break;

		szSounds[nNumSounds] = (char*)buteMgr.GetString(aTagName, szKey);
		if (!szSounds[nNumSounds]) break;
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPropTypeMgr::~CPropTypeMgr
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CPropTypeMgr::~CPropTypeMgr()
{
	// DIEHARD: Term's body inline
    g_pPropTypeMgr = LTNULL;

	m_PropTypeList.Clear();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPropTypeMgr::Init()
//
//	PURPOSE:	Init mgr
//
// ----------------------------------------------------------------------- //

// DIEHARD: the file name only, and g_pPropTypeMgr is set before the parse.
// The sound categories are read before the prop types.
LTBOOL CPropTypeMgr::Init(const char* szAttributeFile)
{
    if (g_pPropTypeMgr || !szAttributeFile) return LTFALSE;

	g_pPropTypeMgr = this;

    if (!Parse(szAttributeFile)) return LTFALSE;


	// Read in the sound categories...

	int nNum = 0;
	sprintf(s_aTagName, PTMGR_SOUNDCAT_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		PROPSOUNDCAT* pSoundCat = new PROPSOUNDCAT;

		if (pSoundCat && pSoundCat->Init(m_buteMgr, s_aTagName))
		{
			pSoundCat->nId = nNum;
			m_SoundCatList.AddTail(pSoundCat);
		}
		else
		{
			delete pSoundCat;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, PTMGR_SOUNDCAT_TAG, nNum);
	}


	// Read in the properties for each prop type record...

	nNum = 0;
	sprintf(s_aTagName, PTMGR_TAG, nNum);

	while (m_buteMgr.Exist(s_aTagName))
	{
		PROPTYPE* pPropType = new PROPTYPE;

		if (pPropType && pPropType->Init(m_buteMgr, s_aTagName))
		{
			pPropType->nId = nNum;
			m_PropTypeList.AddTail(pPropType);
		}
		else
		{
			delete pPropType;
            return LTFALSE;
		}

		nNum++;
		sprintf(s_aTagName, PTMGR_TAG, nNum);
	}

	// DIEHARD: the bute data is freed once read, as in the client's copy
	m_buteMgr.Term();

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPropTypeMgr::GetPropType
//
//	PURPOSE:	Get the specified PropType record
//
// ----------------------------------------------------------------------- //

PROPTYPE* CPropTypeMgr::GetPropType(uint32 nId)
{
    PROPTYPE** pCur  = LTNULL;

	pCur = m_PropTypeList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->nId == nId)
		{
			return *pCur;
		}

		pCur = m_PropTypeList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPropTypeMgr::GetPropType
//
//	PURPOSE:	Get the specified PropType record
//
// ----------------------------------------------------------------------- //

PROPTYPE* CPropTypeMgr::GetPropType(char* pType)
{
    if (!pType) return LTNULL;

    PROPTYPE** pCur  = LTNULL;

	pCur = m_PropTypeList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pType) == 0))
		{
			return *pCur;
		}

		pCur = m_PropTypeList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPropTypeMgr::GetSoundCat
//
//	PURPOSE:	Get the named sound category
//
// ----------------------------------------------------------------------- //

PROPSOUNDCAT* CPropTypeMgr::GetSoundCat(char* pName)
{
    PROPSOUNDCAT** pCur  = LTNULL;

	pCur = m_SoundCatList.GetItem(TLIT_FIRST);

	while (pCur)
	{
		if (*pCur && (*pCur)->szName[0] && (_stricmp((*pCur)->szName, pName) == 0))
		{
			return *pCur;
		}

		pCur = m_SoundCatList.GetItem(TLIT_NEXT);
	}

    return LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPropTypeMgr::Term()
//
//	PURPOSE:	Clean up.
//
// ----------------------------------------------------------------------- //

void CPropTypeMgr::Term()
{
    g_pPropTypeMgr = LTNULL;

	m_PropTypeList.Clear();
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PROPTYPE::PROPTYPE
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

PROPTYPE::PROPTYPE()
{
	memset(this, 0, sizeof(PROPTYPE));

	nId				= 0;

	vScale.Init(1, 1, 1);
	vObjectColor.Init(255, 255, 255);

	fAlpha			= 1.0f;

    bVisible        = LTTRUE;
    bSolid          = LTFALSE;
    bShadow         = LTFALSE;
    bGravity        = LTFALSE;
    bMoveToFloor    = LTTRUE;
    bDetailTexture  = LTFALSE;
    bChrome         = LTFALSE;
    bChromaKey      = LTFALSE;
    bAdditive       = LTFALSE;
    bMultiply       = LTFALSE;
    bRayHit         = LTTRUE;

	nTouchSoundRadius	= 0;
	nHitPoints			= 0;

	szName			= LTNULL;
	szFilename		= LTNULL;
	for (int i=0; i < PROPTYPE_MAX_SKINS; i++)
	{
		szSkins[i]	= LTNULL;
	}
	szTouchSound	= LTNULL;
	szDieTarget		= LTNULL;
	szDieMessage	= LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PROPKEYPOINTS::Init
//
// ----------------------------------------------------------------------- //

LTBOOL PROPKEYPOINTS::Init(CButeMgr & buteMgr, char* aTagName)
{
	char szKey[100];

	nNumKeyPoints = buteMgr.GetInt(aTagName, "NumKeyPoints");
	if (nNumKeyPoints > PROPKEYPOINT_MAX)
	{
		nNumKeyPoints = PROPKEYPOINT_MAX;
	}

	pKeyPoints = new PROPKEYPOINT[nNumKeyPoints];

	for (int i=0; i < nNumKeyPoints; i++)
	{
		pKeyPoints[i].nNumPieces = 0;

		sprintf(szKey, "KeyPoint%d_Offset", i);
		pKeyPoints[i].vOffset = buteMgr.GetVector(aTagName, szKey);

		do
		{
			sprintf(szKey, "KeyPoint%d_piece%d", i, pKeyPoints[i].nNumPieces);
			if (!buteMgr.Exist(aTagName, szKey)) break;

			pKeyPoints[i].aPieces[pKeyPoints[i].nNumPieces] = buteMgr.GetInt(aTagName, szKey);
			pKeyPoints[i].nNumPieces++;
		}
		while (pKeyPoints[i].nNumPieces < PROPKEYPOINT_MAX_PIECES);
	}

	return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PROPGROUPS::Init
//
// ----------------------------------------------------------------------- //

LTBOOL PROPGROUPS::Init(CButeMgr & buteMgr, char* aTagName)
{
	char szName[200];
	char szKey[100];

	nNumGroups = buteMgr.GetInt(aTagName, "NumGroups");
	if (nNumGroups > PROPGROUP_MAX)
	{
		nNumGroups = PROPGROUP_MAX;
	}

	pGroups = new PROPGROUP[nNumGroups];

	for (int i=0; i < nNumGroups; i++)
	{
		sprintf(szKey, "Group%d_MaxBreak", i);
		pGroups[i].nMaxBreak = buteMgr.GetInt(aTagName, szKey);

		sprintf(szKey, "Group%d_MaxBreakFlipped", i);
		pGroups[i].nMaxBreakFlipped = buteMgr.GetInt(aTagName, szKey);

		sprintf(szKey, "Group%d_HitScale", i);
		pGroups[i].fHitScale = buteMgr.GetFloat(aTagName, szKey);

		sprintf(szKey, "Group%d_Name", i);
		const char* pName = buteMgr.GetString(aTagName, szKey);
		if (!pName || !pName[0])
		{
			sprintf(szName, "group%d", i);
			pName = g_ButeMgrStrings.Add(szName);
		}
		pGroups[i].szName = pName;
	}

	return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PROPPIECES::Init
//
// ----------------------------------------------------------------------- //

// DIEHARD: an unused CString lives through the whole function
LTBOOL PROPPIECES::Init(CButeMgr & buteMgr, char* aTagName)
{
	char szName[200];
	char szKey[100];

	nNumPieces = buteMgr.GetInt(aTagName, "NumPieces");
	if (nNumPieces > PROPPIECE_MAX)
	{
		nNumPieces = PROPPIECE_MAX;
	}

	CString str;

	pPieces = new PROPPIECE[nNumPieces];

	for (int i=0; i < nNumPieces; i++)
	{
		sprintf(szKey, "Piece%d_File", i);
		pPieces[i].szFile = (char*)buteMgr.GetString(aTagName, szKey);

		sprintf(szKey, "Piece%d_BreakAll", i);
		pPieces[i].bBreakAll = buteMgr.GetInt(aTagName, szKey);

		sprintf(szKey, "Piece%d_Offset", i);
		pPieces[i].vFileOffset = pPieces[i].vOffset = buteMgr.GetVector(aTagName, szKey);

		sprintf(szKey, "Piece%d_GroupId", i);
		pPieces[i].nGroupId = buteMgr.GetInt(aTagName, szKey);

		sprintf(szKey, "Piece%d_HitPoints", i);
		pPieces[i].nHitPoints = buteMgr.GetInt(aTagName, szKey);

		sprintf(szKey, "Piece%d_Mass", i);
		pPieces[i].nMass = buteMgr.GetInt(aTagName, szKey);

		sprintf(szKey, "Piece%d_Replace", i);
		if (buteMgr.Exist(aTagName, szKey))
		{
			pPieces[i].nReplace = buteMgr.GetInt(aTagName, szKey);
		}
		else
		{
			pPieces[i].nReplace = 0;
		}

		sprintf(szKey, "Piece%d_Spawn", i);
		pPieces[i].bSpawn = buteMgr.GetInt(aTagName, szKey);

		sprintf(szKey, "Piece%d_SpawnInBreakAll", i);
		pPieces[i].bSpawnInBreakAll = buteMgr.GetInt(aTagName, szKey);

		sprintf(szKey, "Piece%d_EnergyTransfer", i);
		pPieces[i].fEnergyTransfer = buteMgr.GetFloat(aTagName, szKey);

		sprintf(szKey, "Piece%d_SpawnOffsetHor", i);
		pPieces[i].vSpawnOffsetHor = buteMgr.GetVector(aTagName, szKey);

		sprintf(szKey, "Piece%d_SpawnOffsetVer", i);
		pPieces[i].vSpawnOffsetVer = buteMgr.GetVector(aTagName, szKey);

		// DIEHARD: from the modeler's axes, through a reference local as in the client's copy
		LTVector & vOffset = pPieces[i].vOffset;
		vOffset.Init(vOffset.x * 0.7f, vOffset.z * 0.7f, vOffset.y * -0.7f);

		if (pPieces[i].szFile)
		{
			char* pSlash = strrchr(pPieces[i].szFile, '\\');
			if (pSlash)
			{
				strcpy(szName, pSlash + 1);
			}
			else
			{
				strcpy(szName, pPieces[i].szFile);
			}

			char* pDot = strrchr(szName, '.');
			if (pDot)
			{
				*pDot = '\0';
			}
		}
		else
		{
			strcpy(szName, "not used");
		}

		pPieces[i].szName = g_ButeMgrStrings.Add(szName);
	}

	return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PROPTYPE::Init
//
//	PURPOSE:	Build the prop type struct
//
// ----------------------------------------------------------------------- //

LTBOOL PROPTYPE::Init(CButeMgr & buteMgr, char* aTagName)
{
    if (!aTagName) return LTFALSE;

	char szKey[100];

	vScale			= buteMgr.GetVector(aTagName, PTMGR_SCALE);
	vObjectColor	= buteMgr.GetVector(aTagName, PTMGR_OBJECTCOLOR);

    fAlpha          = buteMgr.GetFloat(aTagName, PTMGR_ALPHA);

    bVisible        = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_VISIBLE);
    bSolid          = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_SOLID);
    bGravity        = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_GRAVITY);
    bShadow         = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_SHADOW);
    bMoveToFloor    = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_MOVETOFLOOR);
    bDetailTexture  = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_DETAILTEXTURE);
    bChrome         = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_CHROME);
    bChromaKey      = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_CHROMAKEY);
    bAdditive       = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_ADDITIVE);
    bMultiply       = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_MULTIPLY);
    bRayHit         = (LTBOOL) buteMgr.GetInt(aTagName, PTMGR_RAYHIT);

	nTouchSoundRadius	= buteMgr.GetInt(aTagName, PTMGR_TOUCHSOUNDRADIUS);

	pPieceSound = LTNULL;
	pAllSound = LTNULL;

	CString str = buteMgr.GetString(aTagName, "PieceSound");
	if (!str.IsEmpty())
	{
		pPieceSound = g_pPropTypeMgr->GetSoundCat((char*)(LPCSTR)str);
		if (pPieceSound && !pPieceSound->nId)
		{
			pPieceSound = LTNULL;
		}
	}

	str = buteMgr.GetString(aTagName, "AllSound");
	if (!str.IsEmpty())
	{
		pAllSound = g_pPropTypeMgr->GetSoundCat((char*)(LPCSTR)str);
		if (pAllSound && !pAllSound->nId)
		{
			pAllSound = LTNULL;
		}
	}

	szName			= (char*)buteMgr.GetString(aTagName, "Name");
	szFilename		= (char*)buteMgr.GetString(aTagName, "ModelFileName");
	szDieTarget		= (char*)buteMgr.GetString(aTagName, "DieTarget");
	szDieMessage	= (char*)buteMgr.GetString(aTagName, "DieMessage");

	for (nNumSkins = 0; nNumSkins < PROPTYPE_MAX_SKINS; nNumSkins++)
	{
		sprintf(szKey, "ModelSkin%d", nNumSkins);
		if (!buteMgr.Exist(aTagName, szKey)) break;

		szSkins[nNumSkins] = (char*)buteMgr.GetString(aTagName, szKey);
		if (!szSkins[nNumSkins]) break;
	}

	szTouchSound	= (char*)buteMgr.GetString(aTagName, PTMGR_TOUCHSOUND);
	bCanMove		= buteMgr.GetInt(aTagName, "CanMove");
	bCanBreak		= buteMgr.GetInt(aTagName, "CanBreak");
	bCanFlip		= buteMgr.GetInt(aTagName, "CanFlip");
	nFlipType		= buteMgr.GetInt(aTagName, "FlipType");
	nSurfaceType	= buteMgr.GetInt(aTagName, "SurfaceType");
	nHitDebris		= buteMgr.GetInt(aTagName, "HitDebris");
	nPieceDebris	= buteMgr.GetInt(aTagName, "PieceDebris");
	nDieDebris		= buteMgr.GetInt(aTagName, "DieDebris");
	nHitPoints		= buteMgr.GetInt(aTagName, PTMGR_HITPOINTS);
	nMass			= buteMgr.GetInt(aTagName, "Mass");

	// DIEHARD: the breakable prop records are built only in the game, not in the editor's plugin
	if (g_pBaseLT)
	{
		if (buteMgr.GetInt(aTagName, "NumKeyPoints"))
			pKeyPoints = new PROPKEYPOINTS;
		else
			pKeyPoints = LTNULL;

		int nNum = buteMgr.GetInt(aTagName, "NumHitBox");
		if (nNum > PROPHITBOX_MAX) nNum = PROPHITBOX_MAX;
		if (nNum)
			pHitBoxes = new PROPHITBOXES;
		else
			pHitBoxes = LTNULL;

		nNum = buteMgr.GetInt(aTagName, "NumPieces");
		if (nNum > PROPPIECE_MAX) nNum = PROPPIECE_MAX;
		if (nNum)
			pPieces = new PROPPIECES;
		else
			pPieces = LTNULL;

		nNum = buteMgr.GetInt(aTagName, "NumGroups");
		if (nNum > PROPGROUP_MAX) nNum = PROPGROUP_MAX;
		if (nNum)
			pGroups = new PROPGROUPS;
		else
			pGroups = LTNULL;

		if (pHitBoxes) pHitBoxes->Init(buteMgr, aTagName);
		if (pPieces) pPieces->Init(buteMgr, aTagName);
		if (pKeyPoints) pKeyPoints->Init(buteMgr, aTagName);
		if (pGroups) pGroups->Init(buteMgr, aTagName);
	}

    return LTTRUE;
}



////////////////////////////////////////////////////////////////////////////
//
// CPropTypeMgrPlugin is used to help facilitate populating the DEdit object
// properties that use CPropTypeMgr
//
////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPropTypeMgrPlugin::PreHook_EditStringList
//
//	PURPOSE:	Fill the string list
//
// ----------------------------------------------------------------------- //

LTRESULT CPropTypeMgrPlugin::PreHook_EditStringList(
	const char* szRezPath,
	const char* szPropName,
	char** aszStrings,
    uint32* pcStrings,
    const uint32 cMaxStrings,
    const uint32 cMaxStringLength)
{
	if (!g_pPropTypeMgr)
	{
		// This will set the g_pPropTypeMgr...Since this could also be
		// set elsewhere, just check for the global bute mgr...

		char szFile[256];
		sprintf(szFile, "%s\\%s", szRezPath, PTMGR_DEFAULT_FILE);
        sm_PropTypeMgr.SetInRezFile(LTFALSE);
        sm_PropTypeMgr.Init(szFile);
	}

	return PopulateStringList(aszStrings, pcStrings, cMaxStrings, cMaxStringLength) ? LT_OK : LT_UNSUPPORTED;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPropTypeMgrPlugin::PopulateStringList
//
//	PURPOSE:	Populate the list
//
// ----------------------------------------------------------------------- //

LTBOOL CPropTypeMgrPlugin::PopulateStringList(char** aszStrings, uint32* pcStrings,
    const uint32 cMaxStrings, const uint32 cMaxStringLength)
{
    if (!aszStrings || !pcStrings) return LTFALSE;

	// Add an entry for each PropType type

	int nNumPropType = g_pPropTypeMgr->GetNumPropTypes();

    PROPTYPE* pPropType = LTNULL;

	for (int i=0; i < nNumPropType; i++)
	{
		pPropType = g_pPropTypeMgr->GetPropType(i);
		if (pPropType && pPropType->szName[0])
		{
            uint32 dwImpactFXNameLen = strlen(pPropType->szName);

			if (dwImpactFXNameLen < cMaxStringLength && ((*pcStrings) + 1) < cMaxStrings)
			{
				strcpy(aszStrings[(*pcStrings)++], pPropType->szName);
			}
		}
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPropTypeMgrPlugin::PreHook_Dims
//
//	PURPOSE:	Determine the dims for this prop
//
// ----------------------------------------------------------------------- //

LTRESULT CPropTypeMgrPlugin::PreHook_Dims(
			const char* szRezPath,
			const char* szPropValue,
			char* szModelFilenameBuf,
			int	  nModelFilenameBufLen,
			LTVector & vDims)
{

	if (!szModelFilenameBuf || nModelFilenameBufLen < 1) return LT_UNSUPPORTED;

	szModelFilenameBuf[0] = '\0';

	if (!g_pPropTypeMgr)
	{
		// This will set the g_pPropTypeMgr...Since this could also be
		// set elsewhere, just check for the global bute mgr...

		char szFile[256];
		sprintf(szFile, "%s\\%s", szRezPath, PTMGR_DEFAULT_FILE);
        sm_PropTypeMgr.SetInRezFile(LTFALSE);
        sm_PropTypeMgr.Init(szFile);
	}

	PROPTYPE* pPropType = g_pPropTypeMgr->GetPropType((char*)szPropValue);
	if (!pPropType || !pPropType->szFilename)
	{
		return LT_UNSUPPORTED;
	}

	strcpy(szModelFilenameBuf, pPropType->szFilename);

	return LT_OK;
}
