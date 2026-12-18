// How the client reaches the server's AI manager and node manager, which Die Hard's client reads in place
// to push the player out of each AI and out of a script's node outline. The object module fills this bridge,
// and the server sends its address in the two words Die Hard sent the managers' addresses in, low then high.

#ifndef __DH_AIBRIDGE_H__
#define __DH_AIBRIDGE_H__

#include "ltbasedefs.h"

class DHAIList;

struct DHPortAIBridge
{
	// The AI manager's entry count
	int		(*GetNumEntries)();

	// Entry i, as CDHPushTable::PushOut reads it: FALSE when the push skips it, otherwise the object's
	// position and the id the client sends back
	LTBOOL	(*GetEntry)(int i, LTVector* pPos, uint32* pId);

	// The node manager's node path, as CDHNodeOutline reads it: the word the client writes its object to, which
	// the server zeroes whenever it sets a path, the node, the points in node space and the outline the client
	// moves with the node. Answers the manager's m_bActive, and the pointers are null with no manager.
	LTBOOL	(*GetNodeOutline)(uint32** ppdwObj, HMODELNODE* phNode, DHAIList** ppLocal, DHAIList** ppOutline);
};

#endif // __DH_AIBRIDGE_H__
