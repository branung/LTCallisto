// Die Hard's copy of NOLF's PolyLineFX.cpp, with its changes marked DIEHARD.
// Lines and vertices are allocated with new, with no banks, and Draw uses the engine's draw primitive interface.

#include "BasePolyDrawFX_dh.h"	// Die Hard's CBasePolyDrawFX and CTList, ahead of NOLF's headers
#include "iltclient.h"
#include "iltcustomdraw.h"
#include "VarTrack.h"

extern ILTClient* g_pLTClient;

HOBJECT DieHard_GetCamera();			// in ShellGlue.cpp
float GetRandom(float min, float max);

// DIEHARD: Die Hard's visible user flag, bit 16
#define DH_USRFLG_VISIBLE (1<<16)

// Adapters over Jupiter's interfaces
#include "dh_ltdrawprim.h"

// DIEHARD: the vertex Draw fills, NOLF's LTVertex without m_RHW and m_Specular, which is Jupiter's LT_VERTGT layout
class DHLTVertex
{
public:
	LTVector		m_Vec;
	LTVertexColor	m_Color;
	float			m_TU, m_TV;
};

#include "PolyLineFX_dh.h"

// ----------------------------------------------------------------------- //

VarTrack g_vtTestingTexture;
VarTrack g_vtTextureAddr;
VarTrack g_vtTextureColor;
VarTrack g_vtTextureAlpha;
VarTrack g_vtTexture;

// DIEHARD: no vertex or line banks.

// DIEHARD: inline here
inline LTMatrix GetCameraTransform(HOBJECT hCamera)
{
    LTVector vPos, vRight, vUp, vForward;
    LTRotation dRot;

    g_pLTClient->GetObjectPos(hCamera, &vPos);
    g_pLTClient->GetObjectRotation(hCamera, &dRot);
    g_pLTClient->GetRotationVectors(&dRot, &vUp, &vRight, &vForward);

	vPos.x = -vPos.x;
	vPos.y = -vPos.y;
	vPos.z = -vPos.z;

    LTMatrix mTran, mRot, mFull;

	Mat_SetBasisVectors(&mRot, &vRight, &vUp, &vForward);
	MatTranspose3x3(&mRot);

	Mat_Identity(&mTran);
	mTran.m[0][3] = vPos.x;
	mTran.m[1][3] = vPos.y;
	mTran.m[2][3] = vPos.z;

	MatMul(&mFull, &mRot, &mTran);

	return mFull;
}

// DIEHARD: out of line in Die Hard, because CTracerFX::Update calls them
PolyLineList* CPolyLineFX::GetLines() { return &m_Lines; }

LTBOOL CPolyLineFX::HasBeenDrawn() const { return m_bHasBeenDrawn; }

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::CPolyLineFX
//
// ----------------------------------------------------------------------- //

// DIEHARD: m_bHasBeenDrawn is set in the body
CPolyLineFX::CPolyLineFX() : CBasePolyDrawFX()
{
	m_bHasBeenDrawn = LTFALSE;
	m_Lines.Init(LTTRUE);	// DIEHARD: the list owns its lines
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::~CPolyLineFX
//
// ----------------------------------------------------------------------- //

CPolyLineFX::~CPolyLineFX()
{
	DeleteLines();
}

// ----------------------------------------------------------------------- //
// DIEHARD: the four structs' constructors are out of line, here after the destructor
// ----------------------------------------------------------------------- //

PolyLine::PolyLine()
{
	fAlphaStart		= 0.0f;
	fAlphaEnd		= 0.0f;
	fLifeTime		= 0.0f;
	fAlphaLifeTime	= 0.0f;
	fStartTime		= 0.0f;

	vInnerColorStart.Init();
	vInnerColorEnd.Init();
	vOuterColorStart.Init();
	vOuterColorEnd.Init();
}

PolyVertStruct::PolyVertStruct()
{
	fOffset			= 0.0f;
	fPosOffset		= 0.0f;
	fCurAlpha		= 0.0f;

	vPos.Init();
	vCurInnerColor.Init();
	vCurOuterColor.Init();
}

PLFXLINESTRUCT::PLFXLINESTRUCT()
{
	vStartPos.Init();
	vEndPos.Init();
	vInnerColorStart.Init();
	vInnerColorEnd.Init();
	vOuterColorStart.Init();
	vOuterColorEnd.Init();
	fAlphaStart		= 0.0f;
	fAlphaEnd		= 0.0f;
	fLifeTime		= 0.0f;
	fAlphaLifeTime	= 0.0f;
}

PLFXCREATESTRUCT::PLFXCREATESTRUCT()
{
	vStartPos.Init();
	vEndPos.Init();

	fMinWidth				= 0.0f;
	fMaxWidth				= 0.0f;
	fPerturb				= 0.0f;
    bUseObjectRotation      = LTFALSE;
    bDontFadeAlphaAtEdge    = LTFALSE;
    bAlignFlat              = LTFALSE;
    bAlignUp                = LTFALSE;
    bAlignUsingRot          = LTFALSE;
    bNoZ                    = LTFALSE;
    bAdditive               = LTFALSE;
    bMultiply               = LTFALSE;
	nWidthStyle				= 0;
	nNumSegments			= 0;
	fMinDistMult			= 0.5f;
	fMaxDistMult			= 2.5f;
    bLinesShareNormal       = LTTRUE;
	pTexture				= LTNULL;
	dwTexAddr				= LTTEXADDR_WRAP;
	dwColorOp				= LTOP_MODULATE;

	vInnerColorStart.Init();
	vInnerColorEnd.Init();
	vOuterColorStart.Init();
	vOuterColorEnd.Init();
	fAlphaStart		= 0.0f;
	fAlphaEnd		= 0.0f;
	fLifeTime		= 0.0f;
	fAlphaLifeTime	= 0.0f;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::Init
//
// ----------------------------------------------------------------------- //

LTBOOL CPolyLineFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage)
{
	// Client-side only...

    return LTFALSE;
}

LTBOOL CPolyLineFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CBasePolyDrawFX::Init(psfxCreateStruct)) return LTFALSE;

	PLFXCREATESTRUCT* pplfx = (PLFXCREATESTRUCT*)psfxCreateStruct;

	m_cs   = *pplfx;
	m_vPos = m_cs.vStartPos;

	if (!g_vtTextureAddr.IsInitted())
	{
		g_vtTextureAddr.Init(g_pLTClient, "TexAddr", LTNULL, 0.0f);
	}

	if (!g_vtTextureColor.IsInitted())
	{
		g_vtTextureColor.Init(g_pLTClient, "TexColor", LTNULL, 0.0f);
	}

	if (!g_vtTextureAlpha.IsInitted())
	{
		g_vtTextureAlpha.Init(g_pLTClient, "TexAlpha", LTNULL, 0.0f);
	}

	if (!g_vtTexture.IsInitted())
	{
		g_vtTexture.Init(g_pLTClient, "Tex", "fxtest09", 0.0f);
	}

	if (!g_vtTestingTexture.IsInitted())
	{
		g_vtTestingTexture.Init(g_pLTClient, "TexTest", LTNULL, 0.0f);
	}

	// DIEHARD: look the texture up, and without one, draw untextured
	if (m_cs.pTexture)
	{
		if (((DHLTCLIENTPOLYVIEW*)g_pLTClient)->m_pTexInterface->FindTextureFromName(m_hTexture, m_cs.pTexture) != LT_OK &&
			((DHLTCLIENTPOLYVIEW*)g_pLTClient)->m_pTexInterface->CreateTextureFromName(m_hTexture, m_cs.pTexture) != LT_OK)
		{
			m_hTexture = LTNULL;
		}
	}
	else
	{
		m_hTexture = LTNULL;
	}

	if (!m_hTexture)
	{
		m_cs.pTexture = LTNULL;
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::CreateObject
//
// ----------------------------------------------------------------------- //

LTBOOL CPolyLineFX::CreateObject(ILTClient *pClientDE)
{
    if (!CBasePolyDrawFX::CreateObject(pClientDE)) return LTFALSE;

	// Validate our init info...

    if (m_cs.nNumSegments < 1) return LTFALSE;


	// Set up the poly line...

	return Setup();
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::Setup
//
// ----------------------------------------------------------------------- //

LTBOOL CPolyLineFX::Setup()
{
	// Clear list if necessary...
	DeleteLines();

    m_bHasBeenDrawn = LTFALSE;


	// Add the first (only?) line...

	PLFXLINESTRUCT ls;

	ls.vStartPos		= m_cs.vStartPos;
	ls.vEndPos			= m_cs.vEndPos;
	ls.fAlphaStart		= m_cs.fAlphaStart;
	ls.fAlphaEnd		= m_cs.fAlphaEnd;
	ls.fLifeTime		= m_cs.fLifeTime;
	ls.fAlphaLifeTime	= m_cs.fAlphaLifeTime;
	ls.vInnerColorStart	= m_cs.vInnerColorStart;
	ls.vInnerColorEnd	= m_cs.vInnerColorEnd;
	ls.vOuterColorStart	= m_cs.vOuterColorStart;
	ls.vOuterColorEnd	= m_cs.vOuterColorEnd;

	return AddLine(ls);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::AddLine
//
// ----------------------------------------------------------------------- //

LTBOOL CPolyLineFX::AddLine(PLFXLINESTRUCT ls)
{
	PolyLine* pLine = new PolyLine;	// DIEHARD: new, not a bank
    if (!pLine) return LTFALSE;

    pLine->list.Init(LTTRUE);		// DIEHARD: the line owns its vertices

	pLine->fAlphaStart		= ls.fAlphaStart;
	pLine->fAlphaEnd		= ls.fAlphaEnd;
	pLine->fLifeTime		= ls.fLifeTime;
	pLine->fAlphaLifeTime	= ls.fAlphaLifeTime;
	pLine->vInnerColorStart	= ls.vInnerColorStart;
	pLine->vInnerColorEnd	= ls.vInnerColorEnd;
	pLine->vOuterColorStart	= ls.vOuterColorStart;
	pLine->vOuterColorEnd	= ls.vOuterColorEnd;
    pLine->fStartTime       = g_pLTClient->GetTime();

	if (SetupLine(pLine, ls.vStartPos, ls.vEndPos))
	{
		m_Lines.AddTail(pLine);
	}
	else
	{
		delete pLine;
        return LTFALSE;
	}

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::SetupLine
//
// ----------------------------------------------------------------------- //

LTBOOL CPolyLineFX::SetupLine(PolyLine* pLine, LTVector vStartPos, LTVector vEndPos)
{
    if (!pLine) return LTFALSE;

	// Make all the verticies relative to the object's position...

    LTVector vPos = vStartPos;
    LTVector vDir = (vEndPos - vStartPos);
	float fDist  = vDir.Mag();
	float fTotalDist = fDist;

	vDir.Norm();

    LTRotation rRot;
	if (m_cs.bUseObjectRotation)
	{
		rRot = m_rRot;
	}
	else
	{
        g_pLTClient->AlignRotation(&rRot, &vDir, LTNULL);
	}

    LTVector vU, vR, vF;
    g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

	float fMinDist = fDist / m_cs.nNumSegments;
	fMinDist *= m_cs.fMinDistMult;
	float fMaxDist = fMinDist * m_cs.fMaxDistMult;

	PolyVertStruct* pCurVert;

	for (int i=0; i <= m_cs.nNumSegments; i++)
	{
		// Get a new vert from the list
        pCurVert = new PolyVertStruct;	// DIEHARD: new, not a bank
        if (!pCurVert) return LTFALSE;

		// Set up the vertex
		pCurVert->fPosOffset = fTotalDist - fDist;
		pCurVert->vPos		 = vPos - m_vPos;
		pCurVert->fOffset	 = CalcCurOffset(i);

		pLine->list.AddTail(pCurVert);

		float fNewDist = GetRandom(fMinDist, fMaxDist);
		fDist -= fNewDist;

		if (fDist > 0.0)
		{
			vPos += (vF * fNewDist);
			vPos += (vU * GetRandom(-m_cs.fPerturb, m_cs.fPerturb));
			vPos += (vR * GetRandom(-m_cs.fPerturb, m_cs.fPerturb));
		}

		// Calculate end point vert...

		if (i == m_cs.nNumSegments)
		{
			pCurVert->fPosOffset = fTotalDist;
			pCurVert->vPos = vEndPos - m_vPos;
		}
	}


    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::CalcCurOffset
//
// ----------------------------------------------------------------------- //

LTFLOAT CPolyLineFX::CalcCurOffset(int nVertexNum)
{
	// Determine the offset to use...

	float fMaxOffset = m_cs.fMaxWidth/2.0f;
	float fMinOffset = m_cs.fMinWidth/2.0f;
	float fWidth = fMaxOffset - fMinOffset;
	float fHalfNumVerts = float(m_cs.nNumSegments+1)/2.0f;

    LTFLOAT fOffset = 0.0f;

	switch (m_cs.nWidthStyle)
	{
		case PLWS_CONSTANT :
		{
			fOffset = fWidth / 2.0f;
		}
		break;

		case PLWS_SMALL_TO_BIG :
		{
			fOffset = fMinOffset + (fWidth * float(nVertexNum) / float(m_cs.nNumSegments));
		}
		break;

		case PLWS_SMALL_TO_SMALL :
		{
			if (nVertexNum < (int)fHalfNumVerts)
			{
				fOffset = fMinOffset + (fWidth * float(nVertexNum) / fHalfNumVerts);
			}
			else
			{
				fOffset = fMaxOffset - (fWidth * (float(nVertexNum+1) - fHalfNumVerts) / fHalfNumVerts);
			}
		}
		break;

		default:
		case PLWS_BIG_TO_SMALL :
		{
			fOffset = fMaxOffset - (fWidth * float(nVertexNum) / float(m_cs.nNumSegments));
		}
		break;
	}

	return fOffset;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::Draw
//
//	PURPOSE:	Draw the poly line
//
// ----------------------------------------------------------------------- //
LTBOOL CPolyLineFX::Draw()
{
	// DIEHARD: the engine's draw primitive interface, not a custom draw argument
	CDHDrawPrim* pDraw = ((DHLTCLIENTPOLYVIEW*)g_pLTClient)->m_pDrawPrim;

    if (!pDraw || m_Lines.GetLength() < 1) return LTFALSE;

	// DIEHARD: no state is saved or restored

	pDraw->SetTransformType(2);
	pDraw->SetAlphaBlendMode(0);

	if (m_cs.bAdditive)
	{
		pDraw->SetAlphaBlendMode(1);
	}
	else if (m_cs.bMultiply)
	{
		pDraw->SetAlphaBlendMode(6);
	}

	if (m_cs.bNoZ)
	{
		pDraw->SetZBufferMode(1);
	}

	if (m_cs.pTexture)
	{
		pDraw->SetTexture(m_hTexture);
	}
	else
	{
		pDraw->SetTexture(LTNULL);
	}
	pDraw->SetColorOp(m_cs.dwColorOp);

	if (m_cs.pTexture)
	{
		pDraw->SetColorOp(3);
	}

	// DIEHARD: no TexTest block

	// Calculate the transform relative to the camera...

	HLOCALOBJ hCamera = DieHard_GetCamera();
    if (!hCamera) return LTFALSE;

    LTRotation rRot;


	// Used to align the segments using our rotation (usually used with
	// m_cs.bAlignFlat or m_cs.bAlignUp...

	if (m_cs.bAlignUsingRot)
	{
		rRot = m_rRot;
	}
	else
	{
        g_pLTClient->GetObjectRotation(hCamera, &rRot);
	}


    LTVector vU, vR, vF;
    g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

    LTMatrix mCam, mInvCam;
	mCam = GetCameraTransform(hCamera);
	mCam.Normalize();

	mInvCam = mCam.MakeInverseTransform();
	mInvCam.Normalize();

    DHLTVertex verts[4];

	PolyLine** pLine = m_Lines.GetItem(TLIT_FIRST);

	// DIEHARD: no really close flag

    LTBOOL bCalculatedNormal = LTFALSE;

    LTVector vPt1, vPt2, vPt1Trans, vPt2Trans, vDir;
    LTVector vPt2MinusNonTrans, vPt2PlusNonTrans;
    LTVector vLastPt2;
    LTVector vLastPt2MinusNonTrans;
    LTVector vLastPt2PlusNonTrans;

	float x, y;

	while (pLine && *pLine)
	{
		PolyVertStruct** pCurVert  = (*pLine)->list.GetItem(TLIT_FIRST);
		PolyVertStruct** pNextVert = (*pLine)->list.GetItem(TLIT_NEXT);
        if (!pCurVert || !*pCurVert || !pNextVert || !*pNextVert) return LTFALSE;

		vPt1 = GetVertPos(*pCurVert);
		vPt2 = GetVertPos(*pNextVert);

		MatVMul(&vPt1Trans, &mCam, &vPt1);
		MatVMul(&vPt2Trans, &mCam, &vPt2);

		if (m_cs.bLinesShareNormal || !bCalculatedNormal)
		{
			x = (vPt2Trans.y - vPt1Trans.y);
			y = -(vPt2Trans.x - vPt1Trans.x);

			vDir.Init(x, y, 0.0f);
			vDir.Norm();

            bCalculatedNormal = LTTRUE;
		}

		// Initialize last values...

		vLastPt2 = vPt1;
		vLastPt2MinusNonTrans = vPt1Trans - (vDir * (*pCurVert)->fOffset);
		vLastPt2PlusNonTrans  = vPt1Trans + (vDir * (*pCurVert)->fOffset);

		PolyVertStruct** pNextNextVert = (*pLine)->list.GetItem(TLIT_NEXT);

		while (pNextVert)
		{
			vPt1 = GetVertPos(*pCurVert);
			vPt2 = GetVertPos(*pNextVert);

			MatVMul(&vPt1Trans, &mCam, &vPt1);
			MatVMul(&vPt2Trans, &mCam, &vPt2);

			if (!m_cs.bLinesShareNormal)
			{
				x = (vPt2Trans.y - vPt1Trans.y);
				y = -(vPt2Trans.x - vPt1Trans.x);

				vDir.Init(x, y, 0.0f);
				vDir.Norm();

				if (pNextNextVert)
				{
					// Calculate normal for the next segment...

                    LTVector vPt3Trans;
                    LTVector vVertPos; vVertPos = GetVertPos(*pNextNextVert);
					MatVMul(&vPt3Trans, &mCam, &vVertPos);

					x = (vPt3Trans.y - vPt2Trans.y);
					y = -(vPt3Trans.x - vPt2Trans.x);

                    LTVector vDir2(x, y, 0.0f);
					vDir2.Norm();

                    LTVector vNewDir = (vDir + vDir2) / 2.0f;

					vPt2MinusNonTrans = vPt2Trans - (vNewDir * (*pNextVert)->fOffset);
					vPt2PlusNonTrans  = vPt2Trans + (vNewDir * (*pNextVert)->fOffset);
				}
				else
				{
					vPt2MinusNonTrans = vPt2Trans - (vDir * (*pNextVert)->fOffset);
					vPt2PlusNonTrans  = vPt2Trans + (vDir * (*pNextVert)->fOffset);
				}
			}
			else
			{
				vPt2MinusNonTrans = vPt2Trans - (vDir * (*pNextVert)->fOffset);
				vPt2PlusNonTrans  = vPt2Trans + (vDir * (*pNextVert)->fOffset);
			}


			// Set up lower left vertex...

			if (m_cs.bAlignUp)
			{
				verts[0].m_Vec = (vLastPt2 + (-vU * (*pNextVert)->fOffset));
			}
			else if (m_cs.bAlignFlat)
			{
				verts[0].m_Vec = (vLastPt2 + (-vR * (*pNextVert)->fOffset));
			}
			else
			{
				verts[0].m_Vec = vLastPt2MinusNonTrans;
				MatVMul_InPlace(&mInvCam, &(verts[0].m_Vec));
			}

			verts[0].m_Color.Init(
                (uint8)((*pCurVert)->vCurOuterColor.x),
                (uint8)((*pCurVert)->vCurOuterColor.y),
                (uint8)((*pCurVert)->vCurOuterColor.z),
                (uint8) (m_cs.bDontFadeAlphaAtEdge ? ((*pCurVert)->fCurAlpha) : 0));
			verts[0].m_TU = 0.0;
			verts[0].m_TV = 0.0;


			// Set up upper left vertex...

			if (m_cs.bAlignUp)
			{
				verts[1].m_Vec = (vLastPt2 + (vU * (*pNextVert)->fOffset));
			}
			else if (m_cs.bAlignFlat)
			{
				verts[1].m_Vec = (vLastPt2 + (vR * (*pNextVert)->fOffset));
			}
			else
			{
				verts[1].m_Vec = vLastPt2PlusNonTrans;
				MatVMul_InPlace(&mInvCam, &(verts[1].m_Vec));
			}

			verts[1].m_Color.Init(
                (uint8)((*pCurVert)->vCurInnerColor.x),
                (uint8)((*pCurVert)->vCurInnerColor.y),
                (uint8)((*pCurVert)->vCurInnerColor.z),
                (uint8)((*pCurVert)->fCurAlpha));
			verts[1].m_TU = 0.0;
			verts[1].m_TV = 1.0;


			// Set up upper right vertex...

			if (m_cs.bAlignUp)
			{
				verts[2].m_Vec = (vPt2 + (vU * (*pNextVert)->fOffset));
			}
			else if (m_cs.bAlignFlat)
			{
				verts[2].m_Vec = (vPt2 + (vR * (*pNextVert)->fOffset));
			}
			else
			{
				verts[2].m_Vec = vPt2PlusNonTrans;
				MatVMul_InPlace(&mInvCam, &(verts[2].m_Vec));
			}

			verts[2].m_Color.Init(
                (uint8)((*pNextVert)->vCurInnerColor.x),
                (uint8)((*pNextVert)->vCurInnerColor.y),
                (uint8)((*pNextVert)->vCurInnerColor.z),
                (uint8)((*pNextVert)->fCurAlpha));
			verts[2].m_TU = 1.0;
			verts[2].m_TV = 1.0;


			// Set up lower right vertex...

			if (m_cs.bAlignUp)
			{
				verts[3].m_Vec = (vPt2 + (-vU * (*pNextVert)->fOffset));
			}
			else if (m_cs.bAlignFlat)
			{
				verts[3].m_Vec = (vPt2 + (-vR * (*pNextVert)->fOffset));
			}
			else
			{
				verts[3].m_Vec = vPt2MinusNonTrans;
				MatVMul_InPlace(&mInvCam, &(verts[3].m_Vec));
			}

			verts[3].m_Color.Init(
                (uint8)((*pNextVert)->vCurOuterColor.x),
                (uint8)((*pNextVert)->vCurOuterColor.y),
                (uint8)((*pNextVert)->vCurOuterColor.z),
                (uint8)(m_cs.bDontFadeAlphaAtEdge ? ((*pNextVert)->fCurAlpha) : 0));
			verts[3].m_TU = 1.0;
			verts[3].m_TV = 0.0;

			// Draw the poly...

			pDraw->DrawPrim(verts, 1);	// DIEHARD: one quad

			// Save value of last points...

			vLastPt2 = vPt2;
			vLastPt2MinusNonTrans = vPt2MinusNonTrans;
			vLastPt2PlusNonTrans  = vPt2PlusNonTrans;

			// Get next verts...

			pCurVert	  = pNextVert;
			pNextVert	  = pNextNextVert;
			pNextNextVert = (*pLine)->list.GetItem(TLIT_NEXT);

            m_bHasBeenDrawn = LTTRUE;
		}

		pLine = m_Lines.GetItem(TLIT_NEXT);
	}

	// DIEHARD: no states to restore

	return m_bHasBeenDrawn;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::GetVertPos
//
// ----------------------------------------------------------------------- //

LTVector CPolyLineFX::GetVertPos(PolyVertStruct *pVert)
{
	if (m_cs.bUseObjectRotation)
	{
        LTVector vU, vR, vF;
        g_pLTClient->GetRotationVectors(&m_rRot, &vU, &vR, &vF);

		return m_vPos + (vF * pVert->fPosOffset);
	}

	return (pVert->vPos + m_vPos);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolyLineFX::Update
//
// ----------------------------------------------------------------------- //

LTBOOL CPolyLineFX::Update()
{
    if (m_bWantRemove) return LTFALSE;

	// Hide/show poly line if necessary...

	if (m_hServerObject)
	{
        uint32 dwUserFlags;
        g_pLTClient->GetObjectUserFlags(m_hServerObject, &dwUserFlags);

		if (!(dwUserFlags & DH_USRFLG_VISIBLE))
		{
			// DIEHARD: clears the user flag's bit, not FLAG_VISIBLE
			m_Flags &= ~DH_USRFLG_VISIBLE;
            return LTTRUE;
		}
		else
		{
			m_Flags |= FLAG_VISIBLE;
		}
	}


	// Update the color and alpha for all the lines...

    LTFLOAT fTime = g_pLTClient->GetTime();
	PolyLine** ppLine = m_Lines.GetItem(TLIT_FIRST);

	while (ppLine && *ppLine)
	{
		// DIEHARD: the line is read through ppLine again after the update
		LTFLOAT fTimeDelta = fTime - (*ppLine)->fStartTime;

		(*ppLine)->UpdateColorAlpha(fTimeDelta, (m_cs.bAdditive || m_cs.bMultiply));

		PolyLine* pLine = *ppLine;

		if (fTimeDelta > pLine->fLifeTime)
		{
			m_Lines.Remove(pLine);	// DIEHARD: the list deletes the line

            ppLine = m_Lines.GetItem(TLIT_CURRENT);
		}
		else
		{
			ppLine = m_Lines.GetItem(TLIT_NEXT);
		}
	}


	return m_Lines.GetLength();
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PolyLine::UpdateColorAlpha
//
// ----------------------------------------------------------------------- //

void PolyLine::UpdateColorAlpha(LTFLOAT fTimeDelta, LTBOOL bAdjustColors)
{
	PolyVertStruct** pCurVert  = list.GetItem(TLIT_FIRST);

	while (pCurVert && *pCurVert)
	{
		PolyVertStruct* pCur = (*pCurVert);

		// If using additive or multiply blending, colors needs to be
		// adjusted to change alpha...

		pCur->UpdateColorAlpha(this, fTimeDelta, bAdjustColors);

		pCurVert = list.GetItem(TLIT_NEXT);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PolyVertStruct::UpdateColorAlpha
//
// ----------------------------------------------------------------------- //

void PolyVertStruct::UpdateColorAlpha(PolyLine* pLine, LTFLOAT fTimeDelta,
                                      LTBOOL bAdjustColors)
{
	if (!pLine) return;

    LTFLOAT fAlphaPercent = 1.0f;

	if (pLine->fAlphaLifeTime > 0.0f)
	{
		fAlphaPercent = (pLine->fAlphaStart + (fTimeDelta * (pLine->fAlphaEnd - pLine->fAlphaStart) / pLine->fAlphaLifeTime));
		fAlphaPercent = fAlphaPercent < 0.0f ? 0.0f : (fAlphaPercent > 1.0f ? 1.0f : fAlphaPercent);
	}

	fCurAlpha = 255.0f * fAlphaPercent;

	vCurInnerColor.x = pLine->vInnerColorStart.x + (fTimeDelta * (pLine->vInnerColorEnd.x - pLine->vInnerColorStart.x) / pLine->fLifeTime);
	vCurInnerColor.x = vCurInnerColor.x < 0.0f ? 0.0f : (vCurInnerColor.x > 255.0f ? 255.0f : vCurInnerColor.x);
	vCurInnerColor.y = pLine->vInnerColorStart.y + (fTimeDelta * (pLine->vInnerColorEnd.y - pLine->vInnerColorStart.y) / pLine->fLifeTime);
	vCurInnerColor.y = vCurInnerColor.y < 0.0f ? 0.0f : (vCurInnerColor.y > 255.0f ? 255.0f : vCurInnerColor.y);
	vCurInnerColor.z = pLine->vInnerColorStart.z + (fTimeDelta * (pLine->vInnerColorEnd.z - pLine->vInnerColorStart.z) / pLine->fLifeTime);
	vCurInnerColor.z = vCurInnerColor.z < 0.0f ? 0.0f : (vCurInnerColor.z > 255.0f ? 255.0f : vCurInnerColor.z);

	vCurOuterColor.x = pLine->vOuterColorStart.x + (fTimeDelta * (pLine->vOuterColorEnd.x - pLine->vOuterColorStart.x) / pLine->fLifeTime);
	vCurOuterColor.x = vCurOuterColor.x < 0.0f ? 0.0f : (vCurOuterColor.x > 255.0f ? 255.0f : vCurOuterColor.x);
	vCurOuterColor.y = pLine->vOuterColorStart.y + (fTimeDelta * (pLine->vOuterColorEnd.y - pLine->vOuterColorStart.y) / pLine->fLifeTime);
	vCurOuterColor.y = vCurOuterColor.y < 0.0f ? 0.0f : (vCurOuterColor.y > 255.0f ? 255.0f : vCurOuterColor.y);
	vCurOuterColor.z = pLine->vOuterColorStart.z + (fTimeDelta * (pLine->vOuterColorEnd.z - pLine->vOuterColorStart.z) / pLine->fLifeTime);
	vCurOuterColor.z = vCurOuterColor.z < 0.0f ? 0.0f : (vCurOuterColor.z > 255.0f ? 255.0f : vCurOuterColor.z);

	if (bAdjustColors)
	{
		vCurInnerColor.x *= fAlphaPercent;
		vCurInnerColor.y *= fAlphaPercent;
		vCurInnerColor.z *= fAlphaPercent;

		vCurOuterColor.x *= fAlphaPercent;
		vCurOuterColor.y *= fAlphaPercent;
		vCurOuterColor.z *= fAlphaPercent;
	}
}

