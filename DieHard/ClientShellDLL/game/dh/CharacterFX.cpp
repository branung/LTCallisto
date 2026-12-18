// Die Hard's CCharacterFX, written over NOLF's CharacterFX.cpp, with each Die Hard difference marked DIEHARD.
// Die Hard keeps NOLF's footstep, model key, dialogue and node control paths and drops everything else.
// ----------------------------------------------------------------------- //
//
// MODULE  : CharacterFX.cpp
//
// PURPOSE : Character special FX - Implementation
//
// CREATED : 8/24/98
//
// (c) 1998-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhfx.h"	// DIEHARD: this directory's special FX headers, with Die Hard's layout
#include "stdafx.h"
#include "CharacterFX.h"
#include "GameClientShell.h"
#include "SFXMsgIds.h"
#include "ClientUtilities.h"
#include "SoundMgr.h"
#include "iltphysics.h"
#include "SurfaceFunctions.h"
#include "BaseScaleFX.h"
#include "VarTrack.h"
#include "MsgIDs.h"
#include "PlayerShared.h"
#undef CMoveMgr
#include "GameSettings_dh.h"

extern CGameClientShell* g_pGameClientShell;

// ----------------------------------------------------------------------- //
// DIEHARD: views of the parts of Die Hard's client shell this unit reaches
// ----------------------------------------------------------------------- //

// The shell's move manager, whose first member is the player object
#include "CMoveMgr_dh.h"

// The shell's special FX manager is in BloodPoolFX.h

CMoveMgr*	DieHard_GetMoveMgr();
void*		DieHard_GetSFXMgr();
LTBOOL		DHPort_IsFirstPerson();
#define DH_MOVEMGR()		DieHard_GetMoveMgr()
#define DH_SFXMGR()			((CSFXMgr*)DieHard_GetSFXMgr())
#define DH_FIRSTPERSON()	DHPort_IsFirstPerson()

// DIEHARD: a footstep is made by the local player only while this is set

// DIEHARD: Die Hard's GetMovementSound takes the local client flag where NOLF takes the physics model
char* GetMovementSound(SurfaceType eSurface, LTBOOL bLeftFoot, LTBOOL bIsLocalClient);

SurfaceType GetSurfaceType(IntersectInfo & iInfo);
uint32 DieHard_GetDuckCommand();
int DieHard_IsCameraHeld();
void DieHard_SendNoise(LTVector* pVec, float f);

// DIEHARD: the footprint lifetime in Die Hard's SURFACE record
struct DHSURFACEVIEW
{
	uint8		m_Pad[0xa8];
	LTFLOAT		fFootPrintLifetime;
};
#define DH_SURFACE_FOOTPRINTLIFETIME(p)	(((SURFACE*)(p))->fFootPrintLifetime)

#define INTERSECT_Y_OFFSET		50.0f
#define FOOTSTEP_SOUND_RADIUS	750.0f	// DIEHARD: 750; NOLF 1000
#define KEY_FOOTSTEP_SOUND		"FOOTSTEP_KEY"

VarTrack g_vtBreathTime;
VarTrack g_vtZipCord1stWidth;
VarTrack g_vtZipCord3rdWidth;
VarTrack g_vtModelKey;
VarTrack g_vtFootPrintBlend;
VarTrack g_vtMinTrailSegment;
VarTrack g_vtTrailSegmentLifetime;
VarTrack g_vtDialogueCinematicSoundRadius;
VarTrack g_vtVehicleTrials;
VarTrack g_vtDingDelay;

// DIEHARD: the body fall sounds the DROP_SOUND_1 and DROP_SOUND_2 model keys pick from
// (the first two for key 1, the last seven for key 2)
static char* s_aBodyFallSounds[] =
{
	"Sound\\BodyFalls\\BodyFallCarpet1.wav",
	"BodyFalls\\BodyFallCarpet2.wav",
	"Sound\\BodyFalls\\BodyFallCarpet2.wav",
	"Sound\\BodyFalls\\BodyFallCement1.wav",
	"Sound\\BodyFalls\\BodyFallCement2.wav",
	"Sound\\BodyFalls\\BodyFallCement3.wav",
	"Sound\\BodyFalls\\BodyFallMetal1.wav",
	"Sound\\BodyFalls\\BodyFallWood1.wav",
	"Sound\\BodyFalls\\BodyFallWood2.wav",
};

// DIEHARD: which of the four ladder sounds plays next
static int s_nLadderSound;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::Init
//
//	PURPOSE:	Init the character fx
//
// ----------------------------------------------------------------------- //

LTBOOL CCharacterFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage)
{
    if (!CSpecialFX::Init(hServObj, hMessage)) return LTFALSE;
    if (!hMessage) return LTFALSE;

	CHARCREATESTRUCT ch;

	ch.hServerObj = hServObj;
    ch.Read(g_pLTClient, hMessage);

	m_pBloodPool = LTNULL;	// DIEHARD: no marker cycle time

	return Init(&ch);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::Init
//
//	PURPOSE:	Init the character fx
//
// ----------------------------------------------------------------------- //

LTBOOL CCharacterFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	m_cs = *((CHARCREATESTRUCT*)psfxCreateStruct);

	for ( int iAnimTracker = 0 ; iAnimTracker < m_cs.nTrackers ; iAnimTracker++ )
	{
		g_pModelLT->AddTracker(m_hServerObject, &m_aAnimTrackers[iAnimTracker]);
	}

	m_pBloodPool = LTNULL;

	// DIEHARD: no flashlight; the node controller's answer is the result
	return m_NodeController.Init(this) ? LTTRUE : LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::~CCharacterFX()
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CCharacterFX::~CCharacterFX()
{
	for ( int iAnimTracker = 0 ; iAnimTracker < m_cs.nTrackers ; iAnimTracker++ )
	{
		g_pModelLT->RemoveTracker(m_hServerObject, &m_aAnimTrackers[iAnimTracker]);
	}

	if (m_hDialogueSnd)
	{
		g_pLTClient->KillSound(m_hDialogueSnd);
		m_hDialogueSnd = LTNULL;
	}

	// DIEHARD: unhook the blood pool
	if (m_pBloodPool)
	{
		m_pBloodPool->m_pCharacterFX = LTNULL;
		m_pBloodPool = LTNULL;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::DieHard_ClearBloodPool
//
//	PURPOSE:	DIEHARD: forget the blood pool if it is the one going away
//
// ----------------------------------------------------------------------- //

void CCharacterFX::DieHard_ClearBloodPool(CBloodPoolFX* pFX)
{
	if (m_pBloodPool == pFX)
	{
		m_pBloodPool = LTNULL;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::CreateObject
//
//	PURPOSE:	Create the various fx
//
// ----------------------------------------------------------------------- //

LTBOOL CCharacterFX::CreateObject(ILTClient* pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE) || !m_hServerObject) return LTFALSE;

	if (!g_vtModelKey.IsInitted())
	{
        g_vtModelKey.Init(pClientDE, "ModelKey", LTNULL, 0.0f);
	}

	if (!g_vtFootPrintBlend.IsInitted())
	{
        g_vtFootPrintBlend.Init(pClientDE, "FootPrintBlendMode", LTNULL, 2.0f);
	}

	if (!g_vtDialogueCinematicSoundRadius.IsInitted())
	{
        g_vtDialogueCinematicSoundRadius.Init(pClientDE, "DialogueCinematicSndRadius", LTNULL, 10000.0f);
	}

	if (!g_vtVehicleTrials.IsInitted())
	{
        g_vtVehicleTrials.Init(pClientDE, "VehicleTrails", LTNULL, 0.0f);
	}

	if (!g_vtDingDelay.IsInitted())
	{
        g_vtDingDelay.Init(pClientDE, "DingDelay", LTNULL, 1.0f);
	}

    uint32 dwCFlags = m_pClientDE->GetObjectClientFlags(m_hServerObject);
	m_pClientDE->SetObjectClientFlags(m_hServerObject, dwCFlags | CF_NOTIFYMODELKEYS | CF_INSIDERADIUS);

	// Set up MoveMgr's point to us, if applicable...

    HLOCALOBJ hPlayerObj = g_pLTClient->GetClientObject();
	if (m_cs.bIsPlayer && m_hServerObject == hPlayerObj)
	{
		DH_MOVEMGR()->m_pCharFX = this;
	}

	// DIEHARD: every character is solid
	uint32 dwFlags = g_pLTClient->GetObjectFlags(m_hServerObject);
	g_pLTClient->SetObjectFlags(m_hServerObject, dwFlags | FLAG_SOLID);

	m_pBloodPool = LTNULL;

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::Update
//
//	PURPOSE:	Update the fx
//
// ----------------------------------------------------------------------- //

LTBOOL CCharacterFX::Update()
{
    if (!m_pClientDE || !m_hServerObject || m_bWantRemove) return LTFALSE;

	// DIEHARD: no active object test and no effects to update
	g_pLTClient->ProcessAttachments(m_hServerObject);

	m_NodeController.Update();

	UpdateSounds();

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::HandleDialogueMsg
//
//	PURPOSE:	Start a dialogue sound
//
// ----------------------------------------------------------------------- //

void CCharacterFX::HandleDialogueMsg(HMESSAGEREAD hMessage)
{
    HSTRING hSound = g_pLTClient->ReadFromMessageHString(hMessage);
    LTFLOAT fRadius = g_pLTClient->ReadFromMessageFloat(hMessage);

	char szSound[128];
	*szSound = 0;

	if (hSound)
	{
		strcpy(szSound, g_pLTClient->GetStringData(hSound));
	    g_pLTClient->FreeString(hSound);
	}

	if (m_hDialogueSnd)
	{
		g_pLTClient->KillSound(m_hDialogueSnd);
        m_hDialogueSnd = LTNULL;
	}

	if (*szSound && fRadius > 0.0f)
	{
		LTBOOL bSubtitle = LTFALSE;	// DIEHARD: a local, not a member
		m_hDialogueSnd = PlayLipSyncSound(szSound, fRadius, bSubtitle);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::UpdateSounds
//
//	PURPOSE:	Update our sounds
//
// ----------------------------------------------------------------------- //

void CCharacterFX::UpdateSounds()
{
	if (m_hDialogueSnd)
	{
		if (g_pLTClient->IsDone(m_hDialogueSnd))
		{
			g_pLTClient->KillSound(m_hDialogueSnd);
            m_hDialogueSnd = LTNULL;
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::OnModelKey
//
//	PURPOSE:	Handle model key
//
// ----------------------------------------------------------------------- //

void CCharacterFX::OnModelKey(HLOCALOBJ hObj, ArgList *pArgs)
{
	if (!hObj || !pArgs || !pArgs->argv || pArgs->argc == 0) return;

	char* pKey = (char*)pArgs->argv[0];
	if (!pKey) return;

	if (g_vtModelKey.GetFloat() > 0.0f)
	{
        g_pLTClient->CPrint("%s ModelKey: '%s'", (m_cs.bIsPlayer ? "Player" : "AI"), pKey);
	}

	if (stricmp(pKey, KEY_FOOTSTEP_SOUND) == 0)
	{
		if (pArgs->argc > 1)
		{
			// See if this is the left (2) or right (1) foot...

			if (stricmp(pArgs->argv[1], "1") == 0)
			{
                m_bLeftFoot = LTFALSE;
			}
			else
			{
                m_bLeftFoot = LTTRUE;
			}
		}
		else
		{
			// Alternate feet...
			m_bLeftFoot = !m_bLeftFoot;
		}

		DoFootStepKey(hObj);
	}
	else if (stricmp(pKey, "DROP_SOUND_1") == 0)
	{
		// DIEHARD: body fall sounds
		LTVector vPos;
		g_pLTClient->GetObjectPos(hObj, &vPos);
		g_pClientSoundMgr->PlaySoundFromPos(vPos, s_aBodyFallSounds[GetRandom(0, 1)],
			FOOTSTEP_SOUND_RADIUS, SOUNDPRIORITY_AI_HIGH, 0, 100, 1.0f);
	}
	else if (stricmp(pKey, "DROP_SOUND_2") == 0)
	{
		LTVector vPos;
		g_pLTClient->GetObjectPos(hObj, &vPos);
		g_pClientSoundMgr->PlaySoundFromPos(vPos, s_aBodyFallSounds[2 + GetRandom(0, 6)],
			FOOTSTEP_SOUND_RADIUS, SOUNDPRIORITY_AI_HIGH, 0, 100, 1.0f);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::DoFootStepKey
//
//	PURPOSE:	Handle model foot step key
//
// ----------------------------------------------------------------------- //

void CCharacterFX::DoFootStepKey(HLOCALOBJ hObj, LTBOOL bForceSound)
{
	if (!hObj) return;

	// DIEHARD: no vehicle physics models

	CMoveMgr* pMoveMgr = DH_MOVEMGR();
	if (!pMoveMgr) return;

    HLOCALOBJ hPlayerObj = g_pLTClient->GetClientObject();
    LTBOOL bIsLocalClient = (m_cs.bIsPlayer && hPlayerObj == hObj);

	m_eLastSurface = ST_UNKNOWN;

	if (bIsLocalClient)
	{
		if (!g_DHGameSettings.m_bPlayerClip || !pMoveMgr->CanDoFootstep())
		{
			return;
		}

		// Use our current standing on surface if we still don't know what
		// we're standing on...

		m_eLastSurface = (SurfaceType)pMoveMgr->m_eStandingOnSurface;
	}


    LTVector vPos;
    g_pLTClient->GetObjectPos(hObj, &vPos);

	ClientIntersectQuery iQuery;
	ClientIntersectInfo  iInfo;


	// Do an intersect segment to determine where to put the footprint
	// sprites...

	iQuery.m_Flags = IGNORE_NONSOLID | INTERSECT_OBJECTS | INTERSECT_HPOLY;
	iQuery.m_From  = vPos;

	// If the object has Left/RightFoot sockets, use them to determine
	// the location for the InteresectSegment...

    ILTModel* pModelLT   = g_pLTClient->GetModelLT();

    char* pSocketName = (char *)(m_bLeftFoot ? "LeftFoot" : "RightFoot");
	HMODELSOCKET hSocket;

	if (pModelLT->GetSocket(hObj, pSocketName, hSocket) == LT_OK)
	{
		LTransform transform;
        if (pModelLT->GetSocketTransform(hObj, hSocket, transform, LTTRUE) == LT_OK)
		{
            ILTTransform* pTransLT = g_pLTClient->GetTransformLT();
			pTransLT->GetPos(transform, iQuery.m_From);

			// Testing...
			iQuery.m_From.y += INTERSECT_Y_OFFSET;
		}
	}

	iQuery.m_To	= iQuery.m_From;
	iQuery.m_To.y -= (INTERSECT_Y_OFFSET * 2.0f);

	// Don't hit ourself...

    HOBJECT hFilterList[] = {g_pLTClient->GetClientObject(), DH_MOVEMGR()->m_hObject, LTNULL};

	if (bIsLocalClient)
	{
		iQuery.m_FilterFn  = ObjListFilterFn;
		iQuery.m_pUserData = hFilterList;
	}

	if (m_pClientDE->IntersectSegment(&iQuery, &iInfo))
	{
		uint32 dwType;
		if (IsMainWorld(iInfo.m_hObject) ||
			(g_pLTClient->Common()->GetObjectType(iInfo.m_hObject, &dwType), dwType == OT_WORLDMODEL))
		{
			if (m_eLastSurface == ST_UNKNOWN)
			{
				m_eLastSurface = GetSurfaceType(iInfo);
			}
		}
	}


	// Play a footstep sound if this isn't the local client (or we're in
	// 3rd person).  The local client's footsteps are tied to the head bob
	// in 1st person...

    LTBOOL bPlaySound = (bForceSound || (bIsLocalClient ? !DH_FIRSTPERSON() : LTTRUE));
	if (bPlaySound)
	{
		PlayMovementSound(vPos, m_eLastSurface, m_bLeftFoot, PPM_NORMAL);
	}


	// DIEHARD: bloody footprints, for the local client only

	if (bIsLocalClient)
	{
		CreateFootprint(m_eLastSurface, iInfo);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::PlayMovementSound
//
//	PURPOSE:	Play movement sound
//
// ----------------------------------------------------------------------- //

void CCharacterFX::PlayMovementSound(LTVector vPos, SurfaceType eSurface,
                                     LTBOOL bLeftFoot, PlayerPhysicsModel eModel)
{
    char* pSound = LTNULL;

	CMoveMgr* pMoveMgr = DH_MOVEMGR();
	if (!pMoveMgr) return;

	// DIEHARD: no game state test

    HLOCALOBJ hPlayerObj = g_pLTClient->GetClientObject();
    LTBOOL bIsLocalClient = (m_cs.bIsPlayer && hPlayerObj == m_hServerObject);

	// DIEHARD: a player on a ladder surface steps through four ladder sounds,
	// and then plays the surface sound as well

	if ((eSurface & 0xff00) == 0x400 && m_cs.bIsPlayer)
	{
		char* szLadderSounds[4] =
		{
			"Sound\\Surface\\Footsteps\\Ladder\\Ladder_L1.wav",
			"Sound\\Surface\\Footsteps\\Ladder\\Ladder_R1.wav",
			"Sound\\Surface\\Footsteps\\Ladder\\Ladder_L2.wav",
			"Sound\\Surface\\Footsteps\\Ladder\\Ladder_R2.wav",
		};

        uint32 dwFlags = bIsLocalClient ? PLAYSOUND_CLIENTLOCAL : 0;
		LTFLOAT fStealth = (eModel == PPM_NORMAL ? m_cs.fStealthPercent : 1.0f);
		int nVolume = (int) (100.0f * fStealth);

		g_pClientSoundMgr->PlaySoundFromPos(vPos, szLadderSounds[s_nLadderSound],
			FOOTSTEP_SOUND_RADIUS, SOUNDPRIORITY_PLAYER_HIGH, dwFlags, nVolume, 1.0f);

		s_nLadderSound++;
		if (s_nLadderSound > 3)
		{
			s_nLadderSound = 0;
		}
	}

	pSound = GetMovementSound(eSurface, bLeftFoot, bIsLocalClient);

	if (pSound && *pSound)
	{
        uint32 dwFlags = bIsLocalClient ? PLAYSOUND_CLIENTLOCAL : 0;
		SoundPriority ePriority = m_cs.bIsPlayer ? SOUNDPRIORITY_PLAYER_HIGH : SOUNDPRIORITY_AI_HIGH;

		LTFLOAT fStealth = (eModel == PPM_NORMAL ? m_cs.fStealthPercent : 1.0f);
		int nVolume = (int) (100.0f * fStealth);

		// Adjust the volume if we are walking or ducking...

		if (bIsLocalClient && pMoveMgr->IsMovingQuietly())
		{
			nVolume /= 2;
		}

		g_pClientSoundMgr->PlaySoundFromPos(vPos, pSound, FOOTSTEP_SOUND_RADIUS, ePriority, dwFlags, nVolume, 1.0f);

		// DIEHARD: tell the server about the noise
		if (!DieHard_GetDuckCommand())
		{
			DieHard_SendNoise(&vPos, FOOTSTEP_SOUND_RADIUS);
		}
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::CreateFootprint
//
//	PURPOSE:	Create a footprint sprite at the specified location
//
// ----------------------------------------------------------------------- //

void CCharacterFX::CreateFootprint(SurfaceType eType, IntersectInfo & iInfo)
{
	SURFACE* pSurf = g_pSurfaceMgr->GetSurface(eType);
	if (!pSurf) return;

    LTVector vDir = iInfo.m_Plane.m_Normal;

    LTRotation rRot;
    g_pLTClient->GetObjectRotation(m_hServerObject, &rRot);

    LTVector vU, vR, vF;
    g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

	// Create a sprite...

	BSCREATESTRUCT scale;
	scale.dwFlags = FLAG_VISIBLE | FLAG_ROTATEABLESPRITE | FLAG_NOLIGHT;
    g_pLTClient->AlignRotation(&(scale.rRot), &vDir, &vF);

	// DIEHARD: bloody footprints, not the surface's
	scale.pFilename			= (char*)(m_bLeftFoot ? "SFX\\Blood\\Sprites\\bloodyfootprint01.spr" : "SFX\\Blood\\Sprites\\bloodyfootprint02.spr");

	scale.vPos				= iInfo.m_Point + vDir;
	scale.vInitialScale.Init(0.05f, 0.05f, 0.05f);
	scale.vFinalScale.Init(0.05f, 0.05f, 0.05f);
	*(uint32*)&scale.fLifeTime	= *(uint32*)&DH_SURFACE_FOOTPRINTLIFETIME(pSurf);	// Copied as a dword
	scale.fInitialAlpha		= 1.0f;
	scale.fFinalAlpha		= 0.0f;
	scale.vInitialColor.Init(0.5f, 0.5f, 0.5f);
	scale.vFinalColor.Init(0.0f, 0.0f, 0.0f);
    scale.bUseUserColors    = LTFALSE;
	scale.nType				= OT_SPRITE;
	scale.bAdditive			= LTFALSE;
	scale.bMultiply			= LTFALSE;
	scale.bChromakey		= LTTRUE;

    CSpecialFX* pFX = LTNULL;
	pFX = DH_SFXMGR()->CreateSFX(SFX_SCALE_ID, &scale, 0, 0);

	if (pFX)
	{
		pFX->Update();
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::OnServerMessage
//
//	PURPOSE:	Handle any messages from our server object...
//
// ----------------------------------------------------------------------- //

LTBOOL CCharacterFX::OnServerMessage(HMESSAGEREAD hMessage)
{
    if (!CSpecialFX::OnServerMessage(hMessage)) return LTFALSE;

    uint8 nMsgId = g_pLTClient->ReadFromMessageByte(hMessage);

	switch(nMsgId)
	{
		case CFX_NODECONTROL_LIP_SYNC:
		case CFX_NODECONTROL_HEAD_FOLLOW_OBJ:
		case CFX_NODECONTROL_HEAD_FOLLOW_POS:
		case CFX_NODECONTROL_SCRIPT:
		{
			m_NodeController.HandleNodeControlMessage(nMsgId, hMessage);
		}
		break;

		case CFX_DIALOGUE_MSG:
		{
			HandleDialogueMsg(hMessage);
		}
		break;

		case CFX_RESET_TRACKER:
		{
            uint8 iTracker = g_pLTClient->ReadFromMessageByte(hMessage);
			if ( iTracker == 0 )
			{
                g_pLTClient->ResetModelAnimation(m_hServerObject);
			}
			else
			{
				g_pModelLT->ResetAnim(&m_aAnimTrackers[iTracker-1]);
			}
		}
		break;

		case CFX_ALLFX_MSG:
		{
			// Re-init our data...

            m_cs.Read(g_pLTClient, hMessage);
		}
		break;

		// DIEHARD: message 0x16 (NOLF's crosshair message) makes a blood pool
		case 0x16:
		{
			uint32 nType = g_pLTClient->ReadFromMessageByte(hMessage);
			HOBJECT hObj = g_pLTClient->ReadFromMessageObject(hMessage);
			HSTRING hSprite = g_pLTClient->ReadFromMessageHString(hMessage);

			BLOODPOOLCREATESTRUCT bp;
			bp.nType = nType;
			bp.hObj = hObj;
			strcpy(bp.szSprite, g_pLTClient->GetStringData(hSprite));

			if (!m_pBloodPool)
			{
				m_pBloodPool = (CBloodPoolFX*)DH_SFXMGR()->CreateSFX(SFX_DH_BLOODPOOL_ID, &bp, 0, 0);
				if (m_pBloodPool)
				{
					m_pBloodPool->m_pCharacterFX = this;
				}
			}
		}
		break;

		default : break;
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::PlayLipSyncSound
//
//	PURPOSE:	Play a lip synced sound.
//
// ----------------------------------------------------------------------- //

HLTSOUND CCharacterFX::PlayLipSyncSound(char* szSound, LTFLOAT fRadius, LTBOOL & bSubtitle)
{
	bSubtitle = LTFALSE;

    if (!szSound || !szSound[0] || fRadius <= 0.0f) return LTNULL;

    uint32 dwFlags = PLAYSOUND_GETHANDLE;

	SoundPriority ePriority = SOUNDPRIORITY_AI_HIGH;
	if (m_cs.bIsPlayer)
	{
		ePriority = SOUNDPRIORITY_PLAYER_HIGH;

        LTBOOL bIsLocalClient = (g_pLTClient->GetClientObject() == m_hServerObject);
		dwFlags |= bIsLocalClient ? PLAYSOUND_CLIENTLOCAL : 0;
	}
	else if (DieHard_IsCameraHeld())
	{
		// DIEHARD
		ePriority = SOUNDPRIORITY_PLAYER_HIGH;
		dwFlags = PLAYSOUND_GETHANDLE | PLAYSOUND_CLIENTLOCAL;
	}

	LTVector vPos;
	g_pLTClient->GetObjectPos(m_hServerObject, &vPos);

	// DIEHARD: no subtitles

	HLTSOUND hSound = g_pClientSoundMgr->PlaySoundFromObject(m_hServerObject,
		szSound, fRadius, ePriority, dwFlags, 100, 1.0f);

	if (bSubtitle && hSound)
	{
		LTFLOAT fDuration = -1.0f;
		g_pLTClient->GetSoundDuration(hSound, &fDuration);
	}

	return hSound;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CCharacterFX::DieHard_RemoveWithBloodPool
//
//	PURPOSE:	DIEHARD: removes the character and its blood pool
//
// ----------------------------------------------------------------------- //

void CCharacterFX::DieHard_RemoveWithBloodPool()
{
	m_pBloodPool->WantRemove(LTTRUE);
	CSpecialFX::WantRemove(LTTRUE);
}
