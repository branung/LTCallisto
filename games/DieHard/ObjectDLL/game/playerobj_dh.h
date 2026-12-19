// Die Hard's player object

#ifndef __PLAYEROBJ_DH_H__
#define __PLAYEROBJ_DH_H__

#include "character_dh.h"
#include "proplist_dh.h"
#include "dh/CVarTrack_dh.h"

class CPlayerAttachments;
class Steam;
class DHWeaponList;

class CPlayerObj : public CCharacter
{
public:
	void BuildKeepAlives(ObjectList* pList);
	HCLIENT GetClient() const { return m_hClient; }
	CPlayerObj();
	virtual ~CPlayerObj();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	virtual LTBOOL DH_SetProps(DHPropList* pPropList);
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	virtual uint32 GetControlFlags();
	virtual void CreateAttachments();
	virtual void PreCreateSpecialFX(CHARCREATESTRUCT& cs);

	void		DH_SetSprint(uint32 dwValue);
	void		DH_MoveAttachment();
	void		DH_SetAttachObject(HOBJECT hObj);
	void		DH_GetAttachmentPos(LTVector* pvPos);
	void		DH_GetMoveDir(LTVector* pvDir);
	void		DH_Cheat(int nCheat, uint8 nValue);
	void		DH_HandleTweakMsg(HMESSAGEREAD hRead);
	void		DH_HandleTweak(int nArgs, char** pArgs);
	void		SendForcePos();
	void		HandleClientUpdate(HMESSAGEREAD hRead);
	LTFLOAT		DH_GetClimbLerp();
	void		DH_StopSteam();
	void		Update();
	void		DH_UpdateStamina(uint32 dwControlFlags);
	void		DH_DropWeapon(int nWeaponType, int nUnused, int nAmmo);
	void		DH_SetFloat(LTFLOAT fValue);
	void		UpdateStats(LTBOOL bForce);
	void		DH_ChangeWeapon(uint8 nWeapon);
	void		DH_SendWeaponMsg(uint8 nA, uint8 nB);
	void		HandleActivateMsg(HMESSAGEREAD hRead);
	void		DH_ReloadWeapon();
	LTBOOL		DH_IsArmed();
	void		UpdateClientPhysics();
	void		HandleGameMsg(HMESSAGEREAD hRead);
	LTBOOL		DH_CanStand();
	void		DH_SendPlayerDied(uint8 nValue);
	Steam*		CreateSteam();
	void		HandleFireMsg(HMESSAGEREAD hRead);
	void		GetContainers(HOBJECT* pContainers, uint32* pnContainers);
	void		DH_RestoreWeapons(DHWeaponList* pList);
	LTBOOL		DH_TouchTriggers(LTVector* pvFrom, LTVector* pvTo);
	LTBOOL		DH_Activate(LTVector vPos, LTVector vDir, LTBOOL bDebug);

	uint32				m_bFired;	// 1 on a shot, 0 a second later
	ILTMessage*			m_pClientSaveData;	// Saved with WriteMessage
	HCLIENT				m_hClient;
	CPlayerAttachments*	m_pPlayerAttachments;
	int*				m_pnAmmoCounts;	// One per ammo type, last sent
	uint8				m_nClientMoveCode;	// 1, incremented by SendForcePos
	uint8				m_b131[3];
	LTBOOL				m_bFirstUpdate;	// 1
	HOBJECT				m_Containers[4];
	uint32				m_nContainers;
	Steam*				m_pSteam;	// The extinguisher's steam
	HOBJECT				m_hScriptModel;	// A CSimpleModel that follows the player
	uint8				m_b154;
	uint8				m_b155[3];	// Save's raw block begins here
	LTFLOAT				m_fSteamTime;
	uint8				m_nWeaponState;
	uint8				m_b15d[3];
	uint32				m_dw160;
	uint32				m_dwClientUpdate;	// 4
	uint8				m_b168;
	uint8				m_b169[3];
	uint32				m_dwLastControlFlags;
	uint32				m_dwControlFlags;
	LTFLOAT				m_f174;	// 5.0
	CVarTrack			m_SwimVelTrack;	// "SwimVel"
	CVarTrack			m_LadderVelTrack;	// "LadderVel"
	LTFLOAT				m_f190;
	LTFLOAT				m_fHealth;	// 1.0
	LTFLOAT				m_fDeathTime;
	LTFLOAT				m_fLastHealth;
	LTFLOAT				m_fStamina;	// 1.0
	LTFLOAT				m_fLastStamina;
	LTFLOAT				m_f1a8;
	LTFLOAT				m_f1ac;
	LTFLOAT				m_f1b0;	// 1.0
	LTFLOAT				m_fLast1b0;
	LTFLOAT				m_f1b8;
	LTFLOAT				m_f1bc;
	LTFLOAT				m_f1c0;
	LTFLOAT				m_f1c4;
	LTFLOAT				m_f1c8;
	LTFLOAT				m_f1cc;
	LTFLOAT				m_f1d0;
	LTFLOAT				m_f1d4;
	uint32				m_dw1d8;
	uint32				m_dw1dc;
	uint32				m_dw1e0;
	int					m_eClimbState;	// 0, 1, 2, 0xb, 0xc
	uint32				m_dw1e8;
	LTFLOAT				m_fClimbTime;
	LTFLOAT				m_fFireTime;
	LTVector			m_vFirePos;
	LTVector			m_vFirePath;
	LTVector			m_vLastGoodPos;
	HOBJECT				m_hDH218;
	uint32				m_dw21c;
	uint32				m_dw220;
};

extern CPlayerObj* g_pDHPlayerObj;

#endif // __PLAYEROBJ_DH_H__
