// Die Hard's copy of NOLF's PolyDebrisFX.cpp, with its changes marked DIEHARD.
// The base is Die Hard's CDHDebrisFX, and the five poly lines are held in the class, with no bank.

#include "PolyLineFX_dh.h"		// Die Hard's CPolyLineFX and CTList, ahead of NOLF's headers
#include "DebrisFX_dh.h"		// Die Hard's CDHDebrisFX
#include "iltclient.h"
#include "VarTrack.h"

extern ILTClient* g_pLTClient;
HOBJECT DieHard_GetCamera();			// in ShellGlue.cpp
int GetRandom(int lo, int hi);
float GetRandom(float min, float max);

#include "FXStructs_dh.h"	// CPolyDebrisFX, the record

VarTrack	g_cvarPolyDebrisTrailTime;
VarTrack	g_cvarPolyDebrisScaleDist;
VarTrack	g_cvarPolyDebrisMinDistScale;
VarTrack	g_cvarPolyDebrisMaxDistScale;


#include "PolyDebrisFX.h"

// DIEHARD: out of line
CPolygonDebrisFX::CPolygonDebrisFX() : CDHDebrisFX()
{
	m_nNumPolies = 0;
    memset(m_Polies, 0, sizeof(m_Polies));
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolygonDebrisFX::Init
//
//	PURPOSE:	Init the polygon debris
//
// ----------------------------------------------------------------------- //

LTBOOL CPolygonDebrisFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!psfxCreateStruct) return LTFALSE;

	m_cs = *(POLYDEBRISCREATESTRUCT*)psfxCreateStruct;

	DHDEBRISCREATESTRUCT debris;

    g_pLTClient->AlignRotation(&(debris.rRot), &m_cs.vNormal, LTNULL);
	debris.vPos				= m_cs.vPos + (m_cs.vDir * m_cs.PolyDebrisFX.fDirOffset);
	debris.vMinVel			= m_cs.PolyDebrisFX.vMinVel;
	debris.vMaxVel			= m_cs.PolyDebrisFX.vMaxVel;
	debris.fMinLifeTime		= m_cs.PolyDebrisFX.fMinDuration;
	debris.fMaxLifeTime		= m_cs.PolyDebrisFX.fMaxDuration;
	debris.nNumDebris		= GetRandom(m_cs.PolyDebrisFX.nMinDebris, m_cs.PolyDebrisFX.nMaxDebris);
	debris.nMinBounce		= m_cs.PolyDebrisFX.nMinBounce;
	debris.nMaxBounce		= m_cs.PolyDebrisFX.nMaxBounce;
	debris.fGravityScale	= m_cs.PolyDebrisFX.fGravityScale;
	debris.vMinDOffset		= m_cs.PolyDebrisFX.vMinDOffset;
	debris.vMaxDOffset		= m_cs.PolyDebrisFX.vMaxDOffset;
	debris.bDirOffsetOnly	= m_cs.PolyDebrisFX.bDirOffsetOnly;

    if (!CDHDebrisFX::Init(&debris)) return LTFALSE;

	// DIEHARD: no m_ds.bBounce (Die Hard's create struct has none)

	// DIEHARD: Die Hard's defaults (0.015, 150, 0.1, 3; NOLF's are 0.25, 150, 1, 1)
	if (!g_cvarPolyDebrisTrailTime.IsInitted())
	{
		g_cvarPolyDebrisTrailTime.Init(g_pLTClient, "PolyDebrisTrailTime", LTNULL, 0.015f);
	}

	if (!g_cvarPolyDebrisScaleDist.IsInitted())
	{
		g_cvarPolyDebrisScaleDist.Init(g_pLTClient, "PolyDebrisScaleDist", LTNULL, 150.0f);
	}

	if (!g_cvarPolyDebrisMinDistScale.IsInitted())
	{
		g_cvarPolyDebrisMinDistScale.Init(g_pLTClient, "PolyDebrisMinDistScale", LTNULL, 0.1f);
	}

	if (!g_cvarPolyDebrisMaxDistScale.IsInitted())
	{
		g_cvarPolyDebrisMaxDistScale.Init(g_pLTClient, "PolyDebrisMaxDistScale", LTNULL, 3.0f);
	}

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolygonDebrisFX::IsValidDebris
//
//	PURPOSE:	Is this debris object valid
//
// ----------------------------------------------------------------------- //

LTBOOL CPolygonDebrisFX::IsValidDebris(int i)
{
    if (i < 0 || i >= m_ds.nNumDebris) return LTFALSE;

	return (i < m_nNumPolies && m_Polies[i]);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolygonDebrisFX::CreateDebris
//
//	PURPOSE:	Create a debris poly
//
// ----------------------------------------------------------------------- //

void CPolygonDebrisFX::CreateDebris(int i, LTVector vPos)
{
	// DIEHARD: no test of m_Polies[i]
	if (i < 0 || i >= m_ds.nNumDebris || i != m_nNumPolies) return;

	// Create a poly debris object...

	PLFXCREATESTRUCT pls;

    LTVector vLength = (m_cs.vDir * GetRandom(m_cs.PolyDebrisFX.fMinLength, m_cs.PolyDebrisFX.fMaxLength)) / 2.0f;

    LTVector vMinC1 = m_cs.PolyDebrisFX.vMinColor1;
    LTVector vMaxC1 = m_cs.PolyDebrisFX.vMaxColor1;
    LTVector vMinC2 = m_cs.PolyDebrisFX.vMinColor2;
    LTVector vMaxC2 = m_cs.PolyDebrisFX.vMaxColor2;

	pls.pTexture			= m_cs.PolyDebrisFX.szTexture[0] ? m_cs.PolyDebrisFX.szTexture : LTNULL;
	pls.vStartPos			= vPos - vLength;
	pls.vEndPos				= vPos + vLength;
    // Drawn last argument first, as retail does, because Clang evaluates arguments left to right
    const LTFLOAT fDHArg9_z = (LTFLOAT)(GetRandom(vMinC1.z, vMaxC1.z));
    const LTFLOAT fDHArg9_y = (LTFLOAT)(GetRandom(vMinC1.y, vMaxC1.y));
    const LTFLOAT fDHArg9_x = (LTFLOAT)(GetRandom(vMinC1.x, vMaxC1.x));
    pls.vInnerColorStart    = LTVector(fDHArg9_x, fDHArg9_y, fDHArg9_z);
    // Drawn last argument first, as retail does, because Clang evaluates arguments left to right
    const LTFLOAT fDHArg10_z = (LTFLOAT)(GetRandom(vMinC2.z, vMaxC2.z));
    const LTFLOAT fDHArg10_y = (LTFLOAT)(GetRandom(vMinC2.y, vMaxC2.y));
    const LTFLOAT fDHArg10_x = (LTFLOAT)(GetRandom(vMinC2.x, vMaxC2.x));
    pls.vInnerColorEnd      = LTVector(fDHArg10_x, fDHArg10_y, fDHArg10_z);
	pls.vOuterColorStart	= pls.vInnerColorStart;
	pls.vOuterColorEnd		= pls.vInnerColorEnd;
	pls.fAlphaStart			= m_cs.PolyDebrisFX.fInitialAlpha;
	pls.fAlphaEnd			= m_cs.PolyDebrisFX.fFinalAlpha;
	pls.fMinWidth			= 0.0f;
	pls.fMaxWidth			= GetRandom(m_cs.PolyDebrisFX.fMinWidth, m_cs.PolyDebrisFX.fMaxWidth);
	pls.fLifeTime			= m_fDebrisLife[i];		// DIEHARD: one load, copied as a dword
	pls.fAlphaLifeTime		= m_fDebrisLife[i];
	pls.bAdditive			= m_cs.PolyDebrisFX.bAdditive;
	pls.bMultiply			= m_cs.PolyDebrisFX.bMultiply;
	pls.bDontFadeAlphaAtEdge= !m_cs.PolyDebrisFX.bAdditive;
	pls.nWidthStyle			= m_cs.PolyDebrisFX.nStyle > DH_PLWS_CONSTANT ? GetRandom(DH_PLWS_BIG_TO_SMALL, DH_PLWS_CONSTANT) : m_cs.PolyDebrisFX.nStyle;
	pls.bUseObjectRotation	= !m_cs.PolyDebrisFX.bShowTrail;
	pls.bNoZ				= m_cs.PolyDebrisFX.bShowTrail;
	pls.nNumSegments		= 1;

	pls.fMinDistMult		= 1.0f;
	pls.fMaxDistMult		= 1.0f;
	pls.fPerturb			= 0.0f;

	// Scale the width based on the distance the camera is away from the
	// origin of the debris...

	HLOCALOBJ hCamera = DieHard_GetCamera();	// DIEHARD: the shell's camera
    if (hCamera)
	{
		LTVector vCamPos;
		g_pLTClient->GetObjectPos(hCamera, &vCamPos);

		vCamPos -= vPos;
		LTFLOAT fScaleVal = vCamPos.Mag() / g_cvarPolyDebrisScaleDist.GetFloat();

		fScaleVal = (fScaleVal < g_cvarPolyDebrisMinDistScale.GetFloat() ? g_cvarPolyDebrisMinDistScale.GetFloat()
			: (fScaleVal > g_cvarPolyDebrisMaxDistScale.GetFloat() ? g_cvarPolyDebrisMaxDistScale.GetFloat() : fScaleVal));

		pls.fMaxWidth *= fScaleVal;
	}

	// DIEHARD: the line is the member at m_nNumPolies, not a banked one
	if (!m_PolyLines[m_nNumPolies].Init(&pls) ||
		!m_PolyLines[m_nNumPolies].CreateObject(m_pClientDE))
	{
		return;
	}

	m_Polies[m_nNumPolies] = LTTRUE;

	m_nNumPolies++;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolygonDebrisFX::OkToRemoveDebris
//
//	PURPOSE:	See if this particular debris can be removed.
//
// ----------------------------------------------------------------------- //

LTBOOL CPolygonDebrisFX::OkToRemoveDebris(int i)
{
    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolygonDebrisFX::RemoveDebris
//
//	PURPOSE:	Remove the specified debris object
//
// ----------------------------------------------------------------------- //

void CPolygonDebrisFX::RemoveDebris(int i)
{
	if (i < 0 || i >= m_ds.nNumDebris) return;
	if (i >= m_nNumPolies) return;

	// DIEHARD: only the flag, with no base call
	m_Polies[i] = LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolygonDebrisFX::RotateDebrisToRest
//
//	PURPOSE:	Rotate the debris to the rest position
//
// ----------------------------------------------------------------------- //

// Empty in Die Hard
void CPolygonDebrisFX::RotateDebrisToRest(int i)
{
	if (i < 0 || i >= m_ds.nNumDebris) return;
	if (i >= m_nNumPolies) return;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolygonDebrisFX::SetDebrisPos
//
//	PURPOSE:	Set the debris position
//
// ----------------------------------------------------------------------- //

void CPolygonDebrisFX::SetDebrisPos(int i, LTVector vPos)
{
	if (i < 0 || i >= m_ds.nNumDebris) return;
	if (i >= m_nNumPolies) return;

	// Instead of moving the current poly, add another one at the
	// new position if we're showing a trail..

	if (m_cs.PolyDebrisFX.bShowTrail)
	{
		PLFXLINESTRUCT ls;

        LTVector vLength = (m_cs.vDir * GetRandom(m_cs.PolyDebrisFX.fMinLength, m_cs.PolyDebrisFX.fMaxLength)) / 2.0f;

		ls.vStartPos = vPos - vLength;

		// Get the last vert position...

		PolyLineList* pLines = m_PolyLines[i].GetLines();
		if (pLines->GetLength() > 0)
		{
			PolyLine** pLine = pLines->GetItem(TLIT_LAST);
			if (pLine && *pLine)
			{
				PolyVertStruct** pVert = (*pLine)->list.GetItem(TLIT_LAST);
				if (pVert && *pVert)
				{
					ls.vStartPos = m_PolyLines[i].GetVertPos((*pVert));
				}
			}
		}

        LTVector vMinC1 = m_cs.PolyDebrisFX.vMinColor1;
        LTVector vMaxC1 = m_cs.PolyDebrisFX.vMaxColor1;
        LTVector vMinC2 = m_cs.PolyDebrisFX.vMinColor2;
        LTVector vMaxC2 = m_cs.PolyDebrisFX.vMaxColor2;

		ls.vEndPos				= vPos;
        // Drawn last argument first, as retail does, because Clang evaluates arguments left to right
        const LTFLOAT fDHArg11_z = (LTFLOAT)(GetRandom(vMinC1.z, vMaxC1.z));
        const LTFLOAT fDHArg11_y = (LTFLOAT)(GetRandom(vMinC1.y, vMaxC1.y));
        const LTFLOAT fDHArg11_x = (LTFLOAT)(GetRandom(vMinC1.x, vMaxC1.x));
        ls.vInnerColorStart     = LTVector(fDHArg11_x, fDHArg11_y, fDHArg11_z);
        // Drawn last argument first, as retail does, because Clang evaluates arguments left to right
        const LTFLOAT fDHArg12_z = (LTFLOAT)(GetRandom(vMinC2.z, vMaxC2.z));
        const LTFLOAT fDHArg12_y = (LTFLOAT)(GetRandom(vMinC2.y, vMaxC2.y));
        const LTFLOAT fDHArg12_x = (LTFLOAT)(GetRandom(vMinC2.x, vMaxC2.x));
        ls.vInnerColorEnd       = LTVector(fDHArg12_x, fDHArg12_y, fDHArg12_z);
		ls.fAlphaStart			= m_cs.PolyDebrisFX.fInitialAlpha;
		ls.fAlphaEnd			= m_cs.PolyDebrisFX.fFinalAlpha;
		ls.fLifeTime			= g_cvarPolyDebrisTrailTime.GetFloat();
		ls.fLifeTime			= ls.fLifeTime < 0.0f ? 0.0f : ls.fLifeTime;
		ls.fAlphaLifeTime		= ls.fLifeTime;

		m_PolyLines[i].AddLine(ls);
	}
	else
	{
		m_PolyLines[i].SetPos(vPos);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolygonDebrisFX::GetDebrisPos
//
//	PURPOSE:	Get the debris position
//
// ----------------------------------------------------------------------- //

LTBOOL CPolygonDebrisFX::GetDebrisPos(int i, LTVector & vPos)
{
    if (i < 0 || i >= m_ds.nNumDebris) return LTFALSE;
    if (i >= m_nNumPolies) return LTFALSE;

	vPos = m_PolyLines[i].GetPos();

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolygonDebrisFX::SetDebrisRot
//
//	PURPOSE:	Set the debris rotation
//
// ----------------------------------------------------------------------- //

void CPolygonDebrisFX::SetDebrisRot(int i, LTRotation rRot)
{
	if (i < 0 || i >= m_ds.nNumDebris) return;
	if (i >= m_nNumPolies) return;

	if (!m_cs.PolyDebrisFX.bShowTrail)
	{
		m_PolyLines[i].SetRot(rRot);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CPolygonDebrisFX::Update
//
//	PURPOSE:	Update the debris
//
// ----------------------------------------------------------------------- //

LTBOOL CPolygonDebrisFX::Update()
{
	// DIEHARD: a failed base update asks for removal
	if (CDHDebrisFX::Update())
	{
	for (int i=0; i < m_nNumPolies; i++)
	{
		// Align poly forward vector to movement direction...

		if (!m_cs.PolyDebrisFX.bShowTrail)
		{
            LTVector vDir = m_Emitters[i].m_vLastPos - m_Emitters[i].m_vPos;

            LTRotation rRot;
			rRot = m_PolyLines[i].GetRot();
            g_pLTClient->AlignRotation(&rRot, &vDir, LTNULL);
			m_PolyLines[i].SetRot(rRot);
		}

		m_PolyLines[i].Update();
	}

    return LTTRUE;
	}

	CSpecialFX::WantRemove(LTTRUE);
	return LTFALSE;
}

