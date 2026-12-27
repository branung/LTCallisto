// The client's prop type manager and its records, the class PropTypeMgr_dh.cpp implements

#ifndef __PROPTYPEMGR_DH_H__
#define __PROPTYPEMGR_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "mfcs_string.h"
#include "DHButeMgr.h"
#include "DHTList.h"

class CPropTypeMgr;
extern CPropTypeMgr* g_pPropTypeMgr;

#define PTMGR_DEFAULT_FILE		"Attributes\\Prop.txt"
#define PTMGR_INVALID_ID		-1

#define PROPTYPE_MAX_SKINS				10
#define PROPSOUNDCAT_MAX_SOUNDS			5
#define PROPKEYPOINT_MAX				15
#define PROPKEYPOINT_MAX_PIECES			4
#define PROPGROUP_MAX					10
#define PROPPIECE_MAX					100
#define PROPHITBOX_MAX					30

// A sound category
struct PROPSOUNDCAT
{
	LTBOOL		Init(CButeMgr & buteMgr, char* aTagName);

	int			nId;
	char*		szName;							// "name"
	char*		szSounds[PROPSOUNDCAT_MAX_SOUNDS];	// "Sound%d"
	int			nNumSounds;
	LTFLOAT		fRadius;						// "radius"
};

typedef CTList<PROPSOUNDCAT*> PropSoundCatList;

// A key point
struct PROPKEYPOINT
{
	LTVector	vOffset;						// "KeyPoint%d_Offset"
	int			nNumPieces;
	int			aPieces[PROPKEYPOINT_MAX_PIECES];	// "KeyPoint%d_piece%d"
};

struct PROPKEYPOINTS
{
	LTBOOL		Init(CButeMgr & buteMgr, char* aTagName);

	int				nNumKeyPoints;				// "NumKeyPoints"
	PROPKEYPOINT*	pKeyPoints;
};

// A piece group
struct PROPGROUP
{
	int			nMaxBreak;						// "Group%d_MaxBreak"
	int			nMaxBreakFlipped;				// "Group%d_MaxBreakFlipped"
	const char*	szName;							// "Group%d_Name", else "group%d"
	LTFLOAT		fHitScale;						// "Group%d_HitScale"
};

struct PROPGROUPS
{
	LTBOOL		Init(CButeMgr & buteMgr, char* aTagName);

	int			nNumGroups;						// "NumGroups"
	PROPGROUP*	pGroups;
};

// A piece
struct PROPPIECE
{
	const char*	szName;							// the file's base name, else "not used"
	char*		szFile;							// "Piece%d_File"
	LTVector	vOffset;						// "Piece%d_Offset", 0.7 scale, y and z swapped
	LTVector	vFileOffset;					// as read
	LTBOOL		bBreakAll;						// "Piece%d_BreakAll"
	int			nHitPoints;						// "Piece%d_HitPoints"
	int			nMass;							// "Piece%d_Mass"
	int			nGroupId;						// "Piece%d_GroupId"
	LTBOOL		bSpawn;							// "Piece%d_Spawn"
	LTBOOL		bSpawnInBreakAll;				// "Piece%d_SpawnInBreakAll"
	LTFLOAT		fEnergyTransfer;				// "Piece%d_EnergyTransfer"
	LTVector	vSpawnOffsetHor;				// "Piece%d_SpawnOffsetHor"
	LTVector	vSpawnOffsetVer;				// "Piece%d_SpawnOffsetVer"
	int			nReplace;						// "Piece%d_Replace", 0 when absent
};

struct PROPPIECES
{
	LTBOOL		Init(CButeMgr & buteMgr, char* aTagName);

	int			nNumPieces;						// "NumPieces"
	uint32		m_dw04;							// not written by Init
	PROPPIECE*	pPieces;
};

// The owner's record, which holds a pointer that is 8 bytes on x64
#include "HitBox_dh.h"

// DIEHARD: the constructor clears the whole record first
struct PROPTYPE
{
	PROPTYPE();

    LTBOOL      Init(CButeMgr & buteMgr, char* aTagName);

    uint32      nId;

	char*		szName;							// "Name"
	char*		szFilename;						// "ModelFileName"
	char*		szSkins[PROPTYPE_MAX_SKINS];	// "ModelSkin%d"
	char*		szTouchSound;					// "TouchSound"
	int			nNumSkins;

    LTVector    vScale;							// "Scale"
    LTVector    vObjectColor;					// "ObjectColor"
    LTFLOAT     fAlpha;							// "Alpha"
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
	LTBOOL		bCanMove;						// "CanMove"
	LTBOOL		bCanBreak;						// "CanBreak"
	LTBOOL		bCanFlip;						// "CanFlip"
	int			nFlipType;						// "FlipType"
	int			nSurfaceType;					// "SurfaceType"
	int			nHitDebris;						// "HitDebris"
	int			nPieceDebris;					// "PieceDebris"
	int			nDieDebris;						// "DieDebris"
	int			nHitPoints;						// "HitPoints"
	int			nMass;							// "Mass"

	PROPHITBOXES*	pHitBoxes;
	PROPPIECES*		pPieces;
	PROPKEYPOINTS*	pKeyPoints;
	PROPGROUPS*		pGroups;

	PROPSOUNDCAT*	pPieceSound;				// "PieceSound"
	PROPSOUNDCAT*	pAllSound;					// "AllSound"

	char*		szDieTarget;					// "DieTarget"
	char*		szDieMessage;					// "DieMessage"
};

typedef CTList<PROPTYPE*> PropTypeList;

class CPropTypeMgr : public CGameButeMgr
{
	public :

		CPropTypeMgr();
		~CPropTypeMgr();

        LTBOOL           Init(const char* szAttributeFile=PTMGR_DEFAULT_FILE);
		void			Term();

        PROPTYPE*       GetPropType(uint32 nId);
		PROPTYPE*		GetPropType(char* pType);
		PROPSOUNDCAT*	GetSoundCat(char* pName);

		int				GetNumPropTypes() const { return m_PropTypeList.GetLength(); }

	private :

		PropTypeList		m_PropTypeList;
		PropSoundCatList	m_SoundCatList;
};

#endif // __PROPTYPEMGR_DH_H__
