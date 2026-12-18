// The outline and its sides, which both modules compile

#ifndef __AIOUTLINE_DH_H__
#define __AIOUTLINE_DH_H__

#include "ltbasedefs.h"

// A closed outline of up to 100 points, with its center, radius and bounds.
// A volume's outline, an edge's opening and the node path a script sets are each one.
class DHAIList
{
public:
	void Reset();
	void Term();
	void Init(int nSize);
	LTBOOL Nearest(LTVector* pvPos, LTVector* pvFrom, LTFLOAT* pfDist, int* pnEdge);
	LTBOOL Intersect(LTVector* pvA, LTVector* pvB, LTVector* pvOut);
	LTBOOL Clamp(LTVector* pvIn, LTVector* pvOut, LTFLOAT fScale);	// across the side pvIn is farthest outside of
	LTBOOL ClampIn(LTVector* pvIn, LTVector* pvOut, LTFLOAT fInset);	// to the nearest side, fInset inside it
	struct DHAIPlane* GetSide(int i, struct DHAIPlane* pPlane);	// the side from point i to the next, facing the center
	void Clear();
	void AddPoint(LTVector* pvPoint);
	LTVector* GetPoint(int i);
	void Update();
	int Wrap(int i);
	void CalcCenter();
	void CalcBounds();
	int GetCount();
	void Read(ILTStream* pStream);
	LTBOOL Contains(LTVector* pvPos);

	// Wrap's body, which the path code inlines
	int WrapInline(int i)
	{
		while (i >= m_nPoints) i -= m_nPoints;
		while (i < 0) i += m_nPoints;
		return i;
	}

	LTVector	m_vCenter;
	LTFLOAT		m_fRadius;			// the farthest point from the center
	LTVector	m_vMin;
	LTVector	m_vMax;
	LTVector*	m_pPoints;			// malloc'd
	int			m_nPoints;
};

// A vertical plane through two points, facing away from a third. Only x and z of the normal are set.
struct DHAIPlane
{
	LTBOOL Init(LTVector* pvA, LTVector* pvB, LTVector* pvAway);
	void Flip();
	// The node manager's DHAISegment copies use the same layout for the two point Init and the line tests
	LTFLOAT Side(LTVector* pvPos) { return m_vNormal.x * pvPos->x + m_vNormal.z * pvPos->z - m_fDist; }

	LTVector	m_vNormal;
	LTFLOAT		m_fDist;
	LTVector	m_vA;
	LTVector	m_vB;
};

#endif // __AIOUTLINE_DH_H__
