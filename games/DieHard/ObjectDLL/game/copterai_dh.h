// CopterAI (copterai_dh.cpp)

#ifndef __COPTERAI_DH_H__
#define __COPTERAI_DH_H__

#include "gamebase_dh.h"
#include "iaggregate.h"
#include "dh/Attachments.h"
#include "dh/Weapon_dh.h"

class CopterAI : public GameBase
{
public:
	CopterAI();
	virtual ~CopterAI();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return GameBase::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual LTBOOL DH_SetProps(DHPropList* pPropList);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	void	InitialUpdate(void* pData, LTFLOAT fData);
	void	SendCreateMsg();
	LTBOOL	SetSpotlight(LTBOOL bOn);
	LTBOOL	CreateBlur();
	void	SendSpotState();
	void	PlayRotorSound();
	void	Update();
	LTBOOL	PickAttackPos();
	void	FlyTo(LTVector* pvDest);
	LTBOOL	CanOpenFire();
	void	FacePlayer();
	LTBOOL	HasLineOfFire(LTVector* pvPos, LTBOOL bFar);
	void	FireShot();
	void	SetTargetPos(LTVector* pvPos);

	CAttachments*	m_pAttachments;
	IAggregate*		m_pAggregate;
	LPBASECLASS		m_pSpotlight;		// a CSimpleModel
	LPBASECLASS		m_pBlur;			// a CProp on socket "Blur"
	LPBASECLASS		m_pSpotlight2;
	uint8			m_b38;
	uint8			m_b39[3];	// saved raw from here
	int				m_nMoveState;		// 0 hold, 1 pick a point near home, 2 drift to it, 3 fly to m_vDest
	LTVector		m_vPos;				// the copter's position, set every update
	LTVector		m_vVel;
	LTVector		m_vHome;			// what state 1 wanders round
	LTVector		m_vDest;
	int				m_nTurnState;		// 0 hold, 1 pick a yaw near m_fYawBase, 2 sway to it, 3 turn to m_fYawTarget
	LTFLOAT			m_fYaw;
	LTFLOAT			m_fYawRate;
	LTFLOAT			m_fYawBase;
	LTFLOAT			m_fYawTarget;
	LTFLOAT			m_fSwayMass;
	LTVector		m_vSwayVel;
	LTVector		m_vSway;			// a point hanging below the copter that tilts it
	LTFLOAT			m_fSwayLen;
	WFireInfo		m_FireInfo;
	int				m_nFiring;			// 1 while a burst lasts
	LTFLOAT			m_fNextShot;
	int				m_nShots;
	int				m_nMaxShots;
	LTFLOAT			m_fSpread;
	LTFLOAT			m_fSpreadDecay;
	HLTSOUND		m_hRotorSound;
	LTBOOL			m_bFirstUpdate;
	LTFLOAT			m_fLastThink;
	int				m_nAttackState;		// 0 look for a firing point, 1 fly to it, 2 none found
	LTBOOL			m_bHoldFire;		// no attack at all while set
	LTVector		m_vRange;			// "horrange": x min, y max, z far (HasLineOfFire); scaled by g_fDHCopterScale
	LTVector		m_vHeight;			// "verrange": x min, y max, z another range (HasLineOfFire); likewise
	LTFLOAT			m_fYawOffset;
	LTVector		m_vBoundsMin;		// where a firing point may be
	LTVector		m_vBoundsMax;
	LTVector		m_vNoFlyMin;		// and where it may not
	LTVector		m_vNoFlyMax;
	LTBOOL			m_bSpotlightOn;
	LTVector		m_vTarget;
	int				m_nSpotMode;
	HOBJECT			m_hSpotTarget;
	LTBOOL			m_bLoaded;			// set by Load, handled by the next update
	LTFLOAT			m_afYawAccel[3];	// these five by difficulty (m_nDifficulty)
	LTFLOAT			m_afSpeed[3];
	LTFLOAT			m_af1ac[3];
	LTFLOAT			m_afThink[3];		// seconds between attack decisions
	LTFLOAT			m_afFireCone[3];	// degrees
	int				m_nDifficulty;
	uint8			m_Pad1d4[0x1d8 - 0x1d4];
};

extern CopterAI* g_pCopterAI;

#endif // __COPTERAI_DH_H__
