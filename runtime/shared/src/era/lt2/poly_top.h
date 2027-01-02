// The ground under a stepping box, for LT2StairOverPoly

#ifndef __ERA_LT2_POLY_TOP_H__
#define __ERA_LT2_POLY_TOP_H__

// The height of a polygon's highest point over the rectangle x0..x1, z0..z1: the polygon clipped to the
// rectangle from above. Answers 1 and the height, 0 when no part of it is there, and -1 when it has too
// many corners to clip.
template<class GetVert>
int lt2_PolyTopOver(uint32 nVerts, GetVert vert, float x0, float x1, float z0, float z1, float &fTop)
{
	const uint32 MAX_VERTS = 40;
	LTVector vA[MAX_VERTS], vB[MAX_VERTS];
	LTVector *pIn = vA, *pOut = vB;

	if (nVerts < 3 || nVerts > MAX_VERTS)
		return -1;

	uint32 nIn = nVerts;
	for (uint32 i = 0; i < nVerts; i++)
		vA[i] = vert(i);

	for (int nSide = 0; nSide < 4 && nIn; nSide++)
	{
		const bool  bX     = nSide < 2;
		const float fLimit = (nSide == 0) ? x0 : (nSide == 1) ? x1 : (nSide == 2) ? z0 : z1;
		const float fSign  = (nSide & 1) ? -1.0f : 1.0f;

		uint32 nOut = 0;
		LTVector vPrev = pIn[nIn - 1];
		float fPrev = fSign * ((bX ? vPrev.x : vPrev.z) - fLimit);

		for (uint32 i = 0; i < nIn; i++)
		{
			const LTVector vCur = pIn[i];
			const float fCur = fSign * ((bX ? vCur.x : vCur.z) - fLimit);

			if (nOut + 2 > MAX_VERTS)
				return -1;
			if ((fCur >= 0.0f) != (fPrev >= 0.0f))
				pOut[nOut++] = vPrev + (vCur - vPrev) * (fPrev / (fPrev - fCur));
			if (fCur >= 0.0f)
				pOut[nOut++] = vCur;

			vPrev = vCur;
			fPrev = fCur;
		}

		LTVector *pSwap = pIn;
		pIn = pOut;
		pOut = pSwap;
		nIn = nOut;
	}

	if (!nIn)
		return 0;

	fTop = pIn[0].y;
	for (uint32 i = 1; i < nIn; i++)
	{
		if (pIn[i].y > fTop)
			fTop = pIn[i].y;
	}
	return 1;
}

#endif
