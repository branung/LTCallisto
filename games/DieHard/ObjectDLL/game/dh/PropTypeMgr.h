// Die Hard's copy of NOLF's PropTypeMgr.h, with changes marked DIEHARD:
// ----------------------------------------------------------------------- //
//
// MODULE  : PropTypeMgr.h
//
// PURPOSE : Definition of prop type mgr
//
// CREATED : 4/27/2000
//
// (c) 2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __PROP_TYPE_MGR_H__
#define __PROP_TYPE_MGR_H__

#include "GameButeMgr.h"
#include "TemplateList.h"

class CPropTypeMgr;
extern CPropTypeMgr* g_pPropTypeMgr;

#define PTMGR_DEFAULT_FILE		"Attributes\\Prop.txt"
#define PTMGR_INVALID_ID		-1

#define PROPTYPE_MAX_NAME_LENGTH		32
#define PROPTYPE_MAX_FILE_PATH			64

// DIEHARD: names, files and sounds are pointers into the bute string pool, and a prop can carry up to ten skins.
// A breakable prop has key points, pieces, piece groups and hit boxes, and Prop.txt also holds sound categories.

#define PROPTYPE_MAX_SKINS				10
#define PROPSOUNDCAT_MAX_SOUNDS			5
#define PROPKEYPOINT_MAX				15
#define PROPKEYPOINT_MAX_PIECES			4
#define PROPGROUP_MAX					10
#define PROPPIECE_MAX					100

// A sound category
struct PROPSOUNDCAT
{
	LTBOOL		Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;
	char*		szName;
	char*		szSounds[PROPSOUNDCAT_MAX_SOUNDS];
	int			nNumSounds;
	LTFLOAT		fRadius;
};

typedef CTList<PROPSOUNDCAT*> PropSoundCatList;

// A key point
struct PROPKEYPOINT
{
	LTVector	vOffset;
	int			nNumPieces;
	int			aPieces[PROPKEYPOINT_MAX_PIECES];
};

struct PROPKEYPOINTS
{
	LTBOOL		Init(CButeMgr & buteMgr, char* aTagName);

	int				nNumKeyPoints;
	PROPKEYPOINT*	pKeyPoints;
};

// A piece group
struct PROPGROUP
{
	int			nMaxBreak;
	int			nMaxBreakFlipped;
	const char*	szName;							// else "group%d"
	LTFLOAT		fHitScale;
};

struct PROPGROUPS
{
	LTBOOL		Init(CButeMgr & buteMgr, char* aTagName);

	int			nNumGroups;
	PROPGROUP*	pGroups;
};

// A piece
struct PROPPIECE
{
	const char*	szName;							// the file's base name, else "not used"
	char*		szFile;
	LTVector	vOffset;						// 0.7 scale, y and z swapped
	LTVector	vFileOffset;					// as read
	LTBOOL		bBreakAll;
	int			nHitPoints;
	int			nMass;
	int			nGroupId;
	LTBOOL		bSpawn;
	LTBOOL		bSpawnInBreakAll;
	LTFLOAT		fEnergyTransfer;
	LTVector	vSpawnOffsetHor;
	LTVector	vSpawnOffsetVer;
	int			nReplace;						// 0 when absent
};

struct PROPPIECES
{
	LTBOOL		Init(CButeMgr & buteMgr, char* aTagName);

	int			nNumPieces;
	uint32		m_dw04;
	PROPPIECE*	pPieces;
};

// The hit boxes and their Init are hitbox_dh.cpp's
#include "hitbox_dh.h"

struct PROPTYPE
{
	PROPTYPE();

    LTBOOL      Init(CButeMgr & buteMgr, char* aTagName);

    uint32      nId;

	char*		szName;
	char*		szFilename;
	char*		szSkins[PROPTYPE_MAX_SKINS];
	char*		szTouchSound;
	int			nNumSkins;

    LTVector    vScale;
    LTVector    vObjectColor;
    LTFLOAT     fAlpha;
    LTBOOL      bVisible;
    LTBOOL      bSolid;
    LTBOOL      bShadow;
	LTBOOL		bGravity;
    LTBOOL      bMoveToFloor;
    LTBOOL      bDetailTexture;
    LTBOOL      bChrome;
    LTBOOL      bChromaKey;
    LTBOOL      bAdditive;
    LTBOOL      bMultiply;
    LTBOOL      bRayHit;

	int			nTouchSoundRadius;
	LTBOOL		bCanMove;
	LTBOOL		bCanBreak;
	LTBOOL		bCanFlip;
	int			nFlipType;
	int			nSurfaceType;
	int			nHitDebris;
	int			nPieceDebris;
	int			nDieDebris;
	int			nHitPoints;
	int			nMass;

	PROPHITBOXES*	pHitBoxes;
	PROPPIECES*		pPieces;
	PROPKEYPOINTS*	pKeyPoints;
	PROPGROUPS*		pGroups;

	PROPSOUNDCAT*	pPieceSound;
	PROPSOUNDCAT*	pAllSound;

	char*		szDieTarget;
	char*		szDieMessage;
};

typedef CTList<PROPTYPE*> PropTypeList;


class CPropTypeMgr : public CGameButeMgr
{
	public :

		CPropTypeMgr();
		~CPropTypeMgr();

        void            Reload() { Term(); m_buteMgr.Term(); Init(); }

        LTBOOL           Init(const char* szAttributeFile=PTMGR_DEFAULT_FILE);	// DIEHARD: the file name only
		void			Term();

        PROPTYPE*       GetPropType(uint32 nId);
		PROPTYPE*		GetPropType(char* pType);
		PROPSOUNDCAT*	GetSoundCat(char* pName);

		int				GetNumPropTypes() const { return m_PropTypeList.GetLength(); }

	private :

		PropTypeList		m_PropTypeList;
		PropSoundCatList	m_SoundCatList;
};


////////////////////////////////////////////////////////////////////////////
//
// CPropTypeMgrPlugin is used to help facilitate populating the DEdit object
// properties that use CPropTypeMgr
//
////////////////////////////////////////////////////////////////////////////
#include "iobjectplugin.h"

class CPropTypeMgrPlugin : public IObjectPlugin
{
	public:

		virtual LTRESULT	PreHook_EditStringList(
			const char* szRezPath,
			const char* szPropName,
			char** aszStrings,
            uint32* pcStrings,
            const uint32 cMaxStrings,
            const uint32 cMaxStringLength);

		virtual LTRESULT PreHook_Dims(
			const char* szRezPath,
			const char* szPropValue,
			char* szModelFilenameBuf,
			int	  nModelFilenameBufLen,
			LTVector & vDims);

        LTBOOL PopulateStringList(char** aszStrings, uint32* pcStrings,
            const uint32 cMaxStrings, const uint32 cMaxStringLength);

	protected :

		static CPropTypeMgr		sm_PropTypeMgr;
};

#endif // __PROP_TYPE_MGR_H__
