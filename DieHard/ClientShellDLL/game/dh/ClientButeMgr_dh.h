// Die Hard's client bute manager (ClientButeMgr_dh.cpp)

#ifndef __CLIENTBUTEMGR_DH_H__
#define __CLIENTBUTEMGR_DH_H__

#include "ltbasedefs.h"
#include "mfcs_string.h"
#include "DHButeMgr.h"
class CClientButeMgr;
extern CClientButeMgr* g_pClientButeMgr;

class CClientButeMgr : public CGameButeMgr
{
	public :

		CClientButeMgr();
		~CClientButeMgr();

        LTBOOL       Init(const char* szAttributeFile);
		void		Term();

		CString		GetInterfaceAttributeString(char* pAttribute);

	private :

        uint8   m_nNumCheatAttributes;
		int		m_nNumServerAddrs;	// DIEHARD
		int		m_nNumSingleWorldPaths;
		int		m_nNumMultiWorldPaths;
};

#endif // __CLIENTBUTEMGR_DH_H__
