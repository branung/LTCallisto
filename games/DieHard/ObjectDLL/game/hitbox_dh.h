// Die Hard's prop hit boxes: the "HitBox<n>_..." records a Prop.txt prop type holds

#ifndef __HITBOX_DH_H__
#define __HITBOX_DH_H__

#include "ltbasedefs.h"

class CButeMgr;

#define PROPHITBOX_MAX		30

// One hit box: a box of side 1 about the origin, rotated, scaled and placed by
// its record, kept as its six planes
struct PROPHITBOX
{
	PROPHITBOX();
	LTBOOL Intersect(LTVector* pvFrom, LTVector* pvTo, IntersectInfo* pInfo);

	LTPlane		m_aPlanes[6];	// The box's faces, outward
	int			m_nPiece;	// "HitBox%d_Piece": the prop piece, and for a dynamic box the model node
	LTVector	m_vPos;	// "HitBox%d_Pos"
	LTVector	m_vScale;	// "HitBox%d_Scale"
	LTVector	m_vRot;	// "HitBox%d_Rot" (pitch, yaw, roll)
	LTMatrix	m_mNode;	// A dynamic box's frame in its node: "HitBox%d_r0".."_r2", "_pos"
	int			m_nData1;	// "HitBox%d_Data1" (dynamic only)
	int			m_nData2;	// "HitBox%d_Data2" (dynamic only)
};

struct PROPHITBOXES
{
	LTBOOL Init(CButeMgr & buteMgr, char* aTagName);
	void Update(HOBJECT hObj);
	LTBOOL TestPieces(HOBJECT hObj, LTVector* pvFrom, IntersectInfo* pTo,
		IntersectInfo* pInfo, int* pnPieceHits);
	LTBOOL Test(HOBJECT hObj, LTVector* pvFrom, IntersectInfo* pTo, IntersectInfo* pInfo);

	int				m_nNum;	// "NumHitBox", at most 30
	PROPHITBOX*		m_pBoxes;
	int				m_nHitBox;	// The box the last test hit
	LTBOOL			m_bDynamic;	// "HitBoxDynamic": the boxes follow model nodes
};

#endif // __HITBOX_DH_H__
