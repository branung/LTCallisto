// The player camera, the class ShellCamera_dh.cpp implements

#ifndef __SHELLCAMERA_DH_H__
#define __SHELLCAMERA_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "HeadBobMgr_dh.h"
class CGameClientShell;

// ----------------------------------------------------------------------- //
// The camera.
// ----------------------------------------------------------------------- //

class CDHShellCamera
{
public:
	CDHShellCamera();
	virtual ~CDHShellCamera();

	void	SetFirstPersonOffset(LTVector vOffset);
	LTBOOL	Init(CGameClientShell* pClientShell, ILTClient* pClientDE);
	void	CreateInterfaceCamera();
	LTBOOL	IsLeaning();
	void	SetPitchLock(LTBOOL bLock, LTFLOAT fPitch);
	void	StartLookAt(LTVector vPos);
	void	SetF18c(LTFLOAT f);
	void	RemoveInterfaceCamera();
	void	SetFOV(LTFLOAT fFov, bool bForce);
	void	SetPitch(LTFLOAT fPitch);
	LTFLOAT	GetPitch();
	void	SetRotation(LTRotation* pRot);
	LTFLOAT	GetFOV();
	void	ToggleFirstPerson();
	void	SetEditOffsets(LTBOOL bEdit);
	void	SetPlayerObject(HOBJECT hObj);
	void	CreateCamera(HOBJECT hPlayer);
	void	RemoveCamera();
	void	UpdateEditOffsets();
	void	UpdatePitch();
	void	UpdateDuck();
	void	UpdateLeanLeft();
	void	UpdateLeanRight();
	void	UpdateDeathCamera();
	void	SetFirstPerson(LTBOOL bFirstPerson);
	void	UpdateCameraPosition();
	void	GetCameraPosRot(LTVector* pPos, LTRotation* pRot);
	void	Update();
	void	SetCameraPosRot(LTVector* pPos, LTRotation* pRot);
	void	UpdateRecoil();
	void	UpdateLookAt();
	void	UpdateCameraShake();
	void	ShakeScreen(LTVector vShake);
	void	SetRecoil(LTVector vRecoil);
	void	SetRecoilPitch(LTFLOAT fPitch);
	void	AddRecoilPitch(LTFLOAT fPitch);
	void	SetRecoilDecay(LTFLOAT fDecay);
	LTRESULT	RenderCamera();
	LTBOOL	UpdateAlternativeCamera();
	void	TurnOnAlternativeCamera(uint8 nCamType);
	void	TurnOffAlternativeCamera(uint8 nCamType);
	void	Save(HMESSAGEWRITE hWrite);		// empty
	void	Load(HMESSAGEREAD hRead);		// empty
	void	OnEngineTerm();					// empty

	LTBOOL		m_bUpdatePitch;				// the mouse and the look keys move the pitch
	LTBOOL		m_bShowClientObject;		// saved while an alternative camera is on
	LTBOOL		m_bShowServerObject;
	LTBOOL		m_bLeanRight;
	LTBOOL		m_bLeanLeft;
	LTBOOL		m_bNoHeadBob;
	LTBOOL		m_bDeathCamStarted;
	LTFLOAT		m_f20;
	LTFLOAT		m_f24;
	LTFLOAT		m_fDeathCamStart;
	LTBOOL		m_bHoldCamera;				// set while an alternative camera is on
	LTBOOL		m_bLeaning;
	LTBOOL		m_bUnleaning;
	LTFLOAT		m_fLean;					// 0 to m_fMaxLean
	LTFLOAT		m_fLeanInRate;
	LTFLOAT		m_fLeanOutRate;
	LTFLOAT		m_fMaxLean;
	LTFLOAT		m_fLeanStartTime;
	ILTClient*	m_pClientDE;
	HOBJECT		m_hCamera;
	HOBJECT		m_hCameraObject;			// a solid box the camera is moved as
	HOBJECT		m_hInterfaceCamera;
	HOBJECT		m_hPlayer;
	HOBJECT		m_hPlayerModel;
	CHeadBobMgr	m_HeadBobMgr;
	LTBOOL		m_bEditOffsets;
	LTBOOL		m_bFirstPerson;
	LTVector	m_vFirstPersonOffset;
	LTVector	m_vChasePYR;
	LTVector	m_vChaseOffset;				// right, forward, up
	LTFLOAT		m_fPitch;
	LTBOOL		m_bStartedDuckingDown;
	LTBOOL		m_bStartedDuckingUp;
	LTFLOAT		m_fCamDuck;
	LTFLOAT		m_fDuckDownV;
	LTFLOAT		m_fDuckUpV;
	LTFLOAT		m_fMaxDuckDistance;
	LTFLOAT		m_fStartDuckTime;
	LTBOOL		m_bLastAllowPlayerMovement;
	LTBOOL		m_bAllowPlayerMovement;
	LTBOOL		m_bCameraPosInited;
	LTBOOL		m_bUsingExternalCamera;
	LTVector	m_vSavedPos;
	LTRotation	m_rSavedRot;
	LTVector	m_vDeathCamPos;
	LTRotation	m_rRotation;
	LTVector	m_vHeadPos;
	LTRotation	m_rHeadRot;
	LTVector	m_vDeathStartPos;
	LTRotation	m_rDeathStartRot;
	LTVector	m_vDeathDelta;
	LTFLOAT		m_fDeathCamTime;
	LTFLOAT		m_fFov;						// degrees
	LTVector	m_vShakeAmount;
	LTVector	m_vRecoil;
	LTVector	m_vLookAtPos;
	LTFLOAT		m_f18c;
	LTFLOAT		m_fLookAtTime;				// -1 when off
	LTFLOAT		m_fFireJitterPitch;
	LTFLOAT		m_fRecoilDecay;
	LTFLOAT		m_fFireJitterYaw;
	uint8		m_Pad1a0[0x1ac - 0x1a0];
};

#endif // __SHELLCAMERA_DH_H__
