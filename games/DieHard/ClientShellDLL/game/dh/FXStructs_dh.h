// The FX bute manager's three effect records, CScaleFX, CPShowerFX and CPolyDebrisFX, in NOLF's layouts

#ifndef __FXSTRUCTS_DH_H__
#define __FXSTRUCTS_DH_H__

#include "ltbasedefs.h"

#define FXSTRUCT_MAX_FILE_PATH		64
#define FXSTRUCT_MAX_NAME_LENGTH	32

class CButeMgr;

enum ScaleFXType { SCALEFX_MODEL=0, SCALEFX_SPRITE };

// The scale effect record
struct CScaleFX
{
	CScaleFX();

    LTBOOL Init(CButeMgr & buteMgr, char* aTagName);
	void  Cache();

	int			nId;

	ScaleFXType	eType;
	char		szName[FXSTRUCT_MAX_NAME_LENGTH];
	char		szFile[FXSTRUCT_MAX_FILE_PATH];
	char		szSkin[FXSTRUCT_MAX_FILE_PATH];
    LTVector    vInitialScale;
    LTVector    vFinalScale;
    LTBOOL      bUseColors;
    LTBOOL      bLoop;
    LTBOOL      bAlignToSurface;
    LTBOOL      bNoZ;
    LTBOOL      bReallyClose;
    LTBOOL      bAdditive;
	LTBOOL      bMultiply;
    LTBOOL		bChromakey;
	LTBOOL      bFaceCamera;
	uint8		nRotationAxis;
    LTBOOL      bRotate;
    LTVector    vInitialColor;
    LTVector    vFinalColor;
    LTFLOAT     fInitialAlpha;
    LTFLOAT     fFinalAlpha;
    LTFLOAT     fDirOffset;
    LTFLOAT     fDirROffset;
    LTFLOAT     fDirUOffset;
    LTFLOAT     fMinRotVel;
    LTFLOAT     fMaxRotVel;
    LTVector    vVel;
    LTFLOAT     fLifeTime;
    LTFLOAT     fDelayTime;
};

struct CPShowerFX
{
	CPShowerFX();

    LTBOOL Init(CButeMgr & buteMgr, char* aTagName);
	void  Cache();

	int			nId;

	int			nMinParticles;
	int			nMaxParticles;
    LTVector    vColor1;
    LTVector    vColor2;
    LTFLOAT     fMinVel;
    LTFLOAT     fMaxVel;
    LTFLOAT     fDirOffset;
    LTFLOAT     fMinDuration;
    LTFLOAT     fMaxDuration;
    LTFLOAT     fEmissionRadius;
    LTFLOAT     fRadius;
    LTFLOAT     fGravity;
    LTBOOL      bAdditive;
    LTBOOL      bMultiply;
	char		szName[FXSTRUCT_MAX_NAME_LENGTH];
	char		szTexture[FXSTRUCT_MAX_FILE_PATH];
};

struct CPolyDebrisFX
{
	CPolyDebrisFX();

    LTBOOL Init(CButeMgr & buteMgr, char* aTagName);
	void  Cache();

	int			nId;

	char		szName[FXSTRUCT_MAX_NAME_LENGTH];
	char		szTexture[FXSTRUCT_MAX_FILE_PATH];

    LTBOOL      bAdditive;
    LTBOOL      bMultiply;
    LTBOOL      bShowTrail;
    LTBOOL      bDirOffsetOnly;
	int			nMinDebris;
	int			nMaxDebris;
	int			nMinBounce;
	int			nMaxBounce;
	int			nStyle;
    LTVector    vMinColor1;
    LTVector    vMaxColor1;
    LTVector    vMinColor2;
    LTVector    vMaxColor2;
    LTVector    vMinVel;
    LTVector    vMaxVel;
    LTVector    vMinDOffset;
    LTVector    vMaxDOffset;
    LTFLOAT     fDirOffset;
    LTFLOAT     fMinDuration;
    LTFLOAT     fMaxDuration;
    LTFLOAT     fMinWidth;
    LTFLOAT     fMaxWidth;
    LTFLOAT     fMinLength;
    LTFLOAT     fMaxLength;
    LTFLOAT     fInitialAlpha;
    LTFLOAT     fFinalAlpha;
    LTFLOAT     fGravityScale;
};

#endif // __FXSTRUCTS_DH_H__
