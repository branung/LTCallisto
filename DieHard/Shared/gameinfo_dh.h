// Die Hard's client game info, which the client passes to StartGame and the server reads with GetGameInfo

#ifndef __DH_GAMEINFO_H__
#define __DH_GAMEINFO_H__

class CWeaponMgr;
class CAttachButeMgr;
class CFXButeMgr;
class CSurfaceMgr;
class CSoundFilterMgr;
class CPropTypeMgr;
class CDebrisMgr;
class CCharacterButeSettings;

// The client's game info (GetGameInfo): the save it starts from and the
// client's managers, which the server shares.
struct DHGameInfo
{
	uint32			m_nDifficulty;
	char			m_szWorld[100];
	uint32			m_dw68;
	CWeaponMgr*		m_pWeaponMgr;
	CAttachButeMgr*	m_pAttachButeMgr;
	CFXButeMgr*		m_pFXButeMgr;
	CSurfaceMgr*	m_pSurfaceMgr;
	CSoundFilterMgr* m_pSoundFilterMgr;
	CPropTypeMgr*	m_pPropTypeMgr;
	CDebrisMgr*		m_pDebrisMgr;
	// The client writes pointers here, so x64 widens them. Nothing reads them.
	void*			m_dw88;
	void*			m_dw8c;
	CCharacterButeSettings* m_pGameSettings;	// the client's character bute manager, which carries its settings
	uint32			m_bLoadGame;
};

// The managers the client would have handed over, made by the server from the same attribute files
DHGameInfo* DHPort_GameInfo();
// The client's character bute manager, made by the server
CCharacterButeSettings* DHPort_MakeCharacterButeMgr();
// The client's game info with the managers filled in where it gave none.
void DHPort_FillGameInfo(DHGameInfo* pInfo);

#endif // __DH_GAMEINFO_H__
