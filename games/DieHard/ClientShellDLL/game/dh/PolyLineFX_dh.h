// Die Hard's CPolyLineFX and its structs, from NOLF's PolyLineFX.h with Die Hard's CTList.
// It is never included together with dhfx.h, which brings in NOLF's CTList.

#ifndef __DH_POLY_LINE_FX_DH_H__
#define __DH_POLY_LINE_FX_DH_H__

#include "BasePolyDrawFX_dh.h"

// A Jupiter texture handle
#include "dh_ltdrawprim.h"

struct PLFXCREATESTRUCT : public SFXCREATESTRUCT
{
    PLFXCREATESTRUCT();

    LTVector vStartPos;
    LTVector vEndPos;
    LTVector vInnerColorStart;
    LTVector vInnerColorEnd;
    LTVector vOuterColorStart;
    LTVector vOuterColorEnd;
    LTFLOAT  fAlphaStart;
    LTFLOAT  fAlphaEnd;
    LTFLOAT  fMinWidth;
    LTFLOAT  fMaxWidth;
    LTFLOAT  fLifeTime;
    LTFLOAT  fAlphaLifeTime;
    LTFLOAT  fPerturb;
    LTFLOAT  fMinDistMult;
    LTFLOAT  fMaxDistMult;
    LTBOOL   bUseObjectRotation;
    LTBOOL   bDontFadeAlphaAtEdge;
    uint8	 nWidthStyle;
    uint8    nNumSegments;
    LTBOOL   bAlignFlat;
    LTBOOL   bAlignUp;
    LTBOOL   bAlignUsingRot;
    LTBOOL   bAdditive;
    LTBOOL   bMultiply;
    LTBOOL   bNoZ;
    LTBOOL   bLinesShareNormal;
	char*	 pTexture;

	uint32	dwTexAddr;
	uint32	dwColorOp;
};


struct PLFXLINESTRUCT
{
	PLFXLINESTRUCT();

    LTVector vStartPos;
    LTVector vEndPos;
    LTVector vInnerColorStart;
    LTVector vInnerColorEnd;
    LTVector vOuterColorStart;
    LTVector vOuterColorEnd;
    LTFLOAT  fAlphaStart;
    LTFLOAT  fAlphaEnd;
    LTFLOAT  fLifeTime;
    LTFLOAT  fAlphaLifeTime;
};

struct PolyLine;
struct PolyVertStruct
{
    PolyVertStruct();

    void UpdateColorAlpha(PolyLine* pParent, LTFLOAT fTimeDelta,
        LTBOOL bAdjustColors);

    LTVector vPos;
    LTVector vCurInnerColor;
    LTVector vCurOuterColor;

    LTFLOAT  fCurAlpha;
    LTFLOAT  fOffset;
    LTFLOAT  fPosOffset;
};

typedef CTList<PolyVertStruct*> PolyVertStructList;

struct PolyLine
{
    PolyLine();

	// DIEHARD: no destructor body, because the vertex list owns its vertices

    void UpdateColorAlpha(LTFLOAT fTimeDelta, LTBOOL bAdjustColors);

    LTVector vInnerColorStart;
    LTVector vInnerColorEnd;
    LTVector vOuterColorStart;
    LTVector vOuterColorEnd;
    LTFLOAT  fAlphaStart;
    LTFLOAT  fAlphaEnd;
    LTFLOAT  fLifeTime;
    LTFLOAT  fAlphaLifeTime;
    LTFLOAT  fStartTime;

	PolyVertStructList list;
};

typedef CTList<PolyLine*> PolyLineList;

class CPolyLineFX : public CBasePolyDrawFX
{
	public :

		CPolyLineFX();

		~CPolyLineFX();

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();
        virtual LTBOOL CreateObject(ILTClient* pClientDE);

		PolyLineList*	GetLines();
        LTVector         GetVertPos(PolyVertStruct *pVert);

        LTBOOL   AddLine(PLFXLINESTRUCT ls);

        LTBOOL   HasBeenDrawn()      const;

	protected :

        virtual LTBOOL Draw();	// DIEHARD: no ILTCustomDraw

		PLFXCREATESTRUCT	m_cs;

		PolyLineList		m_Lines;
        LTBOOL       m_bHasBeenDrawn;
		DHTEXTURE		m_hTexture;				// DIEHARD: Init's texture handle

		// DIEHARD: inline, because nothing calls a DeleteLines
		void DeleteLines() { m_Lines.Clear(); }

        LTBOOL       Setup();
        LTFLOAT      CalcCurOffset(int nVertexNum);
        LTBOOL       SetupLine(PolyLine* pLine, LTVector vStartPos, LTVector vEndPos);
};

#endif // __DH_POLY_LINE_FX_DH_H__
