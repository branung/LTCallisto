// HUD scaling. Die Hard lays its HUD out in screen pixels, so here it is laid out for a smaller virtual screen
// and each blit scaled back up. HUDScaleManual absent or 0 is Auto, min(width / 640, height / 480) rounded down
// to a 25% step, and Manual is HUDScale. Both are clamped to 100% to 300%, and at scale 1 every draw is Die Hard's own.

#ifndef __DH_PORT_HUDSCALE_H__
#define __DH_PORT_HUDSCALE_H__

#define DH_HUDSCALE_MIN				1.0f
#define DH_HUDSCALE_MAX				3.0f
#define DH_HUDSCALE_STEP			0.25f
#define DH_HUDSCALE_DESIGN_WIDTH	640
#define DH_HUDSCALE_DESIGN_HEIGHT	480

// The Video menu's slider: 100% to 300% in 25% steps, as an index from 0 (its labels are the
// percentages, and Die Hard's slider draws the label its value indexes).
#define DH_HUDSCALE_PERCENT_MIN		100
#define DH_HUDSCALE_PERCENT_MAX		300
#define DH_HUDSCALE_PERCENT_STEP	25
#define DH_HUDSCALE_STOPS			(((DH_HUDSCALE_PERCENT_MAX - DH_HUDSCALE_PERCENT_MIN) / DH_HUDSCALE_PERCENT_STEP) + 1)

// The Video menu's two UI scale rows: their commands, which no other control uses
#define DH_CMD_HUDSCALE_MODE		0x1f0
#define DH_CMD_HUDSCALE_SIZE		0x1f1

// A control the menu draws dimmed and passes over. Die Hard's flag 1 hides it instead.
#define DH_CTRL_GRAYED				2

float	DH_GetHUDScale();
float	DH_GetAutoHUDScale();
LTBOOL	DH_IsHUDScaleManual();

// The slider's stop for a scale, rounded to the nearest step, and the scale for a stop.
int		DH_HUDScaleStop(float fScale);
float	DH_HUDScaleFromStop(int nStop);

// The scale the main menus draw at: the HUD scale, capped at the largest 25% step at which the 640x480 menu
// frame still fits the screen, and never below 1
float	DH_GetMenuScale();

// The scale the HUD or the menu is drawing at now, and the screen point it scales about: 1 and
// (0, 0) outside CDHHud's and CDHMenuMgr's draws, so every other user of the same glyph and
// element code is untouched. The HUD scales about the corner, the menu about the screen's center.
extern float g_fDHHudDrawScale;
extern int g_nDHHudDrawCX;
extern int g_nDHHudDrawCY;

// A HUD blit at g_fDHHudDrawScale about (g_nDHHudDrawCX, g_nDHHudDrawCY): x and y are layout
// coordinates. At scale 1 this is DrawSurfaceToSurfaceTransparent with the same arguments.
void	DH_HudBlit(HSURFACE hDest, HSURFACE hSrc, LTRect* pSrc, int x, int y, HLTCOLOR hTransColor);

// The same without the key: DrawSurfaceToSurface at scale 1. The menus draw their images this way.
void	DH_HudBlitOpaque(HSURFACE hDest, HSURFACE hSrc, LTRect* pSrc, int x, int y);

// ScaleSurfaceToSurface into pDest, with pDest scaled about (g_nDHHudDrawCX, g_nDHHudDrawCY): the load
// screen's bar, which Die Hard stretches to its progress. At scale 1 it is Die Hard's own call.
void	DH_HudScaleOpaque(HSURFACE hDest, HSURFACE hSrc, LTRect* pDest, LTRect* pSrc);

// A mouse position on the screen, made the menu layout's: the inverse of the menu's draw scale.
void	DH_MenuMouseToLayout(int* px, int* py);

// Between the window's client area and the screen surface, for the cursor calls that take the desktop's coordinates
void	DH_WindowToScreen(int* px, int* py);
void	DH_ScreenToWindow(int* px, int* py);

// The same, with x and y real-screen coordinates scaled about (cx, cy): the crosshair, which is
// placed on the screen's center and has to stay there.
void	DH_HudBlitAbout(HSURFACE hDest, HSURFACE hSrc, LTRect* pSrc, int x, int y, HLTCOLOR hTransColor, int cx, int cy);

// The Video menu's two rows: added under the menu's other rows, and set from the console variables when the
// menus are built and when the Video page opens, because Auto follows the resolution
class CDHMenu;
int		DH_AddHUDScaleRows(CDHMenu* pMenu);
void	DH_LoadHUDScaleRows(CDHMenu* pMenu);

// A command from one of the two rows: the mode applies at once, so the slider unlocks or locks as
// the player toggles, and a step of the slider is saved at once (Manual only).
int		DH_HUDScaleCommand(CDHMenu* pMenu, int nCtrl, int nValue);

// Sets g_fDHHudDrawScale and the point it scales about for a scope, and puts them back after.
class CDHHudDrawScale
{
public:
	CDHHudDrawScale(float fScale, int cx = 0, int cy = 0)
		: m_fOld(g_fDHHudDrawScale), m_nOldCX(g_nDHHudDrawCX), m_nOldCY(g_nDHHudDrawCY)
	{
		g_fDHHudDrawScale = fScale;
		g_nDHHudDrawCX = cx;
		g_nDHHudDrawCY = cy;
	}
	~CDHHudDrawScale()
	{
		g_fDHHudDrawScale = m_fOld;
		g_nDHHudDrawCX = m_nOldCX;
		g_nDHHudDrawCY = m_nOldCY;
	}
private:
	float	m_fOld;
	int		m_nOldCX;
	int		m_nOldCY;
};

#endif // __DH_PORT_HUDSCALE_H__
