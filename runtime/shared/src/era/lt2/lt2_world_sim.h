// LT2WorldSim, LT 2.2's collision of a box or a cylinder against the world: the stair pass, then the main move.
// It is a template over the world it walks. collidewithworld.cpp runs it on Jupiter's nodes and polygons.
//
// The world class W supplies:
//   typedef Node, Poly, Info           Info has m_FinalPos, m_nHits, m_pStandingOn (const Node *), m_vForce and m_VelOffset
//   const Node *Root()
//   static bool IsLeaf(const Node *)
//   static const Node *Side(const Node *, int)   0 back, 1 front
//   static const LTPlane *Plane(const Node *)    also a plane's identity
//   static int PlaneType(const Node *)           0-5 axial, 6 generic
//   static const Poly *PolyOf(const Node *)
//   static bool Solid(const Poly *); static bool NoStep(const Poly *)
//   static const LTVector &Center(const Poly *); static float Radius(const Poly *)
//   static uint32 NumVerts(const Poly *); static const LTVector &Vert(const Poly *, uint32)
//   LTPlane &HitPlane()                          the plane of the caller's CollisionInfo
//   void HitObjectAndPoly(const Node *)          its object and polygon
//   void RecordHit(const Node *)                 all three
//   void Respond(Info *, const Node *)           DoObjectCollisionResponse
//   const LTVector &Velocity()                   the mover's
//   void Recursed()                              the console line for a move that never settled

#ifndef __ERA_LT2_WORLD_SIM_H__
#define __ERA_LT2_WORLD_SIM_H__

#include <math.h>
#include "era/lt2/poly_top.h"

namespace lt2sim
{
	// A corner this close to the plane is in front
	const float  WS_PLANE_SLOP      = -0.001f;
	// A polygon has to reach this far into the box
	const float  WS_CLIP_SLOP       = 0.001f;
	const double WS_MOVE_EPSILON    = 0.0001;
	const float  WS_PUSH_BIAS       = 0.1f;
	const float  WS_PUSH_SLOP       = 0.09f;
	const int    WS_PUSH_TRIES      = 10;
	const int    WS_MAX_CONTACTS    = 20;
	const float  WS_FLOOR_NORMAL_Y  = 0.01f;
	const int    WS_MAX_MOVE_STEPS  = 40;
	const uint32 WS_MAX_BOX_PUSHES  = 50;
	const int    WS_MAX_POLY_VERTS  = 40;
	const int    WS_MAX_CLIP_VERTS  = 200;
	const float  WS_STEP_FAR        = 5000.0f;
	const float  WS_FAR             = 1.0e37f;
	const int    WS_NODE_STACK      = 1024;

	const float  STEP_MIN_NORMAL_Y  = 0.1f;
	const float  STEP_SLOPE_LIMIT   = 0.7071f;

	// Where a box or cylinder is against a plane, the first two being the child to take
	enum { WS_BEHIND = 0, WS_INFRONT = 1, WS_STRADDLE = 2 };
	// Where a point is against the height of a cylinder
	enum { WS_INSIDE = 0, WS_ABOVE = 1, WS_BELOW = 2 };

	struct Sphere
	{
		float		m_fRadius;
		LTVector	m_vPoint;
	};

	static const float s_BoxSigns[6] = { 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f };

	inline float Comp(const LTVector &v, int i) { return i == 0 ? v.x : (i == 1 ? v.y : v.z); }
}

template <class W>
class LT2WorldSim
{
public:
	typedef typename W::Node	Node;
	typedef typename W::Poly	Poly;
	typedef typename W::Info	Info;

	explicit LT2WorldSim(W &w)
		: m_W(w), m_pInfo(0), m_bPushOut(false), m_bStairOverPoly(false), m_fBoxRadius(0.0f), m_nContacts(0) {}

	// LT2StairOverPoly, off unless the caller asks
	void SetStairOverPoly(bool b) { m_bStairOverPoly = b; }

	// Moves a box of half extents vDims from vStart to vEnd.
	// fStepHeight is the stair height, half of vDims.y when it is negative.
	// bPushOut slides off what it hits, otherwise the move stops there.
	// bCylinder sweeps a cylinder in place of the box, after the same stair pass.
	// bNoStepCredit leaves a stair lift out of the hit count, for a move that is run again after a push.
	void Run(const LTVector &vStart, const LTVector &vEnd, const LTVector &vDims,
	         bool bStairStep, float fStepHeight, bool bPushOut, bool bCylinder,
	         bool bNoStepCredit, Info *pInfo)
	{
		m_pInfo = pInfo;
		m_bPushOut = bPushOut;

		pInfo->m_pStandingOn = 0;
		pInfo->m_vForce.Init();
		pInfo->m_VelOffset.Init();
		pInfo->m_nHits = 0;

		m_nContacts = 0;

		m_vMoveStart = vStart;
		m_vMoveEnd   = vEnd;
		m_vMoveBase.Init(0.0f, 0.0f, 0.0f);
		m_vDims = vDims;

		int bStepped = 0;

		if (bStairStep)
		{
			if (fStepHeight < 0.0f)
				fStepHeight = vDims.y * 0.5f;

			fStepHeight = (fStepHeight + 0.5f) * 0.5f;

			// The stair pass moves only the bottom of the box, twice fStepHeight tall
			m_vMoveBase.y = -(vDims.y - fStepHeight);

			m_vDims = vDims;
			m_vDims.y = fStepHeight;

			const uint32 nOldHits = pInfo->m_nHits;

			LTVector vMin, vMax;
			SetupSweptBox(vMin, vMax);

			bStepped = StairStep(m_W.Root());

			m_vDims = vDims;

			// The main move takes the rest of the box, or all of it when a SURF_NOTASTEP polygon refused the lift
			if (bStepped)
			{
				m_vMoveBase.y = 0.0f;
			}
			else
			{
				m_vMoveBase.y = fStepHeight;
				m_vDims.y -= fStepHeight;
			}

			if (pInfo->m_nHits != nOldHits && !bNoStepCredit)
				bStepped = 1;
			else
				bStepped = 0;

			pInfo->m_nHits = nOldHits;
		}

		m_fBoxRadius = m_vDims.Mag() + 0.01f;

		int nTries;
		for (nTries = 0; nTries < lt2sim::WS_MAX_MOVE_STEPS; nTries++)
		{
			// Until a pass hits nothing
			uint32 nHits = pInfo->m_nHits;

			if (ShiftBox())
			{
				if (bCylinder)
				{
					// A cylinder gets one pass
					MoveCylinder(m_W.Root());
					nHits = pInfo->m_nHits;
				}
				else
					MoveBox(m_W.Root(), nTries > 0);
			}

			if (nHits == pInfo->m_nHits)
				break;
		}

		if (nTries == lt2sim::WS_MAX_MOVE_STEPS)
		{
			m_W.Recursed();
			m_vMoveEnd = m_vMoveStart;
		}

		pInfo->m_FinalPos = m_vMoveEnd;

		if (pInfo->m_nHits == 0 && bStepped)
			pInfo->m_nHits = 1;
	}

	// The cylinder move alone, for a caller that ran its own stair pass and left the box vBase above the mover (LT2Cylinder).
	// Returns the move's end, and the hits go into pInfo
	LTVector RunCylinder(const Node *pRoot, const LTVector &vStart, const LTVector &vEnd,
	                     const LTVector &vBase, const LTVector &vDims, Info *pInfo)
	{
		m_pInfo      = pInfo;
		m_vMoveStart = vStart;
		m_vMoveEnd   = vEnd;
		m_vMoveBase  = vBase;
		m_vDims      = vDims;
		MoveCylinder(pRoot, true);
		return m_vMoveEnd;
	}

private:
	// One end of the move against a plane: its corners, its sphere and the range of its distances
	struct Project
	{
		const LTPlane			*m_pPlane;
		const LTVector			*m_pPoints;
		const lt2sim::Sphere	*m_pSphere;
		float					m_fMin;
		float					m_fMax;
		uint32					*m_pProjected;
		LTVector				m_vMin;
		LTVector				m_vMax;
	};

	struct PolyTest
	{
		Project		m_Start;
		Project		m_End;
	};

	// A plane the move has been pushed off
	struct Contact
	{
		LTPlane			m_Plane;
		const void		*m_pObject;
	};

	W						&m_W;
	Info					*m_pInfo;
	bool					m_bPushOut;
	bool					m_bStairOverPoly;

	// The center of the swept box from the object's
	LTVector				m_vMoveBase;
	LTVector				m_vMoveStart;
	LTVector				m_vMoveEnd;
	LTVector				m_vDims;

	lt2sim::Sphere			m_BoxSphere;
	lt2sim::Sphere			m_SphereAtOffset;
	lt2sim::Sphere			m_SphereAtDelta;
	float					m_fBoxRadius;

	LTVector				m_SweepPoints[2][8];
	float					m_BoxPlaneDist[6];

	Contact					m_Contacts[lt2sim::WS_MAX_CONTACTS];
	int						m_nContacts;

	// The corners of a box, the top four then the bottom four, each stored twice, and its six clip distances
	void SetupBoxGeometry(const LTVector &vMin, const LTVector &vMax)
	{
		m_SweepPoints[0][0].Init(vMin.x, vMax.y, vMin.z);
		m_SweepPoints[0][1].Init(vMin.x, vMax.y, vMax.z);
		m_SweepPoints[0][2].Init(vMax.x, vMax.y, vMax.z);
		m_SweepPoints[0][3].Init(vMax.x, vMax.y, vMin.z);

		m_SweepPoints[0][4] = m_SweepPoints[0][0];
		m_SweepPoints[0][5] = m_SweepPoints[0][1];
		m_SweepPoints[0][6] = m_SweepPoints[0][2];
		m_SweepPoints[0][7] = m_SweepPoints[0][3];

		m_SweepPoints[1][0].Init(vMin.x, vMin.y, vMin.z);
		m_SweepPoints[1][1].Init(vMin.x, vMin.y, vMax.z);
		m_SweepPoints[1][2].Init(vMax.x, vMin.y, vMax.z);
		m_SweepPoints[1][3].Init(vMax.x, vMin.y, vMin.z);

		m_SweepPoints[1][4] = m_SweepPoints[1][0];
		m_SweepPoints[1][5] = m_SweepPoints[1][1];
		m_SweepPoints[1][6] = m_SweepPoints[1][2];
		m_SweepPoints[1][7] = m_SweepPoints[1][3];

		m_BoxPlaneDist[0] =  vMin.x;
		m_BoxPlaneDist[1] = -vMax.x;
		m_BoxPlaneDist[2] =  vMin.y;
		m_BoxPlaneDist[3] = -vMax.y;
		m_BoxPlaneDist[4] =  vMin.z;
		m_BoxPlaneDist[5] = -vMax.z;
	}

	// The box around both ends of the move, for the stair pass
	void SetupSweptBox(LTVector &vMin, LTVector &vMax)
	{
		VEC_MIN(vMin, m_vMoveStart, m_vMoveEnd);
		VEC_MAX(vMax, m_vMoveStart, m_vMoveEnd);

		vMax += m_vMoveBase + m_vDims;
		vMin += m_vMoveBase - m_vDims;

		const LTVector vHalf = (vMax - vMin) * 0.5f;

		LTVector vCentre;
		vCentre.x = vMin.x + vHalf.x;
		vCentre.y = vMin.y + vHalf.y;
		vCentre.z = vMin.z + vHalf.z;

		m_BoxSphere.m_vPoint = vCentre;
		m_BoxSphere.m_fRadius = vHalf.Mag() + 1.0f;

		SetupBoxGeometry(vMin, vMax);
	}

	// The box at each end of the move. Answers 0 and writes nothing for a move under 0.0001 on every axis
	int ShiftBox()
	{
		LTVector vDiff;
		vDiff.x = m_vMoveEnd.x - m_vMoveStart.x;
		vDiff.y = m_vMoveEnd.y - m_vMoveStart.y;
		vDiff.z = m_vMoveEnd.z - m_vMoveStart.z;

		const LTVector vLen = vDiff;

		if (fabs((double)vLen.x) < lt2sim::WS_MOVE_EPSILON &&
		    fabs((double)vLen.y) < lt2sim::WS_MOVE_EPSILON &&
		    fabs((double)vLen.z) < lt2sim::WS_MOVE_EPSILON)
		{
			return 0;
		}

		LTVector vP1, vP2, vBase[2];
		vP1.x = m_vMoveBase.x + m_vMoveStart.x;
		vP1.y = m_vMoveBase.y + m_vMoveStart.y;
		vP1.z = m_vMoveBase.z + m_vMoveStart.z;
		vBase[0] = vP1;

		vP2.x = m_vMoveBase.x + m_vMoveEnd.x;
		vP2.y = m_vMoveBase.y + m_vMoveEnd.y;
		vP2.z = m_vMoveBase.z + m_vMoveEnd.z;
		vBase[1] = vP2;

		const LTVector &d = m_vDims;
		for (uint32 i = 0; i < 2; i++)
		{
			LTVector *pOut = m_SweepPoints[i];
			const LTVector &b = vBase[i];
			pOut[0].Init(b.x - d.x, b.y + d.y, b.z - d.z);
			pOut[1].Init(b.x - d.x, b.y + d.y, b.z + d.z);
			pOut[2].Init(b.x + d.x, b.y + d.y, b.z + d.z);
			pOut[3].Init(b.x + d.x, b.y + d.y, b.z - d.z);
			pOut[4].Init(b.x - d.x, b.y - d.y, b.z - d.z);
			pOut[5].Init(b.x - d.x, b.y - d.y, b.z + d.z);
			pOut[6].Init(b.x + d.x, b.y - d.y, b.z + d.z);
			pOut[7].Init(b.x + d.x, b.y - d.y, b.z - d.z);
		}

		m_SphereAtDelta.m_vPoint = vP1;
		m_SphereAtOffset.m_vPoint = vP2;
		m_SphereAtOffset.m_fRadius = m_fBoxRadius;
		m_SphereAtDelta.m_fRadius = m_fBoxRadius;

		const LTVector vHalf = vLen * 0.5f;
		const LTVector vMid = vP1 + vHalf;

		// The whole length and not half of it, as LT 2.2 has it
		m_BoxSphere.m_vPoint = vMid;
		m_BoxSphere.m_fRadius = vLen.Mag() + m_fBoxRadius;

		LTVector vMin, vMax;
		VEC_MIN(vMin, vP1, vP2);
		VEC_MAX(vMax, vP1, vP2);

		vMin -= m_vDims;
		vMax += m_vDims;

		m_BoxPlaneDist[0] =  vMin.x;
		m_BoxPlaneDist[1] = -vMax.x;
		m_BoxPlaneDist[2] =  vMin.y;
		m_BoxPlaneDist[3] = -vMax.y;
		m_BoxPlaneDist[4] =  vMin.z;
		m_BoxPlaneDist[5] = -vMax.z;

		return 1;
	}

	// Is the polygon solid, and is any of it inside the swept box?
	// A polygon with too many vertices for the buffers counts as inside.
	int IsPolyBlocking(const Poly *pPoly)
	{
		if (!W::Solid(pPoly))
			return 0;

		const float fSum = m_BoxSphere.m_fRadius + W::Radius(pPoly);
		const float fDZ  = m_BoxSphere.m_vPoint.z - W::Center(pPoly).z;
		const float fDY  = m_BoxSphere.m_vPoint.y - W::Center(pPoly).y;
		const float fDX  = m_BoxSphere.m_vPoint.x - W::Center(pPoly).x;

		if (fDX * fDX + fDY * fDY + fDZ * fDZ > fSum * fSum)
			return 0;

		int nVerts = (int)W::NumVerts(pPoly);
		if (nVerts > lt2sim::WS_MAX_POLY_VERTS)
			return 1;

		LTVector vClipped[lt2sim::WS_MAX_CLIP_VERTS];
		const LTVector *pWork[lt2sim::WS_MAX_CLIP_VERTS];
		const LTVector *pInList[lt2sim::WS_MAX_POLY_VERTS];
		const LTVector **ppOut = pWork, **ppOutBase = pWork, **ppIn = pInList;
		int nStored = 0;

		for (int j = 0; j < nVerts; j++)
			pInList[j] = &W::Vert(pPoly, (uint32)j);

		for (int i = 0; i < 6; i++)
		{
			const float fDist = m_BoxPlaneDist[i];
			const float fSign = lt2sim::s_BoxSigns[i];
			const int nAxis = i >> 1;

			int nPrev = nVerts - 1;
			float fPrevDist = fSign * lt2sim::Comp(*ppIn[nPrev], nAxis) - fDist;
			int bPrevIn = fPrevDist > lt2sim::WS_CLIP_SLOP ? 1 : 0;

			for (int j = 0; j < nVerts; j++)
			{
				if (ppOut + 2 > pWork + lt2sim::WS_MAX_CLIP_VERTS || nStored >= lt2sim::WS_MAX_CLIP_VERTS)
					return 1;

				const float fCurDist = fSign * lt2sim::Comp(*ppIn[j], nAxis) - fDist;
				const int bCurIn = fCurDist > lt2sim::WS_CLIP_SLOP ? 1 : 0;

				if (bPrevIn)
					*ppOut++ = ppIn[nPrev];

				if (bPrevIn != bCurIn)
				{
					const float fT = fPrevDist / (fPrevDist - fCurDist);
					vClipped[nStored].x = (ppIn[j]->x - ppIn[nPrev]->x) * fT + ppIn[nPrev]->x;
					vClipped[nStored].y = (ppIn[j]->y - ppIn[nPrev]->y) * fT + ppIn[nPrev]->y;
					vClipped[nStored].z = (ppIn[j]->z - ppIn[nPrev]->z) * fT + ppIn[nPrev]->z;
					*ppOut++ = &vClipped[nStored];
					nStored++;
				}

				fPrevDist = fCurDist;
				nPrev     = j;
				bPrevIn   = bCurIn;
			}

			ppIn      = ppOutBase;
			nVerts    = (int)(ppOut - ppIn);
			ppOutBase = ppOut;

			if (nVerts == 0)
				return 0;
		}

		return 1;
	}

	// The range of the eight corners' distances to the plane
	int ProjectBox(Project &p)
	{
		const LTPlane *pPlane = p.m_pPlane;
		p.m_fMin =  lt2sim::WS_FAR;
		p.m_fMax = -lt2sim::WS_FAR;
		for (int n = 0; n < 8; n++)
		{
			const LTVector &v = p.m_pPoints[n];
			float fDist;
			fDist  = v.x * pPlane->m_Normal.x;
			fDist += v.y * pPlane->m_Normal.y;
			fDist += v.z * pPlane->m_Normal.z;
			fDist -= pPlane->m_Dist;
			if (fDist < p.m_fMin)
				p.m_fMin = fDist;
			if (fDist > p.m_fMax)
				p.m_fMax = fDist;
		}
		if (p.m_fMin < lt2sim::WS_PLANE_SLOP && p.m_fMax > lt2sim::WS_PLANE_SLOP)
			return lt2sim::WS_STRADDLE;
		else if (p.m_fMin > lt2sim::WS_PLANE_SLOP)
			return lt2sim::WS_INFRONT;
		else
			return lt2sim::WS_BEHIND;
	}

	// The sphere first. When it is clear of the plane no range is made
	int ProjectBoxCheap(Project &p)
	{
		const lt2sim::Sphere *pSphere = p.m_pSphere;
		const LTPlane *pPlane = p.m_pPlane;
		const LTVector v = pSphere->m_vPoint;
		const float fDist = v.x * pPlane->m_Normal.x + v.y * pPlane->m_Normal.y +
		                    v.z * pPlane->m_Normal.z - pPlane->m_Dist;
		if (fDist > pSphere->m_fRadius)
		{
			*p.m_pProjected = 0;
			return lt2sim::WS_INFRONT;
		}
		if (fDist < -pSphere->m_fRadius)
		{
			*p.m_pProjected = 0;
			return lt2sim::WS_BEHIND;
		}
		return ProjectBox(p);
	}

	// An axial plane needs only the box's own bounds
	int ProjectByType(int iType, Project &p)
	{
		if (iType >= 6)
			return ProjectBoxCheap(p);

		const int nAxis = iType >> 1;
		const float lo = lt2sim::Comp(p.m_vMin, nAxis), hi = lt2sim::Comp(p.m_vMax, nAxis);
		if (!(iType & 1))
		{
			p.m_fMin = lo - p.m_pPlane->m_Dist;
			p.m_fMax = hi - p.m_pPlane->m_Dist;
		}
		else
		{
			p.m_fMin = -hi - p.m_pPlane->m_Dist;
			p.m_fMax = -lo - p.m_pPlane->m_Dist;
		}
		if (p.m_fMin <= lt2sim::WS_PLANE_SLOP && p.m_fMax > lt2sim::WS_PLANE_SLOP)
			return lt2sim::WS_STRADDLE;
		else if (p.m_fMin > lt2sim::WS_PLANE_SLOP)
			return lt2sim::WS_INFRONT;
		else
			return lt2sim::WS_BEHIND;
	}

	// Pushes the end of the move out of every plane hit so far, starting over after each push
	void PushBoxOutOfContacts()
	{
		LTVector vTest;
		vTest.Init(m_vMoveBase.x + m_vMoveEnd.x, m_vMoveBase.y + m_vMoveEnd.y, m_vMoveBase.z + m_vMoveEnd.z);

		const LTVector &d = m_vDims;
		LTVector vCorners[8];
		vCorners[0].Init(vTest.x + d.x, vTest.y + d.y, vTest.z + d.z);
		vCorners[1].Init(vTest.x - d.x, vTest.y + d.y, vTest.z + d.z);
		vCorners[2].Init(vTest.x - d.x, vTest.y + d.y, vTest.z - d.z);
		vCorners[3].Init(vTest.x + d.x, vTest.y + d.y, vTest.z - d.z);
		vCorners[4].Init(vTest.x + d.x, vTest.y - d.y, vTest.z + d.z);
		vCorners[5].Init(vTest.x - d.x, vTest.y - d.y, vTest.z + d.z);
		vCorners[6].Init(vTest.x - d.x, vTest.y - d.y, vTest.z - d.z);
		vCorners[7].Init(vTest.x + d.x, vTest.y - d.y, vTest.z - d.z);

		int nTries = 0;
		for (int i = 0; i < m_nContacts; i++)
		{
			if (nTries >= lt2sim::WS_PUSH_TRIES)
				break;

			const LTPlane &plane = m_Contacts[i].m_Plane;
			float fMin = lt2sim::WS_FAR;
			for (int n = 0; n < 8; n++)
			{
				const LTVector &v = vCorners[n];
				float fDist;
				fDist  = v.x * plane.m_Normal.x;
				fDist += v.y * plane.m_Normal.y;
				fDist += v.z * plane.m_Normal.z;
				fDist -= plane.m_Dist;
				if (fDist < fMin)
					fMin = fDist;
			}

			if (fMin < lt2sim::WS_PUSH_SLOP)
			{
				const LTVector vPush = plane.m_Normal * (lt2sim::WS_PUSH_BIAS - fMin);
				m_vMoveEnd.x += vPush.x;
				m_vMoveEnd.y += vPush.y;
				m_vMoveEnd.z += vPush.z;
				for (int n = 0; n < 8; n++)
				{
					vCorners[n].x += vPush.x;
					vCorners[n].y += vPush.y;
					vCorners[n].z += vPush.z;
				}
				i = -1;
				nTries++;
			}
		}
	}

	// Keeps the plane, once for each object, and solves them together when there are two or more
	void RememberContact(const LTPlane *pPlane, const void *pObject)
	{
		if (m_nContacts >= lt2sim::WS_MAX_CONTACTS)
			return;

		if (pObject)
		{
			for (int i = 0; i < m_nContacts; i++)
			{
				if (m_Contacts[i].m_pObject == pObject)
					return;
			}
		}

		m_Contacts[m_nContacts].m_Plane = *pPlane;
		m_Contacts[m_nContacts].m_pObject = pObject;
		m_nContacts++;

		if (m_nContacts > 1)
			PushBoxOutOfContacts();
	}

	// Pushes the end of the move out along the plane's normal
	void AddContact(const LTPlane *pPlane, const void *pObject, float fDepth)
	{
		const float fPush = fDepth + lt2sim::WS_PUSH_BIAS;
		LTVector vPush;
		vPush.x = fPush * pPlane->m_Normal.x;
		vPush.y = fPush * pPlane->m_Normal.y;
		vPush.z = fPush * pPlane->m_Normal.z;
		m_vMoveEnd.x += vPush.x;
		m_vMoveEnd.y += vPush.y;
		m_vMoveEnd.z += vPush.z;

		RememberContact(pPlane, pObject);
	}

	// Winds the end of the move back to where the box touches the plane
	void AddClippedContact(const LTPlane *pPlane, const void *pObject, float fDist)
	{
		LTVector vDelta;
		vDelta.Init(m_vMoveEnd.x - m_vMoveStart.x, m_vMoveEnd.y - m_vMoveStart.y, m_vMoveEnd.z - m_vMoveStart.z);

		const float fDot = pPlane->m_Normal.Dot(vDelta);
		const float fNew = fDist - fDot;

		// A move along the plane has nothing to wind back, and would divide by zero
		if (fDot != 0.0f)
		{
			const float fRatio = -(fNew / (fDist - fNew));
			m_vMoveEnd = vDelta * fRatio;
			m_vMoveEnd.x += m_vMoveStart.x;
			m_vMoveEnd.y += m_vMoveStart.y;
			m_vMoveEnd.z += m_vMoveStart.z;
		}

		RememberContact(pPlane, pObject);
	}

	// Is the box, at both ends of the move, outside one edge of the polygon?
	int IsBoxOutsidePoly(const Node *pNode, const LTVector *pPoints1, const LTVector *pPoints2)
	{
		const Poly *pPoly = W::PolyOf(pNode);
		const uint32 nVerts = W::NumVerts(pPoly);
		uint32 nPrev = nVerts - 1;

		for (uint32 i = 0; i < nVerts; )
		{
			const LTVector &vCur = W::Vert(pPoly, i);
			const LTVector vEdge = vCur - W::Vert(pPoly, nPrev);

			LTPlane edgePlane;
			edgePlane.m_Normal = W::Plane(pNode)->m_Normal.Cross(vEdge);
			edgePlane.m_Normal.Norm();
			edgePlane.m_Dist = edgePlane.m_Normal.Dot(vCur);

			uint32 j = 0;
			for (;;)
			{
				if (edgePlane.DistTo(pPoints1[j]) < 0.0f)
					break;
				if (edgePlane.DistTo(pPoints2[j]) < 0.0f)
					break;
				j++;
				if (j >= 8)
					return 1;
			}

			nPrev = i;
			i++;
		}
		return 0;
	}

	// The response to a hit. The most upward floor hit is what the object stands on
	int HitPoly(const Node *pNode, PolyTest &test)
	{
		const LTPlane *pPlane = W::Plane(pNode);

		if (pPlane->m_Normal.y > lt2sim::WS_FLOOR_NORMAL_Y)
		{
			if (!m_pInfo->m_pStandingOn ||
			    W::Plane(m_pInfo->m_pStandingOn)->m_Normal.y < pPlane->m_Normal.y)
			{
				m_pInfo->m_pStandingOn = pNode;
			}
		}

		m_W.Respond(m_pInfo, pNode);

		m_pInfo->m_nHits++;

		if (*test.m_Start.m_pProjected == 0)
			ProjectBox(test.m_End);

		if (m_bPushOut)
			AddContact(pPlane, pPlane, -test.m_End.m_fMin);
		else
			AddClippedContact(pPlane, pPlane, test.m_End.m_fMin);

		return ShiftBox();
	}

	// The stair pass: lifts the move onto every walkable polygon the bottom of the box is below.
	// The lift is along the polygon's normal, or the horizontal part of it when the polygon is steep.
	// Answers 1 when a SURF_NOTASTEP polygon refused a lift higher than the move was falling.
	int StairStep(const Node *pNode)
	{
		int nResult = 0;

		float fRise;
		if (m_vMoveStart.y > m_vMoveEnd.y)
			fRise = m_vMoveStart.y - m_vMoveEnd.y;
		else
			fRise = 0.0f;

		const Node *stack[lt2sim::WS_NODE_STACK];
		int nStack = 0;

		for (;;)
		{
			if (W::IsLeaf(pNode))
			{
				if (nStack == 0)
					break;
				pNode = stack[--nStack];
			}

			const LTPlane *pPlane = W::Plane(pNode);
			const Poly *pPoly = W::PolyOf(pNode);

			const LTVector vCentre = m_BoxSphere.m_vPoint;
			float fDist = vCentre.z * pPlane->m_Normal.z +
			              vCentre.y * pPlane->m_Normal.y +
			              vCentre.x * pPlane->m_Normal.x - pPlane->m_Dist;

			if (fDist > m_BoxSphere.m_fRadius)
			{
				pNode = W::Side(pNode, 1);
			}
			else if (fDist < -m_BoxSphere.m_fRadius)
			{
				pNode = W::Side(pNode, 0);
			}
			else
			{
				if (pPoly && pPlane->m_Normal.y > lt2sim::STEP_MIN_NORMAL_Y)
				{
					const LTVector vVel = m_pInfo->m_VelOffset;
					const LTVector vNormal = pPlane->m_Normal;
					const LTVector vAny = m_W.Velocity() + vVel;

					if (!(vAny.Dot(vNormal) > 0.0f) && IsPolyBlocking(pPoly))
					{
						float fBest = lt2sim::WS_STEP_FAR;

						LTPlane &hit = m_W.HitPlane();
						hit = *pPlane;

						if (pPlane->m_Normal.y < lt2sim::STEP_SLOPE_LIMIT)
						{
							hit.m_Normal.y = 0.0f;
							hit.m_Normal.Norm();

							const LTVector vOrigNormal = pPlane->m_Normal;
							const float fScale = -1.0f /
								(vOrigNormal.z * hit.m_Normal.z +
								 vOrigNormal.y * hit.m_Normal.y +
								 vOrigNormal.x * hit.m_Normal.x);

							for (int nPoint = 0; nPoint < 4; nPoint++)
							{
								const LTVector vPoint = m_SweepPoints[1][nPoint];
								const float d = (hit.m_Dist -
								                 (vPoint.y * pPlane->m_Normal.y +
								                  vPoint.z * pPlane->m_Normal.z +
								                  vPoint.x * pPlane->m_Normal.x)) * fScale;
								if (d < fBest)
									fBest = d;
							}
						}
						else
						{
							for (int nPoint = 0; nPoint < 4; nPoint++)
							{
								const LTVector vPointA = m_SweepPoints[1][nPoint];
								const float d = vPointA.z * hit.m_Normal.z +
								                vPointA.y * hit.m_Normal.y +
								                vPointA.x * hit.m_Normal.x - hit.m_Dist;
								if (d < fBest)
									fBest = d;
							}
						}

						// LT2StairOverPoly: the plane goes on past the polygon, so a ramp already walked off would still lift the box.
						// Lift straight up onto the part under the feet, or not at all
						bool bStraightUp = false;
						if (m_bStairOverPoly && fBest < 0.0f && pPlane->m_Normal.y >= lt2sim::STEP_SLOPE_LIMIT)
						{
							const LTVector *pFeet = m_SweepPoints[1];
							LTVector vLo = pFeet[0], vHi = pFeet[0];
							for (int nPoint = 1; nPoint < 4; nPoint++)
							{
								vLo.x = LTMIN(vLo.x, pFeet[nPoint].x);
								vLo.z = LTMIN(vLo.z, pFeet[nPoint].z);
								vHi.x = LTMAX(vHi.x, pFeet[nPoint].x);
								vHi.z = LTMAX(vHi.z, pFeet[nPoint].z);
							}

							float fTop = 0.0f;
							const int nOver = lt2_PolyTopOver(W::NumVerts(pPoly),
								[pPoly](uint32 i) { return W::Vert(pPoly, i); }, vLo.x, vHi.x, vLo.z, vHi.z, fTop);
							if (nOver >= 0)
							{
								fBest = (nOver && fTop > vLo.y) ? vLo.y - fTop : 0.0f;
								bStraightUp = true;
							}
						}

						m_W.HitObjectAndPoly(pNode);

						if (fBest < 0.0f)
						{
							const LTVector vFlat = bStraightUp ? LTVector(0.0f, 1.0f, 0.0f) : hit.m_Normal;
							const LTVector vPush = vFlat * -fBest;

							if (W::NoStep(pPoly) && fRise < vPush.y)
							{
								nResult = 1;
								pNode = W::Side(pNode, 1);
								continue;
							}

							m_pInfo->m_nHits++;

							// The lift counts as a touch but doesn't change the velocity
							const LTVector vSave = m_pInfo->m_VelOffset;
							m_W.Respond(m_pInfo, pNode);
							m_pInfo->m_VelOffset = vSave;

							m_vMoveStart = m_vMoveStart + vPush;
							m_vMoveEnd = m_vMoveEnd + vPush;

							// The bottom of the box shrinks from below by the height of the lift
							m_vMoveBase.y = m_vMoveBase.y - vPush.y * 0.5f;
							m_vDims.y = m_vDims.y - vPush.y * 0.5f;

							LTVector vMin, vMax;
							SetupSweptBox(vMin, vMax);

							m_pInfo->m_pStandingOn = pNode;

							fRise = fRise - vPush.y;
						}

						pNode = W::Side(pNode, 1);
						continue;
					}
				}

				const Node *pBack = W::Side(pNode, 0);
				if (!W::IsLeaf(pBack) && nStack < lt2sim::WS_NODE_STACK)
					stack[nStack++] = pBack;

				pNode = W::Side(pNode, 1);
			}
		}

		return nResult;
	}

	// The side the move starts on, with the other one stacked
	const Node *DescendByStart(const Node *pNode, const Node **stack, int &nStack)
	{
		const LTPlane *pPlane = W::Plane(pNode);
		const float fDist = m_vMoveStart.z * pPlane->m_Normal.z +
		                    m_vMoveStart.y * pPlane->m_Normal.y +
		                    m_vMoveStart.x * pPlane->m_Normal.x - pPlane->m_Dist;
		const int nSide = fDist > lt2sim::WS_PLANE_SLOP ? 1 : 0;

		const Node *pChild = W::Side(pNode, nSide == 0);
		if (!W::IsLeaf(pChild) && nStack < lt2sim::WS_NODE_STACK)
			stack[nStack++] = pChild;

		return W::Side(pNode, nSide);
	}

	// The bounds of the box at each end, for the axial planes
	void SetTestBounds(PolyTest &test)
	{
		LTVector vAt;
		vAt.Init(m_vMoveBase.x + m_vMoveStart.x, m_vMoveBase.y + m_vMoveStart.y, m_vMoveBase.z + m_vMoveStart.z);
		test.m_Start.m_vMin = vAt - m_vDims;
		test.m_Start.m_vMax = vAt + m_vDims;

		vAt.Init(m_vMoveBase.x + m_vMoveEnd.x, m_vMoveBase.y + m_vMoveEnd.y, m_vMoveBase.z + m_vMoveEnd.z);
		test.m_End.m_vMin = vAt - m_vDims;
		test.m_End.m_vMax = vAt + m_vDims;
	}

	// Moves the box through the world. Going from in front of a solid polygon to anywhere else is a hit.
	// When both ends are across a polygon the first pass records it, and later passes back the whole move out of it a unit
	// at a time. Answers 0 when it gave up.
	int MoveBox(const Node *pNode, bool bRetry)
	{
		uint32 nProjected = 0;
		PolyTest test;
		test.m_Start.m_pPoints = m_SweepPoints[0];
		test.m_End.m_pPoints   = m_SweepPoints[1];
		test.m_Start.m_pSphere = &m_SphereAtDelta;
		test.m_End.m_pSphere   = &m_SphereAtOffset;
		test.m_End.m_pProjected   = &nProjected;
		test.m_Start.m_pProjected = &nProjected;
		SetTestBounds(test);

		const Node *stack[lt2sim::WS_NODE_STACK];
		int nStack = 0;

		for (;;)
		{
			if (W::IsLeaf(pNode))
			{
				if (nStack == 0)
					return 1;
				pNode = stack[--nStack];
			}

			const LTPlane *pPlane = W::Plane(pNode);
			const float fDist = pPlane->DistTo(m_BoxSphere.m_vPoint);

			if (fDist > m_BoxSphere.m_fRadius)
			{
				pNode = W::Side(pNode, 1);
				continue;
			}
			if (fDist < -m_BoxSphere.m_fRadius)
			{
				pNode = W::Side(pNode, 0);
				continue;
			}

			nProjected = 1;
			test.m_End.m_pPlane   = pPlane;
			test.m_Start.m_pPlane = pPlane;

			const int iType  = W::PlaneType(pNode);
			const int nStart = ProjectByType(iType, test.m_Start);
			const int nEnd   = ProjectByType(iType, test.m_End);
			const Poly *pPoly = W::PolyOf(pNode);

			if (nStart == nEnd)
			{
				if (nStart == lt2sim::WS_STRADDLE)
				{
					if (pPoly && IsPolyBlocking(pPoly) &&
					    !IsBoxOutsidePoly(pNode, test.m_Start.m_pPoints, test.m_End.m_pPoints))
					{
						if (bRetry)
						{
							LTVector vBack;
							vBack.x = m_vMoveStart.x - m_vMoveEnd.x;
							vBack.y = m_vMoveStart.y - m_vMoveEnd.y;
							vBack.z = m_vMoveStart.z - m_vMoveEnd.z;

							LTVector vNorm = vBack;
							vNorm.Norm();

							m_W.Respond(m_pInfo, pNode);
							m_pInfo->m_nHits++;

							const LTVector vSaveStart = m_vMoveStart;

							uint32 nTries;
							for (nTries = 0; nTries < lt2sim::WS_MAX_BOX_PUSHES; nTries++)
							{
								if (!IsPolyBlocking(pPoly))
									break;
								if (IsBoxOutsidePoly(pNode, test.m_Start.m_pPoints, test.m_End.m_pPoints))
									break;

								m_vMoveStart.x = vNorm.x + m_vMoveStart.x;
								m_vMoveStart.y = vNorm.y + m_vMoveStart.y;
								m_vMoveStart.z = vNorm.z + m_vMoveStart.z;

								m_vMoveEnd.x = vNorm.x + m_vMoveEnd.x;
								m_vMoveEnd.y = vNorm.y + m_vMoveEnd.y;
								m_vMoveEnd.z = vNorm.z + m_vMoveEnd.z;

								if (!ShiftBox())
									return 0;
							}

							m_vMoveStart = vSaveStart;

							if (nTries == lt2sim::WS_MAX_BOX_PUSHES)
							{
								m_vMoveEnd = vSaveStart;
								return 0;
							}

							SetTestBounds(test);
						}
						else
						{
							m_W.RecordHit(pNode);
							m_pInfo->m_nHits++;
						}
					}

					pNode = DescendByStart(pNode, stack, nStack);
				}
				else
				{
					pNode = W::Side(pNode, nStart);
				}
			}
			else
			{
				if (nStart == lt2sim::WS_INFRONT && pPoly && IsPolyBlocking(pPoly))
				{
					if (!HitPoly(pNode, test))
						return 0;

					SetTestBounds(test);

					pNode = W::Side(pNode, 1);
					continue;
				}

				pNode = DescendByStart(pNode, stack, nStack);
			}
		}
	}

	// One step of a cylinder's move
	struct Sim
	{
		LTVector	m_vStart;
		LTVector	m_vEnd;
		LTVector	m_vDest;
		float		m_fRadius;
		// Half of the height
		float		m_fHeight;
		// Never set, so a cylinder's hits steer it but reach no one
		uint32		m_bReport;
		float		m_fCornerDist;
		LTVector	m_vDelta;
		LTVector	m_vDir;
		float		m_fLength;
		LTVector	m_vMid;
		float		m_fReach;
		float		m_fRadiusSqr;
		float		m_fCornerSqr;
		float		m_fReachSqr;
		float		m_fLengthSqr;
		float		m_fMax;
		float		m_fMin;
		float		m_fPlaneDist;
		float		m_fOverlap;
		LTVector	m_vHitPoint;
		LTVector	m_vHitNormal;
		float		m_fHitDepth;
		const Node	*m_pHitPoly;
	};

	// The values derived from the start and end of a step
	void SimSetup(Sim &s)
	{
		s.m_fRadiusSqr = s.m_fRadius * s.m_fRadius;
		s.m_fCornerSqr = s.m_fHeight * s.m_fHeight + s.m_fRadiusSqr;
		s.m_fCornerDist = (float)sqrt((double)s.m_fCornerSqr);

		s.m_vDelta = s.m_vEnd - s.m_vStart;

		s.m_fLengthSqr = s.m_vDelta.Dot(s.m_vDelta);
		s.m_fLength = (float)sqrt((double)s.m_fLengthSqr);

		if (s.m_fLength != 0.0f)
			s.m_vDir = s.m_vDelta * (1.0f / s.m_fLength);
		else
			s.m_vDir.Init();

		s.m_vMid = (s.m_vStart + s.m_vEnd) * 0.5f;

		s.m_fReach = s.m_fLength * 0.5f + s.m_fCornerDist;
		s.m_fReachSqr = s.m_fReach * s.m_fReach;

		s.m_fMax = LTMAX(s.m_vStart.y, s.m_vEnd.y) + s.m_fHeight;
		s.m_fMin = LTMIN(s.m_vStart.y, s.m_vEnd.y) - s.m_fHeight;

		s.m_fHitDepth = 0.0f;
		s.m_pHitPoly = 0;
	}

	// A height against the step's range of heights
	static int SimClassifyAxis(const Sim &s, float f)
	{
		if (f < s.m_fMin)
			return lt2sim::WS_BELOW;
		else if (f > s.m_fMax)
			return lt2sim::WS_ABOVE;
		else
			return lt2sim::WS_INSIDE;
	}

	// A cylinder's reach toward a plane is its radius and half height, each by how far the normal leans that way.
	// bCheap settles walls, floors and far planes without the square roots.
	static int SimClassifyPlane(Sim &s, const LTPlane *pPlane, const LTVector &v,
	                            int bWantOverlap, int bCheap)
	{
		float fDist;
		fDist  = v.x * pPlane->m_Normal.x;
		fDist += v.y * pPlane->m_Normal.y;
		fDist += v.z * pPlane->m_Normal.z;
		fDist -= pPlane->m_Dist;

		if (bWantOverlap)
			s.m_fPlaneDist = fDist;

		if (bCheap)
		{
			if (fDist >= s.m_fCornerDist)
				return lt2sim::WS_INFRONT;
			else if (-s.m_fCornerDist >= fDist)
				return lt2sim::WS_BEHIND;
			else if ((double)pPlane->m_Normal.y == 0.0)
			{
				if (fDist >= s.m_fRadius)
					return lt2sim::WS_INFRONT;
				else if (-s.m_fRadius >= fDist)
					return lt2sim::WS_BEHIND;
				else
				{
					if (bWantOverlap)
						s.m_fOverlap = s.m_fRadius - fDist;
					return lt2sim::WS_STRADDLE;
				}
			}
			else if ((double)pPlane->m_Normal.x == 0.0 && (double)pPlane->m_Normal.z == 0.0)
			{
				if (fDist >= s.m_fHeight)
					return lt2sim::WS_INFRONT;
				else if (-s.m_fHeight >= fDist)
					return lt2sim::WS_BEHIND;
				else
				{
					if (bWantOverlap)
						s.m_fOverlap = s.m_fHeight - fDist;
					return lt2sim::WS_STRADDLE;
				}
			}
		}

		const float fFlat = (float)sqrt((double)(pPlane->m_Normal.x * pPlane->m_Normal.x) +
		                                pPlane->m_Normal.z * pPlane->m_Normal.z);

		float fReach = fFlat * s.m_fRadius;
		float fUp = 1.0f - fFlat * fFlat;
		// A normal a little longer than 1 would give a NaN
		if (fUp < 0.0f)
			fUp = 0.0f;
		fReach = (float)sqrt((double)fUp) * s.m_fHeight + fReach;

		if (fDist >= fReach)
			return lt2sim::WS_INFRONT;
		else if (-fReach >= fDist)
		{
			if (!bCheap && bWantOverlap)
				s.m_fOverlap = (fReach + fReach) - fDist;
			return lt2sim::WS_BEHIND;
		}
		else
		{
			if (bWantOverlap)
				s.m_fOverlap = fReach - fDist;
			return lt2sim::WS_STRADDLE;
		}
	}

	// Tests one polygon against the cylinder at the end of the step, and keeps the deepest hit.
	// An edge nearer than the radius pushes straight out from the axis, which lets a cylinder slide around a corner.
	// Otherwise a face the axis is over pushes along its normal.
	int SimTestPoly(Sim &s, const Node *pNode)
	{
		const Poly *pPoly = W::PolyOf(pNode);
		const LTPlane *pPlane = W::Plane(pNode);

		if (!((double)s.m_vDir.Dot(pPlane->m_Normal) > 0.01))
		{
			const float fReach = s.m_fReach + W::Radius(pPoly);
			const LTVector vD = W::Center(pPoly) - s.m_vMid;

			if (!(vD.x * vD.x + vD.y * vD.y + vD.z * vD.z > fReach * fReach))
			{
				const uint32 nVerts = W::NumVerts(pPoly);
				if (nVerts == 0)
					return 0;

				LTVector vOnPlane;
				{
					const LTVector vScaled = pPlane->m_Normal * -s.m_fPlaneDist;
					LTVector vPoint;
					vPoint.x = vScaled.x + s.m_vEnd.x;
					vPoint.y = vScaled.y + s.m_vEnd.y;
					vPoint.z = vScaled.z + s.m_vEnd.z;
					vOnPlane = vPoint;
				}

				if ((float)fabs(pPlane->m_Normal.y) < 0.01f)
				{
					if (W::Center(pPoly).y < s.m_fMin)
						vOnPlane.y = s.m_fMin;
					else if (W::Center(pPoly).y > s.m_fMax)
						vOnPlane.y = s.m_fMax;
					else
						vOnPlane.y = W::Center(pPoly).y;
				}

				int bInsidePoly = 1;
				int bFlatPlane = 0;
				int bStepUp = 0;

				if ((float)fabs(pPlane->m_Normal.y) >= 0.9f)
				{
					const float fDrop = s.m_vEnd.y - W::Center(pPoly).y;
					bFlatPlane = 1;
					if (s.m_bReport && pPlane->m_Normal.y > 0.0f && fDrop >= 0.0f &&
					    s.m_fHeight - fDrop < s.m_fHeight * 0.5f)
						bStepUp = 1;
					else
						bStepUp = 0;
				}

				LTVector vPrev = W::Vert(pPoly, nVerts - 1);
				LTVector vClosest = W::Vert(pPoly, nVerts - 1);
				float fClosest = s.m_fCornerDist;

				for (uint32 i = 0; i < nVerts; i++)
				{
					const LTVector vCur = W::Vert(pPoly, i);
					LTVector vEdge;
					vEdge.x = vCur.x - vPrev.x;
					vEdge.y = vCur.y - vPrev.y;
					vEdge.z = vCur.z - vPrev.z;

					const int nPrev = SimClassifyAxis(s, vPrev.y);
					const int nCur  = SimClassifyAxis(s, vCur.y);

					if (nPrev != nCur || nPrev == lt2sim::WS_INSIDE)
					{
						LTVector vFlat;
						vFlat.Init(vEdge.x, 0.0f, vEdge.z);

						const float fMag = vFlat.Mag();
						float fT;
						if (fMag > 0.01f)
						{
							const float fInv = 1.0f / fMag;
							fT = ((s.m_vEnd.z - vPrev.z) * (vFlat.z * fInv) +
							      (s.m_vEnd.x - vPrev.x) * (vFlat.x * fInv)) * fInv;
						}
						else
							fT = 1.01f;

						LTVector vOn;
						// Past either end of the edge, its last vertex is used and not the nearer one
						if (fT >= 0.0f && fT <= 1.0f)
						{
							vOn.x = fT * vEdge.x + vPrev.x;
							vOn.y = fT * vEdge.y + vPrev.y;
							vOn.z = fT * vFlat.z + vPrev.z;
						}
						else
							vOn.Init(vCur.x, vCur.y, vCur.z);

						if (vEdge.y != 0.0f && (nPrev || nCur))
						{
							vEdge.Norm();
							const float fSlopeX = vEdge.x / vEdge.y;
							const float fSlopeZ = vEdge.z / vEdge.y;

							if (vOn.y < s.m_fMin)
							{
								const float fLift = s.m_fMin - vOn.y;
								vOn.y = s.m_fMin;
								vOn.x += fLift * fSlopeX;
								vOn.z += fLift * fSlopeZ;
							}

							if (vOn.y > s.m_fHeight + s.m_vEnd.y)
							{
								const float fLift = s.m_fMax - vOn.y;
								vOn.y = s.m_fMax;
								vOn.x += fLift * fSlopeX;
								vOn.z += fLift * fSlopeZ;
							}
						}

						LTVector vDelta;
						vDelta.x = vOn.x - s.m_vEnd.x;
						vDelta.y = 0.0f;
						vDelta.z = vOn.z - s.m_vEnd.z;

						const float fDist = vDelta.Mag();
						if (fDist < fClosest)
						{
							fClosest = fDist;
							vClosest = vOn;
						}
					}

					if (bInsidePoly)
					{
						LTPlane edgePlane;
						edgePlane.m_Normal = vEdge.Cross(pPlane->m_Normal);
						edgePlane.m_Normal.Norm();
						edgePlane.m_Dist = edgePlane.m_Normal.Dot(vCur);

						if (edgePlane.m_Normal.Dot(vOnPlane) - edgePlane.m_Dist < -0.01f)
							bInsidePoly = 0;
					}

					vPrev = vCur;
				}

				LTVector vFlatDelta;
				vFlatDelta.x = vOnPlane.x - s.m_vEnd.x;
				vFlatDelta.y = 0.0f;
				vFlatDelta.z = vOnPlane.z - s.m_vEnd.z;
				const float fFlatDist = vFlatDelta.Mag();

				if (fClosest < s.m_fRadius &&
				    !(bInsidePoly && !bFlatPlane && fClosest > fFlatDist) && !bStepUp)
				{
					if (s.m_fRadius - fClosest <= s.m_fHitDepth)
						return 1;

					s.m_vHitPoint = vClosest;

					if (fClosest != 0.0f)
					{
						s.m_vHitNormal.Init(vClosest.x - s.m_vEnd.x, 0.0f, vClosest.z - s.m_vEnd.z);
						s.m_vHitNormal.Norm();
					}
					else
						s.m_vHitNormal.Init(0.0f, 0.0f, 0.0f);

					s.m_fHitDepth = s.m_fRadius - fClosest;
				}
				else
				{
					if (!bInsidePoly)
						return 0;

					if (s.m_fOverlap <= s.m_fHitDepth)
						return 1;

					s.m_vHitPoint = vOnPlane;
					s.m_vHitNormal = -(pPlane->m_Normal);
					s.m_fHitDepth = s.m_fOverlap;
				}

				s.m_pHitPoly = pNode;
				return 1;
			}
		}

		return 0;
	}

	// Backs the end out of the deepest hit, and sideways as well when it was a wall
	void SimDeflectOffHit(Sim &s)
	{
		LTVector vOffset = s.m_vHitNormal * -(s.m_fHitDepth * 1.01f);

		if (s.m_vHitNormal.y == 0.0f)
		{
			const LTVector vSide = s.m_vDir.Cross(LTVector(0.0f, 1.0f, 0.0f));
			vOffset += vSide * (vSide.Dot(s.m_vHitNormal) * -2.0f);
		}

		s.m_vEnd += vOffset;

		if (s.m_bReport && s.m_vHitNormal.y < 0.707f)
		{
			m_pInfo->m_pStandingOn = s.m_pHitPoly;
			m_W.Respond(m_pInfo, s.m_pHitPoly);
		}

		SimSetup(s);
	}

	// The side the step starts on, with the other one stacked
	const Node *SimDescend(const Sim &s, const Node *pNode, const Node **stack, int &nStack)
	{
		const LTPlane *pPlane = W::Plane(pNode);
		const float fDist = s.m_vStart.z * pPlane->m_Normal.z +
		                    s.m_vStart.y * pPlane->m_Normal.y +
		                    s.m_vStart.x * pPlane->m_Normal.x - pPlane->m_Dist;
		const int nSide = fDist > lt2sim::WS_PLANE_SLOP ? 1 : 0;

		const Node *pChild = W::Side(pNode, nSide == 0);
		if (!W::IsLeaf(pChild) && nStack < lt2sim::WS_NODE_STACK)
			stack[nStack++] = pChild;

		return W::Side(pNode, nSide);
	}

	// Moves the cylinder in steps a little shorter than itself. A step that hits is deflected and run again, up to three times.
	// The move ends there, or at its start when it still hits.
	// bTalon is Might and Magic IX's: every step is a fixed part of the radius, and a move over 5000 units isn't tested.
	void MoveCylinder(const Node *pRoot, bool bTalon = false)
	{
		const uint32 nHitsAtStart = m_pInfo->m_nHits;
		uint32 nHitsLast = m_pInfo->m_nHits;
		int nDeflects = 3;

		Sim sim;
		sim.m_bReport = 0;
		sim.m_fRadius = LTMIN(m_vDims.x, m_vDims.z);
		sim.m_fHeight = m_vDims.y;

		if (!bTalon && (!(sim.m_fRadius >= 0.01f) || !(sim.m_fHeight >= 0.01f)))
			return;

		LTVector vFrom, vTo, vAt, vDir;
		vFrom.x = m_vMoveBase.x + m_vMoveStart.x;
		vFrom.y = m_vMoveBase.y + m_vMoveStart.y;
		vFrom.z = m_vMoveBase.z + m_vMoveStart.z;
		vAt = vFrom;

		vTo.x = m_vMoveBase.x + m_vMoveEnd.x;
		vTo.y = m_vMoveBase.y + m_vMoveEnd.y;
		vTo.z = m_vMoveBase.z + m_vMoveEnd.z;

		vDir.x = vTo.x - vFrom.x;
		vDir.y = vTo.y - vFrom.y;
		vDir.z = vTo.z - vFrom.z;

		float fRemaining = vDir.Mag();
		if (fRemaining == 0.0f)
			return;
		if (bTalon && (fRemaining > 5000.0f || !(sim.m_fRadius > 0.0f)))
			return;

		LTVector vFlat;
		vFlat.Init(vDir.x, 0.0f, vDir.z);
		const float fFlat = vFlat.Mag();
		const float fAbsY = (float)fabs(vDir.y);

		float fSide = 1.0f / fRemaining;
		vDir.x = fSide * vDir.x;
		vDir.y = fSide * vDir.y;
		vDir.z = fSide * vDir.z;

		float fStepShort, fStepLong;
		if (bTalon)
		{
			fStepShort = sim.m_fRadius * 0.4f;
			fStepLong  = sim.m_fRadius * 0.5f;
		}
		else if (fAbsY <= sim.m_fHeight * 1.8f && sim.m_fRadius * 0.9f >= fFlat)
		{
			fStepShort = fRemaining;
			fStepLong  = fRemaining;
		}
		else
		{
			// The length of the cylinder along the move
			float fDiag = sim.m_fHeight * 2.0f;
			if (fFlat / sim.m_fRadius > fAbsY / fDiag)
			{
				fSide = sim.m_fRadius;
				fDiag = (sim.m_fRadius / fFlat) * fAbsY;
			}
			else
				fSide = (fDiag / fAbsY) * fFlat;

			fDiag = (float)sqrt((double)(fDiag * fDiag + fSide * fSide));
			fStepShort = fDiag * 0.75f;
			fStepLong  = fDiag * 0.9f;
		}

		if (!bTalon && !(fStepShort > 0.001f))
			return;

		sim.m_vDest = vTo;

		for (;;)
		{
			if (fRemaining <= 0.0f)
				break;

			if (nHitsAtStart == m_pInfo->m_nHits)
			{
				LTVector vNext;
				if (fRemaining < fStepShort)
				{
					vNext.x = vAt.x + vDir.x * fRemaining;
					vNext.y = vAt.y + vDir.y * fRemaining;
					vNext.z = vAt.z + vDir.z * fRemaining;
				}
				else
				{
					vNext.x = vAt.x + fStepLong * vDir.x;
					vNext.y = vAt.y + fStepLong * vDir.y;
					vNext.z = vAt.z + fStepLong * vDir.z;
				}

				sim.m_vStart = vAt;
				sim.m_vEnd   = vNext;
				SimSetup(sim);
			}

			const Node *stack[lt2sim::WS_NODE_STACK];
			int nStack = 0;
			const Node *pNode = pRoot;

			for (;;)
			{
				if (W::IsLeaf(pNode))
				{
					if (nStack == 0)
						break;
					pNode = stack[--nStack];
				}

				const LTPlane *pPlane = W::Plane(pNode);
				const float fDist = sim.m_vMid.z * pPlane->m_Normal.z +
				                    sim.m_vMid.y * pPlane->m_Normal.y +
				                    sim.m_vMid.x * pPlane->m_Normal.x - pPlane->m_Dist;

				if (fDist > sim.m_fReach)
				{
					pNode = W::Side(pNode, 1);
				}
				else if (fDist < -sim.m_fReach)
				{
					pNode = W::Side(pNode, 0);
				}
				else
				{
					const int nStart = SimClassifyPlane(sim, pPlane, sim.m_vStart, 0, 1);
					const int nEnd   = SimClassifyPlane(sim, pPlane, sim.m_vEnd, 1,
					                                    nStart != lt2sim::WS_INFRONT);

					if (nStart == nEnd)
					{
						if (nStart == lt2sim::WS_STRADDLE)
						{
							if (SimTestPoly(sim, pNode))
								m_pInfo->m_nHits++;

							pNode = SimDescend(sim, pNode, stack, nStack);
						}
						else
							pNode = W::Side(pNode, nStart);
					}
					else
					{
						if (nStart == lt2sim::WS_INFRONT)
						{
							if (SimTestPoly(sim, pNode))
								m_pInfo->m_nHits++;
						}

						pNode = SimDescend(sim, pNode, stack, nStack);
					}
				}
			}

			if (nHitsAtStart != m_pInfo->m_nHits)
			{
				if (nDeflects != 0 && nHitsLast != m_pInfo->m_nHits)
				{
					nDeflects--;
					SimDeflectOffHit(sim);
					nHitsLast = m_pInfo->m_nHits;
					continue;
				}

				if (nHitsLast != m_pInfo->m_nHits)
				{
					sim.m_vEnd.x = m_vMoveBase.x + m_vMoveStart.x;
					sim.m_vEnd.y = m_vMoveBase.y + m_vMoveStart.y;
					sim.m_vEnd.z = m_vMoveBase.z + m_vMoveStart.z;
				}

				break;
			}

			vAt.x = vAt.x + fStepShort * vDir.x;
			vAt.y = vAt.y + fStepShort * vDir.y;
			vAt.z = vAt.z + fStepShort * vDir.z;

			fRemaining = fRemaining - fStepShort;
		}

		m_vMoveEnd.x = sim.m_vEnd.x - m_vMoveBase.x;
		m_vMoveEnd.y = sim.m_vEnd.y - m_vMoveBase.y;
		m_vMoveEnd.z = sim.m_vEnd.z - m_vMoveBase.z;
	}
};

#endif
