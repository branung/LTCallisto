// Die Hard's game server shell and the game's statistics it holds

#ifndef __GAMESERVERSHELL_DH_H__
#define __GAMESERVERSHELL_DH_H__

#include "iservershell.h"
#include "missiondata_dh.h"

class DHAINodeMgr;
class GameStartPoint;

// ----------------------------------------------------------------------- //
// The game's statistics: shots, hits, a streak count,
// reported to the player as score changes.

class DHStats
{
public:
	DHStats();
	virtual ~DHStats();
	void AddOtherDamage(LTFLOAT fAmount);
	void Reset()
	{
		m_fC = 1.0f;
		m_nShots = 0;
		m_nHits = 0;
		m_nStreak = 0;
	}

	void AddHit(LTBOOL bBonus, LTFLOAT fDamage);
	void EndLevel();
	void AddFallDamage(LTFLOAT fAmount);
	void AddShot();
	void AddDamage(LTFLOAT fAmount);
	void AddHealed(LTFLOAT fAmount);

	uint32		m_nShots;
	uint32		m_nHits;
	LTFLOAT		m_fC;
	uint32		m_nStreak;
};

class CGameServerShell : public IServerShell
{
public:
	CGameServerShell();
	virtual ~CGameServerShell();

	virtual void		OnAddClient(HCLIENT hClient) {}
	virtual void		OnRemoveClient(HCLIENT hClient) {}
	virtual LPBASECLASS	OnClientEnterWorld(HCLIENT hClient, void *pClientData, uint32 clientDataLen);
	virtual void		OnClientExitWorld(HCLIENT hClient);
	virtual void		PreStartWorld(LTBOOL bSwitchingWorlds);
	virtual void		PostStartWorld() {}
	virtual void		OnMessage(HCLIENT hSender, uint8 messageID, HMESSAGEREAD hMessage);
	virtual void		Update(LTFLOAT timeElapsed);
	virtual void		OnPlaybackFinish() {}
	virtual void		CacheFiles();

	void				DH_StartScripts(char* szWorld, int nA, char* szStart);
	void				DH_ReadMissionData(HCLIENT hClient, HMESSAGEREAD hRead);
	void				DH_ReadStrings(HMESSAGEREAD hRead);
	void				DH_HandleScriptMsg(HMESSAGEREAD hRead);
	void				DH_HandleSaveGame(HCLIENT hSender, HMESSAGEREAD hRead);
	void				DH_HandleLoadGame(HCLIENT hSender, HMESSAGEREAD hRead);
	GameStartPoint*		FindStartPoint(char* szName);
	void				DH_OnDropWeapon();

	LTFLOAT				m_fDropTime;
	LTBOOL				m_bDropPending;
	uint32				m_dwC;
	uint32				m_dw10;
	LTBOOL				m_bInitOk;
	HCLIENT				m_hClient;
	uint32				m_dw1c;
	DHAINodeMgr*		m_pMgr20;
	CMissionData		m_MissionData;
	uint32				m_dw70;
	int					m_nGameMode;
	uint32				m_dw78;
	uint32				m_dw7c;
	uint32				m_nDifficulty;
	char				m_szWorld[100];
	LTBOOL				m_bE8;
	LTVector			m_vSavedPos;
	LTRotation			m_rSavedRot;
	DHStats				m_Stats;
};

extern CGameServerShell* g_pGameServerShell;

#endif // __GAMESERVERSHELL_DH_H__
