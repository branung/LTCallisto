// Die Hard's prop hit boxes: the "HitBox<n>_..." records of a Prop.txt prop type, their planes,
// and the ray tests CProp and the AI glue make against them.

#include "dh/ltvector_ret.h"	// Before the SDK's copy
#include "dh/dhbute.h"
#include "iltmodel.h"

// The server interface CreateServerShell stores
extern ILTServer* g_pDHServerDE;
extern ILTModel* g_pModelLT;






#include "hitbox_dh.h"

// The line through pvFrom towards pvTo against the box: the entry point is
// where it crosses the farthest of the (at most three) faces it enters, and it
// hits when it enters three and that point is behind the face opposite each of
// the other two (planes 0-5 are +x, +y, +z, -z, -y, -x, so 5 - k is k's
// opposite).
LTBOOL PROPHITBOX::Intersect(LTVector* pvFrom, LTVector* pvTo, IntersectInfo* pInfo)
{
	LTVector vDir = *pvTo - *pvFrom;
	vDir.Normalize();

	int aFront[3];
	int iBest = -1;
	LTFLOAT fBest = -10000.0f;
	int nFront = 0;

	int i;
	for (i = 0; i < 6; i++)
	{
		LTFLOAT fDot = m_aPlanes[i].m_Normal.Dot(vDir);
		if (fDot < 0.0001f)
		{
			aFront[nFront++] = i;

			LTVector& vFrom = *pvFrom;
			LTFLOAT t = -(m_aPlanes[i].m_Normal.x * vFrom.x + m_aPlanes[i].m_Normal.z * vFrom.z +
				vFrom.y * m_aPlanes[i].m_Normal.y - m_aPlanes[i].m_Dist) / fDot;
			if (t > fBest)
			{
				fBest = t;
				iBest = i;
			}

			if (nFront >= 3) break;
		}
	}

	LTVector vHit = vDir * fBest + *pvFrom;

	LTBOOL bHit = (nFront >= 3 && iBest != -1) ? LTTRUE : LTFALSE;

	for (i = 0; i < nFront; i++)
	{
		if (aFront[i] == iBest) continue;

		LTPlane* pPlane = &m_aPlanes[5 - aFront[i]];
		if (pPlane->m_Normal.Dot(vHit) - pPlane->m_Dist > 0.0001f)
		{
			bHit = LTFALSE;
			break;
		}
	}

	if (bHit)
	{
		pInfo->m_Point = vHit;
		pInfo->m_Plane = m_aPlanes[iBest];
	}

	return bHit;
}

// Reads the records. Retail sets no return value, and its caller ignores it.
#pragma warning(disable: 4716)
LTBOOL PROPHITBOXES::Init(CButeMgr & buteMgr, char* aTagName)
{
	m_nNum = buteMgr.GetInt(aTagName, "NumHitBox");
	if (m_nNum > PROPHITBOX_MAX) m_nNum = PROPHITBOX_MAX;

	m_pBoxes = new PROPHITBOX[m_nNum];

	LTPlane aPlanes[6];
	LTVector vPos, vPt;

	vPt.Init(0.5f, 0.0f, 0.0f);
	vPos.Init(1.0f, 0.0f, 0.0f);
	aPlanes[0].m_Normal = vPos;
	aPlanes[0].m_Dist = vPos.Dot(vPt);

	vPt.Init(0.0f, 0.5f, 0.0f);
	vPos.Init(0.0f, 1.0f, 0.0f);
	aPlanes[1].m_Normal = vPos;
	aPlanes[1].m_Dist = vPos.Dot(vPt);

	vPt.Init(0.0f, 0.0f, 0.5f);
	vPos.Init(0.0f, 0.0f, 1.0f);
	aPlanes[2].m_Normal = vPos;
	aPlanes[2].m_Dist = vPos.Dot(vPt);

	vPt.Init(0.0f, 0.0f, -0.5f);
	vPos.Init(0.0f, 0.0f, -1.0f);
	aPlanes[3].m_Normal = vPos;
	aPlanes[3].m_Dist = vPos.Dot(vPt);

	vPt.Init(0.0f, -0.5f, 0.0f);
	vPos.Init(0.0f, -1.0f, 0.0f);
	aPlanes[4].m_Normal = vPos;
	aPlanes[4].m_Dist = vPos.Dot(vPt);

	vPt.Init(-0.5f, 0.0f, 0.0f);
	vPos.Init(-1.0f, 0.0f, 0.0f);
	aPlanes[5].m_Normal = vPos;
	aPlanes[5].m_Dist = vPos.Dot(vPt);

	if (!buteMgr.Exist(aTagName, "HitBoxDynamic"))
	{
		m_bDynamic = LTFALSE;
	}
	else
	{
		m_bDynamic = buteMgr.GetInt(aTagName, "HitBoxDynamic");
	}

	char szKey[100];
	for (int i = 0; i < m_nNum; i++)
	{
		LTVector vRot, vScale;
		sprintf(szKey, "HitBox%d_Pos", i);
		vPos = buteMgr.GetVector(aTagName, szKey);
		sprintf(szKey, "HitBox%d_Rot", i);
		vRot = buteMgr.GetVector(aTagName, szKey);
		sprintf(szKey, "HitBox%d_Scale", i);
		vScale = buteMgr.GetVector(aTagName, szKey);
		sprintf(szKey, "HitBox%d_Piece", i);
		m_pBoxes[i].m_nPiece = buteMgr.GetInt(aTagName, szKey);

		LTRotation rRot;
		g_pDHServerDE->GetMathLT()->SetupEuler(rRot, vRot.x, vRot.y, vRot.z);
		LTMatrix mat;
		rRot.ConvertToMatrix(mat);
		mat.Scale(vScale.x, vScale.y, vScale.z);
		mat.SetTranslation(vPos);

		for (int j = 0; j < 6; j++)
		{
			m_pBoxes[i].m_aPlanes[j] = mat.TransformPlane(aPlanes[j]);
		}

		m_pBoxes[i].m_vRot = vRot;
		m_pBoxes[i].m_vScale = vScale;
		m_pBoxes[i].m_vPos = vPos;

		if (m_bDynamic)
		{
			LTVector vR0, vR1, vR2;
			sprintf(szKey, "HitBox%d_r0", i);
			vR0 = buteMgr.GetVector(aTagName, szKey);
			sprintf(szKey, "HitBox%d_r1", i);
			vR1 = buteMgr.GetVector(aTagName, szKey);
			sprintf(szKey, "HitBox%d_r2", i);
			vR2 = buteMgr.GetVector(aTagName, szKey);
			sprintf(szKey, "HitBox%d_pos", i);
			vPt = buteMgr.GetVector(aTagName, szKey);

			m_pBoxes[i].m_mNode.Identity();
			m_pBoxes[i].m_mNode.SetBasisVectors2(&vR0, &vR1, &vR2);
			m_pBoxes[i].m_mNode.SetTranslation(vPt.x, vPt.y, vPt.z);

			sprintf(szKey, "HitBox%d_Data1", i);
			if (buteMgr.Exist(aTagName, szKey))
			{
				m_pBoxes[i].m_nData1 = buteMgr.GetInt(aTagName, szKey);
			}
			else
			{
				m_pBoxes[i].m_nData1 = 0;
			}

			sprintf(szKey, "HitBox%d_Data2", i);
			if (buteMgr.Exist(aTagName, szKey))
			{
				m_pBoxes[i].m_nData2 = buteMgr.GetInt(aTagName, szKey);
			}
			else
			{
				m_pBoxes[i].m_nData2 = 0;
			}
		}
		else
		{
			m_pBoxes[i].m_nData1 = 0;
			m_pBoxes[i].m_nData2 = 0;
		}
	}
	return LTTRUE;	// Retail falls off the end, which GCC makes unreachable
}

// It does nothing
PROPHITBOX::PROPHITBOX()
{
}

// Moves the boxes' planes to where the object (or, for dynamic boxes, each
// box's model node) is now.
void PROPHITBOXES::Update(HOBJECT hObj)
{
	LTPlane aPlanes[6];
	LTVector vNormal, vPt;

	vPt.Init(0.5f, 0.0f, 0.0f);
	vNormal.Init(1.0f, 0.0f, 0.0f);
	aPlanes[0].m_Normal = vNormal;
	aPlanes[0].m_Dist = vNormal.Dot(vPt);

	vPt.Init(0.0f, 0.5f, 0.0f);
	vNormal.Init(0.0f, 1.0f, 0.0f);
	aPlanes[1].m_Normal = vNormal;
	aPlanes[1].m_Dist = vNormal.Dot(vPt);

	vPt.Init(0.0f, 0.0f, 0.5f);
	vNormal.Init(0.0f, 0.0f, 1.0f);
	aPlanes[2].m_Normal = vNormal;
	aPlanes[2].m_Dist = vNormal.Dot(vPt);

	vPt.Init(0.0f, 0.0f, -0.5f);
	vNormal.Init(0.0f, 0.0f, -1.0f);
	aPlanes[3].m_Normal = vNormal;
	aPlanes[3].m_Dist = vNormal.Dot(vPt);

	vPt.Init(0.0f, -0.5f, 0.0f);
	vNormal.Init(0.0f, -1.0f, 0.0f);
	aPlanes[4].m_Normal = vNormal;
	aPlanes[4].m_Dist = vNormal.Dot(vPt);

	vPt.Init(-0.5f, 0.0f, 0.0f);
	vNormal.Init(-1.0f, 0.0f, 0.0f);
	aPlanes[5].m_Normal = vNormal;
	aPlanes[5].m_Dist = vNormal.Dot(vPt);

	int i, j;
	if (!m_bDynamic)
	{
		for (i = 0; i < m_nNum; i++)
		{
			LTVector vPos; vPos = m_pBoxes[i].m_vPos;
			LTVector vScale; vScale = m_pBoxes[i].m_vScale;

			LTRotation rRot;
			g_pDHServerDE->GetMathLT()->SetupEuler(rRot, m_pBoxes[i].m_vRot.x, m_pBoxes[i].m_vRot.y, m_pBoxes[i].m_vRot.z);
			LTMatrix mat;
			rRot.ConvertToMatrix(mat);
			mat.Scale(vScale.x, vScale.y, vScale.z);
			mat.SetTranslation(vPos.x, vPos.y, vPos.z);

			for (j = 0; j < 6; j++)
			{
				m_pBoxes[i].m_aPlanes[j] = mat.TransformPlane(aPlanes[j]);
			}
		}
	}
	else
	{
		for (i = 0; i < m_nNum; i++)
		{
			if (m_pBoxes[i].m_nPiece == -1) continue;

			LTransform trans;
			g_pModelLT->GetNodeTransform(hObj, m_pBoxes[i].m_nPiece, trans, LTTRUE);
			LTMatrix mNode;
			trans.m_Rot.ConvertToMatrix(mNode);
			mNode.SetTranslation(trans.m_Pos.x, trans.m_Pos.y, trans.m_Pos.z);

			LTMatrix mat;
			MatMul(&mat, &mNode, &m_pBoxes[i].m_mNode);
			mat.Scale(m_pBoxes[i].m_vScale.x, m_pBoxes[i].m_vScale.y, m_pBoxes[i].m_vScale.z);

			for (j = 0; j < 6; j++)
			{
				m_pBoxes[i].m_aPlanes[j] = mat.TransformPlane(aPlanes[j]);
			}
		}
	}
}

// The line from pvFrom towards pTo's point against the boxes, in the object's
// space (or, dynamic, the nodes'), skipping a box whose piece has no hit points
// left. At most five hits are kept, one for a dynamic prop. The chosen hit goes to
// pInfo in world space and its box to m_nHitBox. fBest is never lowered, as in retail,
// so the hit chosen is the last one nearer pvFrom than the first, not the nearest.
LTBOOL PROPHITBOXES::TestPieces(HOBJECT hObj, LTVector* pvFrom, IntersectInfo* pTo,
	IntersectInfo* pInfo, int* pnPieceHits)
{
	IntersectInfo aInfo[5];
	int aBox[5];
	LTVector vFrom, vTo;
	LTMatrix mat;

	if (!m_bDynamic)
	{
		LTVector vPos;
		LTRotation rRot;
		LTVector vScale;
		g_pDHServerDE->GetObjectPos(hObj, &vPos);
		g_pDHServerDE->GetObjectRotation(hObj, &rRot);
		g_pDHServerDE->GetObjectScale(hObj, &vScale);

		rRot.ConvertToMatrix(mat);
		mat.Scale(vScale.x, vScale.y, vScale.z);
		mat.SetTranslation(vPos);

		LTMatrix mInv = mat;
		mInv.Inverse();
		mInv.Apply(*pvFrom, vFrom);
		mInv.Apply(pTo->m_Point, vTo);
	}
	else
	{
		Update(hObj);
		vFrom = *pvFrom;
		vTo = pTo->m_Point;
	}

	int nHits = 0;
	int i;
	for (i = 0; i < m_nNum; i++)
	{
		if (pnPieceHits && pnPieceHits[m_pBoxes[i].m_nPiece] <= 0) continue;

		if (m_pBoxes[i].Intersect(&vFrom, &vTo, &aInfo[nHits]))
		{
			aBox[nHits] = i;
			nHits++;
			if (nHits >= 5 || m_bDynamic) break;
		}
	}

	if (!nHits) return LTFALSE;

	LTFLOAT fBest = aInfo[0].m_Point.DistSqr(vFrom);
	int iBest = 0;
	for (i = 1; i < nHits; i++)
	{
		if (aInfo[i].m_Point.DistSqr(vFrom) < fBest)
		{
			iBest = i;
		}
	}

	m_nHitBox = aBox[iBest];

	if (!m_bDynamic)
	{
		mat.Apply(aInfo[iBest].m_Point, pInfo->m_Point);
		pInfo->m_Plane = mat.TransformPlane(aInfo[iBest].m_Plane);
	}
	else
	{
		pInfo->m_Point = aInfo[iBest].m_Point;
		pInfo->m_Plane = aInfo[iBest].m_Plane;
	}

	return LTTRUE;
}

LTBOOL PROPHITBOXES::Test(HOBJECT hObj, LTVector* pvFrom, IntersectInfo* pTo, IntersectInfo* pInfo)
{
	return TestPieces(hObj, pvFrom, pTo, pInfo, LTNULL);
}
