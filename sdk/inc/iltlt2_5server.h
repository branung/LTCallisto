// iltlt2_5server.h: LithTech 2's object auto deactivation, for ported LT2 games
//
// LT2's ILTServer had SetDeactivationTime, PingObjects and OBJSTATE_AUTODEACTIVATE_NOW, which Jupiter dropped.
// They decide the order the server updates objects in: an AI deactivates itself at its first update and the next
// client update wakes the visible ones at the head of the object list.
// runtime/server/src/s_lt25deactivate.cpp implements them, and acts only under LT2AutoDeactivate.

#ifndef __ILTLT2_5SERVER_H__
#define __ILTLT2_5SERVER_H__

#include "ltbasedefs.h"
#include "ltmodule.h"

class ILTLT2_5Server : public IBase
{
public:
	interface_version(ILTLT2_5Server, 0);

	// Interval = countdown = fTime, and an auto deactivated object wakes
	virtual void SetDeactivationTime(HOBJECT hObj, float fTime) = 0;

	// Reset the countdown of every object the visibility walk reaches from hObj's position
	virtual void PingObjects(HOBJECT hObj) = 0;
};

#endif
