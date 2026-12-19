// Die Hard's copy of NOLF's SpecialFX.h, with its changes marked DIEHARD.
// Term is not virtual, there is no GetSFXID, and the vtable has one slot of its own.
// ----------------------------------------------------------------------- //
//
// MODULE  : SpecialFX.h
//
// PURPOSE : Generic client-side Special FX wrapper class - Definition
//
// CREATED : 10/13/97
//
// (c) 1997-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __SPECIAL_FX_H__
#define __SPECIAL_FX_H__

#include <windows.h>	// DIEHARD: so GetObject is GetObjectA here as in every unit that includes this after stdafx.h
#include "ltbasedefs.h"
#include "iltclient.h"
#include "SharedBaseFXStructs.h"
#include "SFXMsgIds.h"

class CSpecialFX
{
	public :

		// DIEHARD: every member function is out of line, in SpecialFX.cpp, where NOLF's are inline here
		CSpecialFX();
		virtual ~CSpecialFX();

		void Term();	// DIEHARD: not virtual

        virtual LTBOOL CreateObject(ILTClient* pClientDE);
        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);

        // Return of LTFALSE indicates special fx is done and can be removed.

        virtual LTBOOL Update();

		// Call this to tell special fx to finish up so we can remove it...

        virtual void WantRemove(LTBOOL bRemove=LTTRUE);
        LTBOOL IsWaitingForRemove() const { return m_bWantRemove; }

		HLOCALOBJ	GetObject()		const;
		HLOCALOBJ	GetServerObj()	const;

        LTFLOAT  GetUpdateDelta()    const;

		virtual void HandleTouch(CollisionInfo *pInfo, float forceMag);
		virtual void OnModelKey(HLOCALOBJ hObj, ArgList *pArgs);
        virtual LTBOOL OnServerMessage(HMESSAGEREAD hMessage);

        LTFLOAT  m_fNextUpdateTime;  // When do we update next

		// DIEHARD: NOLF's GetSFXID slot is gone, and this one adds its argument to m_fNextUpdateTime
		virtual void AdjustNextUpdateTime(LTFLOAT fDelta);

	protected :

        ILTClient*  m_pClientDE;
		HOBJECT		m_hObject;			// Special FX object
		HOBJECT		m_hServerObject;	// Local handle to Server-side object
        LTVector     m_vLastServPos;     // Last position of the server object
        LTVector     m_vVel;             // Our server object's velocity
        LTBOOL       m_bWantRemove;
        LTFLOAT      m_fUpdateDelta;     // Time between updates
};

#endif // __SPECIAL_FX_H__