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

	// The flag word of the first user portal of that name, and storing flags & PORTAL_OPEN in it.
	// LT_NOTFOUND for an unknown name, as LT2
	virtual LTRESULT GetPortalFlags(const char *pName, uint32 *pFlags) = 0;
	virtual LTRESULT SetPortalFlags(const char *pName, uint32 dwFlags) = 0;

	// Die Hard's per-tracker send word, acted on under LT2_5TrackerSend: 4 sends the tracker once, then the writer stores 2
	// and the tracker is left out of every update
	virtual LTRESULT SetTrackerSendWord(HOBJECT hObj, uint32 nTrackerID, uint32 dwWord) = 0;
	virtual LTRESULT GetTrackerSendWord(HOBJECT hObj, uint32 nTrackerID, uint32 *pWord) = 0;

	// LT 2.5's ILTSoundMgr::KillSoundFade: the server lets go of the sound and each client fades it out over fFadeTime seconds
	virtual LTRESULT KillSoundFade(HLTSOUND hSound, float fFadeTime) = 0;
};

#endif
