// Die Hard's head bob manager, NOLF's HeadBobMgr.cpp edited for Die Hard. It drives the DirectMusic
// footstep player and keeps no head cant, no vehicle pace and no zoom test.

#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "VarTrack.h"
#include "SurfaceDefs.h"
#include "SharedMovement.h"


extern ILTClient* g_pLTClient;

float WaveFn_SlowOff(float val);
float WaveFn_SlowOn(float val);

// ----------------------------------------------------------------------- //
// What the unit calls outside itself
// ----------------------------------------------------------------------- //

// The footstep music player, the shell's DirectMusic object
#include "Footsteps_dh.h"

extern HWND g_hMainWnd;

// Die Hard's bute manager and poly line headers go first: they take NOLF's include guards, so the
// NOLF copies CharacterFX.h reaches through ModelButeMgr.h and LaserBeam.h compile empty
#include "DHPortOwners_dh.h"
#include "GameButeMgr.h"
#include "PolyLineFX.h"
#include "CharacterFX.h"

#include "CMoveMgr_dh.h"

#include "CMoveMgr_dh.h"
CMoveMgr* DieHard_GetMoveMgr();			// the move manager

#include "GameClientShell_dh.h"

#include "GameClientShell_dh.h"
CWeaponModel* DieHard_GetWeaponModel();		// the weapon model

uint32	DieHard_GetDuckCommand();
void	DieHard_SendNoise(LTVector* pVec, float f);

#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

#define DH_CFLG_RUN			0x1000	// the run flag in the move manager's flags
#undef DH_CFLG_MOVING	// CMoveMgr_dh.h's, the same 0x33 spelled by its bits
#define DH_CFLG_MOVING		0x33

#define FOOTSTEP_SOUND_RADIUS	750.0f

#include "HeadBobMgr_dh.h"

CHeadBobMgr* g_pHeadBobMgr = LTNULL;

VarTrack		g_vtNormalHeadCantRate;
VarTrack		g_vtVehicleHeadCantRate;
VarTrack		g_vtMaxNormalHeadCant;
VarTrack		g_vtMaxVehicleHeadCant;
// Never Init'ed, as in NOLF.
VarTrack		g_vtVehiclePaceAdjust;
VarTrack		g_vtBobDecayTime;
VarTrack		g_vtBobV;
VarTrack		g_vtSwayH;
VarTrack		g_vtSwayV;
VarTrack		g_vtMaxBobAmp;
VarTrack		g_vtRollAdjust;
VarTrack		g_vtHeadBobAdjust;
VarTrack		g_vtWeaponSway;
// "xxxxx", read by nothing in this unit.
VarTrack		g_vtDieHardXxxxx;

static LTFLOAT   s_fBobDecayStartTime = -1.0f;
static LTFLOAT   s_fBobStartTime      = -1.0f;
static LTBOOL    s_bCanDoLeftFootstep = LTTRUE;
static LTBOOL    s_bCanDoRightFootstep = LTFALSE;
static LTBOOL    s_bLeftFoot = LTFALSE;

// --------------------------------------------------------------------------- //
//
//	ROUTINE:	CHeadBobMgr::CHeadBobMgr
//
//	PURPOSE:	Constructor
//
// --------------------------------------------------------------------------- //

CHeadBobMgr::CHeadBobMgr()
{
	g_pHeadBobMgr	= this;
	m_fBobHeight	= 0.0f;
	m_fBobAmp		= 0.0f;
	m_fBobPhase		= 0.0f;
	m_fSwayPhase	= 0.0f;
}

// --------------------------------------------------------------------------- //
//
//	ROUTINE:	CHeadBobMgr::Init
//
//	PURPOSE:	Init
//
// DIEHARD: the client comes in and is kept; one cant rate, no pace adjusts,
// a thirteenth variable "xxxxx"; then the footstep player. It answers FALSE.
// --------------------------------------------------------------------------- //

LTBOOL CHeadBobMgr::Init(ILTClient* pClient)
{
	m_pClient = pClient;

    g_vtNormalHeadCantRate.Init(m_pClient, "HeadCantRate", NULL, 0.2f);
    g_vtVehicleHeadCantRate.Init(m_pClient, "VehicleHeadCantRate", NULL, 0.3f);
    g_vtMaxNormalHeadCant.Init(m_pClient, "MaxHeadCant", NULL, 2.0f);
    g_vtMaxVehicleHeadCant.Init(m_pClient, "VehicleMaxHeadCant", NULL, 10.0f);
    g_vtBobDecayTime.Init(m_pClient, "BobDecayTime", NULL, 0.1f);
    g_vtBobV.Init(m_pClient, "BobV", NULL, 0.45f);
    g_vtSwayH.Init(m_pClient, "SwayH", NULL, 0.005f);
    g_vtSwayV.Init(m_pClient, "SwayV", NULL, 0.002f);
    g_vtMaxBobAmp.Init(m_pClient, "MaxBobAmp", NULL, 10.0f);
    g_vtRollAdjust.Init(m_pClient, "BobRollAdjust", NULL, 0.005f);
    g_vtHeadBobAdjust.Init(m_pClient, "HeadBob", NULL, 1.0f);
    g_vtWeaponSway.Init(m_pClient, "WeaponSway", NULL, 1.0f);
    g_vtDieHardXxxxx.Init(m_pClient, "xxxxx", NULL, 1.0f);

	m_fRoll			= 0.0f;
	m_pFootsteps	= new CDHFootsteps(g_hMainWnd);
	m_nSurface		= 0;
	m_bLanded		= LTTRUE;

    return LTFALSE;
}

// --------------------------------------------------------------------------- //
//
//	ROUTINE:	CHeadBobMgr::Update
//
//	PURPOSE:	Update all variables
//
// DIEHARD: no first person test and no head cant. A jump and a landing set the footstep player's
// state, a landing first leaves two footprints when the shell asks, and either sends the player's position.
// --------------------------------------------------------------------------- //

void CHeadBobMgr::Update()
{
	CMoveMgr* pMoveMgr = (CMoveMgr*)DieHard_GetMoveMgr();
	if (!pMoveMgr) return;

	// We check CanDoFootstep instead of on ground since CanDoFootstep
	// handles stairs much better...

	if (pMoveMgr->CanDoFootstep())
	{
		UpdateHeadBob();
	}

	if (pMoveMgr->m_bJumped && m_bLanded == LTTRUE)
	{
		m_pFootsteps->SetState(3);
		m_bLanded = LTFALSE;
	}
	else if (!pMoveMgr->m_bJumped && m_bLanded == LTFALSE)
	{
		if (g_pGameClientShell->m_n164)
		{
			((CCharacterFX*)pMoveMgr->m_pCharFX)->DoFootStep();
			((CCharacterFX*)pMoveMgr->m_pCharFX)->DoFootStep();
		}

		m_pFootsteps->SetState(4);
		m_bLanded = LTTRUE;
	}
	else
	{
		return;
	}

    LTVector vPos;
    g_pLTClient->GetObjectPos(pMoveMgr->m_hObject, &vPos);
	DieHard_SendNoise(&vPos, FOOTSTEP_SOUND_RADIUS);
}

// --------------------------------------------------------------------------- //
//
//	ROUTINE:	CHeadBobMgr::UpdateHeadBob
//
//	PURPOSE:	Adjusts the head bobbing & swaying
//
// --------------------------------------------------------------------------- //

void CHeadBobMgr::UpdateHeadBob()
{
	CMoveMgr* pMoveMgr = (CMoveMgr*)DieHard_GetMoveMgr();
	if (!pMoveMgr) return;

	if (pMoveMgr->m_eCurContainerCode == 1) return;

    uint32 dwPlayerFlags = pMoveMgr->m_dwControlFlags;

    LTFLOAT fFrameTime = m_pClient->GetFrameTime();
    LTFLOAT fTime      = m_pClient->GetTime();
    LTFLOAT fRunning   = (dwPlayerFlags & DH_CFLG_RUN) ? 1.0f : 0.0f;
    LTFLOAT fMoveDist  = pMoveMgr->GetVelMagnitude() * fFrameTime;

    LTBOOL bFootstep = LTFALSE;
    LTFLOAT fPace;

	if (fRunning != 0.0f)
	{
		fPace = GetPaceScale() * MATH_CIRCLE;
	}
	else
	{
		fPace = MATH_CIRCLE;
	}

	// Make sure bob phase and sway phase start at the right values...

	if (m_fBobAmp == 0.0f)
	{
		m_fBobPhase  = 0.0f;
		m_fSwayPhase = 0.0f;
	}
	else  // Normal processing...
	{
		// Bob phase should be between MATH_PI and MATH_CIRCLE so that the
		// sin(m_fBobPhase) is always between -1 and 0...

		m_fBobPhase += (fFrameTime * fPace);

		if (m_fBobPhase > MATH_CIRCLE)
		{
			m_fBobPhase -= MATH_PI;
		}
		else if (m_fBobPhase < MATH_PI)
		{
			m_fBobPhase += MATH_PI;
		}

		m_fSwayPhase += (fFrameTime * fPace);

		if (m_fSwayPhase > MATH_CIRCLE)
		{
			m_fSwayPhase -= MATH_CIRCLE;
		}
	}


	// See if it is time to play a footstep sound...

	if ((m_fSwayPhase > MATH_CIRCLE * 0.25f) &&
		(m_fSwayPhase <= MATH_CIRCLE * 0.75f))
	{
		if (s_bCanDoLeftFootstep)
		{
            s_bCanDoLeftFootstep = LTFALSE;
            s_bCanDoRightFootstep = LTTRUE;
            bFootstep = LTTRUE;
		}
	}
	else if (m_fSwayPhase > MATH_CIRCLE * 0.75f)
	{
		if (s_bCanDoRightFootstep)
		{
            s_bCanDoRightFootstep = LTFALSE;
            s_bCanDoLeftFootstep = LTTRUE;
            bFootstep = LTTRUE;
		}
	}


    LTBOOL bMoving = LTFALSE;
    LTFLOAT t;

	if (fMoveDist > 0.1f)
	{
		bMoving = !!(dwPlayerFlags & DH_CFLG_MOVING);
	}


	// If we're not moving, decay the head bob...

	if (!bMoving)
	{
		s_fBobStartTime = -1.0f;

		if (s_fBobDecayStartTime < 0.0f)
		{
			// Calculate what the current bobamp percent is...

			t = (1.0f - m_fBobAmp / g_vtMaxBobAmp.GetFloat());

			s_fBobDecayStartTime = fTime - (g_vtBobDecayTime.GetFloat() * t);
		}

        LTFLOAT fDur = (fTime - s_fBobDecayStartTime);
		if (fDur <= g_vtBobDecayTime.GetFloat())
		{
			t = fDur / g_vtBobDecayTime.GetFloat();	// 0 to 1
			t = WaveFn_SlowOff(t);
			t = 1.0f - t;				// 1 to 0

			m_fBobAmp = t * g_vtMaxBobAmp.GetFloat();

			if (m_fBobAmp < 0.0f)
			{
				m_fBobAmp = 0.0f;
			}
		}
		else
		{
			m_fBobAmp = 0.0f;
		}
	}
	else  // We're moving...
	{
		s_fBobDecayStartTime = -1.0f;

		// If we just started bobing, ramp up the bob...

		if (s_fBobStartTime < 0.0f)
		{
			// Calculate what the current bobamp percent is...

			t = m_fBobAmp / g_vtMaxBobAmp.GetFloat();

			s_fBobStartTime = fTime - (g_vtBobDecayTime.GetFloat() * t);
		}

        LTFLOAT fDur = (fTime - s_fBobStartTime);
		if (fDur <= g_vtBobDecayTime.GetFloat())
		{
			t = fDur / g_vtBobDecayTime.GetFloat();	// 0 to 1
			t = WaveFn_SlowOn(t);

			m_fBobAmp = t * g_vtMaxBobAmp.GetFloat();

			if (m_fBobAmp > g_vtMaxBobAmp.GetFloat())
			{
				m_fBobAmp = g_vtMaxBobAmp.GetFloat();
			}
		}
		else
		{
			m_fBobAmp = g_vtMaxBobAmp.GetFloat();
		}
	}


	// Update the bob...

	// sin's result is not rounded before the multiply, because fsin's result is exact
	m_fBobHeight = (float)(sin((double)m_fBobPhase) * (double)g_vtBobV.GetFloat()) * m_fBobAmp;


	// Update the weapon model bobbing...

	CWeaponModel* pWeaponModel = (CWeaponModel*)DieHard_GetWeaponModel();
	if (pWeaponModel)
	{
        LTFLOAT fSwayHeight = (float)(sin((double)(m_fSwayPhase * 2)) * (double)g_vtSwayV.GetFloat()) * m_fBobAmp;
        LTFLOAT fSwayWidth  = (float)(sin((double)(m_fSwayPhase - (MATH_PI/3))) * (double)g_vtSwayH.GetFloat()) * m_fBobAmp;

		fSwayHeight *= g_vtWeaponSway.GetFloat();
		fSwayWidth *= g_vtWeaponSway.GetFloat();

		pWeaponModel->UpdateBob(fSwayWidth, fSwayHeight);
	}


	// Update the head cant...

    LTFLOAT fRollAdjust = (float)(sin((double)m_fSwayPhase) * (double)g_vtRollAdjust.GetFloat());

	// Turn head bob up/down...

	fRollAdjust *= g_vtHeadBobAdjust.GetFloat();

	if (m_fBobAmp == 0.0f)
	{
		fRollAdjust = 0.0f;
	}

	m_fRoll = fRollAdjust;


	// Play foot step sounds at the appropriate time...

	if (bMoving && bFootstep)
	{
		s_bLeftFoot = !s_bLeftFoot;

		CCharacterFX* pCharFX = (CCharacterFX*)pMoveMgr->m_pCharFX;
		if (pCharFX)
		{
			SurfaceType eSurf = (SurfaceType)pMoveMgr->m_eStandingOnSurface;
			eSurf = (eSurf == ST_UNKNOWN ? pCharFX->GetLastSurface() : eSurf);

			if (g_pGameClientShell->m_n164)
			{
				pCharFX->DoFootStep();
			}

			if (eSurf == 7 || eSurf == 8 || eSurf == 9 || eSurf == 10 ||
				eSurf == 12 || eSurf == 13 || eSurf == 14 || eSurf == 15 ||
				eSurf == 16 || eSurf == 18)
			{
				if (eSurf != m_nSurface)
				{
					m_pFootsteps->SetSurface(eSurf);
					m_nSurface = eSurf;
				}

				if (fRunning != 0.0f)
				{
					m_pFootsteps->SetTempo(300.0f);
				}
				else
				{
					m_pFootsteps->SetTempo(150.0f);
				}

				if (g_pGameClientShell->m_568.m_bHoldCamera) return;

				m_pFootsteps->SetState(2);

	            LTVector vPos;
	            g_pLTClient->GetObjectPos(pMoveMgr->m_hObject, &vPos);

				if (!DieHard_GetDuckCommand())
				{
					DieHard_SendNoise(&vPos, FOOTSTEP_SOUND_RADIUS);
				}
			}
			else
			{
				if (m_nSurface != 18)
				{
					m_pFootsteps->SetSurface(18);
					m_nSurface = 18;
				}

	            LTVector vPos;
	            g_pLTClient->GetObjectPos(pMoveMgr->m_hObject, &vPos);

				if (g_pGameClientShell->m_568.m_bHoldCamera) return;

				pCharFX->PlayMovementSound(vPos, eSurf, s_bLeftFoot);
			}
		}
	}
}

// --------------------------------------------------------------------------- //
//
//	ROUTINE:	CHeadBobMgr::GetPaceScale
//
//	PURPOSE:	DIEHARD: the running pace by the stamina, 2.0 at 100 down to
//				1.1 at 10, else 1.0
//
// --------------------------------------------------------------------------- //

LTFLOAT CHeadBobMgr::GetPaceScale()
{
	uint32 nStamina = g_pGameClientShell->m_PlayerStats.m_nStamina;

	if (nStamina == 100) return 2.0f;
	if (nStamina == 90) return 1.9f;
	if (nStamina == 80) return 1.8f;
	if (nStamina == 70) return 1.7f;
	if (nStamina == 60) return 1.6f;
	if (nStamina == 50) return 1.5f;
	if (nStamina == 40) return 1.4f;
	if (nStamina == 30) return 1.3f;
	if (nStamina == 20) return 1.2f;
	if (nStamina == 10) return 1.1f;

	return 1.0f;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CHeadBobMgr::AdjustCameraPos()
//
//	PURPOSE:	Adjust the camera's bob position...
//
// DIEHARD: a second vector takes the roll in its z
// ----------------------------------------------------------------------- //

void CHeadBobMgr::AdjustCameraPos(LTVector &vPos, LTVector &vRot)
{
	vPos.y += m_fBobHeight * g_vtHeadBobAdjust.GetFloat();
	vRot.z += m_fRoll;
}

