// Two helpers the LT1 and LT1.5 world walks share: collision.cpp's own LT1 branches and era/lt1_5/

#ifndef __COLLISION_LT1_H__
#define __COLLISION_LT1_H__

#ifndef __COLLISION_H__
#include "collision.h"
#endif

// LT1's polygon against box test: the polygon clipped against the box's six faces, a point inside only past 0.001
static inline bool LT1ClipPolyToBox(const WorldPoly &poly, const AABB &box)
{
	// Each clip adds at most one vertex per crossing, and overflow answers "intersects", the safe side
	LTVector aBufA[48], aBufB[48];
	LTVector *pIn = aBufA, *pOut = aBufB;
	uint32 nIn = poly.GetNumVertices();
	if (nIn > 48)
		return true;
	for (uint32 nV = 0; nV < nIn; nV++)
		pIn[nV] = poly.GetVertex(nV);

	// Six half spaces, +x >= Min.x, -x >= -Max.x and so on, each with LT1's 0.001 inset
	for (uint32 nPlane = 0; nPlane < 6; nPlane++)
	{
		const uint32 nAxis = nPlane >> 1;
		const float fSign = (nPlane & 1) ? -1.0f : 1.0f;
		const float fDist = (nPlane & 1) ? -( (nAxis == 0) ? box.Max.x : (nAxis == 1) ? box.Max.y : box.Max.z )
		                                 :  ( (nAxis == 0) ? box.Min.x : (nAxis == 1) ? box.Min.y : box.Min.z );

		uint32 nOut = 0;
		for (uint32 nV = 0; nV < nIn; nV++)
		{
			const LTVector &vCur = pIn[nV];
			const LTVector &vPrev = pIn[(nV + nIn - 1) % nIn];
			const float fCur  = fSign * ((nAxis == 0) ? vCur.x  : (nAxis == 1) ? vCur.y  : vCur.z) - fDist;
			const float fPrev = fSign * ((nAxis == 0) ? vPrev.x : (nAxis == 1) ? vPrev.y : vPrev.z) - fDist;
			const bool bCurIn  = fCur  > 0.001f;
			const bool bPrevIn = fPrev > 0.001f;

			if (bCurIn != bPrevIn)
			{
				const float fT = fPrev / (fPrev - fCur);
				if (nOut < 48)
					pOut[nOut++] = vPrev + (vCur - vPrev) * fT;
			}
			if (bCurIn)
			{
				if (nOut < 48)
					pOut[nOut++] = vCur;
			}
		}

		if (nOut == 0)
			return false; // Clipped away: no intersection

		LTVector *pSwap = pIn; pIn = pOut; pOut = pSwap;
		nIn = nOut;
	}

	return true; // Survived all six half spaces
}

// LT1_5SurfaceGroups: does the mover meet this polygon's surface group? One it doesn't meet is passed like a nonsolid one
static inline bool SurfaceGroupMeets(const CollideRequest &request, const WorldPoly *pPoly)
{
	return request.m_nSurfaceGroup < 0 ||
	       (pPoly->GetSurface()->m_nGroup & request.m_nSurfaceGroup & 0x7fff) != 0;
}

#endif  // __COLLISION_LT1_H__
