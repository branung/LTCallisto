// The client's copy of the prop hit boxes: the "HitBox<n>_..." records of a Prop.txt prop type, which
// the client's prop type manager builds and the bullet hit test asks. Client edits are marked CSHELL.

#include <stdio.h>
#include "ltvector_ret.h"		// before the SDK's
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmodel.h"
#include "DHButeMgr.h"

// CSHELL: the client's interfaces in place of the server's.
extern ILTModel* g_pModelLT;

#define PROPHITBOX_MAX		30


#include "HitBox_dh.h"

// The line through pvFrom towards pvTo against the box: the entry point is
// where it crosses the farthest of the (at most three) faces it enters, and it
// hits when it enters three and that point is behind the face opposite each of
// the other two (planes 0-5 are +x, +y, +z, -z, -y, -x, so 5 - k is k's
// opposite).
// CSHELL: the three dot products are VEC_DOT, and the entry distance is the product with -1/fDot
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
		LTFLOAT fDot = VEC_DOT(m_aPlanes[i].m_Normal, vDir);
		if (fDot < 0.0001f)
		{
			aFront[nFront++] = i;

			LTFLOAT t = (VEC_DOT(m_aPlanes[i].m_Normal, *pvFrom) - m_aPlanes[i].m_Dist) * (-1.0f / fDot);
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
		if (VEC_DOT(pPlane->m_Normal, vHit) - pPlane->m_Dist > 0.0001f)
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

// Reads the records. PropTypeMgr.cpp ignores the answer.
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
		g_pLTClient->GetMathLT()->SetupEuler(rRot, vRot.x, vRot.y, vRot.z);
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
				// GCC dropped the loop's bound when this fell off the end
	return LTTRUE;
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
	LTRotation rRot;
	LTMatrix mat;
	LTransform trans;
	LTMatrix mNode;
	LTMatrix mat2;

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

	if (!m_bDynamic)
	{
		for (int i = 0; i < m_nNum; i++)
		{
			vNormal = m_pBoxes[i].m_vPos;
			LTVector vRot;
			vRot = m_pBoxes[i].m_vRot;
			vPt = m_pBoxes[i].m_vScale;
			g_pLTClient->GetMathLT()->SetupEuler(rRot, vRot.x, vRot.y, vRot.z);
			rRot.ConvertToMatrix(mat);
			mat.Scale(vPt.x, vPt.y, vPt.z);
			mat.SetTranslation(vNormal.x, vNormal.y, vNormal.z);

			for (int j = 0; j < 6; j++)
			{
				m_pBoxes[i].m_aPlanes[j] = mat.TransformPlane(aPlanes[j]);
			}
		}
	}
	else
	{
		for (int i = 0; i < m_nNum; i++)
		{
			if (m_pBoxes[i].m_nPiece == -1) continue;

			g_pModelLT->GetNodeTransform(hObj, m_pBoxes[i].m_nPiece, trans, LTTRUE);
			trans.m_Rot.ConvertToMatrix(mNode);
			mNode.SetTranslation(trans.m_Pos.x, trans.m_Pos.y, trans.m_Pos.z);

			MatMul(&mat2, &mNode, &m_pBoxes[i].m_mNode);
			mat2.Scale(m_pBoxes[i].m_vScale.x, m_pBoxes[i].m_vScale.y, m_pBoxes[i].m_vScale.z);

			for (int j = 0; j < 6; j++)
			{
				m_pBoxes[i].m_aPlanes[j] = mat2.TransformPlane(aPlanes[j]);
			}
		}
	}
}

// The line from pvFrom towards pvTo against the boxes, in the object's space (or, dynamic, the nodes'),
// skipping a box whose piece has no hit points left. At most five hits are kept, one for a dynamic prop.
// fBest is never lowered, so the hit chosen is the last one nearer pvFrom than the first, not the nearest.
LTBOOL PROPHITBOXES::TestPieces(HOBJECT hObj, LTVector* pvFrom, LTVector* pvTo,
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
		g_pLTClient->GetObjectPos(hObj, &vPos);
		g_pLTClient->GetObjectRotation(hObj, &rRot);
		g_pLTClient->GetObjectScale(hObj, &vScale);

		rRot.ConvertToMatrix(mat);
		mat.Scale(vScale.x, vScale.y, vScale.z);
		mat.SetTranslation(vPos);

		LTMatrix mInv = mat;
		mInv.Inverse();
		mInv.Apply(*pvFrom, vFrom);
		mInv.Apply(*pvTo, vTo);
	}
	else
	{
		Update(hObj);
		vFrom = *pvFrom;
		vTo = *pvTo;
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

LTBOOL PROPHITBOXES::Test(HOBJECT hObj, LTVector* pvFrom, LTVector* pvTo, IntersectInfo* pInfo)
{
	return TestPieces(hObj, pvFrom, pvTo, pInfo, LTNULL);
}

