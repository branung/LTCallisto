//----------------------------------------------------------
//
// MODULE  : KeyState.cpp
//
// PURPOSE : "Is this virtual key held down" off Windows.
//
//----------------------------------------------------------

#include "Stdafx.h"

#ifndef _WIN32

#include "KeyState.h"
#include <SDL.h>

// Maps a Windows virtual key code to SDL keycodes, joining ClientUtilities.cpp's s_KeyDefs and the engine's g_Keys on the key name.
// A VK holds up to two keycodes, because Windows reports VK_SHIFT, VK_CONTROL and VK_MENU for either key of the pair.

struct SVKToSDL
{
	int			m_nVK;
	SDL_Keycode	m_Keys[2];
};

static const SVKToSDL s_VKToSDL[] =
{
	{ VK_0,         { SDLK_0, 0 } },
	{ VK_1,         { SDLK_1, 0 } },
	{ VK_2,         { SDLK_2, 0 } },
	{ VK_3,         { SDLK_3, 0 } },
	{ VK_4,         { SDLK_4, 0 } },
	{ VK_5,         { SDLK_5, 0 } },
	{ VK_6,         { SDLK_6, 0 } },
	{ VK_7,         { SDLK_7, 0 } },
	{ VK_8,         { SDLK_8, 0 } },
	{ VK_9,         { SDLK_9, 0 } },
	{ VK_A,         { SDLK_a, 0 } },
	{ VK_ADD,       { SDLK_KP_PLUS, 0 } },
	{ VK_B,         { SDLK_b, 0 } },
	{ VK_BACK,      { SDLK_BACKSPACE, 0 } },
	{ VK_C,         { SDLK_c, 0 } },
	{ VK_CAPITAL,   { SDLK_CAPSLOCK, 0 } },
	{ VK_D,         { SDLK_d, 0 } },
	{ VK_DIVIDE,    { SDLK_KP_DIVIDE, 0 } },
	{ VK_DOWN,      { SDLK_DOWN, 0 } },
	{ VK_E,         { SDLK_e, 0 } },
	{ VK_END,       { SDLK_END, 0 } },
	{ VK_F,         { SDLK_f, 0 } },
	{ VK_G,         { SDLK_g, 0 } },
	{ VK_H,         { SDLK_h, 0 } },
	{ VK_HOME,      { SDLK_HOME, 0 } },
	{ VK_I,         { SDLK_i, 0 } },
	{ VK_J,         { SDLK_j, 0 } },
	{ VK_K,         { SDLK_k, 0 } },
	{ VK_L,         { SDLK_l, 0 } },
	{ VK_LEFT,      { SDLK_LEFT, 0 } },
	{ VK_M,         { SDLK_m, 0 } },
	{ VK_MULTIPLY,  { SDLK_KP_MULTIPLY, 0 } },
	{ VK_N,         { SDLK_n, 0 } },
	{ VK_NEXT,      { SDLK_PAGEDOWN, 0 } },
	{ VK_NUMPAD0,   { SDLK_KP_0, 0 } },
	{ VK_NUMPAD1,   { SDLK_KP_1, 0 } },
	{ VK_NUMPAD2,   { SDLK_KP_2, 0 } },
	{ VK_NUMPAD3,   { SDLK_KP_3, 0 } },
	{ VK_NUMPAD4,   { SDLK_KP_4, 0 } },
	{ VK_NUMPAD5,   { SDLK_KP_5, 0 } },
	{ VK_NUMPAD6,   { SDLK_KP_6, 0 } },
	{ VK_NUMPAD7,   { SDLK_KP_7, 0 } },
	{ VK_NUMPAD8,   { SDLK_KP_8, 0 } },
	{ VK_NUMPAD9,   { SDLK_KP_9, 0 } },
	{ VK_O,         { SDLK_o, 0 } },
	{ VK_P,         { SDLK_p, 0 } },
	{ VK_PRIOR,     { SDLK_PAGEUP, 0 } },
	{ VK_Q,         { SDLK_q, 0 } },
	{ VK_R,         { SDLK_r, 0 } },
	{ VK_RETURN,    { SDLK_RETURN, 0 } },
	{ VK_RIGHT,     { SDLK_RIGHT, 0 } },
	{ VK_S,         { SDLK_s, 0 } },
	{ VK_SPACE,     { SDLK_SPACE, 0 } },
	{ VK_SUBTRACT,  { SDLK_KP_MINUS, 0 } },
	{ VK_T,         { SDLK_t, 0 } },
	{ VK_TAB,       { SDLK_TAB, 0 } },
	{ VK_U,         { SDLK_u, 0 } },
	{ VK_UP,        { SDLK_UP, 0 } },
	{ VK_V,         { SDLK_v, 0 } },
	{ VK_W,         { SDLK_w, 0 } },
	{ VK_X,         { SDLK_x, 0 } },
	{ VK_Y,         { SDLK_y, 0 } },
	{ VK_Z,         { SDLK_z, 0 } },
	{ VK_CONTROL,   { SDLK_LCTRL, SDLK_RCTRL } },
	{ VK_MENU,      { SDLK_LALT, SDLK_RALT } },
	{ VK_SHIFT,     { SDLK_LSHIFT, SDLK_RSHIFT } },

	// Keys g_Keys has and s_KeyDefs does not
	{ VK_F1,        { SDLK_F1, 0 } },
	{ VK_F2,        { SDLK_F2, 0 } },
	{ VK_F3,        { SDLK_F3, 0 } },
	{ VK_F4,        { SDLK_F4, 0 } },
	{ VK_F5,        { SDLK_F5, 0 } },
	{ VK_F6,        { SDLK_F6, 0 } },
	{ VK_F7,        { SDLK_F7, 0 } },
	{ VK_F8,        { SDLK_F8, 0 } },
	{ VK_F9,        { SDLK_F9, 0 } },
	{ VK_F10,       { SDLK_F10, 0 } },
	{ VK_F11,       { SDLK_F11, 0 } },
	{ VK_F12,       { SDLK_F12, 0 } },
	{ VK_INSERT,    { SDLK_INSERT, 0 } },
	{ VK_DELETE,    { SDLK_DELETE, 0 } },

	// Escape is not bindable, so neither table names it, but the interface asks for it
	{ VK_ESCAPE,    { SDLK_ESCAPE, 0 } },
};

LTBOOL ClientKeyDown(int nVKCode)
{
	// The mouse buttons are not in SDL's keyboard state
	if (nVKCode == VK_LBUTTON || nVKCode == VK_RBUTTON || nVKCode == VK_MBUTTON)
	{
		Uint32 nButtons = SDL_GetMouseState(NULL, NULL);
		int    nMask    = (nVKCode == VK_LBUTTON) ? SDL_BUTTON(SDL_BUTTON_LEFT) :
		                  (nVKCode == VK_RBUTTON) ? SDL_BUTTON(SDL_BUTTON_RIGHT) :
		                                            SDL_BUTTON(SDL_BUTTON_MIDDLE);
		return (nButtons & nMask) ? LTTRUE : LTFALSE;
	}

	const Uint8 *pState = SDL_GetKeyboardState(NULL);
	if (!pState)
	{
		return LTFALSE;
	}

	for (int i = 0; i < (int)(sizeof(s_VKToSDL) / sizeof(s_VKToSDL[0])); i++)
	{
		if (s_VKToSDL[i].m_nVK != nVKCode)
		{
			continue;
		}

		for (int j = 0; j < 2; j++)
		{
			SDL_Keycode key = s_VKToSDL[i].m_Keys[j];
			if (key == 0)
			{
				continue;
			}

			SDL_Scancode sc = SDL_GetScancodeFromKey(key);
			if (sc != SDL_SCANCODE_UNKNOWN && pState[sc])
			{
				return LTTRUE;
			}
		}

		return LTFALSE;
	}

	// A VK with no row is reported as not down
	return LTFALSE;
}

#endif // !_WIN32
