// Die Hard's TerroristAI, as its own unit and the state units share it

#ifndef __DH_TERRORISTAI_H__
#define __DH_TERRORISTAI_H__

#include "characterai_dh.h"

#include "dh/Weapon_dh.h"	// WFireInfo

// What the squad code clears
struct DHAISquadTimer
{
	void Clear();

	uint8		m_Pad[0x60];
	int			m_nCount;
	LTFLOAT		m_fTime;
};

extern const char* g_aszDHTerroristTaskNames[100];
extern const char* g_aszDHTerroristStateNames[100];
extern DHAISchedule* g_apDHTerroristSchedules[100];

class TerroristAI : public CharacterAI
{
public:

	TerroristAI();
	virtual ~TerroristAI();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual void HandleModelString(ArgList* pArgs);
	virtual LTBOOL DH_SetProps(DHPropList* pPropList);
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);	// terroristai_states_dh.cpp
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	virtual void CreateAttachments();

	virtual void UpdateMoveAnim();										// HostageAI's body, in terroristai_dh.cpp
	virtual void FirstUpdate();
	virtual char* GetDialogSound(int nSound);
	virtual const char* GetStateName(int eState);
	virtual const char* GetTaskName(int eTask);
	virtual DHAISchedule* GetSchedule(int eState);
	virtual LTBOOL HasThreat();
	virtual LTBOOL ShouldCrouch();
	virtual void OnBuildPath();
	virtual void ReadShootingAttribs();
	virtual int GetIdleState() { return 0xe; }
	virtual void DropWeapons();
	virtual void OnHitFrom(LTVector* pvDir);						// ai_flinch_dh.cpp
	virtual LTBOOL HandleSense(DHAISense* pSense);
	virtual void UpdateSenses(uint32* pdwSenses);
	virtual void PreUpdateAI();
	virtual void MaybeFlinchAway();
	virtual void UpdateShooting();
	virtual int SetState(int eState, int nParam);				// terroristai_states_dh.cpp
	virtual int HandleTask(int eMsg, int nParam);
	virtual LTBOOL IsAlertState(int eState);

	bool DH_InFireState();
	bool DH_InGunAttackState();										// the squad code asks it
	void DH_Attacked(HOBJECT hAttacker);
	int DH_DropWeapon();
	void DH_Reload();
	void DH_FireBurst();
	void DH_FireBurstLeft();
	LTBOOL DH_TargetNear();
	void DH_SetCrouch(int bCrouch);
	LTBOOL DH_WantsSuppress();
	HOBJECT DH_GetWeaponTarget();

	// CharacterAI's accuracy override: 1 scales the spread by m_f3e94, 2 replaces it
	void DH_ModSpread(LTFLOAT& fSpread)
	{
		if (m_n3e98 == 1)
		{
			fSpread *= m_f3e94;
		}
		else if (m_n3e98 == 2)
		{
			fSpread = m_f3e94;
		}
	}

	void DH_UpdateCrouch();

	// The state handlers, one unit each. Each answers the states it owns and hands any other to the next:
	// SetState, State_Attack, State_Flinch, State_Dodge, State_Flash, then CharacterAI::SetState.
	int State_Attack(int eMsg, int nParam);						// terroristai_attack_dh.cpp
	int State_Flinch(int eMsg, int nParam);						// ai_flinch_dh.cpp
	int State_Dodge(int eMsg, int nParam);						// ai_dodge_dh.cpp
	int State_Flash(int eMsg, int nParam);						// terroristai_flash_dh.cpp

	// A flashbang's two senses, and its timer
	void OnFlashbangLanded(HOBJECT hSource, void* pData);				// pData is the sense's position
	void OnFlashbangSeen(LTVector* pvPos);
	LTBOOL DH_FlashReady();
	void DH_StartFlash();

	LTBOOL DH_CheckCover();

	void DH_StartBurst();
	bool DH_BurstDone();
	void DH_UpdateAttack();

	uint8		m_b419c;
	uint8		m_Pad419d[3];		// the raw save starts here
	WFireInfo	m_FireInfo;
	uint32		m_dw41fc;
	LTFLOAT		m_f4200;
	uint32		m_dw4204;
	LTFLOAT		m_f4208;
	LTFLOAT		m_f420c;			// the last shot's accuracy
	uint32		m_dw4210;
	uint32		m_dw4214;			// released through g_DHAIMusic
	DHAISquadTimer	m_Squad;
	int			m_n4280;			// the crouch slot 33 last chose
	LTFLOAT		m_f4284;			// when
	LTFLOAT		m_f4288;			// scales the spread
	int			m_n428c;			// shots left in the burst
	int			m_n4290;			// the ammo when it began
	LTFLOAT		m_f4294;
	LTFLOAT		m_f4298;
	uint32		m_dw429c;
	LTFLOAT		m_f42a0;
	uint32		m_dw42a4;			// "FireVector": 0 target, 1 weapon
	LTVector	m_v42a8;			// "FireDest"
	uint32		m_dw42b4;			// "FireDestType": 0 enemy, 1 enemyfront, 2 pos
	LTBOOL		m_b42b8;			// "like_pistol"
	LTFLOAT		m_f42bc;			// "pistol_dist"
	LTFLOAT		m_f42c0;			// "like_crouch", the attributes' AIP_LIKECROUCH
	LTFLOAT		m_f42c4;			// "like_supresive", the attributes' AIP_LIKESUPRESSIVE
	LTFLOAT		m_f42c8;
	LTFLOAT		m_f42cc;
	LTFLOAT		m_f42d0;			// the range sTFINDENEMY holds its target at
	LTBOOL		m_b42d4;			// the attribute's value at 0x78 above 0.5, "sound_is_threat"
	LTFLOAT		m_f42d8;			// the flashbang's wait
	LTFLOAT		m_f42dc;			// "flashbang_period"
	LTFLOAT		m_f42e0;
	LTFLOAT		m_f42e4;
	uint32		m_dw42e8;
	uint32		m_dw42ec;			// a word Load reads
	uint8		m_Pad42f0[0x4358 - 0x42f0];
};

#endif
