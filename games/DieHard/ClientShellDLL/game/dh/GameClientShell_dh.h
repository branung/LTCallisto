// Die Hard's CGameClientShell and the member classes it is built from

#ifndef __DH_GAMECLIENTSHELL_H__
#define __DH_GAMECLIENTSHELL_H__

#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <windows.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmodel.h"
#include "iclientshell.h"

// An int in retail that carries a pointer, so pointer sized here
#ifndef intptr_t
#include <stdint.h>
#endif

// ----------------------------------------------------------------------- //
// Globals
// ----------------------------------------------------------------------- //

extern ILTClient*		g_pLTClient;
extern ILTPhysics*		g_pDieHardPhysicsLT;	// not CommonUtilities' g_pPhysicsLT
extern ILTModel*		g_pModelLT;
extern ILTTransform*	g_pTransLT;

extern float			g_fDieHardPrimaryKeyTime;		// cleared by the constructor
extern float			g_fDieHardZippoKeyTime;		// cleared by the constructor
extern float			g_fDieHardWeaponKeyDelay;		// set to 1 by the constructor
extern class CClientSoundMgr*	g_pClientSoundMgr;
extern float			g_fDieHardFrameTime;	// the frame time, capped at 0.1

// The 16:9 Resolution list entries, after retail's ten
enum { DH_WIDE_MODES = 6 };
extern const uint32 g_aDHWideModes[DH_WIDE_MODES][2];

extern int				g_bDieHardAppFocus;
extern int				g_bDieHardRenderInit;
extern HWND g_hMainWnd;

BOOL DieHard_HookWindow();
void UnhookWindow();

#include "VarTrack.h"
extern VarTrack			g_vtFOVXNormal;
extern VarTrack			g_vtFOVYNormal;

struct PhysicsState_t;
extern PhysicsState_t	g_normalPhysicsState;
extern PhysicsState_t	g_waterPhysicsState;
void SetPhysicsStateTimeStep(PhysicsState_t *pState, float timeStep);

// The debug print, empty in this build
void DieHard_DebugPrint(const char* pMsg);

// ----------------------------------------------------------------------- //
// The members' classes
// ----------------------------------------------------------------------- //

// The locale table, a global object
#include "LocaleMgr_dh.h"
extern CDHLocaleMgr g_DieHardLocaleMgr;

#include "Music.h"

#include "ClientFXMgr_dh.h"


#include "CMoveMgr_dh.h"

#include "CMoveMgr_dh.h"

class CGameClientShell;
#include "ShellCamera_dh.h"

#include "InterfaceMgr_dh.h"

#include "InterfaceMgr_dh.h"

#include "InterfaceMgr_dh.h"

#include "InterfaceMgr_dh.h"

#include "LevelLoadMgr_dh.h"

#include "InterfaceMgr_dh.h"

#include "WeaponModelClass_dh.h"
#include "OverlayModel_dh.h"

// The bute managers
#include "WeaponMgr_dh.h"
extern CWeaponMgr*	g_pWeaponMgr;

#include "PlayerStats_dh.h"

// Die Hard's own growable mission record
#include "MissionData_dh.h"

#include "ScreenFade_dh.h"

class CSpecialFX;

#include "SpecialFXList.h"

// The special effect manager
#include "SFXMgr_dh.h"

#include "FXButeMgr_dh.h"

#include "ClientSoundMgr_dh.h"

#include "SurfaceMgr_dh.h"

#include "DebrisMgr_dh.h"

#include "LightScale_dh.h"

#include "CameraLightAdd_dh.h"

#include "CharacterButeMgr_dh.h"

#include "PropTypeMgr_dh.h"

#include "ClientButeMgr_dh.h"

// The save slot manager, constructed and never destroyed
#include "SaveMgr_dh.h"

// The sound filter every sound is played through, and two environment records
class ILTMessage;
// A message handle passed where LT2's one message class is taken, a Save's writer or a Load's reader
#ifndef DH_MSG
#define DH_MSG(p)	((ILTMessage*)(p))
#endif
struct DHSOUNDFILTER	// NOLF's SOUNDFILTER without the id and name
{
	void	Read(ILTMessage* pMsg);

	char	szFilterName[100];
	char	szVars[10][50];
	float	fValues[10];
	int		nNumVars;
	LTBOOL	bEnabled;
};

struct DHSOUNDENV
{
	int		n00;
	float	f04;
	int		n08;	// 0xff leaves it as it is
	float	f0c;	// 255 leaves it as it is
	float	f10;
	float	f14;
};

class CDHSoundFilterMgr
{
public:
	CDHSoundFilterMgr();
	~CDHSoundFilterMgr();
	void	ResetFilters();
	LTBOOL	OnPlaySound(PlaySoundInfo* pPlaySoundInfo);
	void	EnableEnvironment(LTBOOL b);	// then Update
	void	SetUnderWater(LTBOOL b);	// then Update
	void	Update();
	void	SetEnv(int nWhich, DHSOUNDENV* pEnv);
	void	ReadFilter(ILTMessage* pMsg);
	void	Load(ILTMessage* pMsg);
	void	Save(ILTMessage* pMsg);

	int				m_n00;
	DHSOUNDFILTER	m_Filter1;				// "LowPass Filter", cutoff 500
	DHSOUNDFILTER	m_Filter2;
	DHSOUNDENV		m_EnvA;
	DHSOUNDENV		m_EnvB;
	LTBOOL			m_b544;
	LTBOOL			m_b548;	// filter 1, not 2
	DHSOUNDFILTER*	m_pCurFilter;
	DHSOUNDENV*		m_pCurEnv;
	int				m_nCurFilter;			// 1 is m_Filter2, 2 m_Filter1
	int				m_nCurEnv;				// 1 is m_EnvB, 2 m_EnvA, 0 none
	uint8			m_Pad55c[0x560 - 0x55c];
};


// Die Hard's RMode, NOLF's without m_RenderDLL
struct DHRMode
{
	LTBOOL		m_bHardware;
	char		m_InternalName[128];
	char		m_Description[128];
	uint32		m_Width, m_Height, m_BitDepth;
	DHRMode*	m_pNext;
};

// Special effect message 0x2f's payload
struct DHSFX2F
{
	float	m_f00;
	float	m_f04;
	float	m_f08;
	float	m_f0c;
	int		m_n10;
	int		m_n14;
	int		m_n18;
};

#include "StaminaSound_dh.h"

// ----------------------------------------------------------------------- //
// The class. Virtual order is NOLF's IClientShell.
// ----------------------------------------------------------------------- //

class CGameClientShell : public IClientShell
{
public:
	CGameClientShell();
	~CGameClientShell();

	virtual void OnCommandOn(int command);
	virtual void OnCommandOff(int command) {}
	virtual void OnMessage(uint8 messageID, HMESSAGEREAD hMessage);
	virtual void OnModelKey(HLOCALOBJ hObj, ArgList *pArgs);
	virtual void PreLoadWorld(char *pWorldName);
	virtual void OnEnterWorld();
	virtual void OnExitWorld();
	virtual void SpecialEffectNotify(HLOCALOBJ hObj, HMESSAGEREAD hMessage);
	virtual void OnObjectRemove(HLOCALOBJ hObj);
	virtual void Update();
	virtual LTRESULT OnObjectMove(HLOCALOBJ hObj, LTBOOL bTeleport, LTVector *pNewPos) { return LT_OK; }
	virtual LTRESULT OnEngineInitialized(RMode *pMode, LTGUID *pAppGuid);
	virtual void OnEngineTerm();
	virtual void OnEvent(uint32 dwEventID, uint32 dwParam);
	virtual LTRESULT OnTouchNotify(HOBJECT hMain, CollisionInfo *pInfo, float forceMag);
	virtual void DemoSerialize(ILTStream *pStream, LTBOOL bLoad) {}
	virtual void OnPlaySound(PlaySoundInfo *pPlaySoundInfo);
	// Slot 24 takes two arguments and returns 0 in Die Hard, not NOLF's SetDisconnectCode
	virtual LTRESULT OnLoadProgress(int nType, uintptr_t dwParam);

	void	ClearScreenTint();
	void	EndZoom();
	void	ZoomIn();	// zooms the camera in to 25 degrees
	LTBOOL	DH_HasRenderMode(uint32 nWidth, uint32 nHeight, uint32 nBitDepth);
	void	ToggleZoom();
	int		SaveGame(struct DHSAVESLOT* pSlot);	// sends the save message
	void	BuildClientSaveMsg(HMESSAGEWRITE hWrite);	// writes the shell's state into the save message
	void	UnpackClientSaveMsg(HMESSAGEREAD hMessage);
	void	LoadWorld(char* szWorld, char* szStartPoint, int nDifficulty, int nArg);
	void	ChangeWeapon(HMESSAGEREAD hMessage);
	void	ChangeWeapon(uint8 nWeaponId, uint8 nAmmoId, uint32 dwAmmo, LTBOOL bDieHard);
	void	DropWeapon();					// drops weapon 8 or 9
	int		SetScreenMode(int nMode);	// one of ten fixed screen modes, or a 16:9 one past them
	void	UpdateUnderWaterFX(LTBOOL bUpdate);
	void	ResetGlobalFog();
	void	UpdateScreenFlash();
	void	UpdateContainerFX();
	void	FlashBang(LTVector vFlashColor, LTVector vPos, LTFLOAT fFlashRange, LTFLOAT fTime,
					LTFLOAT fRampUp, LTFLOAT fRampDown, int n30, int n34, int bForce, int bPain);	// NOLF's FlashScreen
	LTBOOL	SetRenderMode(DHRMode* pMode, LTBOOL bDieHard);	// sets the render mode
	LTRESULT InitSound();
	uint32	GetScreenWidth();
	uint32	GetScreenHeight();
	void	OnMoviesDone();
	void	DeleteStaminaSound();
	void	CreateStaminaSound();					// creates the stamina sound
	LTRESULT	StartInitialWorld();	// starts the first world
	void	HandleCheat(int argc, char **argv);
	void	UpdateWeaponModel();
	void	GetCameraRotation(LTRotation* pRot);
	void	DH_UpdateFrameTime();
	void	DH_InitFOVVars();
	void	PauseGame(LTBOOL bPause, LTBOOL bMusic);
	void	FlashScreen(LTVector vFlashColor, float fTime, float fRampUp, float fRampDown, LTBOOL bDieHard);
	void	DH_SendCameraMsg(uint8 nByte);
	void	DH_FillMissionData();
	void	NextListWeapon();
	void	PrevListWeapon();
	int		QuickSave();
	int		SaveToSlot(int nSlot, intptr_t nValue);
	int		LoadQuickSave();
	int		LoadAutoSave();
	int		LoadSlot(int nSlot);
	int		LoadGame();
	CMoveMgr*	GetMoveMgr() { return &m_334; }
	CMusic*		GetMusic() { return &m_Music; }

	CMusic				m_Music;
	int					m_n15c;
	int					m_n160;
	int					m_n164;
	CClientFXMgr		m_168;
	DHRMode				m_RMode;
	int					m_n2cc;
	int					m_n2d0;
	int					m_n2d4;
	int					m_n2d8;
	int					m_n2dc;
	int					m_n2e0;
	float				m_f2e4;
	float				m_f2e8;
	float				m_f2ec;
	float				m_f2f0;
	LTVector			m_v2f4;
	int					m_n300;	// the screen flash is on
	float				m_fFlashStart;
	float				m_fFlashRampUp;
	float				m_fFlashRampDown;
	float				m_fFlashTime;
	LTVector			m_vFlashColor;
	int					m_n320;
	int					m_n324;
	float				m_fFovX;
	float				m_fFovY;
	uint32				m_dwPlayerFlags;
	CMoveMgr			m_334;
	CDHShellCamera			m_568;
	CInterfaceMgr		m_InterfaceMgr;
	CWeaponModel		m_WeaponModel;
	CDHOverlayModel		m_OverlayModel;
	CWeaponMgr			m_WeaponMgr;
	CDHPlayerStats		m_PlayerStats;
	CMissionData		m_MissionData;
	CDHScreenFade		m_2afbc;
	CSFXMgr				m_sfxMgr;
	CFXButeMgr			m_FXButeMgr;
	CClientSoundMgr		m_ClientSoundMgr;
	CSurfaceMgr			m_SurfaceMgr;
	CDebrisMgr			m_DebrisMgr;
	CDHLightScale		m_2f990;
	CDHCameraLightAdd		m_2f9b8;
	CCharacterButeMgr	m_CharacterButeMgr;
	CPropTypeMgr		m_PropTypeMgr;
	CClientButeMgr		m_ClientButeMgr;
	CDHSaveMgr		m_32eb0;
	uint8				m_Pad33d64[0x33d68 - 0x33d64];	// not reached
	CDHSoundFilterMgr*		m_p33d68;
	intptr_t			m_n33d6c;
	LTVector			m_v33d70;
	intptr_t			m_n33d7c;
	int					m_n33d80;
	float					m_fContainerStartTime;
	float				m_fFovXFXDir;		// the underwater wobble's direction, 0 or 1
	intptr_t			m_n33d8c;
	uint8				m_Pad33d90[0x33d98 - 0x33d90];
	char				m_szWorldName[0x100];
	int					m_n33e98;
	int					m_n33e9c;
	CDHStaminaSound*	m_p33ea0;
};


extern CGameClientShell* g_pGameClientShell;

// The game information the client hands the server: the difficulty, the world and a
// new game flag, then the client's own managers
struct DHGAMEINFO
{
	int		m_nDifficulty;
	char	m_szWorld[0x64];
	int		m_bNewGame;
	void*	m_pWeaponMgr;
	void*	m_p70;
	void*	m_pFXButeMgr;
	void*	m_pSurfaceMgr;
	void*	m_p7c;
	void*	m_pPropTypeMgr;
	void*	m_pDebrisMgr;
	void*	m_p88;
	void*	m_p8c;
	void*	m_pCharacterButeMgr;
	int		m_n94;							// 1 from StartInitialWorld, 0 from LoadWorld
};
extern DHGAMEINFO	g_DieHardGameInfo;
class CWeaponMgr; extern CWeaponMgr* g_pWeaponMgr;
class CFXButeMgr; extern CFXButeMgr* g_pFXButeMgr;
class CSurfaceMgr; extern CSurfaceMgr* g_pSurfaceMgr;
class CPropTypeMgr; extern CPropTypeMgr* g_pPropTypeMgr;
class CDebrisMgr; extern CDebrisMgr* g_pDebrisMgr;
class CCharacterButeMgr; extern CCharacterButeMgr* g_pCharacterButeMgr;


// ----------------------------------------------------------------------- //

// A bounded copy that always terminates
inline void DieHard_CopyString(char* pDest, const char* pSrc, int nSize)
{
	strncpy(pDest, pSrc, nSize - 1);
	pDest[nSize - 1] = 0;
}

#endif // __DH_GAMECLIENTSHELL_H__
