// The client's outline classes and the object that uses one (AIList_dh.cpp)

#ifndef __AILIST_DH_H__
#define __AILIST_DH_H__

#include "ltbasedefs.h"

// The outline and its sides are Shared/AIOutline_dh.h's, which the object module includes too
#include "AIOutline_dh.h"

// A model's outline, its points in the model's node space, which MoveLocalSolidObject pushes the player out of
class CDHNodeOutline
{
public:
	LTBOOL	PushOut(LTVector* pPos, LTVector* pVel);
	LTBOOL	HasModel();

	uint8		m_Pad0[0x118];
	int			m_n118;	// The outline is on
	uint8		m_Pad11c[0x128 - 0x11c];
	HOBJECT		m_hObj;	// The model
	uint8		m_Pad12c[0x130 - 0x12c];
	HMODELNODE	m_hNode;
	uint8		m_Pad134[0x15c - 0x134];
	LTVector*	m_pvLocal;	// The points in node space
	int			m_nLocal;
	DHAIList	m_Outline;
};

// Sets the client's object (AIList_dh.cpp)
void DHPort_SetOutlineObject(CDHNodeOutline* pOutline, HOBJECT hObj);

#endif
