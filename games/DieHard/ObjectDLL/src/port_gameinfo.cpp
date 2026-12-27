// The game info Die Hard's client would hand the server. Retail's client shell made the
// weapon, FX, surface, sound filter, prop type, debris and attachment managers and passed
// them in the game info, and the server copied the pointers into its globals. The client
// here passes nothing, so the server makes its own from their default attribute files.

#include "dh_port.h"
#include "dh/dhbute.h"
#include "dh/WeaponMgr_dh.h"
#include "dh/AttachButeMgr.h"
#include "dh/FXButeMgr.h"
#include "dh/SurfaceMgr.h"
#include "dh/SoundFilterMgr.h"
#include "dh/PropTypeMgr.h"
#include "dh/DebrisMgr.h"
#include "gameinfo_dh.h"

#include <string.h>

namespace
{
	template <class T>
	T *Make(const char *pName)
	{
		T *p = new T;
		if (!p->Init())
			g_pLTServer->CPrint("DIEHARD PORT: %s did not initialise from its attribute file", pName);
		return p;
	}
}

DHGameInfo *DHPort_GameInfo()
{
	static DHGameInfo s_Info;
	static bool s_bMade = false;
	if (s_bMade)
		return &s_Info;
	s_bMade = true;

	memset(&s_Info, 0, sizeof(s_Info));
	// Each manager's Init sets its own global, and some read others' while
	// they parse, so the ones read come first.
	s_Info.m_pFXButeMgr			= Make<CFXButeMgr>("CFXButeMgr");
	s_Info.m_pSurfaceMgr		= Make<CSurfaceMgr>("CSurfaceMgr");
	s_Info.m_pDebrisMgr			= Make<CDebrisMgr>("CDebrisMgr");
	s_Info.m_pSoundFilterMgr	= Make<CSoundFilterMgr>("CSoundFilterMgr");
	s_Info.m_pPropTypeMgr		= Make<CPropTypeMgr>("CPropTypeMgr");
	s_Info.m_pAttachButeMgr		= Make<CAttachButeMgr>("CAttachButeMgr");
	s_Info.m_pWeaponMgr			= Make<CWeaponMgr>("CWeaponMgr");

	// The character bute manager, which the server reads as its game
	// settings, its AI models and its AI constants
	s_Info.m_pGameSettings		= DHPort_MakeCharacterButeMgr();
	return &s_Info;
}

// The client's game info with the server's own managers in it. The two modules' x64
// layouts of these classes need not agree, so the server never adopts the client's and
// always makes its own. Writes into the server's own copy of the game info.
void DHPort_FillGameInfo(DHGameInfo *pInfo)
{
	if (!pInfo)
		return;
	DHGameInfo *pMade = DHPort_GameInfo();
	pInfo->m_pWeaponMgr			= pMade->m_pWeaponMgr;
	pInfo->m_pAttachButeMgr		= pMade->m_pAttachButeMgr;
	pInfo->m_pFXButeMgr			= pMade->m_pFXButeMgr;
	pInfo->m_pSurfaceMgr		= pMade->m_pSurfaceMgr;
	pInfo->m_pSoundFilterMgr	= pMade->m_pSoundFilterMgr;
	pInfo->m_pPropTypeMgr		= pMade->m_pPropTypeMgr;
	pInfo->m_pDebrisMgr			= pMade->m_pDebrisMgr;
	pInfo->m_pGameSettings		= pMade->m_pGameSettings;
}
