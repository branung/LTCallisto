// Die Hard's HUD, the interface manager's member. It draws the health, stamina and morale
// meters, the primary and secondary weapon panels with their clip and ammunition counts, the
// item icons (zippo, CB radio, badge), the weapon select lists that slide in from the right,
// the chat window, the cursors and the crosshair. NOLF draws its HUD in CPlayerStats.
//
// The elements, m_apElements[n]:
//   0 morale  1 stamina  2 health  3 stats_bar  4-6 meter (morale, stamina,
//   health)  7 smg  8 rifle  9 rifle2  10 machine_gun  11 pistol  12 flashbang
//   13 clippers  14 axe  15 extinguisher  16 primary  17 secondary  18 9mm
//   19 556mm  20 7.62mm  21 zippo  22 zippo_off  23 cbradio_on  24 cbradio_off
//   25 badge_on  26 badge_off  27-30 the primary list's slots (primary.pcx)
//   31-33 the secondary list's slots (secondary.pcx)

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHFont.h"

extern ILTClient* g_pLTClient;

HOBJECT DieHard_GetCamera();

// The HUD's blits scale. The chat window and the fill are placed on the virtual screen CDHHud::Draw
// is given, and the crosshair is scaled about the real screen's center. At scale 1 each is retail's call.
#define DH_CURSOR_BLIT(d, s, r, x, y, c)	DH_HudBlitAbout(d, s, r, x, y, c, nWidth / 2, nHeight / 2)

// Adapters over Jupiter's interfaces
#include "dh_ltdrawprim.h"

// A HUD element: a surface that slides from where it is towards a target and can be sent home
#include "DHHudElement_dh.h"

// The player's stats as the HUD reads them
#include "PlayerStats_dh.h"

#include "InterfaceMgr_dh.h"

#include "WeaponMgr_dh.h"

#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

#include "DHHud_dh.h"

static float s_fDieHardNextRay;

__forceinline void DH_FreeSurface(HSURFACE& hSurf)
{
	if (hSurf)
	{
		g_pLTClient->DeleteSurface(hSurf);
		hSurf = LTNULL;
	}
}

CDHHud::CDHHud()
{
	m_fHealthFlash = 0.0f;
	m_nCursorSel = 0xff;
	m_nCursor = 0xff;
	m_n10 = 0;
	m_fStaminaFlash = 0.0f;
	m_n14 = 0;
	m_an30[0] = 0;
	m_an30[1] = 0;
	m_an30[2] = 0;
	m_an30[3] = 0;
	m_hInvBack = LTNULL;
	m_hFill = LTNULL;
	m_hDrop = LTNULL;
	m_hChatWindow = LTNULL;
	m_hPistolCursor = LTNULL;
	m_hSmgCursor = LTNULL;
	m_hM16Cursor = LTNULL;
	m_hAugCursor = LTNULL;
	m_hM60Cursor = LTNULL;
	m_hUseCursor = LTNULL;
	m_hBlankCursor = LTNULL;
	m_hCrosshair = LTNULL;
	m_hLeft = LTNULL;
	m_hRight = LTNULL;
	m_an58[0] = 0;
	m_an58[1] = 0;
	m_an58[2] = 0;
	m_an58[3] = 0;
	m_an58[4] = 0;
	m_an58[5] = 0;
	m_an58[6] = 0;
	m_an58[7] = 0;
	m_an58[8] = 0;
	m_an58[9] = 0;
	m_an58[10] = 0;
	m_an58[11] = 0;
	m_b8a = 0;
	m_bChatWindow = LTFALSE;
	m_bFill = LTFALSE;
	m_hScreen = LTNULL;
	m_apElements[0] = LTNULL;
	m_nMode = 0;
	m_an18[0] = -1;
	m_an18[1] = -1;
	m_fMoraleFlash = 0.0f;
	m_an18[2] = -1;
	m_an18[3] = -1;
	m_an18[4] = -1;
	m_an18[5] = -1;
	m_nLastHealth = -100;
	m_nLastStamina = -100;
	m_nLastMorale = -100;

	for (int i = 0; i < DHHUD_NUM_ELEMENTS; i++)
	{
		m_apElements[i] = LTNULL;
	}
}

CDHHud::~CDHHud()
{
	DH_FreeSurface(m_hInvBack);
	DH_FreeSurface(m_hFill);
	DH_FreeSurface(m_hDrop);
	DH_FreeSurface(m_hChatWindow);
	DH_FreeSurface(m_hPistolCursor);
	DH_FreeSurface(m_hSmgCursor);
	DH_FreeSurface(m_hM16Cursor);
	DH_FreeSurface(m_hAugCursor);
	DH_FreeSurface(m_hM60Cursor);
	DH_FreeSurface(m_hUseCursor);
	DH_FreeSurface(m_hBlankCursor);
	DH_FreeSurface(m_hLeft);
	DH_FreeSurface(m_hRight);

	if (m_hCrosshair)
	{
		((DHLTCLIENTVIEW*)g_pLTClient)->m_pTexInterface->ReleaseTextureHandle(m_hCrosshair);
		m_hCrosshair = LTNULL;
	}

	for (int i = 0; i < DHHUD_NUM_ELEMENTS; i++)
	{
		if (m_apElements[i]) delete m_apElements[i];
	}
}

LTBOOL CDHHud::Init()
{
	for (int i = 0; i < DHHUD_NUM_ELEMENTS; i++)
	{
		m_apElements[i] = new CDHHudElement;
	}

	m_apElements[0]->Init("Interface\\HUD\\Textures\\morale.pcx", 0, 0);
	m_apElements[1]->Init("Interface\\HUD\\Textures\\stamina.pcx", 0, 0);
	m_apElements[2]->Init("Interface\\HUD\\Textures\\health.pcx", 0, 0);
	m_apElements[3]->Init("Interface\\HUD\\Textures\\stats_bar.pcx", 0, 0);
	m_apElements[4]->Init("Interface\\HUD\\Textures\\meter.pcx", 0, 0);
	m_apElements[5]->Init("Interface\\HUD\\Textures\\meter.pcx", 0, 0);
	m_apElements[6]->Init("Interface\\HUD\\Textures\\meter.pcx", 0, 0);
	m_apElements[7]->Init("Interface\\HUD\\Textures\\smg.pcx", 0, 0);
	m_apElements[8]->Init("Interface\\HUD\\Textures\\rifle.pcx", 0, 0);
	m_apElements[9]->Init("Interface\\HUD\\Textures\\rifle2.pcx", 0, 0);
	m_apElements[10]->Init("Interface\\HUD\\Textures\\machine_gun.pcx", 0, 0);
	m_apElements[11]->Init("Interface\\HUD\\Textures\\pistol.pcx", 0, 0);
	m_apElements[12]->Init("Interface\\HUD\\Textures\\flashbang.pcx", 0, 0);
	m_apElements[13]->Init("Interface\\HUD\\Textures\\clippers.pcx", 0, 0);
	m_apElements[14]->Init("Interface\\HUD\\Textures\\axe.pcx", 0, 0);
	m_apElements[15]->Init("Interface\\HUD\\Textures\\extinguisher.pcx", 0, 0);
	m_apElements[16]->Init("Interface\\HUD\\Textures\\primary.pcx", 0, 0);
	m_apElements[17]->Init("Interface\\HUD\\Textures\\secondary.pcx", 0, 0);
	m_apElements[18]->Init("Interface\\HUD\\Textures\\9mm.pcx", 0, 0);
	m_apElements[19]->Init("Interface\\HUD\\Textures\\556mm.pcx", 0, 0);
	m_apElements[20]->Init("Interface\\HUD\\Textures\\7.62mm.pcx", 0, 0);
	m_apElements[21]->Init("Interface\\HUD\\Textures\\zippo.pcx", 0, 0);
	m_apElements[22]->Init("Interface\\HUD\\Textures\\zippo_off.pcx", 0, 0);
	m_apElements[23]->Init("Interface\\HUD\\Textures\\cbradio_on.pcx", 0, 0);
	m_apElements[24]->Init("Interface\\HUD\\Textures\\cbradio_off.pcx", 0, 0);
	m_apElements[25]->Init("Interface\\HUD\\Textures\\badge_on.pcx", 0, 0);
	m_apElements[26]->Init("Interface\\HUD\\Textures\\badge_off.pcx", 0, 0);
	m_apElements[27]->Init("Interface\\HUD\\Textures\\primary.pcx", 0, 0);
	m_apElements[28]->Init("Interface\\HUD\\Textures\\primary.pcx", 0, 0);
	m_apElements[29]->Init("Interface\\HUD\\Textures\\primary.pcx", 0, 0);
	m_apElements[30]->Init("Interface\\HUD\\Textures\\primary.pcx", 0, 0);
	m_apElements[31]->Init("Interface\\HUD\\Textures\\secondary.pcx", 0, 0);
	m_apElements[32]->Init("Interface\\HUD\\Textures\\secondary.pcx", 0, 0);
	m_apElements[33]->Init("Interface\\HUD\\Textures\\secondary.pcx", 0, 0);

	m_hInvBack = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\inv_back.pcx");
	g_pLTClient->OptimizeSurface(m_hInvBack, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hInvBack, 0.5f);
	m_hDrop = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\drop.pcx");
	g_pLTClient->OptimizeSurface(m_hDrop, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hDrop, 0.5f);
	m_hChatWindow = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\chat_window.pcx");
	g_pLTClient->OptimizeSurface(m_hChatWindow, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hChatWindow, 0.5f);
	m_hPistolCursor = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\pistol_cursor.pcx");
	g_pLTClient->OptimizeSurface(m_hPistolCursor, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hPistolCursor, 0.5f);
	m_hSmgCursor = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\smg_cursor.pcx");
	g_pLTClient->OptimizeSurface(m_hSmgCursor, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hSmgCursor, 0.5f);
	m_hM16Cursor = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\m16_cusor.pcx");
	g_pLTClient->OptimizeSurface(m_hM16Cursor, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hM16Cursor, 0.5f);
	m_hAugCursor = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\aug_cursor.pcx");
	g_pLTClient->OptimizeSurface(m_hAugCursor, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hAugCursor, 0.5f);
	m_hM60Cursor = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\m60_cusor.pcx");
	g_pLTClient->OptimizeSurface(m_hM60Cursor, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hM60Cursor, 0.5f);
	m_hUseCursor = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\use_cursor.pcx");
	g_pLTClient->OptimizeSurface(m_hUseCursor, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hUseCursor, 0.5f);
	m_hBlankCursor = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\blank_cursor.pcx");
	g_pLTClient->OptimizeSurface(m_hBlankCursor, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hBlankCursor, 0.5f);
	m_hLeft = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\left.pcx");
	g_pLTClient->OptimizeSurface(m_hLeft, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hLeft, 0.5f);
	m_hRight = g_pLTClient->CreateSurfaceFromBitmap("Interface\\HUD\\Textures\\right.pcx");
	g_pLTClient->OptimizeSurface(m_hRight, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hRight, 0.5f);

	LTRect rcFill(0, 0, 400, 200);
	m_hFill = g_pLTClient->CreateSurface(400, 200);
	g_pLTClient->FillRect(m_hFill, &rcFill, 0xffffff);
	g_pLTClient->OptimizeSurface(m_hFill, 0x80000000);
	g_pLTClient->SetSurfaceAlpha(m_hFill, 0.2f);

	((DHLTCLIENTVIEW*)g_pLTClient)->m_pTexInterface->FindTextureFromName(m_hCrosshair, "Interface\\HUD\\Textures\\crosshair.dtx");
	return LTFALSE;
}

void CDHHud::SetScreen(int nWidth, int nHeight)
{
	if (!m_apElements[0]) return;

	m_nScreenWidth = nWidth;
	m_nScreenHeight = nHeight;

	m_apElements[0]->SetHome(0, nHeight - 51, LTTRUE);
	m_apElements[1]->SetHome(0, nHeight - 101, LTTRUE);
	m_apElements[2]->SetHome(0, nHeight - 149, LTTRUE);
	m_apElements[3]->SetHome(0, nHeight - 150, LTTRUE);
	m_apElements[4]->SetHome(47, nHeight - 47, LTTRUE);
	m_apElements[5]->SetHome(47, nHeight - 96, LTTRUE);
	m_apElements[6]->SetHome(47, nHeight - 144, LTTRUE);
	m_apElements[21]->SetHome(nWidth - 55, 0, LTTRUE);
	m_apElements[22]->SetHome(nWidth - 55, 0, LTTRUE);
	m_apElements[23]->SetHome(0, 0, LTTRUE);
	m_apElements[24]->SetHome(0, 0, LTTRUE);
	m_apElements[25]->SetHome(nWidth - 55, 42, LTTRUE);
	m_apElements[26]->SetHome(nWidth - 55, 42, LTTRUE);
	m_apElements[14]->SetHome(nWidth - 130, nHeight - 137, LTTRUE);
	m_apElements[15]->SetHome(nWidth - 130, nHeight - 137, LTTRUE);
	m_apElements[18]->SetHome(nWidth - 150, 0, LTTRUE);
	m_apElements[19]->SetHome(nWidth - 150, 0, LTTRUE);
	m_apElements[20]->SetHome(nWidth - 150, 0, LTTRUE);
	m_apElements[16]->SetHome(nWidth - 151, nHeight - 137, LTTRUE);
	m_apElements[17]->SetHome(nWidth - 151, nHeight - 68, LTTRUE);
	m_apElements[7]->SetHome(nWidth - 114, nHeight - 137, LTTRUE);
	m_apElements[8]->SetHome(nWidth - 134, nHeight - 137, LTTRUE);
	m_apElements[9]->SetHome(nWidth - 134, nHeight - 137, LTTRUE);
	m_apElements[10]->SetHome(nWidth - 140, nHeight - 137, LTTRUE);
	m_apElements[11]->SetHome(nWidth - 101, nHeight - 68, LTTRUE);
	m_apElements[12]->SetHome(nWidth - 114, nHeight - 68, LTTRUE);
	m_apElements[13]->SetHome(nWidth - 114, nHeight - 68, LTTRUE);
	m_apElements[27]->SetHome(nWidth, nHeight - 276, LTTRUE);
	m_apElements[28]->SetHome(nWidth, nHeight - 207, LTTRUE);
	m_apElements[29]->SetHome(nWidth, nHeight - 138, LTTRUE);
	m_apElements[30]->SetHome(nWidth, nHeight - 69, LTTRUE);
	m_apElements[31]->SetHome(nWidth, nHeight - 207, LTTRUE);
	m_apElements[32]->SetHome(nWidth, nHeight - 138, LTTRUE);
	m_apElements[33]->SetHome(nWidth, nHeight - 69, LTTRUE);

	SetMode(0);
}

LTBOOL CDHHud::Draw(HSURFACE hScreen)
{
	m_hScreen = hScreen;
	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	g_pLTClient->SetOptimized2DColor(0xf0ff);

	if (!g_pGameClientShell->m_n324)
	{
		DrawStats();
		DrawWeapons();
		DrawItems();
		DrawLists();
		DrawChat(m_hScreen, m_nScreenWidth, m_nScreenHeight);
		DrawFill(m_hScreen, m_nScreenWidth, m_nScreenHeight);
	}

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ALPHA);
	g_pLTClient->SetOptimized2DColor(0xffffff);
	return LTFALSE;
}

void CDHHud::DrawStats()
{
	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	g_pLTClient->SetOptimized2DColor(0xf0ff);
	m_apElements[3]->Draw(m_hScreen, LTNULL);
	DrawMorale();
	DrawStamina();
	DrawHealth();
}

// The three meters share one shape: a color by the value, a flash for two
// seconds after the value drops, the icon, and the meter's bar cut to the value.
void CDHHud::DrawHealth()
{
	int nHealth = g_pGameClientShell->m_PlayerStats.m_nHealth;
	int nOffset = 0;
	uint32 dwColor = 0xf0ff;
	LTRect rcSrc(0, 0, 0, 0);

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	if (nHealth < 66) dwColor = 0xf9fc8f;
	if (nHealth < 30) dwColor = 0xff4040;
	g_pLTClient->SetOptimized2DColor(dwColor);

	if (m_nLastHealth > nHealth)
	{
		m_fHealthFlash = 2.0f;
		m_nLastHealth = nHealth;
	}

	if (m_fHealthFlash > 0.0f)
	{
		if ((int)(m_fHealthFlash * 4.0f) % 2)
		{
			g_pLTClient->SetOptimized2DColor(0x960000);
		}
		m_fHealthFlash -= g_pLTClient->GetFrameTime();
		if (m_fHealthFlash < 0.0f) m_fHealthFlash = 0.0f;
	}

	if (m_nLastHealth < nHealth) m_nLastHealth = nHealth;

	m_apElements[2]->Draw(m_hScreen, LTNULL);

	if (nHealth < 95) nOffset = 4;
	if (nHealth < 85) nOffset += 4;
	if (nHealth < 75) nOffset += 4;
	if (nHealth < 65) nOffset += 4;
	if (nHealth < 55) nOffset += 4;
	if (nHealth < 45) nOffset += 4;
	if (nHealth < 35) nOffset += 4;
	if (nHealth < 25) nOffset += 4;
	if (nHealth < 15) nOffset += 4;

	rcSrc.Init(0, nOffset, 10, 39);
	DrawShifted(6, nOffset, &rcSrc);
}

void CDHHud::DrawStamina()
{
	int nStamina = g_pGameClientShell->m_PlayerStats.m_nStamina;
	int nOffset = 0;
	uint32 dwColor = 0xf0ff;
	LTRect rcSrc(0, 0, 0, 0);

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	if (nStamina < 69) dwColor = 0xf9fc8f;
	if (nStamina < 30) dwColor = 0xff4040;
	g_pLTClient->SetOptimized2DColor(dwColor);

	if (m_nLastStamina > nStamina)
	{
		m_fStaminaFlash = 2.0f;
		m_nLastStamina = nStamina;
	}

	if (m_fStaminaFlash > 0.0f)
	{
		if ((int)(m_fStaminaFlash * 4.0f) % 2)
		{
			g_pLTClient->SetOptimized2DColor(0x960000);
		}
		m_fStaminaFlash -= g_pLTClient->GetFrameTime();
		if (m_fStaminaFlash < 0.0f) m_fStaminaFlash = 0.0f;
	}

	if (m_nLastStamina < nStamina) m_nLastStamina = nStamina;

	m_apElements[1]->Draw(m_hScreen, LTNULL);

	if (nStamina < 90) nOffset = 4;
	if (nStamina < 80) nOffset += 4;
	if (nStamina < 70) nOffset += 4;
	if (nStamina < 60) nOffset += 4;
	if (nStamina < 50) nOffset += 4;
	if (nStamina < 40) nOffset += 4;
	if (nStamina < 30) nOffset += 4;
	if (nStamina < 20) nOffset += 4;
	if (nStamina < 10) nOffset += 3;

	rcSrc.Init(0, nOffset, 10, 39);
	DrawShifted(5, nOffset, &rcSrc);
}

void CDHHud::DrawMorale()
{
	int nMorale = g_pGameClientShell->m_PlayerStats.m_nMorale;
	int nOffset = 0;
	uint32 dwColor = 0xf0ff;
	LTRect rcSrc(0, 0, 0, 0);

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	if (nMorale < 69) dwColor = 0xf9fc8f;
	if (nMorale < 30) dwColor = 0xff4040;
	g_pLTClient->SetOptimized2DColor(dwColor);

	if (m_nLastMorale > nMorale)
	{
		m_fMoraleFlash = 2.0f;
		m_nLastMorale = nMorale;
	}

	if (m_fMoraleFlash > 0.0f)
	{
		if ((int)(m_fMoraleFlash * 4.0f) % 2)
		{
			g_pLTClient->SetOptimized2DColor(0x960000);
		}
		m_fMoraleFlash -= g_pLTClient->GetFrameTime();
		if (m_fMoraleFlash < 0.0f) m_fMoraleFlash = 0.0f;
	}

	if (m_nLastMorale < nMorale) m_nLastMorale = nMorale;

	m_apElements[0]->Draw(m_hScreen, LTNULL);

	if (nMorale < 90) nOffset = 4;
	if (nMorale < 80) nOffset += 4;
	if (nMorale < 70) nOffset += 4;
	if (nMorale < 60) nOffset += 4;
	if (nMorale < 50) nOffset += 4;
	if (nMorale < 40) nOffset += 4;
	if (nMorale < 30) nOffset += 4;
	if (nMorale < 20) nOffset += 4;
	if (nMorale < 10) nOffset += 3;

	rcSrc.Init(0, nOffset, 10, 39);
	DrawShifted(4, nOffset, &rcSrc);
}

// The weapon panels: the primary's icon, clip and ammunition, the secondary's,
// or the axe or the extinguisher in place of both
LTBOOL CDHHud::DrawWeapons()
{
	CDHPlayerStats* pStats = &g_pGameClientShell->m_PlayerStats;
	uint8 nItem = pStats->m_nCurWeapon;
	uint8 nPrimary = pStats->GetPrimary();
	uint8 nSecondary = pStats->GetSecondary();
	char szBuf[12];
	int x, y;

	if (m_nMode != 0) return LTFALSE;
	if (!m_apElements[27]->IsHome()) return LTFALSE;
	if (!m_apElements[31]->IsHome()) return LTFALSE;

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	g_pLTClient->SetOptimized2DColor(0xf0ff);

	if (nItem != 8 && nItem != 9)
	{
		m_apElements[16]->Draw(m_hScreen, LTNULL);
		m_apElements[17]->Draw(m_hScreen, LTNULL);

		if (nPrimary == 1)
		{
			x = m_apElements[16]->m_nX;
			y = m_apElements[16]->m_nY;
			m_apElements[7]->SetX(m_apElements[7]->m_nHomeX);
			m_apElements[7]->SetY(y);
			m_apElements[7]->Draw(m_hScreen, LTNULL);
			m_apElements[18]->SetPos(x + 1, y + 40);
			m_apElements[18]->Draw(m_hScreen, LTNULL);
			sprintf(szBuf, "%i / %i", pStats->GetClipCount(1), pStats->GetAmmoCount(1));
			DrawHudText(szBuf, x + 103, y + 46, 1);
		}
		else if (nPrimary == 2)
		{
			x = m_apElements[16]->m_nX;
			y = m_apElements[16]->m_nY;
			m_apElements[8]->SetX(m_apElements[8]->m_nHomeX);
			m_apElements[8]->SetY(y);
			m_apElements[8]->Draw(m_hScreen, LTNULL);
			m_apElements[19]->SetPos(x + 1, y + 40);
			m_apElements[19]->Draw(m_hScreen, LTNULL);
			sprintf(szBuf, "%i / %i", pStats->GetClipCount(2), pStats->GetAmmoCount(2));
			DrawHudText(szBuf, x + 103, y + 46, 1);
		}
		else if (nPrimary == 3)
		{
			x = m_apElements[16]->m_nX;
			y = m_apElements[16]->m_nY;
			m_apElements[9]->SetX(m_apElements[9]->m_nHomeX);
			m_apElements[9]->SetY(y);
			m_apElements[9]->Draw(m_hScreen, LTNULL);
			m_apElements[19]->SetPos(x + 1, y + 40);
			m_apElements[19]->Draw(m_hScreen, LTNULL);
			sprintf(szBuf, "%i / %i", pStats->GetClipCount(3), pStats->GetAmmoCount(2));
			DrawHudText(szBuf, x + 103, y + 46, 1);
		}
		else if (nPrimary == 4)
		{
			x = m_apElements[16]->m_nX;
			y = m_apElements[16]->m_nY;
			m_apElements[10]->SetX(m_apElements[10]->m_nHomeX);
			m_apElements[10]->SetY(y);
			m_apElements[10]->Draw(m_hScreen, LTNULL);
			m_apElements[20]->SetPos(x + 1, y + 40);
			m_apElements[20]->Draw(m_hScreen, LTNULL);
			sprintf(szBuf, "%i / %i", pStats->GetClipCount(4), pStats->GetAmmoCount(3));
			DrawHudText(szBuf, x + 103, y + 46, 1);
		}

		if (nSecondary == 0)
		{
			x = m_apElements[17]->m_nX;
			y = m_apElements[17]->m_nY;
			m_apElements[11]->SetX(m_apElements[11]->m_nHomeX);
			m_apElements[11]->SetY(y);
			m_apElements[11]->Draw(m_hScreen, LTNULL);
			m_apElements[18]->SetPos(x + 1, y + 40);
			m_apElements[18]->Draw(m_hScreen, LTNULL);
			sprintf(szBuf, "%i / %i", pStats->GetClipCount(0), pStats->GetAmmoCount(1));
			DrawHudText(szBuf, x + 103, y + 46, 1);
			return LTFALSE;
		}
		else if (nSecondary == 6)
		{
			x = m_apElements[17]->m_nX;
			y = m_apElements[17]->m_nY;
			m_apElements[12]->SetX(m_apElements[12]->m_nHomeX);
			m_apElements[12]->SetY(y);
			m_apElements[12]->Draw(m_hScreen, LTNULL);
			sprintf(szBuf, "%i", pStats->GetClipCount(6));
			DrawHudText(szBuf, x + 103, y + 46, 1);
		}
		else if (nSecondary == 7)
		{
			y = m_apElements[17]->m_nY;
			m_apElements[13]->SetX(m_apElements[13]->m_nHomeX);
			m_apElements[13]->SetY(y);
			m_apElements[13]->Draw(m_hScreen, LTNULL);
		}
	}
	else if (nItem == 8)
	{
		m_apElements[14]->Draw(m_hScreen, LTNULL);
	}
	else
	{
		m_apElements[15]->Draw(m_hScreen, LTNULL);
	}

	return LTFALSE;
}

// The items: the CB radio, the zippo (lit or not) and the badge
LTBOOL CDHHud::DrawItems()
{
	CDHPlayerStats* pStats = &g_pGameClientShell->m_PlayerStats;
	uint8 nItem = pStats->m_nCurWeapon;

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	g_pLTClient->SetOptimized2DColor(0xf0ff);

	if (pStats->HaveWeapon(13))
	{
		if (nItem == 13)
		{
			m_apElements[23]->Draw(m_hScreen, LTNULL);
		}
		else
		{
			m_apElements[24]->Draw(m_hScreen, LTNULL);
		}
	}

	if (pStats->HaveWeapon(11))
	{
		if (g_pGameClientShell->m_OverlayModel.m_bActive)
		{
			m_apElements[21]->Draw(m_hScreen, LTNULL);
		}
		else
		{
			m_apElements[22]->Draw(m_hScreen, LTNULL);
		}
	}

	if (pStats->HaveWeapon(12))
	{
		if (nItem == 12)
		{
			m_apElements[25]->Draw(m_hScreen, LTNULL);
		}
		else
		{
			m_apElements[26]->Draw(m_hScreen, LTNULL);
		}
	}

	return LTFALSE;
}

// The weapon select lists, drawn while they are out or sliding
LTBOOL CDHHud::DrawLists()
{
	LTBOOL bRet = LTFALSE;

	switch (m_nMode)
	{
		case 0:
		{
			if (!m_apElements[27]->IsHome()) bRet = DrawPrimaryList();
			if (!m_apElements[31]->IsHome()) bRet = DrawSecondaryList();
		}
		break;

		case 1:
		{
			if (!m_apElements[31]->IsHome())
			{
				bRet = DrawSecondaryList();
			}
			else
			{
				bRet = DrawPrimaryList();
			}
		}
		break;

		case 2:
		{
			if (!m_apElements[27]->IsHome())
			{
				bRet = DrawPrimaryList();
			}
			else
			{
				bRet = DrawSecondaryList();
			}
		}
		break;
	}

	return bRet;
}

LTBOOL CDHHud::DrawPrimaryList()
{
	CDHPlayerStats* pStats = &g_pGameClientShell->m_PlayerStats;
	uint8 nSlot = 27;
	char szBuf[12];
	int x, y;

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	g_pLTClient->SetOptimized2DColor(0xf0ff);

	if (pStats->HaveWeapon(1))
	{
		if (pStats->GetPrimary() == 1)
		{
			g_pLTClient->SetOptimized2DColor(0xff4040);
		}
		else
		{
			g_pLTClient->SetOptimized2DColor(0xf0ff);
		}
		m_apElements[nSlot]->Draw(m_hScreen, LTNULL);
		x = m_apElements[nSlot]->m_nX;
		y = m_apElements[nSlot]->m_nY;
		m_apElements[7]->SetPos(x + 37, y);
		m_apElements[7]->Draw(m_hScreen, LTNULL);
		m_apElements[18]->SetPos(x + 1, y + 40);
		m_apElements[18]->Draw(m_hScreen, LTNULL);
		sprintf(szBuf, "%i / %i", pStats->GetClipCount(1), pStats->GetAmmoCount(1));
		DrawHudText(szBuf, x + 103, y + 46, 1);
		nSlot = 28;
	}

	if (pStats->HaveWeapon(2))
	{
		if (pStats->GetPrimary() == 2)
		{
			g_pLTClient->SetOptimized2DColor(0xff4040);
		}
		else
		{
			g_pLTClient->SetOptimized2DColor(0xf0ff);
		}
		m_apElements[nSlot]->Draw(m_hScreen, LTNULL);
		x = m_apElements[nSlot]->m_nX;
		y = m_apElements[nSlot]->m_nY;
		m_apElements[8]->SetPos(x + 17, y);
		m_apElements[8]->Draw(m_hScreen, LTNULL);
		m_apElements[19]->SetPos(x + 1, y + 40);
		m_apElements[19]->Draw(m_hScreen, LTNULL);
		sprintf(szBuf, "%i / %i", pStats->GetClipCount(2), pStats->GetAmmoCount(2));
		DrawHudText(szBuf, x + 103, y + 46, 1);
		nSlot++;
	}

	if (pStats->HaveWeapon(3))
	{
		if (pStats->GetPrimary() == 3)
		{
			g_pLTClient->SetOptimized2DColor(0xff4040);
		}
		else
		{
			g_pLTClient->SetOptimized2DColor(0xf0ff);
		}
		m_apElements[nSlot]->Draw(m_hScreen, LTNULL);
		x = m_apElements[nSlot]->m_nX;
		y = m_apElements[nSlot]->m_nY;
		m_apElements[9]->SetPos(x + 17, y);
		m_apElements[9]->Draw(m_hScreen, LTNULL);
		m_apElements[19]->SetPos(x + 1, y + 40);
		m_apElements[19]->Draw(m_hScreen, LTNULL);
		sprintf(szBuf, "%i / %i", pStats->GetClipCount(3), pStats->GetAmmoCount(2));
		DrawHudText(szBuf, x + 103, y + 46, 1);
		nSlot++;
	}

	if (pStats->HaveWeapon(4))
	{
		if (pStats->GetPrimary() == 4)
		{
			g_pLTClient->SetOptimized2DColor(0xff4040);
		}
		else
		{
			g_pLTClient->SetOptimized2DColor(0xf0ff);
		}
		m_apElements[nSlot]->Draw(m_hScreen, LTNULL);
		x = m_apElements[nSlot]->m_nX;
		y = m_apElements[nSlot]->m_nY;
		m_apElements[10]->SetPos(x + 11, y);
		m_apElements[10]->Draw(m_hScreen, LTNULL);
		m_apElements[20]->SetPos(x + 1, y + 40);
		m_apElements[20]->Draw(m_hScreen, LTNULL);
		sprintf(szBuf, "%i / %i", pStats->GetClipCount(4), pStats->GetAmmoCount(3));
		DrawHudText(szBuf, x + 103, y + 46, 1);
	}

	return LTFALSE;
}

LTBOOL CDHHud::DrawSecondaryList()
{
	CDHPlayerStats* pStats = &g_pGameClientShell->m_PlayerStats;
	uint8 nSlot = 31;
	char szBuf[12];
	int x, y;

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
	g_pLTClient->SetOptimized2DColor(0xf0ff);

	if (pStats->HaveWeapon(0))
	{
		if (pStats->GetSecondary() == 0)
		{
			g_pLTClient->SetOptimized2DColor(0xff4040);
		}
		else
		{
			g_pLTClient->SetOptimized2DColor(0xf0ff);
		}
		m_apElements[nSlot]->Draw(m_hScreen, LTNULL);
		x = m_apElements[nSlot]->m_nX;
		y = m_apElements[nSlot]->m_nY;
		m_apElements[11]->SetPos(x + 50, y);
		m_apElements[11]->Draw(m_hScreen, LTNULL);
		m_apElements[18]->SetPos(x + 1, y + 40);
		m_apElements[18]->Draw(m_hScreen, LTNULL);
		sprintf(szBuf, "%i / %i", pStats->GetClipCount(0), pStats->GetAmmoCount(1));
		DrawHudText(szBuf, x + 103, y + 46, 1);
		nSlot = 32;
	}

	if (pStats->HaveWeapon(6))
	{
		if (pStats->GetSecondary() == 6)
		{
			g_pLTClient->SetOptimized2DColor(0xff4040);
		}
		else
		{
			g_pLTClient->SetOptimized2DColor(0xf0ff);
		}
		m_apElements[nSlot]->Draw(m_hScreen, LTNULL);
		x = m_apElements[nSlot]->m_nX;
		y = m_apElements[nSlot]->m_nY;
		m_apElements[12]->SetPos(x + 37, y);
		m_apElements[12]->Draw(m_hScreen, LTNULL);
		sprintf(szBuf, "%i", pStats->GetClipCount(6));
		DrawHudText(szBuf, x + 103, y + 46, 1);
		nSlot++;
	}

	if (pStats->HaveWeapon(7))
	{
		if (pStats->GetSecondary() == 7)
		{
			g_pLTClient->SetOptimized2DColor(0xff4040);
		}
		else
		{
			g_pLTClient->SetOptimized2DColor(0xf0ff);
		}
		m_apElements[nSlot]->Draw(m_hScreen, LTNULL);
		m_apElements[13]->SetPos(m_apElements[nSlot]->m_nX + 37, m_apElements[nSlot]->m_nY);
		m_apElements[13]->Draw(m_hScreen, LTNULL);
	}

	return LTFALSE;
}

// Draws a string in "font1": nAlign 0 from x, 1 centered on x, 2 ending at x
LTBOOL CDHHud::DrawHudText(char* szText, int x, int y, int nAlign)
{
	if (!szText) return LTTRUE;

	CInterfaceMgr* pIM = &g_pGameClientShell->m_InterfaceMgr;
	CDHFont* pFont = pIM->m_FontMgr.GetFont("font1");

	if (nAlign)
	{
		int nWidth, nHeight;
		pIM->MeasureString((intptr_t)pFont, szText, &nWidth, &nHeight);
		if (nAlign == 1)
		{
			x += nWidth / -2;
		}
		else if (nAlign == 2)
		{
			x -= nWidth;
		}
	}

	pIM->DrawString((intptr_t)pFont, x, y, szText, 0x80000000);
	return LTFALSE;
}

void CDHHud::SetMode(int nMode)
{
	int i;

	m_nMode = nMode;
	switch (nMode)
	{
		case 0:
		{
			for (i = 0; i < 7; i++)
			{
				m_apElements[27 + i]->m_nTargetX = m_nScreenWidth;
			}
		}
		break;

		case 1:
		{
			for (i = 0; i < 4; i++)
			{
				m_apElements[27 + i]->m_nTargetX = m_nScreenWidth - 151;
			}
			for (i = 0; i < 3; i++)
			{
				m_apElements[31 + i]->m_nTargetX = m_nScreenWidth;
			}
		}
		break;

		case 2:
		{
			for (i = 0; i < 3; i++)
			{
				m_apElements[31 + i]->m_nTargetX = m_nScreenWidth - 151;
			}
			for (i = 0; i < 4; i++)
			{
				m_apElements[27 + i]->m_nTargetX = m_nScreenWidth;
			}
		}
		break;

		default:
		{
			m_nMode = 0;
		}
		break;
	}
}

// Sends the server the camera's forward ray (message 0xd0), at most every 0.1 s while
// the crosshair is drawn. The two arguments are not read.
void DH_SendCameraRay(uint8* pCursor, uint8* pCursorSel)
{
	HOBJECT hCamera = DieHard_GetCamera();

	LTVector vPos;
	g_pLTClient->GetObjectPos(hCamera, &vPos);
	LTRotation rRot;
	g_pLTClient->GetObjectRotation(hCamera, &rRot);

	LTVector vU, vR, vF;
	g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

	float fDist = 5000.0f;
	if (g_pGameClientShell->m_WeaponModel.m_pWeapon)
	{
		fDist = (float)g_pGameClientShell->m_WeaponModel.m_pWeapon->nRange;
	}

	IntersectQuery iq;
	iq.m_From = vPos;
	iq.m_To = vPos + vF * fDist;

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xd0);
	g_pLTClient->WriteToMessageByte(hMessage, 1);
	g_pLTClient->WriteToMessageByte(hMessage, 1);
	g_pLTClient->WriteToMessageVector(hMessage, &iq.m_From);
	g_pLTClient->WriteToMessageVector(hMessage, &iq.m_To);
	g_pLTClient->EndMessage(hMessage);
}

// The crosshair, by the current weapon: a cursor surface in the screen's center,
// tinted red while the cursor is on slot 7, and for weapon 3 (the rifle) with the scope
// up the scope texture drawn through the draw primitive interface between four masking
// bars. A use cursor follows over cursor slots 1 to 6. Every 0.1 s the camera's ray goes
// to the server first.
void CDHHud::DrawCrosshair(HSURFACE hScreen, int nWidth, int nHeight)
{
	g_pLTClient->SetOptimized2DColor(0xf0ff);
	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);

	CDHPlayerStats* pStats = &g_pGameClientShell->m_PlayerStats;

	float fTime = g_pLTClient->GetTime();
	if (s_fDieHardNextRay < fTime)
	{
		s_fDieHardNextRay = fTime + 0.1f;
		DH_SendCameraRay(&m_nCursor, &m_nCursorSel);
	}

	switch (pStats->m_nCurWeapon)
	{
		case 0:
		{
			if (m_nCursor == 0xff || m_nCursor == 7 || m_nCursor == 8)
			{
				if (m_nCursorSel == 7)
				{
					g_pLTClient->SetOptimized2DColor(0xff4040);
					g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
				}
				else
				{
					g_pLTClient->SetOptimized2DColor(0xfff6);
					g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
				}
				DH_CURSOR_BLIT(hScreen, m_hPistolCursor, LTNULL,
					nWidth / 2 - 16, nHeight / 2 - 16, 0x80000000);
			}
		}
		break;

		case 1:
		{
			if (m_nCursor == 0xff || m_nCursor == 7 || m_nCursor == 8)
			{
				if (m_nCursorSel == 7)
				{
					g_pLTClient->SetOptimized2DColor(0xff4040);
					g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
				}
				else
				{
					g_pLTClient->SetOptimized2DColor(0xfff6);
					g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
				}
				DH_CURSOR_BLIT(hScreen, m_hSmgCursor, LTNULL,
					nWidth / 2 - 16, nHeight / 2 - 16, 0x80000000);
			}
		}
		break;

		case 2:
		{
			if (m_nCursor == 0xff || m_nCursor == 7 || m_nCursor == 8)
			{
				if (m_nCursorSel == 7)
				{
					g_pLTClient->SetOptimized2DColor(0xff4040);
					g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
				}
				else
				{
					g_pLTClient->SetOptimized2DColor(0xfff6);
					g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
				}
				DH_CURSOR_BLIT(hScreen, m_hM16Cursor, LTNULL,
					nWidth / 2 - 16, nHeight / 2 - 16, 0x80000000);
			}
		}
		break;

		case 3:
		{
			if (g_pGameClientShell->m_n324)
			{
				CDHHudDrawPrim* pDrawPrim = ((DHLTCLIENTVIEW*)g_pLTClient)->m_pDrawPrim;
				pDrawPrim->SetAlphaBlendMode(8);
				pDrawPrim->SetTexture(m_hCrosshair);
				pDrawPrim->SetZBufferMode(2);
				pDrawPrim->SetTransformType(1);

				DHPOLYF4 poly;
				float fCenterY = (float)(nHeight / 2);
				float fHalfX = (float)nHeight * 0.45f;
				float fHalfY = (nWidth / nHeight) * fHalfX;
				float fTop = fCenterY - fHalfY;
				float fWidth = (float)(nWidth + 33);
				pDrawPrim->SetXYWHF4(&poly, 0.0f, 0.0f, fWidth, fTop);
				pDrawPrim->SetRGBA(&poly, 0xff);
				pDrawPrim->DrawPrimF4(&poly, 1);

				float fBottom = fHalfY + fCenterY;
				pDrawPrim->SetXYWHF4(&poly, 0.0f, (float)(int)fBottom, fWidth, (float)((int)fTop + 33));
				pDrawPrim->SetRGBA(&poly, 0xff);
				pDrawPrim->DrawPrimF4(&poly, 1);

				float fHeight = (float)(nHeight + 33);
				float fCenterX = (float)(nWidth / 2);
				float fLeft = fCenterX - fHalfX;
				pDrawPrim->SetXYWHF4(&poly, 0.0f, 0.0f, fLeft, fHeight);
				pDrawPrim->SetRGBA(&poly, 0xff);
				pDrawPrim->DrawPrimF4(&poly, 1);

				float fRight = fCenterX + fHalfX;
				pDrawPrim->SetXYWHF4(&poly, (float)(int)fRight, 0.0f, fLeft + 33.0f, fHeight);
				pDrawPrim->SetRGBA(&poly, 0xff);
				pDrawPrim->DrawPrimF4(&poly, 1);

				DHPOLYFT4 scope;
				pDrawPrim->SetUV4(&scope, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
				pDrawPrim->SetXYWHFT4(&scope, fLeft - 1.0f, fTop - 1.0f,
					fRight - fLeft + 4.0f, fBottom - fTop + 2.0f);
				pDrawPrim->SetAlphaBlendMode(3);
				pDrawPrim->SetTexture(m_hCrosshair);
				pDrawPrim->SetColorOp(3);
				pDrawPrim->DrawPrimFT4(&scope, 1);
			}
			else
			{
				if (m_nCursor == 0xff || m_nCursor == 7 || m_nCursor == 8)
				{
					if (m_nCursorSel == 7)
					{
						g_pLTClient->SetOptimized2DColor(0xff4040);
						g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
					}
					else
					{
						g_pLTClient->SetOptimized2DColor(0xfff6);
						g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
					}
					DH_CURSOR_BLIT(hScreen, m_hAugCursor, LTNULL,
						nWidth / 2 - 16, nHeight / 2 - 16, 0x80000000);
				}
			}
		}
		break;

		case 4:
		{
			if (m_nCursor == 0xff || m_nCursor == 7 || m_nCursor == 8)
			{
				if (m_nCursorSel == 7)
				{
					g_pLTClient->SetOptimized2DColor(0xff4040);
					g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
				}
				else
				{
					g_pLTClient->SetOptimized2DColor(0xfff6);
					g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
				}
				DH_CURSOR_BLIT(hScreen, m_hM60Cursor, LTNULL,
					nWidth / 2 - 16, nHeight / 2 - 16, 0x80000000);
			}
		}
		break;

		case 7:
		{
			if (m_nCursor == 0xff || m_nCursor == 7 || m_nCursor == 8)
			{
				DH_CURSOR_BLIT(hScreen, m_hBlankCursor, LTNULL,
					nWidth / 2 - 16, nHeight / 2 - 16, 0x80000000);
			}
		}
		break;

		default:
		{
			if (m_nCursor == 0xff || m_nCursor == 7 || m_nCursor == 8)
			{
				DH_CURSOR_BLIT(hScreen, m_hBlankCursor, LTNULL,
					nWidth / 2 - 16, nHeight / 2 - 16, 0x80000000);
			}
		}
		break;
	}

	if (m_nCursor >= 1 && m_nCursor <= 6)
	{
		if (m_nCursor == 1 && m_nCursorSel == 1)
		{
			g_pLTClient->SetOptimized2DColor(0xff4040);
			g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
		}
		else
		{
			g_pLTClient->SetOptimized2DColor(0xfff6);
			g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
		}
		DH_CURSOR_BLIT(hScreen, m_hUseCursor, LTNULL,
			nWidth / 2 - 16, nHeight / 2 - 16, 0x80000000);
	}

	g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ALPHA);
}

void CDHHud::DrawChat(HSURFACE hScreen, int nWidth, int nHeight)
{
	if (m_bChatWindow)
	{
		g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ADD);
		g_pLTClient->SetOptimized2DColor(0xf0ff);
		DH_HudBlit(hScreen, m_hChatWindow, LTNULL, nWidth / 2 - 210, 0, 0x80000000);
	}
}

void CDHHud::DrawFill(HSURFACE hScreen, int nWidth, int nHeight)
{
	if (m_bFill)
	{
		LTRect rcFill(0, 0, 400, 200);
		g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ALPHA);
		g_pLTClient->SetOptimized2DColor(0xf0ff);
		DH_HudBlit(hScreen, m_hFill, &rcFill,
			(nWidth - 640) / 2 + 120, (nHeight - 480) / 2 + 100, 0x80000000);
		g_pLTClient->SetOptimized2DBlend(LTSURFACEBLEND_ALPHA);
		g_pLTClient->SetOptimized2DColor(0xffffff);

		HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xf9);
		g_pLTClient->EndMessage(hMessage);
	}
}

void CDHHud::CheckScreen(int nWidth, int nHeight)
{
	if (nWidth != m_nScreenWidth || nHeight != m_nScreenHeight)
	{
		SetScreen(nWidth, nHeight);
	}
}
