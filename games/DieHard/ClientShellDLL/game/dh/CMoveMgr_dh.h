// Die Hard's client move manager, the client shell's member, whose code is in CMoveMgr_dh.cpp and CMoveMgrUpdate_dh.cpp.
// A member named after one of NOLF's CMoveMgr is used the way NOLF uses it.

#ifndef __DH_CMOVEMGR_H__
#define __DH_CMOVEMGR_H__

#include <stddef.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltphysics.h"
#include "iltmessage.h"
#include "SurfaceDefs.h"

extern ILTClient*	g_pLTClient;
extern ILTPhysics*	g_pDieHardPhysicsLT;
extern float		g_fDieHardFrameTime;

#define MIN_ONGROUND_Y		-10000000.0f

// Die Hard's surface numbers, by the role NOLF's ST_* values play in the same code: no footsteps on 3 or 6,
// no landing sound on 3, and UpdateOnGround's ladder and water
#define DH_ST_INVISIBLE		3
#define DH_ST_SKY			6
#define DH_ST_LADDER		0x400
#define DH_ST_LIQUID		0x500
#define DH_FORCEPOS_DIMS	0.5f

// The control flags, built by UpdateControlFlags from Die Hard's command numbers.
// The bits are the server's own, and the names follow the commands that set them.
#define DH_CFLG_FORWARD			0x1			// command 0
#define DH_CFLG_REVERSE			0x2			// command 1
#define DH_CFLG_RIGHT			0x4			// command 3 (Right: a turn on the client)
#define DH_CFLG_LEFT			0x8			// command 2 (Left)
#define DH_CFLG_STRAFE_LEFT		0x10		// command 4
#define DH_CFLG_STRAFE_RIGHT	0x20		// command 5
#define DH_CFLG_JUMP			0x400		// command 11, not while ducking
#define DH_CFLG_DUCK			0x800		// command 10
#define DH_CFLG_RUN				0x1000	// Command 12, or the sprint toggle
#define DH_CFLG_LLEAN			0x2000000	// command 43, only standing still
#define DH_CFLG_RLEAN			0x4000000	// command 44, only standing still
#define DH_CFLG_MOVING			(DH_CFLG_FORWARD | DH_CFLG_REVERSE | DH_CFLG_STRAFE_LEFT | DH_CFLG_STRAFE_RIGHT)

// The step mask CMoveMgr::Update hands each step: a step runs only while its bit is set,
// and a step can clear the bits of the ones after it
#define DH_STEP_CONTROLFLAGS	0x1	// UpdateControlFlags
#define DH_STEP_ROTATION		0x2	// UpdateRotation
#define DH_STEP_CONTAINERS		0x8	// UpdateContainers
#define DH_STEP_CONTAINERMOTION	0x10	// UpdateContainerMotion
#define DH_STEP_ONGROUND		0x20	// UpdateOnGround
#define DH_STEP_ACCELERATION	0x40	// UpdateAcceleration
#define DH_STEP_VELOCITY		0x80	// UpdateVelocity
#define DH_STEP_FRICTION		0x100	// UpdateNormalFriction
#define DH_STEP_MOVE			0x200	// MoveLocalSolidObject
#define DH_STEP_STAMINA			0x400	// The run acceleration's stamina bands
#define DH_STEP_JUMP			0x1000	// The jump, in UpdateVelocity

// NOLF's console variable tracker
#include "VarTrack.h"

// NOLF's CContainerInfo. The fields after m_bHidden are Die Hard's: an object and a vector
// that Save writes only for container code 15, the platform UpdateOnPlatform rides, and a ladder's normal.
class CContainerInfo
{
public:
	HOBJECT			m_hObject;
	float			m_fGravity;
	float			m_fViscosity;	// Summed by UpdateContainerMotion
	LTVector		m_Current;
	int				m_ContainerCode;
	LTBOOL			m_bHidden;
	HOBJECT			m_hPlatform;	// Code 15's object
	LTVector		m_vPlatformOffset;	// .y is added to its position
	LTVector		m_vLadderNormal;	// A ladder's, copied to the manager's m_vLadderNormal
};

#define DH_MAX_TRACKED_CONTAINERS	4

// The rope swing: the player object, a position, a velocity, an anchor and a length.
// Save writes it raw.
class CDHPendulum
{
public:
	CDHPendulum();
	void	SetObject(HOBJECT hObj);
	void	Start(LTVector* pAnchor, float fLength, float fForce);
	void	Update(uint32* pMask, uint32 dwControlFlags, LTVector* pRight, LTVector* pForward);
	void	SetPlayer(HOBJECT hPlayer);	// Sets m_hPlayer

	HOBJECT			m_hObject;	// SetObject's
	HOBJECT			m_hPlayer;	// The move manager's object
	LTVector		m_vPos;
	LTVector		m_vVel;
	LTVector		m_vAnchor;
	float			m_fLength;
	float			m_fForce;	// Update's acceleration is 50 times it
};

class CMoveMgr
{
public:
	CMoveMgr();
	~CMoveMgr();

	LTRESULT Init(ILTClient* pClientDE);	// LT_OK, because OnEngineInitialized fails on anything else
	void	OnLoadWorld();
	void	OnExitWorld();
	void	SendPlayerUpdate(int nUnused);
	LTBOOL	AreDimsCorrect();
	void	SetYaw(float fYaw);
	float	GetYaw();
	void	AllowMovement(LTBOOL b);
	void	OnEnterWorld();	// Empty
	LTRESULT OnTouchNotify(CollisionInfo* pInfo, float forceMag);
	LTRESULT OnShellTouchNotify(HOBJECT hMain, CollisionInfo* pInfo, float forceMag);
	LTBOOL	OnPhysicsUpdate(HMESSAGEREAD hRead);
	void	OnServerForcePos(HMESSAGEREAD hRead);
	void	ResetDims(LTVector* pOffset);
	void	WritePositionInfo(HMESSAGEWRITE hWrite);

	LTFLOAT	GetVelMagnitude();
	LTVector GetVelocity() const;
	LTBOOL	CanDoFootstep();
	void	Save(HMESSAGEWRITE hWrite);
	void	Load(HMESSAGEREAD hRead);
	LTBOOL	CanStandUp();
	LTBOOL	IsMovingQuietly();
	void	HandleFallLand(LTFLOAT fDistFell);
	void	SetDefaultAnimation();
	void	SetAnimation(char* pAnim, LTBOOL bForce);

	void	Update();
	LTVector* GetLastVelocity();
	void	UpdateExposure(uint32* pMask);
	void	ToggleSprint();
	void	UpdateControlFlags(uint32* pMask);
	void	UpdateRotation(uint32* pMask, LTVector* pRight, LTVector* pForward);
	void	UpdateNormalFriction(uint32* pMask);
	void	MoveLocalSolidObject(uint32* pMask);
	void	UpdateSpectatorMotion(uint32* pMask, LTVector* pRight, LTVector* pForward);
	void	UpdateContainers(uint32* pMask);
	void	UpdateLadderMotion(uint32* pMask, LTVector* pRight, LTVector* pForward);
	LTBOOL	IsHeadInLiquid();	// For the shell's update
	void	UpdateSwimMotion(uint32* pMask, LTVector* pRight, LTVector* pForward);
	void	UpdateOnPlatform(uint32* pMask);
	void	UpdateHeld(uint32* pMask);
	void	UpdateStopped(uint32* pMask);
	void	UpdateAcceleration(uint32* pMask, LTVector* pRight, LTVector* pForward);
	void	UpdateVelocity(uint32* pMask);
	void	UpdateContainerMotion(uint32* pMask);
	void	ApplyStamina(uint32* pMask, float* pAccel);
	void	UpdateOnGround(uint32* pMask);
	void	UpdateAnimation(uint32* pMask);

protected:
	void	InitWorldData();
	void	SetClientObjNonsolid();

public:
	HOBJECT			m_hObject;
	uint8			m_Pad4[0xc - 4];
	void*			m_pCharFX;
	LTBOOL			m_bDH10;	// 0 in the constructor, 1 after Init; Update needs it
	uint32			m_dwDH14;
	uint32			m_dwDH18;	// 1 in the constructor
	HOBJECT			m_hLadderObject;	// The ladder container's object
	LTVector		m_vLadderNormal;	// The ladder container's normal
	LTVector		m_vLastVel;	// Each step's velocity as it set it
	float			m_fYaw;	// Sent *1000 by SendPlayerUpdate
	float			m_fLastOnGroundY;
	uint32			m_eStandingOnSurface;	// Tested as a byte (3, 6); 0x400 on a ladder, 0x500 in water
	uint8			m_ClientMoveCode;
	uint8			m_Pad45[0x48 - 0x45];
	HOBJECT			m_hLiquidObject;	// The water container's object
	LTBOOL			m_bBodyInLiquid;
	LTBOOL			m_bDH50;	// Drives UpdateExposure's timer
	LTBOOL			m_bBodyOnLadder;
	LTBOOL			m_bOnPlatform;	// In a container of code 15
	LTBOOL			m_bOnGround;	// 1 in InitWorldData
	LTBOOL			m_bJumped;	// WritePositionInfo sends (m_bJumped == 0)
	uint32			m_dwDH64;
	LTBOOL			m_bFalling;	// Set by UpdateOnGround off the ground
	uint32			m_dwDH6c;	// HandleFallLand clears it instead of landing
	int				m_nDH70;	// UpdateExposure's state, 0-3
	float			m_fDH74;	// ...the time it entered it
	float			m_fDH78;	// ...and the damage it has dealt
	uint32			m_dwControlFlags;
	uint32			m_dwLastControlFlags;
	int				m_nContainers;
	int				m_eCurContainerCode;	// Update copies the shell's container code
	HLTSOUND		m_hDH8cSound;	// Killed on leaving the water
	CContainerInfo	m_Containers[DH_MAX_TRACKED_CONTAINERS];
	LTVector		m_vTotalCurrent;
	float			m_fTotalViscosity;
	uint8			m_Pad190[0x1c0 - 0x190];
	int				m_nDH1c0;	// -1 in the constructor
	uint32			m_dwDimsFlags;	// SetObjectDims' flags, SETDIMS_PUSHOBJECTS
	LTVector		m_vWantedDims;
	CDHPendulum	m_1d4;
	float			m_fLastLandTime;	// GetTime() at the last landing
	float			m_fLastAirTime;	// GetTime() while off the ground
	LTVector		m_vForceDims;	// Applied after a forced position...
	LTVector		m_vForcePos;	// ...with this position
	LTBOOL			m_bForcePos;
	int				m_nForcePosCount;	// ...while this counts down
	LTBOOL			m_bSprint;	// ToggleSprint's
};

#endif // __DH_CMOVEMGR_H__
