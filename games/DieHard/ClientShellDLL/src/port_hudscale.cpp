// HUD scaling, with Blood 2's rules so one autoexec.cfg setting means the same in every game

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "dh_port_hudscale.h"
#include "DHMenu.h"

extern ILTClient* g_pLTClient;

float g_fDHHudDrawScale = 1.0f;
int g_nDHHudDrawCX = 0;
int g_nDHHudDrawCY = 0;

// Whether the Video menu's HUD scale is Manual, so HUDScale applies. An absent variable is Auto.
LTBOOL DH_IsHUDScaleManual()
{
	if (!g_pLTClient) return LTFALSE;
	HCONSOLEVAR hVar = g_pLTClient->GetConsoleVar("HUDScaleManual");
	if (!hVar) return LTFALSE;
	return g_pLTClient->GetVarValueFloat(hVar) != 0.0f;
}

// Auto's scale: min(width / 640, height / 480), down to a 25% step, clamped to the slider's range.
float DH_GetAutoHUDScale()
{
	if (!g_pLTClient) return 1.0f;
	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	if (!hScreen) return 1.0f;

	uint32 nWidth = 0, nHeight = 0;
	g_pLTClient->GetSurfaceDims(hScreen, &nWidth, &nHeight);
	if (!nWidth || !nHeight) return 1.0f;

	float fFit = (float)nHeight / (float)DH_HUDSCALE_DESIGN_HEIGHT;
	float fFitX = (float)nWidth / (float)DH_HUDSCALE_DESIGN_WIDTH;
	if (fFitX < fFit) fFit = fFitX;

	int nSteps = (int)(fFit / DH_HUDSCALE_STEP);
	float fScale = (float)nSteps * DH_HUDSCALE_STEP;

	if (fScale < DH_HUDSCALE_MIN) fScale = DH_HUDSCALE_MIN;
	if (fScale > DH_HUDSCALE_MAX) fScale = DH_HUDSCALE_MAX;
	return fScale;
}

// The scale the HUD draws at: Auto's, or HUDScale in Manual, clamped to the slider's range.
float DH_GetHUDScale()
{
	if (!g_pLTClient) return 1.0f;
	if (!DH_IsHUDScaleManual()) return DH_GetAutoHUDScale();

	HCONSOLEVAR hVar = g_pLTClient->GetConsoleVar("HUDScale");
	if (!hVar) return 1.0f;

	float fScale = g_pLTClient->GetVarValueFloat(hVar);
	if (fScale < DH_HUDSCALE_MIN) fScale = DH_HUDSCALE_MIN;
	if (fScale > DH_HUDSCALE_MAX) fScale = DH_HUDSCALE_MAX;
	return fScale;
}

// The menus' scale: the HUD scale, capped at the largest 25% step at which the 640x480 frame fits.
// The cap only lowers the scale, and a screen at or below 640x480 keeps 1, Die Hard's own layout.
float DH_GetMenuScale()
{
	if (!g_pLTClient) return 1.0f;
	HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	if (!hScreen) return 1.0f;

	uint32 nWidth = 0, nHeight = 0;
	g_pLTClient->GetSurfaceDims(hScreen, &nWidth, &nHeight);
	if (nWidth < DH_HUDSCALE_DESIGN_WIDTH || nHeight < DH_HUDSCALE_DESIGN_HEIGHT) return 1.0f;

	float fFit = (float)nHeight / (float)DH_HUDSCALE_DESIGN_HEIGHT;
	float fFitX = (float)nWidth / (float)DH_HUDSCALE_DESIGN_WIDTH;
	if (fFitX < fFit) fFit = fFitX;
	fFit = (float)(int)(fFit / DH_HUDSCALE_STEP) * DH_HUDSCALE_STEP;

	float fScale = DH_GetHUDScale();
	if (fScale > fFit) fScale = fFit;
	if (fScale < 1.0f) fScale = 1.0f;
	return fScale;
}

// The menu lays itself out on a 640x480 frame centered on the screen and draws scaled about the
// screen's center, so a mouse position maps back about the same point.
static void DH_ConvertMouse(const char* pHook, int* px, int* py)
{
	void (*pConvert)(int*, int*) = LTNULL;
	if (g_pLTClient->GetEngineHook((char*)pHook, (void**)&pConvert) == LT_OK) pConvert(px, py);
}

void DH_WindowToScreen(int* px, int* py) { DH_ConvertMouse("window_to_picture", px, py); }
void DH_ScreenToWindow(int* px, int* py) { DH_ConvertMouse("picture_to_window", px, py); }

void DH_MenuMouseToLayout(int* px, int* py)
{
	float fScale = DH_GetMenuScale();
	if (fScale == 1.0f) return;

	uint32 nWidth = 0, nHeight = 0;
	g_pLTClient->GetSurfaceDims(g_pLTClient->GetScreenSurface(), &nWidth, &nHeight);
	int cx = (int)nWidth / 2;
	int cy = (int)nHeight / 2;

	*px = cx + (int)floorf((float)(*px - cx) / fScale);
	*py = cy + (int)floorf((float)(*py - cy) / fScale);
}

// The slider's stop for a scale. autoexec.cfg can hold any value; the slider sits on a step.
int DH_HUDScaleStop(float fScale)
{
	int nPercent = (int)((fScale * 100.0f) + 0.5f);
	if (nPercent < DH_HUDSCALE_PERCENT_MIN) nPercent = DH_HUDSCALE_PERCENT_MIN;
	if (nPercent > DH_HUDSCALE_PERCENT_MAX) nPercent = DH_HUDSCALE_PERCENT_MAX;
	int nStop = ((nPercent - DH_HUDSCALE_PERCENT_MIN) + (DH_HUDSCALE_PERCENT_STEP / 2)) / DH_HUDSCALE_PERCENT_STEP;
	if (nStop > DH_HUDSCALE_STOPS - 1) nStop = DH_HUDSCALE_STOPS - 1;
	return nStop;
}

float DH_HUDScaleFromStop(int nStop)
{
	if (nStop < 0) nStop = 0;
	if (nStop > DH_HUDSCALE_STOPS - 1) nStop = DH_HUDSCALE_STOPS - 1;
	return (float)(DH_HUDSCALE_PERCENT_MIN + nStop * DH_HUDSCALE_PERCENT_STEP) / 100.0f;
}

// One HUD blit. The HUD draws inside the frame's Start3D and StartOptimized2D bracket, which is what lets
// the engine's 2D path honor a destination rectangle's size.
void DH_HudBlit(HSURFACE hDest, HSURFACE hSrc, LTRect* pSrc, int x, int y, HLTCOLOR hTransColor)
{
	DH_HudBlitAbout(hDest, hSrc, pSrc, x, y, hTransColor, g_nDHHudDrawCX, g_nDHHudDrawCY);
}

// The scaled destination of a blit at g_fDHHudDrawScale about (cx, cy). False if the source is empty.
static bool DH_HudBlitRect(HSURFACE hSrc, LTRect* pSrc, int x, int y, int cx, int cy, LTRect* pDest)
{
	const float fScale = g_fDHHudDrawScale;
	int nSrcWidth, nSrcHeight;
	if (pSrc)
	{
		nSrcWidth = pSrc->right - pSrc->left;
		nSrcHeight = pSrc->bottom - pSrc->top;
	}
	else
	{
		uint32 nWidth = 0, nHeight = 0;
		g_pLTClient->GetSurfaceDims(hSrc, &nWidth, &nHeight);
		nSrcWidth = (int)nWidth;
		nSrcHeight = (int)nHeight;
	}
	if (nSrcWidth <= 0 || nSrcHeight <= 0) return false;

	// Both edges from the layout coordinates, so neighboring pieces (a meter's bar inside its
	// frame, one glyph after another) meet where they met unscaled. floorf, so a point left of
	// the center rounds the same way as one right of it.
	pDest->left = cx + (int)floorf((float)(x - cx) * fScale);
	pDest->top = cy + (int)floorf((float)(y - cy) * fScale);
	pDest->right = cx + (int)floorf((float)(x + nSrcWidth - cx) * fScale);
	pDest->bottom = cy + (int)floorf((float)(y + nSrcHeight - cy) * fScale);
	return true;
}

void DH_HudBlitAbout(HSURFACE hDest, HSURFACE hSrc, LTRect* pSrc, int x, int y, HLTCOLOR hTransColor, int cx, int cy)
{
	if (g_fDHHudDrawScale == 1.0f)
	{
		g_pLTClient->DrawSurfaceToSurfaceTransparent(hDest, hSrc, pSrc, x, y, hTransColor);
		return;
	}

	LTRect rcDest;
	if (DH_HudBlitRect(hSrc, pSrc, x, y, cx, cy, &rcDest))
		g_pLTClient->ScaleSurfaceToSurfaceTransparent(hDest, hSrc, &rcDest, pSrc, hTransColor);
}

void DH_HudBlitOpaque(HSURFACE hDest, HSURFACE hSrc, LTRect* pSrc, int x, int y)
{
	if (g_fDHHudDrawScale == 1.0f)
	{
		g_pLTClient->DrawSurfaceToSurface(hDest, hSrc, pSrc, x, y);
		return;
	}

	LTRect rcDest;
	if (DH_HudBlitRect(hSrc, pSrc, x, y, g_nDHHudDrawCX, g_nDHHudDrawCY, &rcDest))
		g_pLTClient->ScaleSurfaceToSurface(hDest, hSrc, &rcDest, pSrc);
}

void DH_HudScaleOpaque(HSURFACE hDest, HSURFACE hSrc, LTRect* pDest, LTRect* pSrc)
{
	if (g_fDHHudDrawScale != 1.0f)
	{
		const float fScale = g_fDHHudDrawScale;
		const int cx = g_nDHHudDrawCX, cy = g_nDHHudDrawCY;
		LTRect rcDest;
		rcDest.left = cx + (int)floorf((float)(pDest->left - cx) * fScale);
		rcDest.top = cy + (int)floorf((float)(pDest->top - cy) * fScale);
		rcDest.right = cx + (int)floorf((float)(pDest->right - cx) * fScale);
		rcDest.bottom = cy + (int)floorf((float)(pDest->bottom - cy) * fScale);
		g_pLTClient->ScaleSurfaceToSurface(hDest, hSrc, &rcDest, pSrc);
		return;
	}
	g_pLTClient->ScaleSurfaceToSurface(hDest, hSrc, pDest, pSrc);
}

// The Video menu's rows. The slider's value is a stop, 0 for 100% to 8 for 300%, because Die Hard's
// slider draws the label its value indexes (DHCtrlSlider_dh.cpp).
int DH_AddHUDScaleRows(CDHMenu* pMenu)
{
	if (pMenu->AddCycle((char*)"UI Scale", 0, DH_CMD_HUDSCALE_MODE, 1)) return 1;
	CDHCycleCtrl* pMode = (CDHCycleCtrl*)pMenu->GetLastCtrl();
	pMode->AddItem((char*)"Auto");
	pMode->AddItem((char*)"Manual");

	if (pMenu->AddSlider((char*)"UI Size", 0, 0, DH_HUDSCALE_STOPS - 1, DH_CMD_HUDSCALE_SIZE, 1)) return 1;
	CDHSliderCtrl* pSize = (CDHSliderCtrl*)pMenu->GetLastCtrl();
	for (int i = 0; i < DH_HUDSCALE_STOPS; i++)
	{
		char szLabel[10];
		sprintf(szLabel, "%d%%", DH_HUDSCALE_PERCENT_MIN + i * DH_HUDSCALE_PERCENT_STEP);
		pSize->AddItem(szLabel);
	}

	DH_LoadHUDScaleRows(pMenu);
	return 0;
}

// The rows from the variables: the mode, and the slider on HUDScale in Manual or on Auto's choice in Auto,
// where it is grayed and passed over. A HUDScale never saved starts Manual from Auto's step, so the HUD keeps its size.
void DH_LoadHUDScaleRows(CDHMenu* pMenu)
{
	if (!pMenu) return;

	LTBOOL bManual = DH_IsHUDScaleManual();
	HCONSOLEVAR hVar = g_pLTClient->GetConsoleVar("HUDScale");
	float fScale = (bManual && hVar) ? g_pLTClient->GetVarValueFloat(hVar) : DH_GetAutoHUDScale();

	CDHCtrl* pMode = pMenu->FindCtrl(DH_CMD_HUDSCALE_MODE);
	if (pMode) pMode->SetCommand(bManual ? 1 : 0);

	CDHCtrl* pSize = pMenu->FindCtrl(DH_CMD_HUDSCALE_SIZE);
	if (pSize)
	{
		pSize->SetCommand(DH_HUDScaleStop(fScale));
		if (bManual) pSize->m_dwFlags &= ~DH_CTRL_GRAYED;
		else pSize->m_dwFlags |= DH_CTRL_GRAYED;
	}
}

static void DH_SaveHUDScaleStop(int nStop)
{
	// The slider has nothing to say in Auto, and HUDScale keeps the Manual value
	if (!DH_IsHUDScaleManual()) return;

	char szCmd[64];
	sprintf(szCmd, "+HUDScale %.2f", DH_HUDScaleFromStop(nStop));
	g_pLTClient->RunConsoleString(szCmd);
}

int DH_HUDScaleCommand(CDHMenu* pMenu, int nCtrl, int nValue)
{
	if (!pMenu) return 0;

	if (nCtrl == DH_CMD_HUDSCALE_SIZE)
	{
		DH_SaveHUDScaleStop(nValue);
		return 0;
	}

	// The list's left arrow steps below 0 without wrapping, so with two entries anything but 0 is Manual
	LTBOOL bManual = nValue ? LTTRUE : LTFALSE;
	if (bManual != DH_IsHUDScaleManual())
		g_pLTClient->RunConsoleString(bManual ? (char*)"+HUDScaleManual 1" : (char*)"+HUDScaleManual 0");

	DH_LoadHUDScaleRows(pMenu);
	if (bManual)
	{
		// So a HUDScale never saved holds Auto's step
		CDHCtrl* pSize = pMenu->FindCtrl(DH_CMD_HUDSCALE_SIZE);
		if (pSize) DH_SaveHUDScaleStop((int)pSize->GetCommand());
	}
	return 0;
}
