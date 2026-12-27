// Die Hard's FX bute manager, the class FXButeMgr_dh.cpp implements

#ifndef __FXBUTEMGR_DH_H__
#define __FXBUTEMGR_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHButeMgr.h"
#include "DHTList.h"
#include "SurfaceDefs.h"
#include "ContainerCodes.h"
struct PROJECTILEFX;
struct PROJECTILECLASSDATA;
struct IMPACTFX;
struct FIREFX;
struct CScaleFX;
struct PEXPLFX;
struct DLIGHTFX;
struct CPShowerFX;
struct CPolyDebrisFX;
struct PVFX;
struct CParticleMuzzleFX;
struct CMuzzleFX;
struct TRACERFX;
struct BEAMFX;
struct SOUNDFX;
struct PUSHERFX;
struct IFXCS;
class CSpecialFX;
class CBaseScaleFX;
class CSoundFX;
class CDynamicLightFX;
typedef CTList<PROJECTILEFX*> ProjectileFXList;
typedef CTList<PROJECTILECLASSDATA*> ProjClassDataList;
typedef CTList<IMPACTFX*> ImpactFXList;
typedef CTList<FIREFX*> FireFXList;
typedef CTList<CScaleFX*> ScaleFXList;
typedef CTList<PEXPLFX*> PExplFXList;
typedef CTList<DLIGHTFX*> DLightFXList;
typedef CTList<CPShowerFX*> PShowerFXList;
typedef CTList<CPolyDebrisFX*> PolyDebrisFXList;
typedef CTList<PVFX*> PVFXList;
typedef CTList<CParticleMuzzleFX*> ParticleMuzzleFXList;
typedef CTList<CMuzzleFX*> MuzzleFXList;
typedef CTList<TRACERFX*> TracerFXList;
typedef CTList<BEAMFX*> BeamFXList;
typedef CTList<SOUNDFX*> SoundFXList;
typedef CTList<PUSHERFX*> PusherFXList;
class CFXButeMgr;
extern CFXButeMgr* g_pFXButeMgr;

class CFXButeMgr : public CGameButeMgr
{
	public :

		CFXButeMgr();
		~CFXButeMgr();

        LTBOOL      Init(const char* szAttributeFile);
		void		Term();

		PUSHERFX*		GetPusherFX(char* pName);
		CScaleFX*		GetScaleFX(char* pName);
		PEXPLFX*		GetPExplFX(char* pName);
		DLIGHTFX*		GetDLightFX(char* pName);
		CPolyDebrisFX*	GetPolyDebrisFX(char* pName);
		BEAMFX*			GetBeamFX(char* pName);
		SOUNDFX*		GetSoundFX(char* pName);
		CParticleMuzzleFX*	GetParticleMuzzleFX(char* pName);
		PROJECTILECLASSDATA*	GetProjectileClassData(char* pName);

		CSpecialFX*		CreateScaleFX(CScaleFX* pScaleFX, LTVector vPos,
                                     LTVector vDir, LTVector* pvSurfaceNormal,
                                     // NOLF's header's default, which WeaponFX_dh.cpp's two calls use
                                     LTRotation* prRot, CBaseScaleFX* pFX = LTNULL);
		CSpecialFX*		CreatePShowerFX(CPShowerFX* pPShowerFX, LTVector vPos,
                                        LTVector vDir, LTVector vSurfaceNormal);
		CSpecialFX*		CreatePolyDebrisFX(CPolyDebrisFX* pPolyDebrisFX, LTVector vPos,
                                          LTVector vDir, LTVector vSurfaceNormal);
		CSpecialFX*		CreateBeamFX(BEAMFX* pBeamFX, LTVector vStartPos, LTVector vEndPos);
		CSpecialFX*		CreateSoundFX(SOUNDFX* pSoundFX, LTVector vPos, CSoundFX* pFX);
		CSpecialFX*		CreatePExplFX(PEXPLFX* pPExplFX, LTRotation rSurfaceRot,
                                     SurfaceType eSurfaceType, LTVector vPos,
									 ContainerCode eCode);
		CSpecialFX*		CreateDLightFX(DLIGHTFX* pDLightFX, LTVector vPos,
									   CDynamicLightFX* pFX=LTNULL);
		void			CreateImpactFX(IMPACTFX* pImpactFX, IFXCS & cs);

		CScaleFX*		GetScaleFX(int nScaleFXId);
		PEXPLFX*		GetPExplFX(int nPExplFXId);
		CPolyDebrisFX*	GetPolyDebrisFX(int nPolyDebrisFXId);
		DLIGHTFX*		GetDLightFX(int nDLightFXId);
		CPShowerFX*		GetPShowerFX(char* pName);
		// The getters by id, which WeaponFX_dh, PVFXMgr and ExplosionFX call
		CPShowerFX*		GetPShowerFX(int nPShowerFXId);
		SOUNDFX*		GetSoundFX(int nSoundFXId);
		IMPACTFX*		GetImpactFX(int nImpactFXId);
		PVFX*			GetPVFX(int nPVFXId);
		PROJECTILEFX*	GetProjectileFX(char* pName);
		FIREFX*			GetFireFX(char* pName);
		IMPACTFX*		GetImpactFX(char* pName);
		PVFX*			GetPVFX(char* pName);
		CMuzzleFX*		GetMuzzleFX(char* pName);
		TRACERFX*		GetTracerFX(char* pName);

	protected :

		ProjectileFXList		m_ProjectileFXList;
		ProjClassDataList		m_ProjClassDataList;
		ImpactFXList			m_ImpactFXList;
		FireFXList				m_FireFXList;
		ScaleFXList				m_ScaleFXList;
		PExplFXList				m_PExplFXList;
		DLightFXList			m_DLightFXList;
		PShowerFXList			m_PShowerFXList;
		PolyDebrisFXList		m_PolyDebrisFXList;
		PVFXList				m_PVFXList;
		ParticleMuzzleFXList	m_PartMuzzleFXList;
		MuzzleFXList			m_MuzzleFXList;
		TracerFXList			m_TracerFXList;
		BeamFXList				m_BeamFXList;
		SoundFXList				m_SoundFXList;
		PusherFXList			m_PusherFXList;
};

#endif // __FXBUTEMGR_DH_H__
