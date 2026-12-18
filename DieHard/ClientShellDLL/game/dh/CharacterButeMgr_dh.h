// Die Hard's character bute manager (CharacterButeMgr_dh.cpp)

#ifndef __CHARACTERBUTEMGR_DH_H__
#define __CHARACTERBUTEMGR_DH_H__

#include "ltbasedefs.h"
#include "mfcs_string.h"
#include "DHButeMgr.h"
#include "DHTList.h"
class CCharacterButeMgr;
extern CCharacterButeMgr* g_pCharacterButeMgr;

// The records are Shared/CharacterButes_dh.h's, which the object module's AI units include too
#include "CharacterButes_dh.h"

// ----------------------------------------------------------------------- //
//	The manager
// ----------------------------------------------------------------------- //

class CCharacterButeMgr : public CGameButeMgr, public CCharacterButeSettings
{
public:
	CCharacterButeMgr();
	virtual ~CCharacterButeMgr();

	virtual LTBOOL Init(const char* szAttributeFile);
	void	Term();

	CAIAnimButes*	GetButes(char* szName);
	CAIAnimButes*	GetButes(int nId);

	// CCharacterButeSettings' members come first
	CTList<CAIAnimButes*>	m_AIButesList;
	CAIAnimButes*	m_pDefaultButes;	// Character0's
	int			m_n1188;
};

#endif // __CHARACTERBUTEMGR_DH_H__
