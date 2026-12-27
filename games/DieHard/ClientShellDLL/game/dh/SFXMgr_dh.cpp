// Die Hard's special effect manager, written over NOLF's SFXMgr.cpp with Die Hard's changes marked DIEHARD.
// It keeps NOLF's lists and update loop but has no effect banks: every effect is a plain new, deleted through its virtual destructor.

// The real effect classes, Die Hard's managers first
#include "dhfx.h"
#include "DebrisFX_dh.h"
#include "BombFX.h"
// The fire hose is defined only in its own unit, because its base is Die Hard's CBasePolyDrawFX
class CSpecialFX;
CSpecialFX* DHPort_NewFireHoseFX();		// FireHoseFX_dh.cpp
#include <windows.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltlightanim.h"
#include "ltanimtracker.h"	// LTAnimTracker, for CCharacterFX's anim trackers
#include "SpecialFX.h"			// DIEHARD: this directory's copy (no GetSFXID; slot 9 AdjustNextUpdateTime)
#include "SharedBaseFXStructs.h"

class CFXButeMgr;
class CGameClientShell;
class CollisionInfo;
struct ArgList;

extern ILTClient*			g_pLTClient;
extern CFXButeMgr*			g_pFXButeMgr;
extern CGameClientShell*	g_pGameClientShell;

// DIEHARD: a switch in WeaponModel_dh.cpp. No effect is made or handled while it is clear.
extern LTBOOL g_bDieHardWeaponFX;

// ----------------------------------------------------------------------- //
// Die Hard's special effect ids, where SFXMsgIds.h has NOLF's
// ----------------------------------------------------------------------- //

#define SFX_DH_GLASS_ID			0x2c	// NOLF's SFX_OBJSPRITE_ID
#define SFX_DH_PROPPIECE_ID		0x2d	// NOLF's SFX_VIDEO_ID
#define SFX_DH_BOMB_ID			0x30
#define SFX_DH_FIREHOSE_ID		0x31
#define SFX_DH_BLOODPOOL_ID		0x32
#define SFX_DH_SPOTLIGHT_ID		0x33
#define SFX_DH_TOTAL_NUMBER		SFX_DH_SPOTLIGHT_ID

#define DYN_ARRAY_SIZE		(SFX_DH_TOTAL_NUMBER + 1)
#define	CAMERA_LIST_SIZE	20

// ----------------------------------------------------------------------- //
// What the unit calls outside itself
// ----------------------------------------------------------------------- //

// NOLF's SpecialFXList.h as Die Hard has it, shared with the units that call the class
#include "SpecialFXList.h"

struct CScaleFX;
struct CPShowerFX;
struct CPolyDebrisFX;
struct DLIGHTFX;
class CBaseScaleFX;
class CDynamicLightFX;

// NOLF's CFXButeMgr
#include "FXButeMgr_dh.h"

#include "GameClientShell_dh.h"

// The shell's move manager. Its first member is the player object.
#include "CMoveMgr_dh.h"

CMoveMgr*	DieHard_GetMoveMgr();
HOBJECT			DieHard_GetCamera();

#include "GlassFX_dh.h"	// CDHGlassFX and its create struct

#include "PropPieceFX_dh.h"	// CDHPropPieceFX and its create struct
#include "SpotLightFX_dh.h"	// CDHSpotLightFX

LTBOOL DHPort_NoSFX(uint8 nId);	// dh_clientglue.cpp: declines no effect

#include "SFXMgr_dh.h"

// DIEHARD: one entry per Die Hard id, with no mark special case
static unsigned int s_nDynArrayMaxNums[DYN_ARRAY_SIZE] =
{
	10,		// General fx (Unused?)
	50,		// Polygrid
	50,		// Particle trails
	10,		// Particle systems
	5,		// Particle shower
	50,		// Tracers
	50,		// Weapons
	10,		// Dynamic lights
	50,		// Particle trail segments
	50,		// Smoke
	50,		// Bullet trail
	50,		// Volume brush
	50,		// Shell casings
	1,		// Camera - Unused, it has its own list
	5,		// Particle explosions
	100,	// Sprites/Models (base scale)
	3,		// Debris
	50,		// Death
	20,		// Gibs
	5,		// Projectile
	100,	// Marks - bullet holes
	100,	// Light
	5,		// Random sparks
	50,		// Pickup item
	30,		// Character
	20,		// Player sounds
	1000,	// Node Lines
	100,	// Weather
	50,		// Lightning
	10,		// Sprinkles
	100,	// Fire
	50,		// Lens Flares
	20,		// Muzzle flash
	100,	// Search lights
	100,	// Polygon debris
	100,	// Steam
	100,	// Explosion
	200,	// PolyLine
	200,	// Body
	100,	// Laser trigger
	100,	// Mines
	50,		// Beams
	20,		// Player vehicles
	1,		// Sound fx
	5,		// Glass
	30,		// Prop pieces
	10,		// (46)
	5,		// (47)
	20,		// Bombs
	1,		// Fire hose
	20,		// Blood pools
	1,		// Spot lights
};

// The special effect ids' names, one per id in id order, which CInterfaceMgr::Draw prints in its VarTrack list
char* g_aszDieHardSFXNames[] =
{
	"SFX_INVALID_ID",
	"SFX_POLYGRID_ID",
	"SFX_PARTICLETRAIL_ID",
	"SFX_PARTICLESYSTEM_ID",
	"SFX_PARTICLESHOWER_ID",
	"SFX_TRACER_ID",
	"SFX_WEAPON_ID",
	"SFX_DYNAMICLIGHT_ID",
	"SFX_PARTICLETRAILSEG_ID",
	"SFX_SMOKE_ID",
	"SFX_BULLETTRAIL_ID",
	"SFX_VOLUMEBRUSH_ID",
	"SFX_SHELLCASING_ID",
	"SFX_CAMERA_ID",
	"SFX_PARTICLEEXPLOSION_ID",
	"SFX_SCALE_ID",
	"SFX_DEBRIS_ID",
	"SFX_DEATH_ID",
	"SFX_GIB_ID",
	"SFX_PROJECTILE_ID",
	"SFX_MARK_ID",
	"SFX_LIGHT_ID",
	"SFX_RANDOMSPARKS_ID",
	"SFX_PICKUPITEM_ID",
	"SFX_CHARACTER_ID",
	"SFX_WEAPONSOUND_ID",
	"SFX_NODELINES_ID",
	"SFX_WEATHER_ID",
	"SFX_LIGHTNING_ID",
	"SFX_SPRINKLES_ID",
	"SFX_FIRE_ID",
	"SFX_LENSFLARE_ID",
	"SFX_MUZZLEFLASH_ID",
	"SFX_SEARCHLIGHT_ID",
	"SFX_POLYDEBRIS_ID",
	"SFX_STEAM_ID",
	"SFX_EXPLOSION_ID",
	"SFX_POLYLINE_ID",
	"SFX_BODY_ID",
	"SFX_LASERTRIGGER_ID",
	"SFX_MINE_ID",
	"SFX_BEAM_ID",
	"SFX_PLAYERVEHICLE_ID",
	"SFX_SOUND_ID",
	"SFX_GLASSBREAK_ID",
	"SFX_GIBFX_ID",
	"SFX_ADD_TRACKERS",
	"SFX_FADE_ID",
	"SFX_BOMBFX_ID",
	"SFX_FIREHOSE_ID",
	"SFX_BLOODPOOL_ID",
	"SFX_COPTER_ID",
};

inline unsigned int CSFXMgr::GetDynArrayMaxNum(uint8 nIndex)
{
	if (0 <= nIndex && nIndex < DYN_ARRAY_SIZE)
	{
		return s_nDynArrayMaxNums[nIndex];
	}

	return 0;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::Init()
//
// ----------------------------------------------------------------------- //

LTBOOL CSFXMgr::Init(ILTClient *pClientDE)
{
	if (!pClientDE) return LTFALSE;

	m_pClientDE = pClientDE;

	LTBOOL bRet = LTTRUE;

	for (int i=0; i < DYN_ARRAY_SIZE; i++)
	{
		bRet = m_dynSFXLists[i].Create(GetDynArrayMaxNum(i));
		if (!bRet) return LTFALSE;
	}

	return m_cameraSFXList.Create(CAMERA_LIST_SIZE);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::CreateButeFX()
//
//	PURPOSE:	DIEHARD: make one of the FX bute manager's effects by name
//				from a server message
//
// ----------------------------------------------------------------------- //

void CSFXMgr::CreateButeFX(uint8 nType, char* szName, HMESSAGEREAD hMessage)
{
	if (nType == 0)
	{
		LTVector vPos, vDir, vNormal;
		g_pLTClient->ReadFromMessageVector(hMessage, &vPos);
		g_pLTClient->ReadFromMessageVector(hMessage, &vDir);
		g_pLTClient->ReadFromMessageVector(hMessage, &vNormal);

		CPolyDebrisFX* pPolyDebrisFX = g_pFXButeMgr->GetPolyDebrisFX(szName);
		g_pFXButeMgr->CreatePolyDebrisFX(pPolyDebrisFX, vPos, vDir, vNormal);
	}
	else if (nType == 1)
	{
		LTVector vPos, vDir, vNormal, vAngles;
		g_pLTClient->ReadFromMessageVector(hMessage, &vPos);
		g_pLTClient->ReadFromMessageVector(hMessage, &vDir);
		g_pLTClient->ReadFromMessageVector(hMessage, &vNormal);
		g_pLTClient->ReadFromMessageVector(hMessage, &vAngles);

		LTRotation rRot;
		g_pLTClient->SetupEuler(&rRot, vAngles.x, vAngles.y, vAngles.z);

		CScaleFX* pScaleFX = g_pFXButeMgr->GetScaleFX(szName);
		g_pFXButeMgr->CreateScaleFX(pScaleFX, vPos, vDir, &vNormal, &rRot, LTNULL);
	}
	else
	{
		if (nType == 2)
		{
			uint32 dwClientId;
			PROJECTILECREATESTRUCT pcs;
			g_pLTClient->GetLocalClientID(&dwClientId);

			pcs.hServerObj	= g_pLTClient->ReadFromMessageObject(hMessage);
			pcs.nWeaponId	= (uint8)g_pLTClient->ReadFromMessageDWord(hMessage);
			pcs.bLocal		= LTTRUE;
			pcs.nShooterId	= (uint8)dwClientId;
			pcs.bAltFire	= LTFALSE;
			pcs.nAmmoId		= (uint8)g_pLTClient->ReadFromMessageDWord(hMessage);

			CreateSFX(SFX_PROJECTILE_ID, &pcs, LTNULL, LTNULL);
		}

		if (nType == 3)
		{
			LTVector vPos, vDir, vNormal;
			g_pLTClient->ReadFromMessageVector(hMessage, &vPos);
			g_pLTClient->ReadFromMessageVector(hMessage, &vDir);
			g_pLTClient->ReadFromMessageVector(hMessage, &vNormal);

			CPShowerFX* pPShowerFX = g_pFXButeMgr->GetPShowerFX(szName);
			g_pFXButeMgr->CreatePShowerFX(pPShowerFX, vPos, vDir, vNormal);
		}

		if (nType == 4)
		{
			LTVector vPos;
			g_pLTClient->ReadFromMessageVector(hMessage, &vPos);

			DLIGHTFX* pDLightFX = g_pFXButeMgr->GetDLightFX(szName);
			g_pFXButeMgr->CreateDLightFX(pDLightFX, vPos, LTNULL);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::HandleSFXMsg()
//
//	PURPOSE:	Handle a special fx message
//
// ----------------------------------------------------------------------- //

void CSFXMgr::HandleSFXMsg(uint8 nId, HLOCALOBJ hObj, HMESSAGEREAD hMessage)
{
	// DIEHARD: the id comes as an argument, and nothing is done without the switch and an interface
	if (!g_bDieHardWeaponFX || !m_pClientDE) return;

	switch (nId)
	{
		case SFX_WEAPON_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_PLAYERSOUND_ID :
		{
			PLAYERSOUNDCREATESTRUCT pscs;

			pscs.hServerObj	= hObj;
			pscs.nType		= m_pClientDE->ReadFromMessageByte(hMessage);
			pscs.nWeaponId	= m_pClientDE->ReadFromMessageByte(hMessage);
			pscs.nClientId	= m_pClientDE->ReadFromMessageByte(hMessage);
			m_pClientDE->ReadFromMessageCompPosition(hMessage, &(pscs.vPos));

			CreateSFX(nId, &pscs);
		}
		break;

		case SFX_PROJECTILE_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_MUZZLEFLASH_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_DEBRIS_ID :
		{
			DHDEBRISCREATESTRUCT debris;

			debris.hServerObj	= hObj;
			m_pClientDE->ReadFromMessageRotation(hMessage, &(debris.rRot));
			m_pClientDE->ReadFromMessageCompPosition(hMessage, &(debris.vPos));
			debris.nDebrisId	= m_pClientDE->ReadFromMessageByte(hMessage);

			CreateSFX(nId, &debris);
		}
		break;

		case SFX_RANDOMSPARKS_ID :
		{
			RANDOMSPARKSCREATESTRUCT rs;

			rs.hServerObj = hObj;
			m_pClientDE->ReadFromMessageCompPosition(hMessage, &(rs.vPos));
			m_pClientDE->ReadFromMessageVector(hMessage, &(rs.vDir));
			rs.nSparks	 = m_pClientDE->ReadFromMessageByte(hMessage);
			rs.fDuration = m_pClientDE->ReadFromMessageWord(hMessage);

			CreateSFX(nId, &rs);
		}
		break;

		case SFX_EXPLOSION_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_VOLUMEBRUSH_ID :
		{
			// DIEHARD: read in place, through this manager's interface
			VBCREATESTRUCT vb;

			vb.hServerObj		= hObj;
			vb.bFogEnable		= (LTBOOL)m_pClientDE->ReadFromMessageByte(hMessage);
			vb.fFogFarZ			= m_pClientDE->ReadFromMessageFloat(hMessage);
			vb.fFogNearZ		= m_pClientDE->ReadFromMessageFloat(hMessage);
			m_pClientDE->ReadFromMessageVector(hMessage, &vb.vFogColor);
			m_pClientDE->ReadFromMessageVector(hMessage, &vb.vTintColor);
			m_pClientDE->ReadFromMessageVector(hMessage, &vb.vLightAdd);
			vb.nSoundFilterId	= m_pClientDE->ReadFromMessageByte(hMessage);

			CreateSFX(nId, &vb);
		}
		break;

		case SFX_CAMERA_ID :
		{
			// DIEHARD: a camera ends the zoomed view
			g_pGameClientShell->EndZoom();

			CAMCREATESTRUCT cam;

			cam.hServerObj			 = hObj;
			cam.bAllowPlayerMovement = (LTBOOL) m_pClientDE->ReadFromMessageByte(hMessage);
			cam.nCameraType			 = m_pClientDE->ReadFromMessageByte(hMessage);
			cam.bIsListener          = (LTBOOL) m_pClientDE->ReadFromMessageByte(hMessage);
			cam.fFOV				 = m_pClientDE->ReadFromMessageFloat(hMessage);

			CreateSFX(nId, &cam);
		}
		break;

		case SFX_TRACER_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_POLYGRID_ID :
		{
			PGCREATESTRUCT pg;

			pg.hServerObj = hObj;
			m_pClientDE->ReadFromMessageVector(hMessage, &(pg.vDims));
			uint16 wColor = m_pClientDE->ReadFromMessageWord(hMessage);
			Color255WordToVector(wColor, &(pg.vColor1));
			wColor = m_pClientDE->ReadFromMessageWord(hMessage);
			Color255WordToVector(wColor, &(pg.vColor2));
			pg.fXScaleMin = m_pClientDE->ReadFromMessageFloat(hMessage);
			pg.fXScaleMax = m_pClientDE->ReadFromMessageFloat(hMessage);
			pg.fYScaleMin = m_pClientDE->ReadFromMessageFloat(hMessage);
			pg.fYScaleMax = m_pClientDE->ReadFromMessageFloat(hMessage);
			pg.fXScaleDuration = m_pClientDE->ReadFromMessageFloat(hMessage);
			pg.fYScaleDuration = m_pClientDE->ReadFromMessageFloat(hMessage);
			pg.fXPan = m_pClientDE->ReadFromMessageFloat(hMessage);
			pg.fYPan = m_pClientDE->ReadFromMessageFloat(hMessage);
			pg.fAlpha = m_pClientDE->ReadFromMessageFloat(hMessage);
			pg.hstrSurfaceSprite = m_pClientDE->ReadFromMessageHString(hMessage);
			pg.dwNumPolies = (uint32)m_pClientDE->ReadFromMessageWord(hMessage);
			pg.bAdditive = (LTBOOL)m_pClientDE->ReadFromMessageByte(hMessage);
			pg.bMultiply = (LTBOOL)m_pClientDE->ReadFromMessageByte(hMessage);
			pg.nPlasmaType = m_pClientDE->ReadFromMessageByte(hMessage);
			pg.nRingRate[0] = m_pClientDE->ReadFromMessageByte(hMessage);
			pg.nRingRate[1] = m_pClientDE->ReadFromMessageByte(hMessage);
			pg.nRingRate[2] = m_pClientDE->ReadFromMessageByte(hMessage);
			pg.nRingRate[3] = m_pClientDE->ReadFromMessageByte(hMessage);

			CreateSFX(nId, &pg);
		}
		break;

		case SFX_PARTICLESYSTEM_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_MARK_ID :
		{
			MARKCREATESTRUCT mark;

			mark.hServerObj = hObj;
			m_pClientDE->ReadFromMessageRotation(hMessage, &(mark.m_Rotation));
			m_pClientDE->ReadFromMessageVector(hMessage, &(mark.m_vPos));
			mark.m_fScale		= m_pClientDE->ReadFromMessageFloat(hMessage);
			mark.nAmmoId		= m_pClientDE->ReadFromMessageByte(hMessage);
			mark.nSurfaceType	= m_pClientDE->ReadFromMessageByte(hMessage);
			mark.m_hDieHardObj	= m_pClientDE->ReadFromMessageObject(hMessage);	// DIEHARD

			CreateSFX(nId, &mark);
		}
		break;

		case SFX_LIGHTNING_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_POLYLINE_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_FIRE_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_LENSFLARE_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_SEARCHLIGHT_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_LASERTRIGGER_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_MINE_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_BEAM_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_LIGHT_ID :
		{
			LIGHTCREATESTRUCT light;

			light.hServerObj	= hObj;

			m_pClientDE->ReadFromMessageVector(hMessage, &light.vColor);
			light.dwLightFlags = m_pClientDE->ReadFromMessageDWord(hMessage);
			light.fIntensityMin = m_pClientDE->ReadFromMessageFloat(hMessage);
			light.fIntensityMax = m_pClientDE->ReadFromMessageFloat(hMessage);
			light.nIntensityWaveform = m_pClientDE->ReadFromMessageByte(hMessage);
			light.fIntensityFreq = m_pClientDE->ReadFromMessageFloat(hMessage);
			light.fIntensityPhase = m_pClientDE->ReadFromMessageFloat(hMessage);
			light.fRadiusMin = m_pClientDE->ReadFromMessageFloat(hMessage);
			light.fRadiusMax = m_pClientDE->ReadFromMessageFloat(hMessage);
			light.nRadiusWaveform = m_pClientDE->ReadFromMessageByte(hMessage);
			light.fRadiusFreq = m_pClientDE->ReadFromMessageFloat(hMessage);
			light.fRadiusPhase = m_pClientDE->ReadFromMessageFloat(hMessage);
			light.hstrRampUpSound = m_pClientDE->ReadFromMessageHString(hMessage);
			light.hstrRampDownSound = m_pClientDE->ReadFromMessageHString(hMessage);
			LTBOOL bUseLightAnim = (LTBOOL)m_pClientDE->ReadFromMessageByte(hMessage);
			if(bUseLightAnim)
			{
				light.m_hLightAnim = (HLIGHTANIM)m_pClientDE->ReadFromMessageDWord(hMessage);
			}
			else
			{
				light.m_hLightAnim = INVALID_LIGHT_ANIM;
			}

			CreateSFX(nId, &light);
		}
		break;

		case SFX_CHARACTER_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_BODY_ID :
		{
			hObj = hObj;
		}
		break;

		case SFX_SPRINKLES_ID:
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_STEAM_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_PLAYERVEHICLE_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		// DIEHARD: Die Hard's own effects from here

		case SFX_DH_GLASS_ID :
		{
			DHGLASSCREATESTRUCT gcs;

			m_pClientDE->ReadFromMessageVector(hMessage, &gcs.vPos);
			m_pClientDE->ReadFromMessageVector(hMessage, &gcs.vDims);
			m_pClientDE->ReadFromMessageRotation(hMessage, &gcs.rRot);
			HOBJECT hPane = m_pClientDE->ReadFromMessageObject(hMessage);
			m_pClientDE->ReadFromMessageVector(hMessage, &gcs.plane.m_Normal);
			gcs.plane.m_Dist = m_pClientDE->ReadFromMessageFloat(hMessage);

			// The bullet holes on the pane go with it.
			RemoveMarksOn(hPane);

			CreateSFX(nId, &gcs, LTNULL, hObj);
		}
		break;

		case SFX_DH_PROPPIECE_ID :
		{
			DHPROPPIECECREATESTRUCT ppcs;

			ppcs.hProp	= m_pClientDE->ReadFromMessageObject(hMessage);
			ppcs.nPiece	= m_pClientDE->ReadFromMessageWord(hMessage);
			m_pClientDE->ReadFromMessageVector(hMessage, &ppcs.vPos);
			m_pClientDE->ReadFromMessageVector(hMessage, &ppcs.vImpulse);

			CreateSFX(nId, &ppcs, LTNULL, hObj);
		}
		break;

		case SFX_DH_BOMB_ID :
		{
			BOMBCREATESTRUCT bomb;

			bomb.hSocket		= g_pLTClient->ReadFromMessageHString(hMessage);
			bomb.bScaleFX		= g_pLTClient->ReadFromMessageByte(hMessage);
			bomb.nScaleFXId		= (uint8)g_pLTClient->ReadFromMessageDWord(hMessage);
			bomb.bDLightFX		= g_pLTClient->ReadFromMessageByte(hMessage);
			bomb.nDLightFXId	= (uint8)g_pLTClient->ReadFromMessageDWord(hMessage);
			bomb.fLifetime		= g_pLTClient->ReadFromMessageFloat(hMessage);
			bomb.hServerObj		= hObj;

			CreateSFX(nId, &bomb, LTNULL, hObj);
		}
		break;

		case SFX_DYNAMICLIGHT_ID :	// DIEHARD
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		case SFX_DH_FIREHOSE_ID :
		case SFX_DH_BLOODPOOL_ID :
		case SFX_DH_SPOTLIGHT_ID :
		{
			CreateSFX(nId, LTNULL, hMessage, hObj);
		}
		break;

		default : break;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::CreateSFX()
//
//	PURPOSE:	Create the special fx
//
// ----------------------------------------------------------------------- //

CSpecialFX* CSFXMgr::CreateSFX(uint8 nId, SFXCREATESTRUCT *psfxCreateStruct,
							   HMESSAGEREAD hMessage, HOBJECT hServerObj)
{
	CSpecialFX* pSFX = LTNULL;

	if (!m_pClientDE || !g_bDieHardWeaponFX) return LTNULL;

	// The client glue may decline an effect
	if (DHPort_NoSFX(nId)) return LTNULL;
	switch (nId)
	{
		case SFX_WEAPON_ID :
		{
			pSFX = new CWeaponFX;
		}
		break;

		case SFX_PLAYERSOUND_ID :
		{
			pSFX = new CPlayerSoundFX;
		}
		break;

		case SFX_PROJECTILE_ID :
		{
			pSFX = new CProjectileFX;
		}
		break;

		case SFX_MUZZLEFLASH_ID :
		{
			pSFX = new CMuzzleFlashFX;
		}
		break;

		case SFX_SCALE_ID :
		{
			pSFX = new CBaseScaleFX;
		}
		break;

		case SFX_TRACER_ID :
		{
			pSFX = new CTracerFX;
		}
		break;

		case SFX_POLYLINE_ID :
		{
			pSFX = new CPolyLineFX;
		}
		break;

		case SFX_BEAM_ID :
		{
			pSFX = new CBeamFX;
		}
		break;

		case SFX_PARTICLETRAIL_ID :
		{
			pSFX = new CParticleTrailFX;	// DIEHARD
		}
		break;

		case SFX_PARTICLESHOWER_ID :
		{
			pSFX = new CParticleShowerFX;
		}
		break;

		case SFX_RANDOMSPARKS_ID :
		{
			pSFX = new CRandomSparksFX;
		}
		break;

		case SFX_PARTICLETRAILSEG_ID :
		{
			pSFX = new CParticleTrailSegmentFX;
		}
		break;

		case SFX_BULLETTRAIL_ID :
		{
			pSFX = new CBulletTrailFX;
		}
		break;

		case SFX_MARK_ID :
		{
			// DIEHARD: no bullet holes while the decal setting is off
			if (!m_bShowMarks) return LTNULL;

			pSFX = new CMarkSFX;
		}
		break;

		case SFX_SHELLCASING_ID :
		{
			pSFX = new CShellCasingFX;
		}
		break;

		case SFX_PARTICLEEXPLOSION_ID :
		{
			pSFX = new CParticleExplosionFX;
		}
		break;

		case SFX_DEBRIS_ID :
		{
			pSFX = new CDHDebrisFX;
		}
		break;

		case SFX_POLYDEBRIS_ID :
		{
			pSFX = new CPolygonDebrisFX;
		}
		break;

		case SFX_DYNAMICLIGHT_ID :
		{
			pSFX = new CDynamicLightFX;
		}
		break;

		case SFX_SMOKE_ID :
		{
			pSFX = new CSmokeFX;
		}
		break;

		case SFX_CAMERA_ID :
		{
			pSFX = new CCameraFX;
			if (pSFX)
			{
				if (pSFX->Init(psfxCreateStruct))
				{
					if (m_pClientDE->IsConnected())
					{
						if (pSFX->CreateObject(m_pClientDE))
						{
							m_cameraSFXList.Add(pSFX);
						}
						else
						{
							delete pSFX;
							pSFX = LTNULL;
						}
					}
					else
					{
						delete pSFX;
						pSFX = LTNULL;
					}
				}
			}

			return pSFX;
		}
		break;

		case SFX_POLYGRID_ID :
		{
			pSFX = new CPolyGridFX;
		}
		break;

		case SFX_EXPLOSION_ID :
		{
			pSFX = new CExplosionFX;
		}
		break;

		case SFX_VOLUMEBRUSH_ID :
		{
			pSFX = new CVolumeBrushFX;
		}
		break;

		case SFX_LIGHT_ID :
		{
			pSFX = new CLightFX;
		}
		break;

		case SFX_CHARACTER_ID :
		{
			pSFX = new CCharacterFX;
		}
		break;

		case SFX_STEAM_ID:
		{
			pSFX = new CSteamFX;
		}
		break;

		case SFX_DH_GLASS_ID:
		{
			pSFX = new CDHGlassFX;
		}
		break;

		case SFX_DH_PROPPIECE_ID:
		{
			pSFX = new CDHPropPieceFX;
		}
		break;

		case SFX_DH_BOMB_ID:
		{
			pSFX = new CBombFX;
		}
		break;

		case SFX_DH_SPOTLIGHT_ID:
		{
			pSFX = new CDHSpotLightFX;
		}
		break;

		case SFX_DH_FIREHOSE_ID:
		{
			pSFX = DHPort_NewFireHoseFX();
		}
		break;

		case SFX_DH_BLOODPOOL_ID:
		{
			pSFX = new CBloodPoolFX;
		}
		break;

		default :
			return LTNULL;
		break;
	}


	// Initialize the sfx, and add it to the appropriate array...

	if (!pSFX) return LTNULL;


	// First initialize with the create struct, else with the message...

	if (psfxCreateStruct)
	{
		if (!pSFX->Init(psfxCreateStruct))
		{
			delete pSFX;
			return LTNULL;
		}
	}
	else
	{
		if (!hMessage || !pSFX->Init(hServerObj, hMessage))
		{
			delete pSFX;
			return LTNULL;
		}
	}

	if (!pSFX->CreateObject(m_pClientDE))
	{
		delete pSFX;
		return LTNULL;
	}

	AddDynamicSpecialFX(pSFX, nId);

	return pSFX;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::AdjustUpdateTimes()
//
//	PURPOSE:	DIEHARD: move every dynamic effect's next update by a time
//
// ----------------------------------------------------------------------- //

void CSFXMgr::AdjustUpdateTimes(LTFLOAT fDelta)
{
	if (!m_pClientDE) return;

	LTFLOAT fTime = m_pClientDE->GetTime();

	for (int j=0; j < DYN_ARRAY_SIZE; j++)
	{
		int nNumSFX  = m_dynSFXLists[j].GetSize();

		for (int i=0; i < nNumSFX; i++)
		{
			if (m_dynSFXLists[j][i])
			{
				m_dynSFXLists[j][i]->AdjustNextUpdateTime(fDelta);
			}
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::UpdateSpecialFX()
//
// ----------------------------------------------------------------------- //

void CSFXMgr::UpdateSpecialFX()
{
	if (!m_pClientDE) return;

	LTFLOAT fTime = m_pClientDE->GetTime();

	// Update dynamic sfx...

	UpdateDynamicSpecialFX();


	// Update camera sfx...

	int nNumSFX = m_cameraSFXList.GetSize();

	for (int i=0; i < nNumSFX; i++)
	{
		if (m_cameraSFXList[i])
		{
			if (fTime >= m_cameraSFXList[i]->m_fNextUpdateTime)
			{
				if (!m_cameraSFXList[i]->Update())
				{
					m_cameraSFXList.Remove(m_cameraSFXList[i]);
				}
				else
				{
					m_cameraSFXList[i]->m_fNextUpdateTime = fTime + m_cameraSFXList[i]->GetUpdateDelta();
				}
			}
		}
	}


	// Make sure the global canvase is near the camera...

	HOBJECT hCamera = DieHard_GetCamera();
	if (hCamera)
	{
		HOBJECT hObj = CBasePolyDrawFX::GetGlobalCanvaseObj();
		if (hObj)
		{
			LTVector vPos;
			g_pLTClient->GetObjectPos(hCamera, &vPos);
			g_pLTClient->SetObjectPos(hObj, &vPos);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::RemoveSpecialFX()
//
// ----------------------------------------------------------------------- //

void CSFXMgr::RemoveSpecialFX(HLOCALOBJ hObj)
{
	if (!m_pClientDE) return;

	// Remove the dynamic special fx associated with this object..

	RemoveDynamicSpecialFX(hObj);


	// See if this was a camera...

	int nNumSFX = m_cameraSFXList.GetSize();

	for (int i=0; i < nNumSFX; i++)
	{
		if (m_cameraSFXList[i] && m_cameraSFXList[i]->GetServerObj() == hObj)
		{
			m_cameraSFXList[i]->WantRemove();
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::RemoveMarksOn()
//
//	PURPOSE:	DIEHARD: remove the bullet holes on an object (HandleSFXMsg's
//				glass case)
//
// ----------------------------------------------------------------------- //

void CSFXMgr::RemoveMarksOn(HOBJECT hObj)
{
	CSpecialFXList* pList = &m_dynSFXLists[SFX_MARK_ID];
	int nNumSFX = pList->GetNumItems();

	for (int i=0; i < nNumSFX; i++)
	{
		CMarkSFX* pMark = (CMarkSFX*)(*pList)[i];
		if (pMark && pMark->m_hDieHardObj == hObj)
		{
			pList->Remove(pMark);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::RemoveAllMarks()
//
//	PURPOSE:	DIEHARD: remove every bullet hole, when the decal setting
//				goes off
//
// ----------------------------------------------------------------------- //

void CSFXMgr::RemoveAllMarks()
{
	CSpecialFXList* pList = &m_dynSFXLists[SFX_MARK_ID];
	int nNumSFX = pList->GetNumItems();

	for (int i=0; i < nNumSFX; i++)
	{
		CSpecialFX* pMark = (*pList)[i];
		if (pMark)
		{
			pList->Remove(pMark);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::RemoveAll()
//
// ----------------------------------------------------------------------- //

void CSFXMgr::RemoveAll()
{
	RemoveAllDynamicSpecialFX();

	int nNumSFX = m_cameraSFXList.GetSize();

	for (int i=0; i < nNumSFX; i++)
	{
		m_cameraSFXList.Remove(m_cameraSFXList[i]);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::AddDynamicSpecialFX()
//
// ----------------------------------------------------------------------- //

void CSFXMgr::AddDynamicSpecialFX(CSpecialFX* pSFX, uint8 nId)
{
	int nIndex = GetDynArrayIndex(nId);

	if (0 <= nIndex && nIndex < DYN_ARRAY_SIZE)
	{
		m_dynSFXLists[nIndex].Add(pSFX);
	}

}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::UpdateDynamicSpecialFX()
//
// ----------------------------------------------------------------------- //

void CSFXMgr::UpdateDynamicSpecialFX()
{
	if (!m_pClientDE) return;

	LTFLOAT fTime = m_pClientDE->GetTime();

	for (int j=0; j < DYN_ARRAY_SIZE; j++)
	{
		int nNumSFX  = m_dynSFXLists[j].GetSize();

		for (int i=0; i < nNumSFX; i++)
		{
			if (m_dynSFXLists[j][i])
			{
				if (fTime >= m_dynSFXLists[j][i]->m_fNextUpdateTime)
				{
					if (!m_dynSFXLists[j][i]->Update())
					{
						m_dynSFXLists[j].Remove(m_dynSFXLists[j][i]);
					}
					else
					{
						m_dynSFXLists[j][i]->m_fNextUpdateTime = fTime + m_dynSFXLists[j][i]->GetUpdateDelta();
					}
				}
			}
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::RemoveDynamicSpecialFX()
//
// ----------------------------------------------------------------------- //

void CSFXMgr::RemoveDynamicSpecialFX(HOBJECT hObj)
{
	for (int j=0; j < DYN_ARRAY_SIZE; j++)
	{
		int nNumSFX  = m_dynSFXLists[j].GetSize();

		for (int i=0; i < nNumSFX; i++)
		{
			// More than one sfx may have the same server handle, so let them
			// all have an opportunity to remove themselves...

			if (m_dynSFXLists[j][i] && m_dynSFXLists[j][i]->GetServerObj() == hObj)
			{
				m_dynSFXLists[j][i]->WantRemove();
			}
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::RemoveAllDynamicSpecialFX()
//
// ----------------------------------------------------------------------- //

void CSFXMgr::RemoveAllDynamicSpecialFX()
{
	for (int j=0; j < DYN_ARRAY_SIZE; j++)
	{
		int nNumSFX  = m_dynSFXLists[j].GetSize();

		for (int i=0; i < nNumSFX; i++)
		{
			m_dynSFXLists[j].Remove(m_dynSFXLists[j][i]);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::FindSpecialFX()
//
// ----------------------------------------------------------------------- //

CSpecialFX* CSFXMgr::FindSpecialFX(uint8 nType, HLOCALOBJ hObj)
{
	// DIEHARD: there is one fire hose, whatever the object
	if (nType == SFX_DH_FIREHOSE_ID)
	{
		return m_dynSFXLists[SFX_DH_FIREHOSE_ID][0];
	}

	if (0 <= nType && nType < DYN_ARRAY_SIZE && nType != SFX_CAMERA_ID)
	{
		int nNumSFX  = m_dynSFXLists[nType].GetSize();

		for (int i=0; i < nNumSFX; i++)
		{
			if (m_dynSFXLists[nType][i] && m_dynSFXLists[nType][i]->GetServerObj() == hObj)
			{
				return m_dynSFXLists[nType][i];
			}
		}
	}

	// DIEHARD: cameras are found in their own list
	if (nType == SFX_CAMERA_ID)
	{
		int nNumSFX  = m_cameraSFXList.GetSize();

		for (int i=0; i < nNumSFX; i++)
		{
			if (m_cameraSFXList[i] && m_cameraSFXList[i]->GetServerObj() == hObj)
			{
				return m_cameraSFXList[i];
			}
		}
	}

	return LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::OnTouchNotify()
//
// ----------------------------------------------------------------------- //

void CSFXMgr::OnTouchNotify(HOBJECT hMain, CollisionInfo *pInfo, float forceMag)
{
	if (!hMain) return;

	// See if this is the move-mgr's object...

	if (hMain == DieHard_GetMoveMgr()->m_hObject)
	{
		DieHard_GetMoveMgr()->OnTouchNotify(pInfo, forceMag);
	}
	else
	{
		// Okay see if this is a special fx...

		CSpecialFX* pFX = FindSpecialFX(SFX_PROJECTILE_ID, hMain);

		if (pFX)
		{
			pFX->HandleTouch(pInfo, forceMag);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::OnSFXMessage()
//
// ----------------------------------------------------------------------- //

void CSFXMgr::OnSFXMessage(HMESSAGEREAD hMessage)
{
	if (!hMessage) return;

	uint8 nFXType   = m_pClientDE->ReadFromMessageByte(hMessage);
	HOBJECT hObj	= m_pClientDE->ReadFromMessageObject(hMessage);

	if (0 <= nFXType && nFXType < DYN_ARRAY_SIZE && hObj)
	{
		CSpecialFX* pFX = FindSpecialFX(nFXType, hObj);

		if (pFX)
		{
			pFX->OnServerMessage(hMessage);
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CSFXMgr::OnModelKey()
//
// ----------------------------------------------------------------------- //

void CSFXMgr::OnModelKey(HLOCALOBJ hObj, ArgList *pArgs)
{
	if (!hObj || !pArgs) return;

	// Only pass these on to the player (and AI)...
	// DIEHARD: there is no body list to pass them to

	int nNumSFX = m_dynSFXLists[SFX_CHARACTER_ID].GetSize();

	for (int i=0; i < nNumSFX; i++)
	{
		if (m_dynSFXLists[SFX_CHARACTER_ID][i] && m_dynSFXLists[SFX_CHARACTER_ID][i]->GetServerObj() == hObj)
		{
			m_dynSFXLists[SFX_CHARACTER_ID][i]->OnModelKey(hObj, pArgs);
		}
	}
}

// ----------------------------------------------------------------------- //
// The camera effect's members
// ----------------------------------------------------------------------- //

inline CCameraFX::CCameraFX() : CSpecialFX()
{
	m_bAllowPlayerMovement	= LTFALSE;
	m_nCameraType			= 0;
	m_bIsListener			= LTFALSE;
	m_fFOV					= 0.0f;
	m_fEndFOV				= 0.0f;
}

inline LTBOOL CCameraFX::Update()
{
	// DIEHARD: move the field of view toward its end value
	if (m_fFOV != m_fEndFOV)
	{
		LTFLOAT fTime = g_pLTClient->GetTime();

		if (fTime > m_fFOVTime + m_fFOVStartTime)
		{
			m_fFOV = m_fEndFOV;
		}
		else
		{
			LTFLOAT t = (fTime - m_fFOVStartTime) / m_fFOVTime;
			m_fFOV = (1.0f - t) * m_fStartFOV + t * m_fEndFOV;
		}
	}

	return !m_bWantRemove;
}

inline LTBOOL CCameraFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
	if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	CAMCREATESTRUCT* pCAM = (CAMCREATESTRUCT*)psfxCreateStruct;

	m_bAllowPlayerMovement	= pCAM->bAllowPlayerMovement;
	m_nCameraType			= pCAM->nCameraType;
	m_bIsListener			= pCAM->bIsListener;
	m_fEndFOV = m_fFOV		= pCAM->fFOV;

	return LTTRUE;
}

inline LTBOOL CCameraFX::OnServerMessage(HMESSAGEREAD hMessage)
{
	// DIEHARD: message 1 starts a change of the field of view
	if (g_pLTClient->ReadFromMessageByte(hMessage) == 1)
	{
		m_fStartFOV		= m_fFOV;
		m_fEndFOV		= g_pLTClient->ReadFromMessageFloat(hMessage);
		m_fFOVTime		= g_pLTClient->ReadFromMessageFloat(hMessage);
		m_fFOVStartTime	= g_pLTClient->GetTime();
	}

	return LTTRUE;
}

// The decal switch's setter, which the menus and the settings call
void CSFXMgr::SetShowMarks(int nShowMarks)
{
	m_bShowMarks = nShowMarks;
}
