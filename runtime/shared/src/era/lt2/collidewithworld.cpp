// The LT2 set's CollideWithWorld: LT 2.2's box and cylinder moves (lt2_world_sim.h) on Jupiter's world.
// collision.cpp's CollideWithWorld reaches it through the era set EngineEra 3 selects.
// Off unless LT2CollideWithWorld is set on both sides.

#include "bdefs.h"

#include "de_world.h"
#include "collision.h"
#include "de_objects.h"
#include "impl_common.h"
#include "moveobject.h"
#include "iltphysics.h"
#include "era/era.h"
#include "era/lt2/lt2_world_sim.h"
#include "era_vars.h"

extern int32 g_DebugLevel;

namespace
{
	// Jupiter's world, as LT2WorldSim reads it
	class JupiterWorld
	{
	public:
		typedef ::Node			Node;
		typedef WorldPoly		Poly;
		typedef CollideInfo		Info;

		explicit JupiterWorld(CollideRequest &request) : m_Request(request) {}

		// The world PBlock that holds the move's start under LT2_5PBlockCollide, otherwise the whole BSP
		const Node *Root() const { return m_Request.m_pWorld->GetCollideRoot(m_Request.m_OriginalPos); }

		static bool IsLeaf(const Node *p) { return !p || p == NODE_IN || p == NODE_OUT; }
		static const Node *Side(const Node *p, int s) { return p->m_Sides[s]; }
		static const LTPlane *Plane(const Node *p) { return p->GetPlane(); }
		static int PlaneType(const Node *p) { return p->m_PlaneType; }
		static const Poly *PolyOf(const Node *p) { return p->m_pPoly; }

		static bool Solid(const Poly *p) { return (p->GetSurface()->m_Flags & SURF_SOLID) != 0; }
		static bool NoStep(const Poly *p) { return (p->GetSurface()->m_Flags & SURF_NOTASTEP) != 0; }
		static const LTVector &Center(const Poly *p) { return p->GetCenter(); }
		static float Radius(const Poly *p) { return p->GetRadius(); }
		static uint32 NumVerts(const Poly *p) { return p->GetNumVertices(); }
		static const LTVector &Vert(const Poly *p, uint32 i) { return p->GetVertex(i); }

		LTPlane &HitPlane() { return m_Request.m_pCollisionInfo->m_Plane; }

		void HitObjectAndPoly(const Node *pNode)
		{
			CollisionInfo *pCI = m_Request.m_pCollisionInfo;
			pCI->m_hObject = (HOBJECT)m_Request.m_pWorldObj;
			pCI->m_hPoly = m_Request.m_pWorld ? m_Request.m_pWorld->MakeHPoly(pNode) : INVALID_HPOLY;
		}

		void RecordHit(const Node *pNode)
		{
			m_Request.m_pCollisionInfo->m_Plane = *pNode->GetPlane();
			HitObjectAndPoly(pNode);
		}

		void Respond(Info *pInfo, const Node *pNode) { DoObjectCollisionResponse(m_Request, pInfo, pNode); }

		const LTVector &Velocity() const { return m_Request.m_pObject->m_Velocity; }

		void Recursed()
		{
			if (g_DebugLevel > 0)
				dsi_ConsolePrint("Error: physics recursed infinitely on a %s",
					m_Request.m_pAbstract->GetObjectClassName(m_Request.m_pObject));
		}

	private:
		CollideRequest &m_Request;
	};
}

// The era set's entry. A point mover keeps Jupiter's routine.
// The world blockers come after this in CollideWithWorld, so they don't run, because LT 2.2 has none.
bool era_lt2_CollideWithWorld(CollideRequest &request, CollideInfo *pInfo)
{
	if( !g_bLT2CollideWithWorld || !request.m_pWorld ||
	    (request.m_pObject->m_Flags & FLAG_POINTCOLLIDE) )
		return false;

	const bool bStairStep = (request.m_pObject->m_Flags & FLAG_STAIRSTEP) != 0;
	float fStepHeight = -1.0f;
	if( bStairStep )
		request.m_pAbstract->GetPhysics()->GetStairHeight(fStepHeight);

	JupiterWorld world(request);
	LT2WorldSim<JupiterWorld> sim(world);
	sim.SetStairOverPoly(g_bLT2StairOverPoly != 0);
	sim.Run(request.m_OriginalPos, request.m_NewPos, request.m_Dims,
	        bStairStep, fStepHeight, request.m_bSlide != 0,
	        (request.m_pObject->m_Flags2 & FLAG2_PLAYERCOLLIDE) != 0,
	        request.m_nRestart != 0, pInfo);
	return true;
}

// LT2Cylinder: LT2's cylinder move from inside collision.cpp's walk, which has run its own stair pass. True when it hit something
bool era_lt2_MoveCylinder(CollideRequest &request, CollideInfo *pInfo, const LTVector &P0,
	const LTVector &vOffset, LTVector &P1)
{
	const uint32 nOldHits = pInfo->m_nHits;

	JupiterWorld world(request);
	LT2WorldSim<JupiterWorld> sim(world);
	P1 = sim.RunCylinder(request.m_pWalkRoot, P0, P1, vOffset, request.m_Dims, pInfo);
	return pInfo->m_nHits != nOldHits;
}
