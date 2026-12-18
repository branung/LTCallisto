// The client's copy of the server's outline class DHAIList and its plane DHAIPlane, and the client
// object that uses one: the outline of a model, moved with one of its nodes, that the player is pushed out of.
// The client has GetSide, Init, Clamp, Flip, CalcCenter, CalcBounds and Contains only.

#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmodel.h"
#include "ilttransform.h"

extern ILTClient* g_pLTClient;

#include "AIList_dh.h"
#include "dh_aibridge.h"

// The client's object, which retail writes into the node manager. The word there says only
// whether it is set, because the server still zeroes it when a script sets a path.
static HOBJECT s_hDHPortOutlineObj = LTNULL;

static HOBJECT DHPort_OutlineObject(const CDHNodeOutline* pOutline, HMODELNODE* phNode,
                                    DHAIList** ppLocal, DHAIList** ppOutline, LTBOOL* pbActive)
{
	uint32* pdwObj;
	*pbActive = ((const DHPortAIBridge*)pOutline)->GetNodeOutline(&pdwObj, phNode, ppLocal, ppOutline);
	return (pdwObj && *pdwObj) ? s_hDHPortOutlineObj : LTNULL;
}

// DieHard_SetOutlineObject's write
void DHPort_SetOutlineObject(CDHNodeOutline* pOutline, HOBJECT hObj)
{
	uint32* pdwObj;
	HMODELNODE hNode;
	DHAIList *pLocal, *pList;
	((const DHPortAIBridge*)pOutline)->GetNodeOutline(&pdwObj, &hNode, &pLocal, &pList);
	if (!pdwObj) return;
	*pdwObj = hObj ? 1 : 0;
	s_hDHPortOutlineObj = hObj;
}

DHAIPlane* DHAIList::GetSide(int i, DHAIPlane* pPlane)
{
	int j = i + 1;
	if (j >= m_nPoints) j = 0;
	pPlane->Init(&m_pPoints[i], &m_pPoints[j], &m_vCenter);
	return pPlane;
}

LTBOOL DHAIPlane::Init(LTVector* pvA, LTVector* pvB, LTVector* pvAway)
{
	m_vA = *pvA;
	m_vB = *pvB;
	m_vNormal.z = -(pvB->x - pvA->x);
	m_vNormal.x = pvB->z - pvA->z;
	m_vNormal.y = 0.0f;
	if (m_vNormal.x == 0.0f && m_vNormal.z == 0.0f) return LTFALSE;

	m_vNormal.Normalize();
	m_fDist = 0.0f;
	m_fDist = pvA->x * m_vNormal.x + m_vNormal.z * pvA->z;
	if (pvAway->z * m_vNormal.z + pvAway->x * m_vNormal.x - m_fDist < 0.0f) Flip();
	return LTTRUE;
}

LTBOOL DHAIList::Clamp(LTVector* pvIn, LTVector* pvOut, LTFLOAT fScale)
{
	int nBest = -1;
	LTFLOAT fBest = 1.0e11f;
	DHAIPlane side;

	for (int i = 0; i < m_nPoints; i++)
	{
		GetSide(i, &side);
		LTFLOAT fSide = side.Side(pvIn);
		if (fSide < fBest)
		{
			fBest = fSide;
			nBest = i;
		}
	}

	if (nBest == -1) return LTFALSE;

	GetSide(nBest, &side);
	*pvOut = side.m_vNormal * (-fBest - fScale) + *pvIn;
	return LTTRUE;
}

void DHAIPlane::Flip()
{
	m_vNormal.z = -m_vNormal.z;
	m_vNormal.x = -m_vNormal.x;
	m_fDist = -m_fDist;
}

void DHAIList::CalcCenter()
{
	m_vCenter.x = 0.0f;
	m_vCenter.y = 0.0f;
	m_vCenter.z = 0.0f;

	int i;
	for (i = 0; i < m_nPoints; i++)
	{
		LTFLOAT fX = m_vCenter.x;
		m_vCenter.x = fX + m_pPoints[i].x;
		m_vCenter.y += m_pPoints[i].y;
		m_vCenter.z += m_pPoints[i].z;
	}

	m_vCenter *= 1.0f / (LTFLOAT)m_nPoints;
	m_fRadius = 0.0f;

	for (i = 0; i < m_nPoints; i++)
	{
		LTFLOAT fDist = m_vCenter.Dist(m_pPoints[i]);
		if (fDist > m_fRadius) m_fRadius = fDist;
	}
}

void DHAIList::CalcBounds()
{
	m_vMin.Init(10000000.0f, 10000000.0f, 10000000.0f);
	m_vMax.Init(-10000000.0f, -10000000.0f, -10000000.0f);

	for (int i = 0; i < m_nPoints; i++)
	{
		LTVector vPos = m_pPoints[i];
		if (vPos.x < m_vMin.x) m_vMin.x = vPos.x;
		if (vPos.y < m_vMin.y) m_vMin.y = vPos.y;
		if (vPos.z < m_vMin.z) m_vMin.z = vPos.z;
		if (vPos.x > m_vMax.x) m_vMax.x = vPos.x;
		if (vPos.y > m_vMax.y) m_vMax.y = vPos.y;
		if (vPos.z > m_vMax.z) m_vMax.z = vPos.z;
	}
}

LTBOOL DHAIList::Contains(LTVector* pvPos)
{
	if (m_vMax.x < pvPos->x) return LTFALSE;
	if (m_vMin.x > pvPos->x) return LTFALSE;
	if (m_vMax.z < pvPos->z) return LTFALSE;
	if (m_vMin.z > pvPos->z) return LTFALSE;

	for (int i = 0; i < m_nPoints; i++)
	{
		int j = i + 1;
		if (j >= m_nPoints) j = 0;

		DHAIPlane plane;
		plane.Init(&m_pPoints[i], &m_pPoints[j], &m_vCenter);
		if (plane.m_vNormal.z * pvPos->z + plane.m_vNormal.x * pvPos->x - plane.m_fDist < 0.0f) return LTFALSE;
	}

	return LTTRUE;
}

// The outline follows the model's node; a position inside it is moved out across the nearest side,
// one unit clear. The velocity is not used. `this` is the server's bridge, and the fields are the
// node manager's, read and written in place.
LTBOOL CDHNodeOutline::PushOut(LTVector* pPos, LTVector* pVel)
{
	HMODELNODE hNode;
	DHAIList *pLocal, *pOutline;
	LTBOOL bActive;
	HOBJECT hObj = DHPort_OutlineObject(this, &hNode, &pLocal, &pOutline, &bActive);
	if (!bActive) return LTTRUE;
	if (hObj)
	{
		LTransform tf;
		g_pLTClient->GetModelLT()->GetNodeTransform(hObj, hNode, tf, LTTRUE);

		LTMatrix mat;
		g_pLTClient->GetTransformLT()->ToMatrix(tf, mat);

		int nLocal = pLocal->m_nPoints;
		for (int i = 0; i < nLocal; i++)
		{
			mat.Apply(pLocal->m_pPoints[i], pOutline->m_pPoints[i]);
		}

		pOutline->CalcBounds();
		pOutline->CalcCenter();

		if (pOutline->Contains(pPos))
		{
			LTVector vPos = *pPos;
			pOutline->Clamp(&vPos, pPos, 1.0f);
		}
	}

	return LTTRUE;
}

LTBOOL CDHNodeOutline::HasModel()
{
	HMODELNODE hNode;
	DHAIList *pLocal, *pOutline;
	LTBOOL bActive;
	return DHPort_OutlineObject(this, &hNode, &pLocal, &pOutline, &bActive) != LTNULL;
}
