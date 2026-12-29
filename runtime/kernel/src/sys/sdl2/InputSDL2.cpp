#include "bdefs.h"
#include "input.h"
#include <SDL.h>
#ifdef WIN32
#include "dsys_interface.h"
#include "dinput.h"
#else
#include "linuxdsys.h"
#endif
#include "sdl2_scancode_to_dinput.h"
#include "concommand.h"
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

#define SPECIAL_MOUSEX	-50000
#define SPECIAL_MOUSEY	-50001
#define SPECIAL_MOUSECLICK_LEFT	 -50002
#define SPECIAL_MOUSECLICK_RIGHT -50003
#define SPECIAL_MOUSEWHEEL_UP	 -50004
#define SPECIAL_MOUSEWHEEL_DOWN -50005
#define SPECIAL_MOUSECLICK_MIDDLE -50006

struct SDL2Key
{
	const char *m_pName;
	SDL_Keycode key;
	float m_Scale;
};

struct ISAction
{
	char m_Name[100];
	int m_Code;
	ISAction *m_pNext;
};

struct ISBinding
{
	char m_deviceName[32];
	// The trigger name the binding was made with, reported as strRealName
	char m_realName[INPUTNAME_LEN];
	float m_ranges[2];
	SDL2Key *m_pKey;
	ISAction *m_pAction;
	ISBinding *m_pNext;
};


std::unordered_map<std::string, ISAction*> g_sdl2_actions;
std::vector<ISBinding*> g_sdl2_bindings;

int g_key_state[SDL_NUM_SCANCODES];
int g_click_state[3];
int g_mousewheel;

SDL2Key g_Keys[] =
{
	"X-axis", SPECIAL_MOUSEX, 1.0f,
	"Y-axis", SPECIAL_MOUSEY, 1.0f,

	"Button 0", SPECIAL_MOUSECLICK_LEFT, 1.0f,
	"Button 1", SPECIAL_MOUSECLICK_RIGHT, 1.0f,

	"Mousewheel Up", SPECIAL_MOUSEWHEEL_UP, 1.0f,
	"Mousewheel Down", SPECIAL_MOUSEWHEEL_DOWN, 1.0f,

	"Left Alt", SDLK_LALT,  1.0f,
	"Right Alt", SDLK_RALT, 1.0f,

	"A", SDLK_a, 1.0f,
	"B", SDLK_b, 1.0f,
	"C", SDLK_c, 1.0f,
	"D", SDLK_d, 1.0f,
	"E", SDLK_e, 1.0f,
	"F", SDLK_f, 1.0f,
	"G", SDLK_g, 1.0f,
	"H", SDLK_h, 1.0f,
	"I", SDLK_i, 1.0f,
	"J", SDLK_j, 1.0f,
	"K", SDLK_k, 1.0f,
	"L", SDLK_l, 1.0f,
	"M", SDLK_m, 1.0f,
	"N", SDLK_n, 1.0f,
	"O", SDLK_o, 1.0f,
	"P", SDLK_p, 1.0f,
	"Q", SDLK_q, 1.0f,
	"R", SDLK_r, 1.0f,
	"S", SDLK_s, 1.0f,
	"T", SDLK_t, 1.0f,
	"U", SDLK_u, 1.0f,
	"V", SDLK_v, 1.0f,
	"W", SDLK_w, 1.0f,
	"X", SDLK_x, 1.0f,
	"Y", SDLK_y, 1.0f,
	"Z", SDLK_z, 1.0f,

	"1", SDLK_1, 1.0f,
	"2", SDLK_2, 1.0f,
	"3", SDLK_3, 1.0f,
	"4", SDLK_4, 1.0f,
	"5", SDLK_5, 1.0f,
	"6", SDLK_6, 1.0f,
	"7", SDLK_7, 1.0f,
	"8", SDLK_8, 1.0f,
	"9", SDLK_9, 1.0f,
	"0", SDLK_0, 1.0f,

	"F1", SDLK_F1, 1.0f,
	"F2", SDLK_F2, 1.0f,
	"F3", SDLK_F3, 1.0f,
	"F4", SDLK_F4, 1.0f,
	"F5", SDLK_F5, 1.0f,
	"F6", SDLK_F6, 1.0f,
	"F7", SDLK_F7, 1.0f,
	"F8", SDLK_F8, 1.0f,
	"F9", SDLK_F9, 1.0f,
	"F10", SDLK_F10, 1.0f,
	"F11", SDLK_F11, 1.0f,
	"F12", SDLK_F12, 1.0f,

	// "Numpad 1", VK_NUMPAD1, DIK_NUMPAD1, 1.0f,
	// "Numpad 2", VK_NUMPAD2, DIK_NUMPAD2, 1.0f,
	// "Numpad 3", VK_NUMPAD3, DIK_NUMPAD3, 1.0f,
	// "Numpad 4", VK_NUMPAD4, DIK_NUMPAD4, 1.0f,
	// "Numpad 5", VK_NUMPAD5, DIK_NUMPAD5, 1.0f,
	// "Numpad 6", VK_NUMPAD6, DIK_NUMPAD6, 1.0f,
	// "Numpad 7", VK_NUMPAD7, DIK_NUMPAD7, 1.0f,
	// "Numpad 8", VK_NUMPAD8, DIK_NUMPAD8, 1.0f,
	// "Numpad 9", VK_NUMPAD9, DIK_NUMPAD9, 1.0f,
	// "Numpad +", VK_ADD, DIK_ADD, 1.0f,
	// "Numpad -", VK_SUBTRACT, DIK_SUBTRACT, 1.0f,
	// "Numpad *", VK_MULTIPLY, DIK_MULTIPLY, 1.0f,
	// "Numpad /", VK_DIVIDE, DIK_DIVIDE, 1.0f,

	"Up Arrow", SDLK_UP, 1.0f,
	"Left Arrow", SDLK_LEFT, 1.0f,
	"Down Arrow", SDLK_DOWN, 1.0f,
	"Right Arrow", SDLK_RIGHT, 1.0f,
	// "PgUp", VK_PRIOR, DIK_PRIOR, 1.0f,
	// "PgDn", VK_NEXT, DIK_NEXT, 1.0f,
	// "Home", VK_HOME, DIK_HOME, 1.0f,
	// "End", VK_END, DIK_END, 1.0f,

	"Backspace", SDLK_BACKSPACE, 1.0f,
	"Tab", SDLK_TAB, 1.0f,
	"Enter", SDLK_RETURN, 1.0f,
	"Left Ctrl", SDLK_LCTRL, 1.0f,
	"Right Ctrl", SDLK_RCTRL, 1.0f,
	"Left Shift", SDLK_LSHIFT, 1.0f,
	"Right Shift", SDLK_RSHIFT, 1.0f,
	"Space", SDLK_SPACE, 1.0f,
	"CapsLock", SDLK_CAPSLOCK, 1.0f,
	"Delete", SDLK_DELETE, 1.0f,

	"Minus", SDLK_MINUS, 1.0f,
	"Equals", SDLK_EQUALS, 1.0f,
	"LBracket", SDLK_LEFTBRACKET, 1.0f,
	"RBracket", SDLK_RIGHTBRACKET, 1.0f,
	"Backslash", SDLK_BACKSLASH, 1.0f,
	"Semicolon", SDLK_SEMICOLON, 1.0f,
	"Apostrophe", SDLK_QUOTE, 1.0f,
	"Grave", SDLK_BACKQUOTE, 1.0f,
	"Comma", SDLK_COMMA, 1.0f,
	"Period", SDLK_PERIOD, 1.0f,
	"Slash", SDLK_SLASH, 1.0f,

	"Insert", SDLK_INSERT, 1.0f,
	"Home", SDLK_HOME, 1.0f,
	"End", SDLK_END, 1.0f,
	"PgUp", SDLK_PAGEUP, 1.0f,
	"PgDn", SDLK_PAGEDOWN, 1.0f,

	"Numpad 0", SDLK_KP_0, 1.0f,
	"Numpad 1", SDLK_KP_1, 1.0f,
	"Numpad 2", SDLK_KP_2, 1.0f,
	"Numpad 3", SDLK_KP_3, 1.0f,
	"Numpad 4", SDLK_KP_4, 1.0f,
	"Numpad 5", SDLK_KP_5, 1.0f,
	"Numpad 6", SDLK_KP_6, 1.0f,
	"Numpad 7", SDLK_KP_7, 1.0f,
	"Numpad 8", SDLK_KP_8, 1.0f,
	"Numpad 9", SDLK_KP_9, 1.0f,
	"Numpad .", SDLK_KP_PERIOD, 1.0f,
	"Numpad +", SDLK_KP_PLUS, 1.0f,
	"Numpad -", SDLK_KP_MINUS, 1.0f,
	"Numpad *", SDLK_KP_MULTIPLY, 1.0f,
	"Numpad /", SDLK_KP_DIVIDE, 1.0f,
	"Numpad Enter", SDLK_KP_ENTER, 1.0f,

	"Button 2", SPECIAL_MOUSECLICK_MIDDLE, 1.0f,

	// Escape, DirectInput key 1. Without it "##1" fell through to the name lookup and bound the 1 key
	"Escape", SDLK_ESCAPE, 1.0f
};
#define NUM_KEYS (sizeof(g_Keys)/sizeof(g_Keys[0]))

static SDL2Key* input_sdl2_MouseButton(int nButton)
{
	switch (nButton)
	{
	case 0: return &g_Keys[2];
	case 1: return &g_Keys[3];
	case 2:
		for (uint32 i = 0; i < NUM_KEYS; ++i)
		{
			if (g_Keys[i].key == SPECIAL_MOUSECLICK_MIDDLE)
				return &g_Keys[i];
		}
		break;
	}
	return LTNULL;
}

static int SDLScanCodeToKeyNum(SDL_Scancode sc)
{
	int idx = (int)sc;
	ASSERT(idx >= 0 && idx < SDL_NUM_SCANCODES);
	return scanCodeToKeyNum[idx];
}

/*
    Game controllers

    This backend is the only input manager on every platform, so a game
    controller is read here through SDL's game-controller layer, which gives
    every Xbox, PlayStation and Switch pad the same layout and handles
    plugging in and out.

    It is presented the way DirectInput presented an Xbox pad, so the 1998
    joystick code, menus and config files work unchanged:

      - one device, "##joystick", also named "Joystick 1" and "##gamepad",
        which exists whether or not a pad is plugged in, so bindings survive
        unplugging and a pad plugged in mid-game starts working;
      - DirectInput's object names: X-axis and Y-axis for the left stick,
        Rx-axis and Ry-axis for the right, Z-axis for both triggers together,
        Button 0..9 in XInput order (A B X Y LB RB Back Start LS RS), each
        trigger alone, the guide button and the D-pad as buttons, and the
        D-pad as POV 0;
      - DirectInput's numbers: axes run 0..65535 centered at 32768, a POV
        reads hundredths of a degree and 65535 at rest, rangescale maps an
        axis as input_ScaleTrigger does, a range given high to low is
        swapped, and an action whose code is -10000 or below adds the axis
        into a console variable of its own name, reset every frame.

    The D-pad, left stick, A, B and Start also drive the menus as key
    presses, and the bumpers and Back can; see input_sdl2_PadMenuKeys.
*/
#define SPECIAL_PAD_FIRST	-51000		// pad object i is SPECIAL_PAD_FIRST - i
#define PAD_AXIS_MAX		65535.0f
#define PAD_POV_CENTERED	65535.0f

enum EPadKind { PADKIND_AXIS, PADKIND_TRIGGER, PADKIND_BUTTON, PADKIND_POV };

enum
{
	PAD_LX, PAD_LY, PAD_Z, PAD_RX, PAD_RY, PAD_LT, PAD_RT,
	PAD_A, PAD_B, PAD_X, PAD_Y, PAD_LB, PAD_RB, PAD_BACK, PAD_START, PAD_LS, PAD_RS,
	PAD_GUIDE, PAD_MISC, PAD_DUP, PAD_DDOWN, PAD_DLEFT, PAD_DRIGHT,
	PAD_POV,
	PAD_NUM
};

struct PadObject
{
	const char	*m_pNames[5];		// [0] is the name reported and saved
	uint32		m_nControlType;
	EPadKind	m_eKind;
	int			m_nSDL;				// SDL_GameControllerAxis / Button, or -1
};

static const PadObject g_PadObjects[PAD_NUM] =
{
	{ { "X-axis", "X Axis", "LeftX" },						CONTROLTYPE_XAXIS,	PADKIND_AXIS,	 SDL_CONTROLLER_AXIS_LEFTX },
	{ { "Y-axis", "Y Axis", "LeftY" },						CONTROLTYPE_YAXIS,	PADKIND_AXIS,	 SDL_CONTROLLER_AXIS_LEFTY },
	{ { "Z-axis", "Z Axis" },								CONTROLTYPE_ZAXIS,	PADKIND_AXIS,	 -1 },
	{ { "Rx-axis", "X Rotation", "U-axis", "RightX" },		CONTROLTYPE_RXAXIS,	PADKIND_AXIS,	 SDL_CONTROLLER_AXIS_RIGHTX },
	{ { "Ry-axis", "Y Rotation", "V-axis", "RightY" },		CONTROLTYPE_RYAXIS,	PADKIND_AXIS,	 SDL_CONTROLLER_AXIS_RIGHTY },
	{ { "Left Trigger", "LT" },								CONTROLTYPE_SLIDER,	PADKIND_TRIGGER, SDL_CONTROLLER_AXIS_TRIGGERLEFT },
	{ { "Right Trigger", "RT" },							CONTROLTYPE_SLIDER,	PADKIND_TRIGGER, SDL_CONTROLLER_AXIS_TRIGGERRIGHT },
	{ { "Button 0", "A Button" },							CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_A },
	{ { "Button 1", "B Button" },							CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_B },
	{ { "Button 2", "X Button" },							CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_X },
	{ { "Button 3", "Y Button" },							CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_Y },
	{ { "Button 4", "Left Shoulder", "LB" },				CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_LEFTSHOULDER },
	{ { "Button 5", "Right Shoulder", "RB" },				CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_RIGHTSHOULDER },
	{ { "Button 6", "Back" },								CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_BACK },
	{ { "Button 7", "Start" },								CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_START },
	{ { "Button 8", "Left Stick" },							CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_LEFTSTICK },
	{ { "Button 9", "Right Stick" },						CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_RIGHTSTICK },
	{ { "Button 10", "Guide" },								CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_GUIDE },
	{ { "Button 11", "Misc" },								CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 -1 },
	{ { "Button 12", "DPad Up" },							CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_DPAD_UP },
	{ { "Button 13", "DPad Down" },							CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_DPAD_DOWN },
	{ { "Button 14", "DPad Left" },							CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_DPAD_LEFT },
	{ { "Button 15", "DPad Right" },						CONTROLTYPE_BUTTON,	PADKIND_BUTTON,	 SDL_CONTROLLER_BUTTON_DPAD_RIGHT },
	{ { "POV 0", "Hat Switch", "D-Pad" },					CONTROLTYPE_POV,	PADKIND_POV,	 -1 },
};

// The binding table's handle on each pad object.  m_Scale is the "scale"
// half of DirectInput's trigger scaling; the range scale is below.
static SDL2Key g_PadKeys[PAD_NUM];

// DirectInput's per-trigger range scale for an axis whose data runs
// 0..65535.  The values are kept as given so they can be saved.
struct PadRangeScale
{
	bool	m_bSet;
	float	m_fMin, m_fMax, m_fPreCenter;
	float	m_fMult, m_fOffset;
	float	m_fMultLo, m_fOffsetLo, m_fMultHi, m_fOffsetHi, m_fCenter;
};
static PadRangeScale g_PadRange[PAD_NUM];

static ConsoleState		*g_pPadConsole = LTNULL;
static SDL_GameController *g_pPad = LTNULL;
static float			g_PadRaw[PAD_NUM];		// this frame, in DirectInput units
static bool				g_bPadLatched = false;	// buttons held across a menu exit
static bool				g_bPadTracking = false;
static float			g_PadTrackPrev[PAD_NUM];

extern int32 g_CV_JoystickDisable;

static int input_sdl2_PadIndex(const SDL2Key *pKey)
{
	if (pKey < &g_PadKeys[0] || pKey >= &g_PadKeys[PAD_NUM])
		return -1;
	return (int)(pKey - &g_PadKeys[0]);
}

static bool input_sdl2_IsPadDevice(const char *pDeviceName)
{
	return pDeviceName && stricmp(pDeviceName, "##joystick") == 0;
}

static SDL2Key* input_sdl2_FindPadKey(const char *pName)
{
	if (!pName)
		return LTNULL;
	if (pName[0] == '#' && pName[1] == '#')
		pName += 2;

	for (int i = 0; i < PAD_NUM; ++i)
	{
		for (int n = 0; n < 5 && g_PadObjects[i].m_pNames[n]; ++n)
		{
			if (stricmp(pName, g_PadObjects[i].m_pNames[n]) == 0)
				return &g_PadKeys[i];
		}
	}

	// "##pov 0", the hat's DirectInput index name
	if (strnicmp(pName, "pov", 3) == 0)
		return &g_PadKeys[PAD_POV];

	// "##<n>" is the object number input_sdl2_TrackDevice reports, which a binding menu can write back as the trigger
	if (isdigit((unsigned char)pName[0]))
	{
		int nPad = atoi(pName);
		if (nPad < PAD_NUM)
			return &g_PadKeys[nPad];
	}

	return LTNULL;
}

static void input_sdl2_PadSetRange(int i, float fMin, float fMax, float fPreCenter)
{
	// input_ScaleTrigger with a data range of 0..65535
	PadRangeScale &r = g_PadRange[i];
	const float fDataMin = 0.0f, fDataMax = PAD_AXIS_MAX;

	r.m_bSet = true;
	r.m_fMin = fMin;
	r.m_fMax = fMax;
	r.m_fPreCenter = fPreCenter;

	r.m_fMult = (fMin - fMax) / (fDataMin - fDataMax);
	r.m_fOffset = fMin - (r.m_fMult * fDataMin);

	if (fPreCenter != 0.0f)
	{
		float fDataCenter = ((fDataMax - fDataMin) / 2.0f) + fDataMin + fPreCenter;
		float fRangeCenter = ((fMax - fMin) / 2.0f) + fMin;

		float fHi = fDataCenter - fDataMax;
		r.m_fMultHi = (fHi != 0.0f) ? (fRangeCenter - fMax) / fHi : 1.0f;
		r.m_fOffsetHi = fRangeCenter - (r.m_fMultHi * fDataCenter);

		float fLo = fDataMin - fDataCenter;
		r.m_fMultLo = (fLo != 0.0f) ? (fMin - fRangeCenter) / fLo : 1.0f;
		r.m_fOffsetLo = fMin - (r.m_fMultLo * fDataMin);

		r.m_fCenter = fDataCenter;
	}
}

// A pad object's value as DirectInput would have handed it to a binding
static float input_sdl2_PadValue(int i)
{
	float v = g_PadRaw[i];
	const PadObject &obj = g_PadObjects[i];

	if (obj.m_eKind == PADKIND_AXIS || obj.m_eKind == PADKIND_TRIGGER)
	{
		v = LTCLAMP(v, 0.0f, PAD_AXIS_MAX);
		const PadRangeScale &r = g_PadRange[i];
		if (r.m_bSet)
		{
			if (r.m_fPreCenter != 0.0f)
				v = (v <= r.m_fCenter) ? r.m_fOffsetLo + r.m_fMultLo * v : r.m_fOffsetHi + r.m_fMultHi * v;
			else
				v = r.m_fOffset + r.m_fMult * v;
		}
	}
	if (obj.m_eKind != PADKIND_POV)
		v *= g_PadKeys[i].m_Scale;
	return v;
}

static bool input_sdl2_PadButtonHeld(int i)
{
	const PadObject &obj = g_PadObjects[i];
	if (obj.m_eKind == PADKIND_BUTTON)
		return g_PadRaw[i] != 0.0f;
	if (obj.m_eKind == PADKIND_TRIGGER)
		return g_PadRaw[i] > PAD_AXIS_MAX * 0.25f;
	return false;
}

static void input_sdl2_PadInitKeys()
{
	for (int i = 0; i < PAD_NUM; ++i)
	{
		g_PadKeys[i].m_pName = g_PadObjects[i].m_pNames[0];
		g_PadKeys[i].key = (SDL_Keycode)(SPECIAL_PAD_FIRST - i);
		g_PadKeys[i].m_Scale = 1.0f;
		memset(&g_PadRange[i], 0, sizeof(g_PadRange[i]));
	}
}

static const char* input_sdl2_PadVar(const char *pName)
{
	if (!g_pPadConsole)
		return LTNULL;
	LTCommandVar *pVar = cc_FindConsoleVar(g_pPadConsole, pName);
	return (pVar && pVar->pStringVal) ? pVar->pStringVal : LTNULL;
}

// One controller's values for every pad object but the hat, in DirectInput units
static void input_sdl2_PadRead(SDL_GameController *pPad, float *pRaw)
{
	for (int i = 0; i < PAD_NUM; ++i)
	{
		const PadObject &obj = g_PadObjects[i];
		switch (obj.m_eKind)
		{
		case PADKIND_AXIS:
			if (obj.m_nSDL >= 0)
			{
				pRaw[i] = (float)SDL_GameControllerGetAxis(pPad, (SDL_GameControllerAxis)obj.m_nSDL) + 32768.0f;
			}
			else
			{
				// DirectInput's Z for an XInput pad: the left trigger above the
				// center, the right one below it.
				float fLT = (float)SDL_GameControllerGetAxis(pPad, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
				float fRT = (float)SDL_GameControllerGetAxis(pPad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
				pRaw[i] = 32768.0f + (fLT - fRT);
			}
			break;
		case PADKIND_TRIGGER:
			pRaw[i] = (float)SDL_GameControllerGetAxis(pPad, (SDL_GameControllerAxis)obj.m_nSDL) * 2.0f;
			break;
		case PADKIND_BUTTON:
#if SDL_VERSION_ATLEAST(2, 0, 14)
			if (obj.m_nSDL < 0)
			{
				pRaw[i] = SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_MISC1) ? 1.0f : 0.0f;
				break;
			}
#else
			if (obj.m_nSDL < 0) { pRaw[i] = 0.0f; break; }
#endif
			pRaw[i] = SDL_GameControllerGetButton(pPad, (SDL_GameControllerButton)obj.m_nSDL) ? 1.0f : 0.0f;
			break;
		case PADKIND_POV:
			break;
		}
	}
}

// Opens the first game controller, closes one that went away, and reads this
// frame's values into g_PadRaw.  Answers whether a pad is there.
static bool input_sdl2_PadPoll()
{
	// No pad before input is initialized, so -noinput never reads one
	if (!g_pPadConsole)
		return false;

	if (g_CV_JoystickDisable)
	{
		if (g_pPad)
		{
			SDL_GameControllerClose(g_pPad);
			g_pPad = LTNULL;
		}
		return false;
	}

	if (g_pPad && !SDL_GameControllerGetAttached(g_pPad))
	{
		dsi_ConsolePrint("Gamepad: %s disconnected", SDL_GameControllerName(g_pPad) ? SDL_GameControllerName(g_pPad) : "controller");
		SDL_GameControllerClose(g_pPad);
		g_pPad = LTNULL;
	}

	if (!g_pPad)
	{
		// Throttled because SDL's device scan is not free
		static uint32 s_nNextScanMS = 0;
		uint32 nNow = SDL_GetTicks();
		if (nNow >= s_nNextScanMS)
		{
			s_nNextScanMS = nNow + 1000;
			for (int i = 0; i < SDL_NumJoysticks(); ++i)
			{
				if (!SDL_IsGameController(i))
					continue;
				g_pPad = SDL_GameControllerOpen(i);
				if (g_pPad)
				{
					dsi_ConsolePrint("Gamepad: %s connected", SDL_GameControllerName(g_pPad) ? SDL_GameControllerName(g_pPad) : "controller");
					break;
				}
			}
		}
		if (!g_pPad)
			return false;
	}

	input_sdl2_PadRead(g_pPad, g_PadRaw);

	// The hat, from the D-pad buttons: 0 up, 9000 right, 18000 down, 27000
	// left, the diagonals between, 65535 at rest
	{
		int x = (g_PadRaw[PAD_DRIGHT] != 0.0f) - (g_PadRaw[PAD_DLEFT] != 0.0f);
		int y = (g_PadRaw[PAD_DDOWN] != 0.0f) - (g_PadRaw[PAD_DUP] != 0.0f);
		static const float kPov[3][3] =
		{
			{ 31500.0f,  0.0f,             4500.0f },		// up-left, up, up-right
			{ 27000.0f,  PAD_POV_CENTERED, 9000.0f },		// left, rest, right
			{ 22500.0f, 18000.0f,         13500.0f },		// down-left, down, down-right
		};
		g_PadRaw[PAD_POV] = kPov[y + 1][x + 1];
	}

	if (g_bPadLatched)
	{
		bool bAny = false;
		for (int i = 0; i < PAD_NUM; ++i)
			bAny = bAny || input_sdl2_PadButtonHeld(i);
		if (!bAny)
			g_bPadLatched = false;
	}

	return true;
}

// One pad binding's contribution to a frame, by DirectInput's rules for an
// absolute axis, a push button and a POV
static void input_sdl2_PadBinding(ISBinding *pBinding, int iPad, uint8 *pActionsOn,
	float axisOffsets[3], std::unordered_map<ISAction*, float> &convars)
{
	const PadObject &obj = g_PadObjects[iPad];
	int nCode = pBinding->m_pAction->m_Code;

	// A button still held from the menu press that closed the menu does not
	// reach the game until it is let go
	if (g_bPadLatched && (obj.m_eKind == PADKIND_BUTTON || obj.m_eKind == PADKIND_TRIGGER))
		return;

	float v = input_sdl2_PadValue(iPad);
	bool bRange = pBinding->m_ranges[0] != 0.0f || pBinding->m_ranges[1] != 0.0f;

	if (obj.m_eKind == PADKIND_BUTTON)
	{
		if (nCode >= 0 && g_PadRaw[iPad] != 0.0f)
			pActionsOn[nCode] |= 1;
		return;
	}

	// A trigger alone bound with no range is a button, on past a quarter of
	// its pull.  DirectInput never turns on a 0 to 0 range on an axis, and
	// NOLF2 binds every control that way.  The triggers alone are this
	// backend's own controls, so no 1998 config binds them.
	if (obj.m_eKind == PADKIND_TRIGGER && !bRange && nCode >= 0)
	{
		if (g_PadRaw[iPad] > PAD_AXIS_MAX * 0.25f)
			pActionsOn[nCode] |= 1;
		return;
	}

	if (nCode <= -10000)
	{
		convars[pBinding->m_pAction] += v;
		return;
	}
	if (nCode < 0)
	{
		if (obj.m_eKind != PADKIND_POV && nCode >= -3)
			axisOffsets[-nCode - 1] += v;
		return;
	}
	if (bRange && v >= pBinding->m_ranges[0] && v <= pBinding->m_ranges[1])
		pActionsOn[nCode] |= 1;
}

SDL2Key* input_sdl2_FindKey(const char *pName, const char* deviceName, float rangelow, float rangehigh)
{
	uint32 i;
	int testCode;
	int dik;
	SDL_Scancode scancode;

	// The joystick's triggers are the pad's and never fall through to the
	// keyboard and mouse names below, which would bind the mouse
	if (input_sdl2_IsPadDevice(deviceName))
		return input_sdl2_FindPadKey(pName);

	if (stricmp(deviceName, "##mouse") == 0)
	{
		const char *pBare = (pName[0] == '#' && pName[1] == '#') ? pName + 2 : pName;
		// "##2" is the wheel too, because DirectInput's mouse objects are X 0, Y 1, Z 2 and the buttons 3, 4, 5
		if (stricmp(pBare, "z-axis") == 0 || stricmp(pBare, "wheel") == 0 ||
			(pBare != pName && strcmp(pBare, "2") == 0))
		{
			if (rangelow > 0.0f && rangehigh > 0.0f) return &g_Keys[4];
			if (rangelow < 0.0f && rangehigh < 0.0f) return &g_Keys[5];
			return LTNULL;
		}
	}

	if(strlen(pName) > 2 && pName[0] == '#' && pName[1] == '#')
	{
		pName += 2;

		if(stricmp(pName, "x-axis") == 0)
		{
			return &g_Keys[0];
		}
		if(stricmp(pName, "y-axis") == 0)
		{
			return &g_Keys[1];
		}
		// The mouse's axes by DirectInput object number
		if(!strcmp(pName, "0") && !stricmp(deviceName, "##mouse"))
		{
			return &g_Keys[0];
		}
		if(!strcmp(pName, "1") && !stricmp(deviceName, "##mouse"))
		{
			return &g_Keys[1];
		}
		if(!strcmp(pName, "3") && !stricmp(deviceName, "##mouse"))
		{
			return &g_Keys[2];
		}
		if(!strcmp(pName, "4") && !stricmp(deviceName, "##mouse"))
		{
			return &g_Keys[3];
		}
		if(!strcmp(pName, "5") && !stricmp(deviceName, "##mouse"))
		{
			return input_sdl2_MouseButton(2);
		}

		if(isdigit((unsigned char)pName[0]))
		{
			testCode = atoi(pName);
			for(i=0; i < NUM_KEYS; i++)
			{
				scancode = SDL_GetScancodeFromKey(g_Keys[i].key);
				dik = SDLScanCodeToKeyNum(scancode);

				// dik 0 means the entry has no DirectInput number (the mouse keys). Never match on it
				if(dik != 0 && dik == testCode)
				{
					return &g_Keys[i];
				}
			}

			// A number is a key number and never a key's name
			return LTNULL;
		}

		// Fall below where it looks without the ##.
	}

	for(i=0; i < NUM_KEYS; i++)
	{
		if(stricmp(pName, g_Keys[i].m_pName) == 0)
		{
			return &g_Keys[i];
		}
	}

	return LTNULL;
}

ISAction* input_sdl2_FindAction(const char *pName)
{
	std::string tmp{pName};
	if (g_sdl2_actions.find(tmp) != g_sdl2_actions.end())
		return g_sdl2_actions.at(tmp);

	return nullptr;
}


bool input_sdl2_init(InputMgr *pMgr, ConsoleState *pState)
{
	size_t i;
	for (i = 0; i < SDL_NUM_SCANCODES; i++)
	{
		g_key_state[i] = 0;
	}
	g_click_state[0] = g_click_state[1] = 0;
	g_mousewheel = 0;

	g_pPadConsole = pState;
	input_sdl2_PadInitKeys();
	return true;
}

void input_sdl2_term(InputMgr *pMgr)
{
	for (auto &bind : g_sdl2_bindings)
		dfree(bind);

	for(auto &act : g_sdl2_actions)
		dfree(act.second);

	g_sdl2_bindings.clear();
	g_sdl2_actions.clear();

	if (g_pPad)
	{
		SDL_GameControllerClose(g_pPad);
		g_pPad = LTNULL;
	}
}

bool input_sdl2_IsInitted(InputMgr *pMgr)
{
	return true;
}

void input_sdl2_ListDevices(InputMgr *pMgr)
{
	dsi_ConsolePrint("SIMULATED INPUT ------------------");
	dsi_ConsolePrint("Devices: ##keyboard, ##mouse, ##joystick");
	dsi_ConsolePrint("- ##joystick: %s", g_pPad && SDL_GameControllerName(g_pPad) ? SDL_GameControllerName(g_pPad) : "no game controller connected");
}

long input_sdl2_PlayJoystickEffect(InputMgr *pMgr, const char* strEffectName, float x, float y)
{
	return 0;
}

void input_sdl2_ReadInput(InputMgr *pMgr, uint8 *pActionsOn, float axisOffsets[3], void* keyDowns, int* mouseclick, int* mouserel, int mousewheel)
{
	SDL_Keycode* downs = (SDL_Keycode*)keyDowns;
	memcpy(g_key_state, keyDowns, sizeof(int) * SDL_NUM_SCANCODES);
	memcpy(g_click_state, mouseclick, sizeof(int) * 3);
	g_mousewheel = mousewheel;

	axisOffsets[0] = axisOffsets[1] = axisOffsets[2] = 0.0f;

	// The pad's console variable actions are written from zero every frame,
	// so a stick let go reads 0
	std::unordered_map<ISAction*, float> padConvars;
	bool bPad = input_sdl2_PadPoll();

	// PadConnected says whether a pad is attached now, because the joystick
	// device is reported either way.  Never saved, and absent under -noinput.
	static int s_nPadConnected = -1;
	if (g_pPadConsole && (bPad ? 1 : 0) != s_nPadConnected)
	{
		s_nPadConnected = bPad ? 1 : 0;
		cc_SetConsoleVariable(g_pPadConsole, "PadConnected", bPad ? "1" : "0");
	}

	for (auto &pBinding: g_sdl2_bindings)
	{
		float value = 0.0f;

		int iPad = input_sdl2_PadIndex(pBinding->m_pKey);
		if (iPad >= 0)
		{
			if (pBinding->m_pAction->m_Code <= -10000)
				padConvars[pBinding->m_pAction] += 0.0f;
			if (bPad)
				input_sdl2_PadBinding(pBinding, iPad, pActionsOn, axisOffsets, padConvars);
			continue;
		}

		switch(pBinding->m_pKey->key)
		{
		case SPECIAL_MOUSEX:
			value = float(mouserel[0]) * pBinding->m_pKey->m_Scale;
			break;
		case SPECIAL_MOUSEY:
			value = float(mouserel[1]) * pBinding->m_pKey->m_Scale;
			break;
		case SPECIAL_MOUSECLICK_LEFT:
			if(mouseclick[0])
				value = 1.0f;
			break;
		case SPECIAL_MOUSECLICK_RIGHT:
			if(mouseclick[1])
				value = 1.0f;
			break;
		case SPECIAL_MOUSECLICK_MIDDLE:
			if(mouseclick[2])
				value = 1.0f;
			break;
		case SPECIAL_MOUSEWHEEL_UP:
			if(mousewheel > 0)
				value = 1.0f;
			break;
		case SPECIAL_MOUSEWHEEL_DOWN:
			if(mousewheel < 0)
				value = 1.0f;
			break;
		default:
			auto scancode = SDL_GetScancodeFromKey(pBinding->m_pKey->key);
			if(downs[scancode] == 1)
			{
				value = 1.0f;
			}
			break;
		}

		switch(pBinding->m_pAction->m_Code)
		{
		case -1:
			axisOffsets[0] += value;
			break;
		case -2:
			axisOffsets[1] += value;
			break;
		case -3:
			axisOffsets[2] += value;
			break;
		default:
			// A code of -10000 or below names a console variable, not a slot
			if (pBinding->m_pAction->m_Code >= 0)
				pActionsOn[pBinding->m_pAction->m_Code] |= (uint8)value;
			break;

		}
	}

	for (auto &cv : padConvars)
	{
		if (!g_pPadConsole)
			break;
		char szValue[32];
		LTSNPrintF(szValue, sizeof(szValue), "%f", (double)cv.second);
		cc_SetConsoleVariable(g_pPadConsole, cv.first->m_Name, szValue);
	}
}

bool input_sdl2_FlushInputBuffers(InputMgr *pMgr)
{
	return true;
}

LTRESULT input_sdl2_ClearInput()
{
	return LT_OK;
}

void input_sdl2_AddAction(InputMgr *pMgr, const char *pActionName, int actionCode)
{
	ISAction *pAction = input_sdl2_FindAction(pActionName);

	if(pAction)
		return;

	LT_MEM_TRACK_ALLOC(pAction = (ISAction*)dalloc(sizeof(ISAction)),LT_MEM_TYPE_INPUT);
	LTStrCpy(pAction->m_Name, pActionName, sizeof(pAction->m_Name));
	pAction->m_Code = actionCode;
	pAction->m_pNext = nullptr;
	g_sdl2_actions[pActionName] = pAction;
}

bool input_sdl2_EnableDevice(InputMgr *pMgr, const char *pDeviceName)
{
	return true;
}

/*
    Device names in the '##' spelling

    LT1 wrote 'Keyboard", 'Mouse' and 'Joystick', and Jupiter compares against "##keyboard" and so on.
    An LT1 spelling works in game but is invisible to the menus and dropped from autoexec.cfg.
    Converting it where the name is stored fixes every consumer, and both spellings still load.
*/
static const char *input_sdl2_CanonicalDeviceName(const char *pDeviceName)
{
	if (!pDeviceName)
		return pDeviceName;

	// The pad answers to every name a game has used for a joystick, including
	// DirectInput's "Joystick 1" that LT1 configs bind
	if (stricmp(pDeviceName, "##gamepad") == 0 || stricmp(pDeviceName, "gamepad") == 0 ||
		strnicmp(pDeviceName, "joystick", 8) == 0)
		return "##joystick";

	// Already in the '##' spelling or a device this doesn't know
	if (pDeviceName[0] == '#' && pDeviceName[1] == '#')
		return pDeviceName;

	if (stricmp(pDeviceName, "keyboard") == 0)
		return "##keyboard";
	if (stricmp(pDeviceName, "mouse") == 0)
		return "##mouse";
	if (stricmp(pDeviceName, "joystick") == 0)
		return "##joystick";

	return pDeviceName;
}

bool input_sdl2_ClearBindings(InputMgr *pMgr, const char *pDeviceName, const char *pTriggerName)
{
	if (!pDeviceName || !pTriggerName)
		return false;

	pDeviceName = input_sdl2_CanonicalDeviceName(pDeviceName);

	// Which keys the trigger stands for.
	// Only the wheel needs two since a clear carries no range to pick up or down
	const char *pBare = pTriggerName;
	if (pBare[0] == '#' && pBare[1] == '#')
		pBare += 2;

	SDL2Key *pKeys[2] = { LTNULL, LTNULL };

	// "##2" is the wheel too, as in FindKey
	if (stricmp(pBare, "z-axis") == 0 || stricmp(pBare, "wheel") == 0 ||
		(pBare != pTriggerName && strcmp(pBare, "2") == 0 && stricmp(pDeviceName, "##mouse") == 0))
	{
		pKeys[0] = input_sdl2_FindKey(pTriggerName, pDeviceName,  1.0f,  1.0f);
		pKeys[1] = input_sdl2_FindKey(pTriggerName, pDeviceName, -1.0f, -1.0f);
	}
	else
	{
		pKeys[0] = input_sdl2_FindKey(pTriggerName, pDeviceName, 0.0f, 0.0f);
	}

	if (!pKeys[0] && !pKeys[1])
		return false;

	for (auto it = g_sdl2_bindings.begin(); it != g_sdl2_bindings.end(); )
	{
		ISBinding *pBinding = *it;

		bool bSameKey = pBinding &&
			((pKeys[0] && pBinding->m_pKey == pKeys[0]) ||
			 (pKeys[1] && pBinding->m_pKey == pKeys[1]));

		if (bSameKey && stricmp(pBinding->m_deviceName, pDeviceName) == 0)
		{
			dfree(pBinding);
			it = g_sdl2_bindings.erase(it);
		}
		else
		{
			++it;
		}
	}

	return true;
}

bool input_sdl2_AddBinding(InputMgr *pMgr,
	const char *pDeviceName, const char *pTriggerName, const char *pActionName,
	float rangeLow, float rangeHigh)
{
	ISBinding *pBinding, *bind_cur;
	if (strlen(pDeviceName) == 0 || strlen(pActionName) == 0)
	{
		return false;
	}

	pDeviceName = input_sdl2_CanonicalDeviceName(pDeviceName);

	ISAction *pAction = input_sdl2_FindAction(pActionName);
	if(!pAction)
		return false;

	SDL2Key *pKey = input_sdl2_FindKey(pTriggerName, pDeviceName, rangeLow, rangeHigh);
	if(!pKey)
		return false;

	// DirectInput stores a pad range low to high, and LT1 configs write the
	// negative half of an axis high to low
	if (input_sdl2_PadIndex(pKey) >= 0 && rangeLow > rangeHigh)
	{
		float fSwap = rangeLow;
		rangeLow = rangeHigh;
		rangeHigh = fSwap;
	}
	// A pad action may be on several triggers, as under DirectInput, so a pad binding is matched on its trigger as well
	bool bPadKey = input_sdl2_PadIndex(pKey) >= 0;
    auto bind = std::find_if(g_sdl2_bindings.begin(),g_sdl2_bindings.end(),
		[pAction, pDeviceName, pKey, bPadKey](auto b) {
			return b->m_pAction == pAction && !stricmp(b->m_deviceName, pDeviceName) && (!bPadKey || b->m_pKey == pKey);
		}
	);
	if (bind != g_sdl2_bindings.end())
	{
		bind_cur = *bind;
		if(bind_cur->m_pKey != pKey)
		{
			bind_cur->m_pKey = pKey;
			bind_cur->m_ranges[0] = rangeLow;
			bind_cur->m_ranges[1] = rangeHigh;
			return true;
		} else {
			bind_cur->m_ranges[0] = rangeLow;
			bind_cur->m_ranges[1] = rangeHigh;
			return true;
		}
	}

	LT_MEM_TRACK_ALLOC(pBinding = (ISBinding*)dalloc(sizeof(ISBinding)),LT_MEM_TYPE_INPUT);
	pBinding->m_pKey = pKey;
	pBinding->m_pAction = pAction;
	strcpy(pBinding->m_deviceName, pDeviceName);
	LTStrCpy(pBinding->m_realName, pTriggerName ? pTriggerName : "", sizeof(pBinding->m_realName));
	pBinding->m_ranges[0] = rangeLow;
	pBinding->m_ranges[1] = rangeHigh;

	g_sdl2_bindings.push_back(pBinding);
	return true;
}

bool input_sdl2_ScaleTrigger(InputMgr *pMgr, const char *pDeviceName, const char *pTriggerName, float scale, float fRangeScaleMin, float fRangeScaleMax, float fRangeScalePreCenterOffset )
{
	pDeviceName = input_sdl2_CanonicalDeviceName(pDeviceName);
	SDL2Key *pKey = input_sdl2_FindKey(pTriggerName, pDeviceName, fRangeScaleMin, fRangeScaleMax);

	if(pKey)
	{
		int iPad = input_sdl2_PadIndex(pKey);
		if (iPad >= 0)
		{
			// As input_ScaleTrigger, the scale is clamped and a range of 0..0
			// keeps the range scale the trigger already has
			pKey->m_Scale = LTCLAMP(scale, -500.0f, 500.0f);
			if ((fRangeScaleMin != 0.0f || fRangeScaleMax != 0.0f) &&
				(g_PadObjects[iPad].m_eKind == PADKIND_AXIS || g_PadObjects[iPad].m_eKind == PADKIND_TRIGGER))
				input_sdl2_PadSetRange(iPad, fRangeScaleMin, fRangeScaleMax, fRangeScalePreCenterOffset);
			return true;
		}
		pKey->m_Scale = scale;
		return true;
	}
	else
	{
		return false;
	}
}

void make_keyboard_binding(DeviceBinding* pBinding, ISBinding *bind)
{
	LTStrCpy( pBinding->strRealName, bind->m_realName, sizeof(pBinding->strRealName) );
	LTStrCpy( pBinding->strDeviceName, "Keyboard", sizeof(pBinding->strDeviceName) );
	LTStrCpy( pBinding->strTriggerName, bind->m_pKey->m_pName, sizeof(pBinding->strTriggerName) );
	pBinding->m_nObjectId = (uint32)bind->m_pKey->key;
}

void make_joystick_binding(DeviceBinding* pBinding, ISBinding *bind)
{
	LTStrCpy( pBinding->strRealName, bind->m_realName, sizeof(pBinding->strRealName) );
	LTStrCpy( pBinding->strDeviceName, "##joystick", sizeof(pBinding->strDeviceName) );
	LTStrCpy( pBinding->strTriggerName, bind->m_pKey->m_pName, sizeof(pBinding->strTriggerName) );
	int iPad = input_sdl2_PadIndex(bind->m_pKey);
	pBinding->m_nObjectId = (uint32)iPad;
	pBinding->pActionHead->nRangeLow = bind->m_ranges[0];
	pBinding->pActionHead->nRangeHigh = bind->m_ranges[1];

	// The trigger's scaling, as DirectInput reports it, which Blood 2's joystick menu reads back
	const PadRangeScale &r = g_PadRange[iPad];
	pBinding->nScale = bind->m_pKey->m_Scale;
	pBinding->nRangeScaleMin = r.m_bSet ? r.m_fMin : 0.0f;
	pBinding->nRangeScaleMax = r.m_bSet ? r.m_fMax : 0.0f;
	pBinding->nRangeScalePreCenterOffset = r.m_bSet ? r.m_fPreCenter : 0.0f;
}

void make_mouse_binding(DeviceBinding* pBinding, ISBinding *bind)
{
	LTStrCpy( pBinding->strRealName, bind->m_realName, sizeof(pBinding->strRealName) );
	LTStrCpy( pBinding->strDeviceName, "Mouse", sizeof(pBinding->strDeviceName) );
	LTStrCpy( pBinding->strTriggerName, bind->m_pKey->m_pName, sizeof(pBinding->strTriggerName) );
	switch (bind->m_pKey->key) {
	case SPECIAL_MOUSECLICK_LEFT:
		pBinding->m_nObjectId = 1;
		break;
	case SPECIAL_MOUSECLICK_RIGHT:
		pBinding->m_nObjectId = 2;
		break;
	case SPECIAL_MOUSECLICK_MIDDLE:
		pBinding->m_nObjectId = 5;
		break;
	case SPECIAL_MOUSEWHEEL_UP:
		pBinding->m_nObjectId = 3;
		pBinding->pActionHead->nRangeLow = bind->m_ranges[0];
		pBinding->pActionHead->nRangeHigh = bind->m_ranges[1];
		break;
	case SPECIAL_MOUSEWHEEL_DOWN:
		pBinding->m_nObjectId = 4;
		pBinding->pActionHead->nRangeLow = bind->m_ranges[0];
		pBinding->pActionHead->nRangeHigh = bind->m_ranges[1];
		break;
	}
}

DeviceBinding* input_sdl2_GetDeviceBindings ( uint32 nDevice )
{
	DeviceBinding* pBindingsHead = nullptr;

	// The keyboard, the mouse and the pad, which answers for both the joystick
	// and the gamepad device types.  Any other device has no bindings.
	bool bPadDevice = (nDevice == DEVICETYPE_JOYSTICK || nDevice == DEVICETYPE_GAMEPAD);
	if (nDevice != DEVICETYPE_MOUSE && nDevice != DEVICETYPE_KEYBOARD && !bPadDevice)
		return nullptr;

	for (auto &cur_bind: g_sdl2_bindings)
	{
		if (nDevice == DEVICETYPE_MOUSE && stricmp(cur_bind->m_deviceName, "##mouse"))
		{
			continue;
		}
		if (nDevice == DEVICETYPE_KEYBOARD && stricmp(cur_bind->m_deviceName, "##keyboard"))
		{
			continue;
		}
		if (bPadDevice && stricmp(cur_bind->m_deviceName, "##joystick"))
		{
			continue;
		}
		GameAction *Action;
		LT_MEM_TRACK_ALLOC(Action = new GameAction,LT_MEM_TYPE_INPUT);
		memset( Action, 0, sizeof(GameAction) );

		Action->nActionCode = cur_bind->m_pAction->m_Code;
		LTStrCpy( Action->strActionName, cur_bind->m_pAction->m_Name, sizeof( Action->strActionName) );

		DeviceBinding* pBinding;
		LT_MEM_TRACK_ALLOC(pBinding = new DeviceBinding,LT_MEM_TYPE_INPUT);
		if( !pBinding ) break;
		memset( pBinding, 0, sizeof(DeviceBinding) );

		LTStrCpy( pBinding->strDeviceName, "Unknown", sizeof(pBinding->strDeviceName) );
		pBinding->pActionHead = Action;
		switch(nDevice)
		{
		case DEVICETYPE_MOUSE:
			make_mouse_binding(pBinding, cur_bind);
			break;
		case DEVICETYPE_KEYBOARD:
			 make_keyboard_binding(pBinding, cur_bind);
			break;
		default:
			make_joystick_binding(pBinding, cur_bind);
			break;
		}

		pBinding->pNext = pBindingsHead;
		pBindingsHead = pBinding;
	}

	return pBindingsHead;
}

void input_sdl2_SaveBindings(FILE *fp)
{
	for( auto &pCur : g_sdl2_actions)
		fprintf(fp, "AddAction %s %d\n", pCur.second->m_Name, pCur.second->m_Code);

	fprintf(fp, "\nenabledevice \"##keyboard\"\n");

	for (auto &cur_bind: g_sdl2_bindings)
	{
		if(!stricmp(cur_bind->m_deviceName, "##keyboard"))
		{
			auto dik = SDLScanCodeToKeyNum(
				SDL_GetScancodeFromKey(cur_bind->m_pKey->key)
			);
			fprintf(fp, "rangebind \"##keyboard\" \"##%d\" %f %f \"%s\"\n",
				dik,
				cur_bind->m_ranges[0], cur_bind->m_ranges[1],
				cur_bind->m_pAction->m_Name
			);
		}
	}

	fprintf(fp, "\nenabledevice \"##mouse\"\n");
	for(auto &cur_bind: g_sdl2_bindings)
	{
		const char *axis = nullptr;
		if(stricmp(cur_bind->m_deviceName, "##mouse")) // if not mouse binding, continue
			continue;

		if (!strcmp(cur_bind->m_pAction->m_Name, "Axis1"))
		{
			axis = "x-axis";
		}
		else if (!strcmp(cur_bind->m_pAction->m_Name, "Axis2"))
		{
			axis = "y-axis";
		} else {
			switch (cur_bind->m_pKey->key) {
			case SPECIAL_MOUSECLICK_LEFT:
				axis = "3";
				break;
			case SPECIAL_MOUSECLICK_RIGHT:
				axis = "4";
				break;
			case SPECIAL_MOUSECLICK_MIDDLE:
				axis = "5";
				break;
			case SPECIAL_MOUSEWHEEL_DOWN:
			case SPECIAL_MOUSEWHEEL_UP:
				continue;
			}
		}
		if (!axis)
			continue;

		fprintf(fp, "rangebind \"##mouse\" \"##%s\" %f %f \"%s\"\n",
			axis, cur_bind->m_ranges[0], cur_bind->m_ranges[1], cur_bind->m_pAction->m_Name);
	}

	{
		char szLine[512];
		LTSNPrintF(szLine, sizeof(szLine), "rangebind \"##mouse\" \"##z-axis\"");
		bool bAny = false;
		for (auto &cur_bind : g_sdl2_bindings)
		{
			if (stricmp(cur_bind->m_deviceName, "##mouse"))
				continue;
			if (cur_bind->m_pKey->key != SPECIAL_MOUSEWHEEL_UP &&
				cur_bind->m_pKey->key != SPECIAL_MOUSEWHEEL_DOWN)
				continue;
			char szAct[160];
			LTSNPrintF(szAct, sizeof(szAct), " %f %f \"%s\"",
				cur_bind->m_ranges[0], cur_bind->m_ranges[1], cur_bind->m_pAction->m_Name);
			LTStrCat(szLine, szAct, sizeof(szLine));
			bAny = true;
		}
		if (bAny)
			fprintf(fp, "%s\n", szLine);
	}

	for(int i = 0; i < NUM_KEYS; i++)
	{
		if(!stricmp(g_Keys[i].m_pName, "x-axis"))
		{
			fprintf(fp, "scale \"##mouse\" \"##x-axis\" %f\n", g_Keys[i].m_Scale);
		}
		if(!stricmp(g_Keys[i].m_pName, "y-axis"))
		{
			fprintf(fp, "scale \"##mouse\" \"##y-axis\" %f\n", g_Keys[i].m_Scale);
		}
	}

	// The pad, one rangebind per trigger carrying every action because
	// rangebind clears the trigger first, then the scales that were set
	bool bPadHeader = false;
	for (int iPad = 0; iPad < PAD_NUM; ++iPad)
	{
		char szLine[1024];
		LTSNPrintF(szLine, sizeof(szLine), "rangebind \"##joystick\" \"%s\"", g_PadKeys[iPad].m_pName);
		bool bAny = false;
		for (auto &cur_bind : g_sdl2_bindings)
		{
			if (cur_bind->m_pKey != &g_PadKeys[iPad] || stricmp(cur_bind->m_deviceName, "##joystick"))
				continue;
			char szAct[160];
			LTSNPrintF(szAct, sizeof(szAct), " %f %f \"%s\"",
				cur_bind->m_ranges[0], cur_bind->m_ranges[1], cur_bind->m_pAction->m_Name);
			LTStrCat(szLine, szAct, sizeof(szLine));
			bAny = true;
		}
		if (!bAny)
			continue;
		if (!bPadHeader)
		{
			fprintf(fp, "\nenabledevice \"##joystick\"\n");
			bPadHeader = true;
		}
		fprintf(fp, "%s\n", szLine);
	}
	for (int iPad = 0; iPad < PAD_NUM; ++iPad)
	{
		const PadRangeScale &r = g_PadRange[iPad];
		if (!r.m_bSet && g_PadKeys[iPad].m_Scale == 1.0f)
			continue;
		fprintf(fp, "rangescale \"##joystick\" \"%s\" %f %f %f %f\n", g_PadKeys[iPad].m_pName,
			g_PadKeys[iPad].m_Scale, r.m_bSet ? r.m_fMin : 0.0f, r.m_bSet ? r.m_fMax : 0.0f,
			r.m_bSet ? r.m_fPreCenter : 0.0f);
	}
}

void input_sdl2_FreeDeviceBindings ( DeviceBinding* pBindings )
{
	DeviceBinding* pBinding = pBindings;
	while( pBinding )
	{
		GameAction* pAction = pBinding->pActionHead;
		while( pAction )
		{
			GameAction* pNext = pAction->pNext;
			delete pAction;
			pAction = pNext;
		}

		DeviceBinding* pNext = pBinding->pNext;
		delete pBinding;
		pBinding = pNext;
	}
}

// Edge state for device tracking
static int g_track_prev_key[SDL_NUM_SCANCODES];
static int g_track_prev_click[3];

bool input_sdl2_StartDeviceTrack(InputMgr *pMgr, uint32 nDeviceFlags, uint32 nBufferSize)
{
	for (size_t i = 0; i < SDL_NUM_SCANCODES; i++)
	{
		g_track_prev_key[i] = dsi_GetSDLInput((uint32)i);
	}
	for (size_t i = 0; i < 3; i++)
	{
		g_track_prev_click[i] = dsi_GetSDLMouseDown((uint32)i);
	}

	// The pad is tracked from what it holds now, and the menu keys stand down
	// meanwhile so the press being bound does not also act on the menu
	g_bPadTracking = (nDeviceFlags & (DEVICETYPE_JOYSTICK | DEVICETYPE_GAMEPAD)) != 0;
	if (g_bPadTracking)
	{
		input_sdl2_PadPoll();
		memcpy(g_PadTrackPrev, g_PadRaw, sizeof(g_PadTrackPrev));
	}
	return true;
}

// m_ControlCode is DirectInput's object number: a key's DIK code, 2 for the mouse wheel and 3, 4, 5 for the mouse buttons.
// It is the "##<n>" a rangebind takes, and some games' binding menus build the trigger from it
bool input_sdl2_TrackDevice(DeviceInput *pInputArray, uint32 *pnInOut)
{
	size_t i, j;
	uint32 cnt = 0;
	SDL_Keycode keycode;
	int found_keycode;

	for (i = 0; i < SDL_NUM_SCANCODES; i++)
	{
		if (g_key_state[i] == 1 && g_track_prev_key[i] == 0)
		{
			found_keycode = 0;
			pInputArray[cnt].m_DeviceType = DEVICETYPE_KEYBOARD;
			LTStrCpy(pInputArray[cnt].m_DeviceName, "##keyboard", sizeof(pInputArray[cnt].m_DeviceName) );
			pInputArray[cnt].m_ControlType = CONTROLTYPE_KEY;
			pInputArray[cnt].m_ControlCode = 0;
			pInputArray[cnt].m_nObjectId = i;
			pInputArray[cnt].m_InputValue = 1;
			for (j = 0; j < NUM_KEYS; j++)
			{
				keycode = SDL_GetKeyFromScancode((SDL_Scancode)i);
				if (g_Keys[j].key == keycode)
				{
					LTStrCpy(pInputArray[cnt].m_ControlName, g_Keys[j].m_pName, sizeof(pInputArray[cnt].m_ControlName) );
					pInputArray[cnt].m_ControlCode = (uint16)SDLScanCodeToKeyNum((SDL_Scancode)i);
					found_keycode = 1;
				}
			}
			// A key with no g_Keys entry should be skipped since it has no name to report
			if (!found_keycode)
			{
				continue;
			}
			cnt++;
		}
	}

	for (i = 0; i < 3; i++)
	{
		if (g_click_state[i] == 1 && g_track_prev_click[i] == 0)
		{
			pInputArray[cnt].m_DeviceType = DEVICETYPE_MOUSE;
			LTStrCpy(pInputArray[cnt].m_DeviceName, "##mouse", sizeof(pInputArray[cnt].m_DeviceName) );
			pInputArray[cnt].m_ControlType = CONTROLTYPE_BUTTON;
			pInputArray[cnt].m_ControlCode = (uint16)(3 + i);
			pInputArray[cnt].m_nObjectId = i + 1;
			pInputArray[cnt].m_InputValue = 1;
			SDL2Key *pBtn = input_sdl2_MouseButton((int)i);
			if (!pBtn)
				continue;
			LTStrCpy(pInputArray[cnt].m_ControlName, pBtn->m_pName, sizeof(pInputArray[cnt].m_ControlName) );
			cnt++;
		}
	}

	if (g_mousewheel != 0)
	{
		pInputArray[cnt].m_DeviceType = DEVICETYPE_MOUSE;
		LTStrCpy(pInputArray[cnt].m_DeviceName, "##mouse", sizeof(pInputArray[cnt].m_DeviceName) );
		pInputArray[cnt].m_ControlType = CONTROLTYPE_ZAXIS;
		pInputArray[cnt].m_ControlCode = 2;
		pInputArray[cnt].m_nObjectId = g_mousewheel > 0 ? 3 : 4;
		pInputArray[cnt].m_InputValue = g_mousewheel > 0 ? 1 : -1;
		LTStrCpy(pInputArray[cnt].m_ControlName, g_Keys[g_mousewheel > 0 ? 4 : 5].m_pName, sizeof(pInputArray[cnt].m_ControlName) );
		cnt++;
	}

	// The pad: a button that went down, or a stick or trigger pushed past half
	// way from rest
	if (g_bPadTracking && input_sdl2_PadPoll())
	{
		uint32 nCap = *pnInOut;
		for (i = 0; i < PAD_NUM && (nCap == 0 || cnt < nCap); i++)
		{
			const PadObject &obj = g_PadObjects[i];
			bool bNow = false, bPrev = false;
			switch (obj.m_eKind)
			{
			case PADKIND_BUTTON:
				bNow = g_PadRaw[i] != 0.0f;
				bPrev = g_PadTrackPrev[i] != 0.0f;
				break;
			case PADKIND_AXIS:
				bNow = fabsf(g_PadRaw[i] - 32768.0f) > 16384.0f;
				bPrev = fabsf(g_PadTrackPrev[i] - 32768.0f) > 16384.0f;
				break;
			case PADKIND_TRIGGER:
				bNow = g_PadRaw[i] > 32768.0f;
				bPrev = g_PadTrackPrev[i] > 32768.0f;
				break;
			case PADKIND_POV:
				break;
			}
			if (!bNow || bPrev)
				continue;

			pInputArray[cnt].m_DeviceType = DEVICETYPE_JOYSTICK;
			LTStrCpy(pInputArray[cnt].m_DeviceName, "##joystick", sizeof(pInputArray[cnt].m_DeviceName));
			// A trigger is reported as a button, because bound with no range
			// it acts as one and binding screens take only buttons and keys
			pInputArray[cnt].m_ControlType = (obj.m_eKind == PADKIND_TRIGGER) ? CONTROLTYPE_BUTTON : obj.m_nControlType;
			pInputArray[cnt].m_ControlCode = (uint16)i;
			pInputArray[cnt].m_nObjectId = (uint32)i;
			pInputArray[cnt].m_InputValue = (uint32)g_PadRaw[i];
			LTStrCpy(pInputArray[cnt].m_ControlName, obj.m_pNames[0], sizeof(pInputArray[cnt].m_ControlName));
			cnt++;
		}
		memcpy(g_PadTrackPrev, g_PadRaw, sizeof(g_PadTrackPrev));
	}

	memcpy(g_track_prev_key, g_key_state, sizeof(g_track_prev_key));
	memcpy(g_track_prev_click, g_click_state, sizeof(g_track_prev_click));

	*pnInOut = cnt;
	return true;
}

bool input_sdl2_EndDeviceTrack()
{
	g_bPadTracking = false;
	return true;
}

DeviceObject* input_sdl2_GetDeviceObjects ( uint32 nDeviceFlags )
{
	DeviceObject *pHead = LTNULL;
	DeviceObject *pTail = LTNULL;

	// The pad's objects, with DirectInput's 0..65535 for an axis or a trigger
	if (nDeviceFlags & (DEVICETYPE_JOYSTICK | DEVICETYPE_GAMEPAD))
	{
		for (int i = 0; i < PAD_NUM; ++i)
		{
			DeviceObject *pObj = new DeviceObject;
			if (!pObj)
				break;
			memset(pObj, 0, sizeof(DeviceObject));
			pObj->m_DeviceType = DEVICETYPE_JOYSTICK;
			LTStrCpy(pObj->m_DeviceName, "##joystick", sizeof(pObj->m_DeviceName));
			pObj->m_ObjectType = g_PadObjects[i].m_nControlType;
			LTStrCpy(pObj->m_ObjectName, g_PadObjects[i].m_pNames[0], sizeof(pObj->m_ObjectName));
			pObj->m_nObjectId = (uint32)i;
			bool bRanged = g_PadObjects[i].m_eKind == PADKIND_AXIS || g_PadObjects[i].m_eKind == PADKIND_TRIGGER;
			pObj->m_RangeLow = 0.0f;
			pObj->m_RangeHigh = bRanged ? PAD_AXIS_MAX : 0.0f;
			pObj->m_pNext = LTNULL;
			if (pTail)
				pTail->m_pNext = pObj;
			else
				pHead = pObj;
			pTail = pObj;
		}
	}

	// The keyboard's keys, by the names GetDeviceBindings gives their triggers. NOLF and NOLF2 look a binding's key up here,
	// and show it as unassigned when it is missing. The negative codes in g_Keys are the mouse's
	if (nDeviceFlags & DEVICETYPE_KEYBOARD)
	{
		for (size_t i = 0; i < NUM_KEYS; ++i)
		{
			if (g_Keys[i].key < 0)
				continue;
			DeviceObject *pObj = new DeviceObject;
			if (!pObj)
				break;
			memset(pObj, 0, sizeof(DeviceObject));
			pObj->m_DeviceType = DEVICETYPE_KEYBOARD;
			LTStrCpy(pObj->m_DeviceName, "##keyboard", sizeof(pObj->m_DeviceName));
			pObj->m_ObjectType = CONTROLTYPE_KEY;
			LTStrCpy(pObj->m_ObjectName, g_Keys[i].m_pName, sizeof(pObj->m_ObjectName));
			pObj->m_nObjectId = (uint32)i;
			pObj->m_pNext = LTNULL;
			if (pTail)
				pTail->m_pNext = pObj;
			else
				pHead = pObj;
			pTail = pObj;
		}
	}

	if ((nDeviceFlags & DEVICETYPE_MOUSE) == 0)
		return pHead;

	struct SObjectDesc
	{
		uint32      m_nType;
		const char *m_pName;
		uint32      m_nId;
	};

	static const SObjectDesc kMouseObjects[] =
	{
		{ CONTROLTYPE_XAXIS,  "##x-axis", 0 },
		{ CONTROLTYPE_YAXIS,  "##y-axis", 1 },
		{ CONTROLTYPE_BUTTON, "Button 0", 2 },
		{ CONTROLTYPE_BUTTON, "Button 1", 3 },
		{ CONTROLTYPE_BUTTON, "Button 2", 6 },
	};

	for (uint32 i = 0; i < sizeof(kMouseObjects) / sizeof(kMouseObjects[0]); ++i)
	{
		DeviceObject *pObj = new DeviceObject;
		if (!pObj)
			break;

		memset(pObj, 0, sizeof(DeviceObject));
		pObj->m_DeviceType = DEVICETYPE_MOUSE;
		LTStrCpy(pObj->m_DeviceName, "##mouse", sizeof(pObj->m_DeviceName));
		pObj->m_ObjectType = kMouseObjects[i].m_nType;
		LTStrCpy(pObj->m_ObjectName, kMouseObjects[i].m_pName, sizeof(pObj->m_ObjectName));
		pObj->m_nObjectId = kMouseObjects[i].m_nId;
		pObj->m_RangeLow = 0.0f;
		pObj->m_RangeHigh = 0.0f;
		pObj->m_pNext = LTNULL;

		if (pTail)
			pTail->m_pNext = pObj;
		else
			pHead = pObj;
		pTail = pObj;
	}

	return pHead;
}

void input_sdl2_FreeDeviceObjects ( DeviceObject* pList )
{
	while (pList)
	{
		DeviceObject *pNext = pList->m_pNext;
		delete pList;
		pList = pNext;
	}
}

bool input_sdl2_GetDeviceName ( uint32 nDeviceType, char* pStrBuffer, uint32 nBufferSize )
{
	switch (nDeviceType)
	{
	case DEVICETYPE_KEYBOARD:
		LTStrCpy( pStrBuffer, "##keyboard", nBufferSize );
		break;
	case DEVICETYPE_MOUSE:
		LTStrCpy( pStrBuffer, "##mouse", nBufferSize );
		break;
	case DEVICETYPE_JOYSTICK:
	case DEVICETYPE_GAMEPAD:
		// There whether or not a pad is plugged in, unless JoystickDisable
		// takes it away as it did DirectInput's
		if (g_CV_JoystickDisable)
			return false;
		LTStrCpy( pStrBuffer, "##joystick", nBufferSize );
		break;
	default:
		return false;
		break;
	}

	return true;
}

bool input_sdl2_IsDeviceEnabled ( const char* pDeviceName )
{
	return true;
}

// The name shown to a player for a pad object, by its index in g_PadObjects.
// Games still bind with DirectInput's names, so these are only for display.
static const char *g_aPadDisplayNames[PAD_NUM] =
{
	"Left Stick X", "Left Stick Y", "Triggers", "Right Stick X", "Right Stick Y",
	"Left Trigger", "Right Trigger",
	"A", "B", "X", "Y", "Left Bumper", "Right Bumper", "Back", "Start",
	"Left Stick Click", "Right Stick Click", "Guide", "Misc",
	"D-Pad Up", "D-Pad Down", "D-Pad Left", "D-Pad Right",
	"D-Pad",
};

// A device object's name for display, which NOLF2's Controls screen shows a
// pad binding by
static bool input_sdl2_GetDeviceObjectName( char const* pszDeviceName, uint32 nDeviceObjectId,
	char* pszDeviceObjectName, uint32 nDeviceObjectNameLen )
{
	if (!pszDeviceObjectName || nDeviceObjectNameLen == 0)
		return false;
	pszDeviceObjectName[0] = '\0';

	if (pszDeviceName && input_sdl2_IsPadDevice(input_sdl2_CanonicalDeviceName(pszDeviceName)) &&
		nDeviceObjectId < (uint32)PAD_NUM)
	{
		LTStrCpy(pszDeviceObjectName, g_aPadDisplayNames[nDeviceObjectId], nDeviceObjectNameLen);
		return true;
	}
	return false;
}

/*
    The pad in the menus

    Every game drives its menus from OnKeyDown, so the pad's presses are
    handed to the caller as virtual-key codes, which it delivers as key
    events.  They never set the held-key state the bindings read, so a D-pad
    press in a menu cannot also walk the player.

    In a menu, which is the engine's input switched off, the D-pad and the
    left stick are the arrow keys, repeating while held, and A and B are
    PadMenuA and PadMenuB.  Start is PadMenuStart everywhere because it opens
    the menu in play.  Each is a console variable holding one or more
    virtual-key codes, Enter (13) for A and Escape (27) for B and Start by
    default.

    The bumpers are PadMenuLB and PadMenuRB, in a menu only.  Back is
    PadMenuBack, in play and in a menu as Start is.  All three send nothing
    unless a game sets them.

    A button still held when a menu closes is latched until it is let go, so
    the A that chose "resume" does not also jump the player.  A menu press
    sets the latch itself, because a press that closes the menu turns input
    back on and the bindings are read later in the same frame.
*/
static void input_sdl2_PadVKs(const char *pVar, const char *pDefault, uint32 *pOut, int nMax, int *pn)
{
	const char *p = input_sdl2_PadVar(pVar);
	if (!p)
		p = pDefault;
	while (*p && *pn < nMax)
	{
		while (*p == ' ' || *p == ',')
			++p;
		if (!isdigit((unsigned char)*p))
			break;
		pOut[(*pn)++] = (uint32)atoi(p);
		while (isdigit((unsigned char)*p))
			++p;
	}
}

void input_sdl2_PadMenuKeys(bool bMenuMode, uint32 *pDowns, int nMaxDowns, int *pnDowns,
	uint32 *pUps, int nMaxUps, int *pnUps)
{
	*pnDowns = 0;
	*pnUps = 0;

	enum { MK_UP, MK_DOWN, MK_LEFT, MK_RIGHT, MK_A, MK_B, MK_START, MK_LB, MK_RB, MK_BACK, MK_NUM };
	static bool s_bHeld[MK_NUM];
	static uint32 s_nSent[MK_NUM][4];
	static int s_nNumSent[MK_NUM];
	static uint32 s_nRepeatMS[MK_NUM];
	static bool s_bWasMenu = false;

	bool bPad = input_sdl2_PadPoll() && !g_bPadTracking;

	bool bNow[MK_NUM] = { false };
	if (bPad)
	{
		bNow[MK_UP]    = g_PadRaw[PAD_DUP]    != 0.0f || g_PadRaw[PAD_LY] < 32768.0f - 16384.0f;
		bNow[MK_DOWN]  = g_PadRaw[PAD_DDOWN]  != 0.0f || g_PadRaw[PAD_LY] > 32768.0f + 16384.0f;
		bNow[MK_LEFT]  = g_PadRaw[PAD_DLEFT]  != 0.0f || g_PadRaw[PAD_LX] < 32768.0f - 16384.0f;
		bNow[MK_RIGHT] = g_PadRaw[PAD_DRIGHT] != 0.0f || g_PadRaw[PAD_LX] > 32768.0f + 16384.0f;
		bNow[MK_A]     = g_PadRaw[PAD_A]      != 0.0f;
		bNow[MK_B]     = g_PadRaw[PAD_B]      != 0.0f;
		bNow[MK_START] = g_PadRaw[PAD_START]  != 0.0f;
		bNow[MK_LB]    = g_PadRaw[PAD_LB]     != 0.0f;
		bNow[MK_RB]    = g_PadRaw[PAD_RB]     != 0.0f;
		bNow[MK_BACK]  = g_PadRaw[PAD_BACK]   != 0.0f;
	}

	// Leaving a menu with a button still down holds it back from the game
	if (s_bWasMenu && !bMenuMode && bPad)
	{
		for (int i = 0; i < PAD_NUM; ++i)
		{
			if (input_sdl2_PadButtonHeld(i))
				g_bPadLatched = true;
		}
	}
	s_bWasMenu = bMenuMode;

	static const uint32 kArrows[4] = { 0x26, 0x28, 0x25, 0x27 };	// VK_UP DOWN LEFT RIGHT
	uint32 nNowMS = SDL_GetTicks();

	for (int k = 0; k < MK_NUM; ++k)
	{
		// Only Start and Back act outside a menu
		bool bActive = bNow[k] && (bMenuMode || k == MK_START || k == MK_BACK);

		if (bActive && !s_bHeld[k])
		{
			s_nNumSent[k] = 0;
			if (k < MK_A)
				s_nSent[k][s_nNumSent[k]++] = kArrows[k];
			else if (k == MK_A)
				input_sdl2_PadVKs("PadMenuA", "13", s_nSent[k], 4, &s_nNumSent[k]);
			else if (k == MK_B)
				input_sdl2_PadVKs("PadMenuB", "27", s_nSent[k], 4, &s_nNumSent[k]);
			else if (k == MK_START)
				input_sdl2_PadVKs("PadMenuStart", "27", s_nSent[k], 4, &s_nNumSent[k]);
			else if (k == MK_LB)
				input_sdl2_PadVKs("PadMenuLB", "", s_nSent[k], 4, &s_nNumSent[k]);
			else if (k == MK_RB)
				input_sdl2_PadVKs("PadMenuRB", "", s_nSent[k], 4, &s_nNumSent[k]);
			else
				input_sdl2_PadVKs("PadMenuBack", "", s_nSent[k], 4, &s_nNumSent[k]);

			for (int n = 0; n < s_nNumSent[k] && *pnDowns < nMaxDowns; ++n)
				pDowns[(*pnDowns)++] = s_nSent[k][n];
			// A menu press may close the menu before the bindings are read this frame
			if (bMenuMode && s_nNumSent[k] > 0)
				g_bPadLatched = true;
			s_nRepeatMS[k] = nNowMS + 400;
			s_bHeld[k] = true;
		}
		else if (bActive && s_bHeld[k] && k < MK_A && nNowMS >= s_nRepeatMS[k])
		{
			// A direction held down repeats, as a held arrow key does
			if (*pnDowns < nMaxDowns)
				pDowns[(*pnDowns)++] = kArrows[k];
			s_nRepeatMS[k] = nNowMS + 120;
		}
		else if (!bActive && s_bHeld[k])
		{
			for (int n = 0; n < s_nNumSent[k] && *pnUps < nMaxUps; ++n)
				pUps[(*pnUps)++] = s_nSent[k][n];
			s_nNumSent[k] = 0;
			s_bHeld[k] = false;
		}
	}
}

InputMgr g_InputSDL2Mgr =
{
	input_sdl2_init,
	input_sdl2_term,
	input_sdl2_IsInitted,
	input_sdl2_ListDevices,
	input_sdl2_PlayJoystickEffect,
	input_sdl2_ReadInput,
	input_sdl2_FlushInputBuffers,
	input_sdl2_ClearInput,
	input_sdl2_AddAction,
	input_sdl2_EnableDevice,
	input_sdl2_ClearBindings,
	input_sdl2_AddBinding,
	input_sdl2_ScaleTrigger,
	input_sdl2_GetDeviceBindings,
	input_sdl2_FreeDeviceBindings,
	input_sdl2_StartDeviceTrack,
	input_sdl2_TrackDevice,
	input_sdl2_EndDeviceTrack,
	input_sdl2_GetDeviceObjects,
	input_sdl2_FreeDeviceObjects,
	input_sdl2_GetDeviceName,
	input_sdl2_GetDeviceObjectName,
	input_sdl2_IsDeviceEnabled
};
