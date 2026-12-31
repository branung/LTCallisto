// The LT1.5 set's CollideWithWorld: KISS's world walk on Jupiter's world.
// collision.cpp's CollideWithWorld reaches it through the era set EngineEra 2 selects. Off unless LT1_5CollideWithWorld.
//
// A stair pass lifts both ends of the move off the floors in a 24.4 unit band at the box's bottom, only when the move
// began standing on something. The lifts are undone when the full box at the lifted start touches a solid polygon.
// Then the full box is swept with the start left lifted, sliding to 1/32 off each plane it meets, up to 40 times

#include "bdefs.h"

#include "de_world.h"
#include "collision.h"
#include "collision_lt1.h"
#include "de_objects.h"
#include "impl_common.h"
#include "moveobject.h"
#include "era/era.h"
#include "era_vars.h"
#include <string.h>

extern int32 g_DebugLevel;

namespace
{
	const float KISS_BAND       = 12.2f;     // Half the stair band
	const float KISS_STAIR_NY   = 0.30f;     // The flattest normal a stair pass steps onto
	const float KISS_RESPONSE_NY = 0.9f;     // A step on a plane flatter than this also stops the velocity
	const float KISS_EXIT_RISE  = 6.0f;      // A higher step ends the stair pass
	const float KISS_CLEAR      = 0.03125f;  // The gap left in front of a plane
	const float KISS_MINMOVE    = 0.03125f;  // A shorter move isn't swept
	const float KISS_RECHECK    = 0.09f;     // A touched plane closer than this is backed off again
	const float KISS_EPS        = -0.001f;
	const uint32 KISS_MAX_PLANES = 20;
	const uint32 KISS_MAX_FIXES  = 10;
	const uint32 KISS_MAX_PUSH   = 5;
	const int32  KISS_MAX_ITER   = 40;

	struct KissCww
	{
		CollideRequest	*req;
		CollideInfo		*info;
		LTVector		P0, P1, off, dims;
		bool			bLifted;

		// The stair pass's swept box
		AABB			sweep;
		PhysicsSphere	sweepSphere;
		LTVector		bottom[4];

		// SetupBox's state
		float			afc0;
		LTVector		start[8], end[8];
		LTVector		startMin, startMax, endMin, endMax;
		AABB			box;
		PhysicsSphere	walkSphere;

		// The planes touched so far
		const LTPlane	*planes[KISS_MAX_PLANES];
		uint32			nPlanes;
	};

	// Each sum below is in KISS's order, because another order can round differently
	inline float DotZYX(const LTVector &a, const LTVector &b) { return (a.z * b.z + a.y * b.y) + a.x * b.x; }
	inline float DotXZY(const LTVector &a, const LTVector &b) { return (a.x * b.x + a.z * b.z) + a.y * b.y; }
	inline float DotYZX(const LTVector &a, const LTVector &b) { return (a.y * b.y + a.z * b.z) + a.x * b.x; }
	inline float DistZYX(const LTPlane *p, const LTVector &v) { return DotZYX(v, p->m_Normal) - p->m_Dist; }
	inline float DistXZY(const LTPlane *p, const LTVector &v) { return DotXZY(v, p->m_Normal) - p->m_Dist; }
	inline float MagZYX(const LTVector &a) { return ltsqrtf(DotZYX(a, a)); }

	inline bool IsLeaf(const Node *p) { return p == NODE_IN || p == NODE_OUT; }

	void BoxCorners(const LTVector &lo, const LTVector &hi, LTVector *c)
	{
		for (uint32 i = 0; i < 8; i++)
			c[i].Init((i & 4) ? hi.x : lo.x, (i & 2) ? hi.y : lo.y, (i & 1) ? hi.z : lo.z);
	}

	// A solid polygon, within reach of the sphere, that survives being clipped to the box
	bool KissOverlap(const Node *pNode, const PhysicsSphere &sphere, const AABB &box)
	{
		const WorldPoly &poly = *pNode->m_pPoly;
		if (!(poly.GetSurface()->m_Flags & SURF_SOLID))
			return false;
		const float r = sphere.m_Radius + poly.GetRadius();
		if ((sphere.m_Center - poly.GetCenter()).MagSqr() > r * r)
			return false;
		return LT1ClipPolyToBox(poly, box);
	}

	bool GroupMeets(const KissCww &c, const Node *pNode)
	{
		return SurfaceGroupMeets(*c.req, pNode->m_pPoly);
	}

	void RecordHit(KissCww &c, const Node *pNode)
	{
		CollisionInfo *pCI = c.req->m_pCollisionInfo;
		pCI->m_Plane = *pNode->GetPlane();
		pCI->m_hObject = (HOBJECT)c.req->m_pWorldObj;
		pCI->m_hPoly = c.req->m_pWorld ? c.req->m_pWorld->MakeHPoly(pNode) : INVALID_HPOLY;
	}

	// Sets up the stair pass's swept box and its bottom corners
	void SweepSetup(KissCww &c)
	{
		LTVector lo, hi;
		VEC_MIN(lo, c.P0, c.P1);
		VEC_MAX(hi, c.P0, c.P1);
		// The box's own edge and the offset are summed first, which is how KISS rounds
		c.sweep.Min = lo + (c.off - c.dims);
		c.sweep.Max = hi + (c.off + c.dims);
		const LTVector half = (c.sweep.Max - c.sweep.Min) * 0.5f;
		c.sweepSphere.m_Center = c.sweep.Min + half;
		c.sweepSphere.m_Radius = MagZYX(half) + 1.0f;
		const LTVector &a = c.sweep.Min, &b = c.sweep.Max;
		c.bottom[0].Init(a.x, a.y, a.z);
		c.bottom[1].Init(a.x, a.y, b.z);
		c.bottom[2].Init(b.x, a.y, b.z);
		c.bottom[3].Init(b.x, a.y, a.z);
	}

	// The stair pass. Only the front side is walked after a step, and both sides after a node that isn't one
	void StairWalk(KissCww &c)
	{
		const Node *stack[1024];
		uint32 nStack = 0;
		const Node *pNode = c.req->m_pWorld->GetRootNode();
		for (;;)
		{
			if (IsLeaf(pNode))
			{
				if (!nStack)
					return;
				pNode = stack[--nStack];
				continue;
			}
			const LTPlane *pPlane = pNode->GetPlane();
			const float d = DistZYX(pPlane, c.sweepSphere.m_Center);
			if (d > c.sweepSphere.m_Radius)
			{
				pNode = pNode->m_Sides[FrontSide];
				continue;
			}
			if (d < -c.sweepSphere.m_Radius)
			{
				pNode = pNode->m_Sides[BackSide];
				continue;
			}
			const LTVector &n = pPlane->m_Normal;
			const bool bAccept = pNode->m_pPoly && n.y > KISS_STAIR_NY &&
				DotZYX(c.req->m_pObject->m_Velocity + c.info->m_VelOffset, n) <= 0.0f &&
				GroupMeets(c, pNode) && KissOverlap(pNode, c.sweepSphere, c.sweep);
			if (!bAccept)
			{
				if (!IsLeaf(pNode->m_Sides[BackSide]) && nStack < 1024)
					stack[nStack++] = pNode->m_Sides[BackSide];
				pNode = pNode->m_Sides[FrontSide];
				continue;
			}
			++c.info->m_nHits;
			RecordHit(c, pNode);
			float fDepth = 500.0f;
			for (uint32 k = 0; k < 4; k++)
			{
				const float dd = DistXZY(pPlane, c.bottom[k]);
				if (dd < fDepth)
					fDepth = dd;
			}
			if (fDepth < 0.0f)
			{
				if (n.y > KISS_RESPONSE_NY)
					DoObjectCollisionResponse(*c.req, c.info, pNode);
				const float L = -fDepth;
				c.P0 += n * L;
				c.P1 += n * L;
				c.bLifted = true;
				SweepSetup(c);
				c.info->m_pStandingOn = pNode;
				if (L * n.y > KISS_EXIT_RISE)
				{
					c.info->m_bSteppedUp = true;
					return;
				}
			}
			pNode = pNode->m_Sides[FrontSide];
		}
	}

	// Does the box touch any solid polygon, whatever its group or facing?
	bool BoxHitsWorld(const KissCww &c, const LTVector &P)
	{
		AABB box(P - c.dims, P + c.dims);
		PhysicsSphere sphere;
		sphere.m_Center = P;
		sphere.m_Radius = c.dims.Mag() + 0.03125f;
		const Node *stack[1024];
		uint32 nStack = 0;
		const Node *pNode = c.req->m_pWorld->GetRootNode();
		for (;;)
		{
			if (IsLeaf(pNode))
			{
				if (!nStack)
					return false;
				pNode = stack[--nStack];
				continue;
			}
			const float d = DistZYX(pNode->GetPlane(), sphere.m_Center);
			if (d > sphere.m_Radius)
			{
				pNode = pNode->m_Sides[FrontSide];
				continue;
			}
			if (d < -sphere.m_Radius)
			{
				pNode = pNode->m_Sides[BackSide];
				continue;
			}
			if (pNode->m_pPoly && KissOverlap(pNode, sphere, box))
				return true;
			if (!IsLeaf(pNode->m_Sides[BackSide]) && nStack < 1024)
				stack[nStack++] = pNode->m_Sides[BackSide];
			pNode = pNode->m_Sides[FrontSide];
		}
	}

	// Sets up the sweep. False when the move is too short to sweep
	bool KissSetupBox(KissCww &c)
	{
		const LTVector D = c.P1 - c.P0;
		if (fabsf(D.x) < KISS_MINMOVE && fabsf(D.y) < KISS_MINMOVE && fabsf(D.z) < KISS_MINMOVE)
			return false;
		const LTVector s = c.P0 + c.off, e = c.P1 + c.off;
		c.startMin = s - c.dims; c.startMax = s + c.dims;
		c.endMin = e - c.dims;   c.endMax = e + c.dims;
		BoxCorners(c.startMin, c.startMax, c.start);
		BoxCorners(c.endMin, c.endMax, c.end);
		VEC_MIN(c.box.Min, c.startMin, c.endMin);
		VEC_MAX(c.box.Max, c.startMax, c.endMax);
		c.walkSphere.m_Center = s + D * 0.5f;
		c.walkSphere.m_Radius = MagZYX(D) + c.afc0;
		return true;
	}

	// Which side of the node's plane the box is on: 2 across it, 1 in front, 0 behind. An axial plane reads the box as it was
	// when the walk began, and any other the corners SetupBox last wrote
	int KissClassify(const Node *pNode, const LTVector *pCorners, const LTVector &lo, const LTVector &hi, float *pMin)
	{
		const LTPlane *pPlane = pNode->GetPlane();
		float mn, mx;
		const uint32 t = pNode->m_PlaneType;
		if (t < 6)
		{
			const uint32 a = t >> 1;
			const float l = (a == 0) ? lo.x : (a == 1) ? lo.y : lo.z;
			const float h = (a == 0) ? hi.x : (a == 1) ? hi.y : hi.z;
			if (!(t & 1)) { mn = l - pPlane->m_Dist;  mx = h - pPlane->m_Dist; }
			else          { mn = -h - pPlane->m_Dist; mx = -l - pPlane->m_Dist; }
		}
		else
		{
			mn = (float)MAX_CREAL; mx = (float)-MAX_CREAL;
			for (uint32 k = 0; k < 8; k++)
			{
				const float dd = DistZYX(pPlane, pCorners[k]);
				if (dd < mn) mn = dd;
				if (dd > mx) mx = dd;
			}
		}
		*pMin = mn;
		if (mn < KISS_EPS && mx > KISS_EPS)
			return 2;
		return mn > KISS_EPS ? 1 : 0;
	}

	// True when all sixteen corners are outside one of the polygon's edges
	bool EdgeSeparated(const KissCww &c, const Node *pNode)
	{
		const WorldPoly *pPoly = pNode->m_pPoly;
		const LTVector &n = pNode->GetPlane()->m_Normal;
		const uint32 nVerts = pPoly->GetNumVertices();
		if (!nVerts)
			return false;
		LTVector prev = pPoly->GetVertex(nVerts - 1);
		for (uint32 v = 0; v < nVerts; v++)
		{
			const LTVector cur = pPoly->GetVertex(v);
			// The normal crossed with the edge points outward
			LTVector en = n.Cross(cur - prev);
			const float L = MagZYX(en);
			if (L != 0.0f)
				en *= 1.0f / L;
			const float dd = DotZYX(cur, en);
			bool bAll = true;
			for (uint32 k = 0; k < 8 && bAll; k++)
				bAll = ((c.start[k].z * en.z + c.start[k].x * en.x) + c.start[k].y * en.y) - dd >= 0.0f && DotYZX(c.end[k], en) - dd >= 0.0f;
			if (bAll)
				return true;
			prev = cur;
		}
		return false;
	}

	// Backs P1 off every touched plane it is closer than KISS_RECHECK to, starting over after each, ten times at most
	void Recheck(KissCww &c)
	{
		const LTVector e = c.P1 + c.off;
		LTVector corn[8];
		BoxCorners(e - c.dims, e + c.dims, corn);
		uint32 nFix = 0;
		for (uint32 i = 0; i < c.nPlanes && nFix < KISS_MAX_FIXES; )
		{
			const LTPlane *pPlane = c.planes[i];
			float mn = (float)MAX_CREAL;
			for (uint32 k = 0; k < 8; k++)
			{
				const float dd = DistXZY(pPlane, corn[k]);
				if (dd < mn) mn = dd;
			}
			if (mn < KISS_RECHECK)
			{
				const LTVector dv = pPlane->m_Normal * (KISS_CLEAR - mn);
				c.P1 += dv;
				for (uint32 k = 0; k < 8; k++)
					corn[k] += dv;
				++nFix;
				i = 0;
				continue;
			}
			++i;
		}
	}

	// The main walk. False when it ended early
	bool MainWalk(KissCww &c, bool bPushOff)
	{
		const LTVector staleSMin = c.startMin, staleSMax = c.startMax;
		const LTVector staleEMin = c.endMin, staleEMax = c.endMax;
		const Node *stack[1024];
		uint32 nStack = 0;
		const Node *pNode = c.req->m_pWorld->GetRootNode();
		for (;;)
		{
			if (IsLeaf(pNode))
			{
				if (!nStack)
					return true;
				pNode = stack[--nStack];
				continue;
			}
			const LTPlane *pPlane = pNode->GetPlane();
			const float d = DistZYX(pPlane, c.walkSphere.m_Center);
			if (d > c.walkSphere.m_Radius)
			{
				pNode = pNode->m_Sides[FrontSide];
				continue;
			}
			if (d < -c.walkSphere.m_Radius)
			{
				pNode = pNode->m_Sides[BackSide];
				continue;
			}
			const LTVector &n = pPlane->m_Normal;
			float fMinStart, fMinEnd;
			const int cs = KissClassify(pNode, c.start, staleSMin, staleSMax, &fMinStart);
			const int ce = KissClassify(pNode, c.end, staleEMin, staleEMax, &fMinEnd);
			if (cs == ce)
			{
				if (cs != 2)
				{
					pNode = pNode->m_Sides[cs];
					continue;
				}
				if (pNode->m_pPoly && GroupMeets(c, pNode) && KissOverlap(pNode, c.walkSphere, c.box) &&
				    !EdgeSeparated(c, pNode))
				{
					if (!bPushOff)
					{
						RecordHit(c, pNode);
						++c.info->m_nHits;
					}
					else
					{
						// Both ends step back along the move and the plane's normal
						LTVector dir = c.P0 - c.P1;
						dir *= 1.0f / MagZYX(dir);
						const LTVector pv = n + dir;
						DoObjectCollisionResponse(*c.req, c.info, pNode);
						++c.info->m_nHits;
						const LTVector vSave = c.P0;
						uint32 k = 0;
						for (; k < KISS_MAX_PUSH; k++)
						{
							if (!(KissOverlap(pNode, c.walkSphere, c.box) && !EdgeSeparated(c, pNode)))
								break;
							c.P0 += pv;
							c.P1 += pv;
							if (!KissSetupBox(c))
								return false;
						}
						c.P0 = vSave;
						if (k == KISS_MAX_PUSH)
						{
							c.P1 = vSave;
							return false;
						}
					}
				}
			}
			else if (cs == 1 && pNode->m_pPoly && GroupMeets(c, pNode) && KissOverlap(pNode, c.walkSphere, c.box))
			{
				// The box crossed the plane from its front, so it ends in front of it
				if (n.y > 0.01f && (!c.info->m_pStandingOn || c.info->m_pStandingOn->GetPlane()->m_Normal.y < n.y))
				{
					c.info->m_pStandingOn = pNode;
				}
				DoObjectCollisionResponse(*c.req, c.info, pNode);
				++c.info->m_nHits;
				if (pNode->m_PlaneType >= 6)
				{
					fMinEnd = (float)MAX_CREAL;
					for (uint32 k = 0; k < 8; k++)
					{
						const float dd = DistZYX(pPlane, c.end[k]);
						if (dd < fMinEnd) fMinEnd = dd;
					}
				}
				if (c.req->m_bSlide)
					c.P1 += n * (KISS_CLEAR - fMinEnd);
				else
				{
					const LTVector v = c.P1 - c.P0;
					const float A = fMinEnd - DotZYX(v, n);
					c.P1 = c.P0 + v * (-A / (fMinEnd - A));
				}
				if (c.nPlanes < KISS_MAX_PLANES)
				{
					bool bListed = false;
					for (uint32 k = 0; k < c.nPlanes && !bListed; k++)
						// Compared by value, because the converter gives polygons on one plane a copy each
						bListed = c.planes[k] == pPlane || !memcmp(c.planes[k], pPlane, sizeof(LTPlane));
					if (!bListed)
					{
						c.planes[c.nPlanes++] = pPlane;
						if (c.nPlanes > 1)
							Recheck(c);
					}
				}
				if (!KissSetupBox(c))
					return false;
				pNode = pNode->m_Sides[FrontSide];
				continue;
			}
			// The side P0 is on first, then the other
			const int s = DistZYX(pPlane, c.P0) > KISS_EPS ? 1 : 0;
			if (!IsLeaf(pNode->m_Sides[!s]) && nStack < 1024)
				stack[nStack++] = pNode->m_Sides[!s];
			pNode = pNode->m_Sides[s];
		}
	}
}

static void KissCollideWithWorld(CollideRequest &request, CollideInfo *pInfo)
{
	KissCww c;
	c.req = &request;
	c.info = pInfo;
	c.P0 = request.m_OriginalPos;
	c.P1 = request.m_NewPos;
	c.off.Init();
	c.dims = request.m_Dims;
	c.bLifted = false;
	c.nPlanes = 0;

	// The stair pass, for a move that began standing on something
	if (request.m_bStairArmed && (request.m_pObject->m_Flags & FLAG_STAIRSTEP))
	{
		c.dims.y = KISS_BAND;
		c.off.y = -request.m_Dims.y + KISS_BAND;
		SweepSetup(c);
		StairWalk(c);
		c.off.Init();
		c.dims = request.m_Dims;
		// P0 stays lifted, unless the box is stuck there
		if (c.bLifted && BoxHitsWorld(c, c.P0))
		{
			c.P0 = request.m_OriginalPos;
			c.P1 = request.m_NewPos;
		}
	}

	c.afc0 = MagZYX(c.dims) + 0.01f;
	int32 i = 0;
	for (;;)
	{
		const uint32 nHits = pInfo->m_nHits;
		if (KissSetupBox(c))
			MainWalk(c, i > 0);
		if (nHits == pInfo->m_nHits)
			break;
		if (++i >= KISS_MAX_ITER)
			break;
	}
	if (i == KISS_MAX_ITER)
	{
		if (g_DebugLevel > 0)
			dsi_ConsolePrint("Error: physics recursed infinitely on a %s",
				request.m_pAbstract->GetObjectClassName(request.m_pObject));
		c.P1 = request.m_OriginalPos;
		pInfo->m_bSteppedUp = false;
	}
	pInfo->m_FinalPos = c.P1;
}

// False leaves the move to Jupiter's walk
bool era_lt1_5_CollideWithWorld(CollideRequest &request, CollideInfo *pInfo)
{
	if( !g_bLT1_5CollideWithWorld || (request.m_pObject->m_Flags2 & FLAG2_PLAYERCOLLIDE) )
		return false;
	KissCollideWithWorld( request, pInfo );
	return true;
}
