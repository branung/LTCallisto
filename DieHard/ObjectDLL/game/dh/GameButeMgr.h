// Die Hard's copy of NOLF's GameButeMgr.h, with Die Hard's edits marked DIEHARD:
// ----------------------------------------------------------------------- //
//
// MODULE  : GameButeMgr.h
//
// PURPOSE : GameButeMgr definition - Base class for all bute mgrs
//
// CREATED : 3/30/99
//
// ----------------------------------------------------------------------- //

#ifndef __GAME_BUTE_MGR_H__
#define __GAME_BUTE_MGR_H__

void GBM_DisplayError(const char* szMsg);


// DIEHARD: the class for the units that include dhbute.h, on Die Hard's own CButeMgr (ButeMgr.h).
// NOLF's CString m_strAttributeFile is gone. Init and Parse take the file name only.
#include "ButeMgr.h"

class CGameButeMgr
{
	public :

        virtual LTBOOL Init(const char* szAttributeFile="") = 0;

		CGameButeMgr()
		{
			m_buteMgr.Init(GBM_DisplayError);
            m_pCryptKey = LTNULL;
            m_bInRezFile = LTTRUE;
		}

		virtual ~CGameButeMgr() { m_buteMgr.Term(); }

        inline void SetInRezFile(LTBOOL bInRezFile) { m_bInRezFile = bInRezFile; }

		CButeMgr*	GetButeMgr() { return &m_buteMgr; }

	protected :

		CButeMgr	m_buteMgr;
		char		m_szAttributeFile[_MAX_PATH];	// DIEHARD: a buffer, after m_buteMgr

		char*		m_pCryptKey;
        LTBOOL       m_bInRezFile;

        LTBOOL       Parse(const char* sButeFile);
};


#endif // __GAME_BUTE_MGR_H__
