// The client shell Jupiter's engine sees. Jupiter creates its shell when the module loads, before the engine
// is up, so this one creates Die Hard's shell in OnEngineInitialized and forwards every hook to it.
// It also defines g_pDHLTClient and the bodies of the calls CDHLTClient adds. The client prefix's renamings
// are undone first, so names here mean Jupiter's.

#include <chrono>
#include <ctype.h>
#include <string>
#include <thread>
#include <unordered_set>
#include "iltlt2_5client.h"

// Die Hard's shell, in the prefix's types
DHPortClientShell *CreateClientShell(CDHLTClient *pClientDE);	// GameClientShell_dh.cpp
void DeleteClientShell(DHPortClientShell *pShell);				// GameClientShell_dh.cpp
// Die Hard's window procedure. The engine's window is SDL's and is never subclassed,
// so the glue calls the procedure itself with the messages Win32 would have sent.
LRESULT CALLBACK DieHard_HookedWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

// The client interface, as Die Hard's code holds it
CDHLTClient *g_pDHLTClient = LTNULL;

#undef IClientShell
#undef ILTClient
#undef g_pLTClient

// Jupiter's client pointer and the module's instance handle
SETUP_CLIENTSHELL();

static DHPortClientShell *s_pDHShell = LTNULL;
void DieHard_SaveSettingsAtTerm();		// GameSettings_dh.cpp

// A Win32 message to Die Hard's window procedure, once the shell exists.
// The mouse position is packed as Win32 packs it: x in the low word, y in the high.
static void DH_Deliver(UINT uMsg, WPARAM w, int x, int y)
{
	if (!s_pDHShell)
		return;
	LPARAM l = (LPARAM)(((uint32)(uint16)(short)y << 16) | (uint32)(uint16)(short)x);
	DieHard_HookedWindowProc(0, uMsg, w, l);
}

// The load progress calls. 2 starts counting the bytes of every file the engine opens, and each open hands
// the shell's progress hook (5, bytes so far), which draws a frame. 3 and 4 pause and resume around the
// load screen's own draw, and 1 stops and calls the hook with (5, -1), which closes the load screen.
// Each file counts once, by its name in upper case, because the world loader opens textures many times.
// Only the thread that started the count counts, and a frame is drawn at most every 50 ms.
static ILTLT2_5Client *s_pDHLT2_5Client = LTNULL;
define_holder(ILTLT2_5Client, s_pDHLT2_5Client);

enum { DH_LOAD_IDLE, DH_LOAD_COUNTING, DH_LOAD_PAUSED };
static int s_nDHLoadState = DH_LOAD_IDLE;
static uint32 s_nDHLoadBytes = 0;
static std::thread::id s_DHLoadThread;
static std::chrono::steady_clock::time_point s_DHLoadLastDraw;
static bool s_bDHLoadInHook = false;
static std::unordered_set<std::string> s_DHLoadFiles;

// One load screen frame, marked so the engine leaves the double precision a load sets alone
static void DH_DrawLoadScreen(uint32 nBytes)
{
	if (s_pDHLT2_5Client)
		s_pDHLT2_5Client->SetLoadScreenFrame(true);
	s_pDHShell->OnLoadProgress(5, nBytes);
	if (s_pDHLT2_5Client)
		s_pDHLT2_5Client->SetLoadScreenFrame(false);
}

static void DH_LoadFileOpened(const char *pName, uint32 nSize)
{
	if (s_nDHLoadState != DH_LOAD_COUNTING || !s_pDHShell || s_bDHLoadInHook ||
		std::this_thread::get_id() != s_DHLoadThread || !pName)
		return;
	std::string sKey(pName);
	for (size_t i = 0; i < sKey.size(); i++)
		sKey[i] = (sKey[i] == '/') ? '\\' : (char)toupper((unsigned char)sKey[i]);
	if (!s_DHLoadFiles.insert(sKey).second)
		return;
	s_nDHLoadBytes += nSize;

	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
	if (now - s_DHLoadLastDraw < std::chrono::milliseconds(50))
		return;
	s_DHLoadLastDraw = now;
	s_bDHLoadInHook = true;
	DH_DrawLoadScreen(s_nDHLoadBytes);
	s_bDHLoadInHook = false;
}

static void DH_LoadCountEnd()
{
	if (s_pDHLT2_5Client)
		s_pDHLT2_5Client->SetFileOpenNotify(LTNULL);
	s_nDHLoadState = DH_LOAD_IDLE;
	s_DHLoadFiles.clear();
}

void CDHLTClient::DHPort_LoadProgress(int nMode)
{
	switch (nMode)
	{
	case 2:
		s_nDHLoadBytes = 0;
		s_DHLoadFiles.clear();
		s_nDHLoadState = DH_LOAD_COUNTING;
		s_DHLoadThread = std::this_thread::get_id();
		s_DHLoadLastDraw = std::chrono::steady_clock::now();	// Start draws the first frame
		if (s_pDHLT2_5Client)
			s_pDHLT2_5Client->SetFileOpenNotify(DH_LoadFileOpened);
		break;
	case 3:
		if (s_nDHLoadState == DH_LOAD_COUNTING)
			s_nDHLoadState = DH_LOAD_PAUSED;
		break;
	case 4:
		if (s_nDHLoadState == DH_LOAD_PAUSED)
			s_nDHLoadState = DH_LOAD_COUNTING;
		break;
	case 1:
		DH_LoadCountEnd();
		if (s_pDHShell)
			s_pDHShell->OnLoadProgress(5, (uint32)-1);	// (int)-1 to SetProgress
		break;
	}
}

// Every file open draws the load screen through the progress hook.
// CLevelLoadButeMgr::Start calls this for the first frame, with no progress.
void CDHLTClient::DHPort_LoadScreenStarted()
{
	if (s_pDHShell)
		DH_DrawLoadScreen(0);
}

// One sound's volume, 0 to 100. Jupiter's client interface has no volume for one sound,
// so the sound keeps the volume it started with. Said once.
LTRESULT CDHLTClient::SetSoundInstanceVolume(HLTSOUND hSound, uint8 nVolume)
{
	static bool s_bSaid = false;
	if (!s_bSaid && g_pLTClient)
	{
		s_bSaid = true;
		g_pLTClient->CPrint("DIEHARD CLIENT: per-sound volume is not implemented (sound %p, volume %u)", (void *)hSound, (unsigned)nVolume);
	}
	return hSound ? LT_OK : LT_INVALIDPARAMS;
}

// NOLF's game client shell owns these three, and it is not compiled, so Die Hard's code sets them here
class CGameClientShell;
CGameClientShell *g_pGameClientShell = LTNULL;
HWND g_hMainWnd = 0;
WNDPROC g_pfnMainWndProc = 0;


// SoundMAX.dll's exports, which Die Hard's footstep synthesizer imports. Jupiter has no such library,
// so every call fails and the footsteps are silent. Said once.
static int DHPort_NoSoundMAX(const char *szName)
{
	static bool s_bSaid = false;
	if (!s_bSaid && g_pLTClient)
	{
		s_bSaid = true;
		g_pLTClient->CPrint("DIEHARD CLIENT: SoundMAX footsteps are not implemented (%s)", szName);
	}
	return 1;
}
extern "C"
{
int SoundMAX_30(void *, void *)							{ return DHPort_NoSoundMAX("SoundMAX_30"); }
int SoundMAX_4(void *, uint32 *)						{ return DHPort_NoSoundMAX("SoundMAX_4"); }
int SoundMAX_2(uint32 *, uint32 *)						{ return DHPort_NoSoundMAX("SoundMAX_2"); }
int SoundMAX_6(uint32)									{ return DHPort_NoSoundMAX("SoundMAX_6"); }
int SoundMAX_50()										{ return DHPort_NoSoundMAX("SoundMAX_50"); }
int SoundMAX_31(uint32, char *, char *)					{ return DHPort_NoSoundMAX("SoundMAX_31"); }
int SoundMAX_44(uint32, int, uint32, char *)			{ return DHPort_NoSoundMAX("SoundMAX_44"); }
int SoundMAX_18(uint32, int, char *, uint32 *)			{ return DHPort_NoSoundMAX("SoundMAX_18"); }
int SoundMAX_41(uint32, int, uint32, char *)			{ return DHPort_NoSoundMAX("SoundMAX_41"); }
int SoundMAX_49(uint32, int)							{ return DHPort_NoSoundMAX("SoundMAX_49"); }
int SoundMAX_67(uint32, int, uint32, double)			{ return DHPort_NoSoundMAX("SoundMAX_67"); }
}

// CSFXMgr::CreateSFX's port gate, which declines no effect
LTBOOL DHPort_NoSFX(uint8 nId)
{
	return LTFALSE;
}

class CDHGlueShell : public IClientShellStub
{
public:
	declare_interface(CDHGlueShell);

	// The engine is up, so Die Hard's shell is created and initialized now
	virtual LTRESULT OnEngineInitialized(RMode *pMode, LTGUID *pAppGuid)
	{
		g_pDHLTClient = static_cast<CDHLTClient *>(static_cast<CLTClient *>(g_pLTClient));
		s_pDHShell = CreateClientShell(g_pDHLTClient);
		if (!s_pDHShell)
		{
			g_pLTClient->CPrint("DIEHARD CLIENT: CreateClientShell failed");
			return LT_ERROR;
		}
		return s_pDHShell->OnEngineInitialized(pMode, pAppGuid);
	}
	virtual void OnEngineTerm()
	{
		if (!s_pDHShell)
			return;
		DH_LoadCountEnd();
		s_pDHShell->OnEngineTerm();
		DeleteClientShell(s_pDHShell);
		s_pDHShell = LTNULL;
		// The settings object's destructor saved here, at the module's unload.
		// On Linux the module outlives the engine's console, so the save runs now.
		DieHard_SaveSettingsAtTerm();
	}

	// Every other hook, unchanged, to Die Hard's shell once it exists
#define DH_FWD(call) { if (s_pDHShell) s_pDHShell->call; }
#define DH_FWDR(call, r) { return s_pDHShell ? s_pDHShell->call : (r); }
	virtual void OnCommandOn(int command)							DH_FWD(OnCommandOn(command))
	virtual void OnCommandOff(int command)							DH_FWD(OnCommandOff(command))
	// The engine's key down, a Win32 virtual key code, goes to the shell and to the window procedure
	virtual void OnKeyDown(int key, int rep)
	{
		if (!s_pDHShell)
			return;
		s_pDHShell->OnKeyDown(key, rep);
		DieHard_HookedWindowProc(0, WM_KEYDOWN, (WPARAM)key, (LPARAM)rep);
	}
	virtual void OnKeyUp(int key)									DH_FWD(OnKeyUp(key))
	virtual void OnMessage(ILTMessage_Read *pMessage)				DH_FWD(OnMessage(pMessage))
	virtual void OnModelKey(HLOCALOBJ hObj, ArgList *pArgs)			DH_FWD(OnModelKey(hObj, pArgs))
	virtual void PreLoadWorld(const char *pWorldName)				DH_FWD(PreLoadWorld(pWorldName))
	virtual void OnEnterWorld()										DH_FWD(OnEnterWorld())
	virtual void OnExitWorld()										DH_FWD(OnExitWorld())
	virtual void SpecialEffectNotify(HLOCALOBJ hObj, ILTMessage_Read *pMessage)	DH_FWD(SpecialEffectNotify(hObj, pMessage))
	virtual void OnObjectRemove(HLOCALOBJ hObj)						DH_FWD(OnObjectRemove(hObj))
	virtual void PreUpdate()										DH_FWD(PreUpdate())
	virtual void Update()
	{
		if (!s_pDHShell)
			return;
		s_pDHShell->Update();
	}
	virtual void PostUpdate()										DH_FWD(PostUpdate())
	// The mouse, as the window procedure's WM_ messages.
	// A second click within the double click time is a double click, as for a CS_DBLCLKS window class.
	virtual void HandleEvent(SDL_Event e)
	{
		if (!s_pDHShell)
			return;
		s_pDHShell->HandleEvent(e);
		switch (e.type)
		{
			case SDL_MOUSEMOTION:
				DH_Deliver(WM_MOUSEMOVE, 0, e.motion.x, e.motion.y);
				break;
			case SDL_MOUSEBUTTONDOWN:
				if (e.button.button == SDL_BUTTON_LEFT)
					DH_Deliver(e.button.clicks == 2 ? WM_LBUTTONDBLCLK : WM_LBUTTONDOWN, 0, e.button.x, e.button.y);
				else if (e.button.button == SDL_BUTTON_RIGHT)
					DH_Deliver(e.button.clicks == 2 ? WM_RBUTTONDBLCLK : WM_RBUTTONDOWN, 0, e.button.x, e.button.y);
				break;
			case SDL_MOUSEBUTTONUP:
				if (e.button.button == SDL_BUTTON_LEFT)
					DH_Deliver(WM_LBUTTONUP, 0, e.button.x, e.button.y);
				else if (e.button.button == SDL_BUTTON_RIGHT)
					DH_Deliver(WM_RBUTTONUP, 0, e.button.x, e.button.y);
				break;
			default:
				break;
		}
	}
	virtual LTRESULT OnObjectMove(HLOCALOBJ hObj, bool bTeleport, LTVector *pNewPos)	DH_FWDR(OnObjectMove(hObj, bTeleport, pNewPos), LT_OK)
	virtual LTRESULT OnObjectRotate(HLOCALOBJ hObj, bool bTeleport, LTRotation *pNewRot)	DH_FWDR(OnObjectRotate(hObj, bTeleport, pNewRot), LT_OK)
	virtual void OnEvent(uint32 dwEventID, uint32 dwParam)			DH_FWD(OnEvent(dwEventID, dwParam))
	virtual LTRESULT OnTouchNotify(HOBJECT hMain, CollisionInfo *pInfo, float forceMag)	DH_FWDR(OnTouchNotify(hMain, pInfo, forceMag), LT_OK)
	virtual void SRand()											DH_FWD(SRand())
	virtual void OnPlaySound(PlaySoundInfo *pPlaySoundInfo)			DH_FWD(OnPlaySound(pPlaySoundInfo))
	virtual void OnConsolePrint(CConsolePrintData *pData)			DH_FWD(OnConsolePrint(pData))
	virtual LTRESULT ProcessPacket(ILTMessage_Read *pMsg, uint8 senderAddr[4], uint16 senderPort)	DH_FWDR(ProcessPacket(pMsg, senderAddr, senderPort), LT_OK)
	virtual void OnLockRenderer()									DH_FWD(OnLockRenderer())
	virtual void OnUnLockRenderer()									DH_FWD(OnUnLockRenderer())
#undef DH_FWD
#undef DH_FWDR
};

define_interface(CDHGlueShell, IClientShell);
