// Die Hard's player stats: health, stamina, morale, the ammo and weapon arrays and the current weapons

#include "GameClientShell_dh.h"

LTBOOL DieHard_HaveClientShell();			// in ShellGlue.cpp

// The weapon manager's records
#include "WeaponMgr_dh.h"

#include "WeaponMgr_dh.h"

#include "MissionData_dh.h"

#include "Radio_dh.h"
extern CDHRadio g_DieHardRadio;

uint8 CDHPlayerStats::GetPrimary()
{
	return m_nPrimary;
}

uint8 CDHPlayerStats::GetSecondary()
{
	return m_nSecondary;
}

void CDHPlayerStats::SetPrimary(uint8 nWeaponId)
{
	m_nPrimary = nWeaponId;
}

void CDHPlayerStats::SetSecondary(uint8 nWeaponId)
{
	m_nSecondary = nWeaponId;
}

CDHPlayerStats::CDHPlayerStats()
{
	m_nCurWeapon	= 0xff;
	m_nCurAmmo		= 0xff;
	m_nPrimary		= 0xff;
	m_nSecondary	= 0xff;

	m_pnAmmo		= LTNULL;
	m_pnClip			= LTNULL;
	m_pbHaveAmmo			= LTNULL;
	m_pbHaveWeapon			= LTNULL;

	m_nHealth		= 100;
	m_nStamina		= 100;
	m_f0c			= 1.0f;
	m_nMorale		= 100;

	int i;
	for (i = 0; i < 4; i++)
	{
		m_an24[i] = -1;
	}
	for (i = 0; i < 3; i++)
	{
		m_an34[i] = -1;
	}

	m_n40 = 1;
}

CDHPlayerStats::~CDHPlayerStats()
{
	Term();
}

// Resets every weapon and every ammo type but 8 and 9
void CDHPlayerStats::ResetInventory()
{
	g_pWeaponMgr->GetFirstWeaponCommandId();

	int i;
	for (i = 0; i < g_pWeaponMgr->GetNumWeapons(); i++)
	{
		if (i == 8 || i == 9) continue;
		UpdateAmmo(i, 0xff, 0, LTTRUE, LTTRUE);
	}

	for (i = 0; i < g_pWeaponMgr->GetNumAmmoTypes(); i++)
	{
		if (i == 8 || i == 9) continue;
		UpdateAmmo(0xff, i, 100, LTFALSE, LTTRUE);
	}
}

LTBOOL CDHPlayerStats::Init()
{
	if (!g_pLTClient) return LTFALSE;

	Term();

	int nNumAmmo = g_pWeaponMgr->GetNumAmmoTypes();
	if (nNumAmmo > 0)
	{
		m_pnAmmo = new uint32[nNumAmmo];
		m_pbHaveAmmo = new uint32[nNumAmmo];
		memset(m_pnAmmo, 0, sizeof(uint32) * nNumAmmo);
		memset(m_pbHaveAmmo, 0, sizeof(uint32) * nNumAmmo);
	}

	int nNumWeapons = g_pWeaponMgr->GetNumWeapons();
	if (nNumWeapons > 0)
	{
		m_pnClip = new uint32[nNumWeapons];
		m_pbHaveWeapon = new uint32[nNumWeapons];
		memset(m_pbHaveWeapon, 0, sizeof(uint32) * nNumWeapons);
		memset(m_pnClip, 0, sizeof(uint32) * nNumWeapons);
	}

	return LTTRUE;
}

void CDHPlayerStats::Term()
{
	if (!g_pLTClient) return;

	if (m_pnAmmo)
	{
		delete [] m_pnAmmo;
		m_pnAmmo = LTNULL;
	}

	if (m_pnClip)
	{
		delete [] m_pnClip;
		m_pnClip = LTNULL;
	}

	if (m_pbHaveAmmo)
	{
		delete [] m_pbHaveAmmo;
		m_pbHaveAmmo = LTNULL;
	}

	if (m_pbHaveWeapon)
	{
		delete [] m_pbHaveWeapon;
		m_pbHaveWeapon = LTNULL;
	}
}

// Asks whether the shell exists and does nothing with the answer
void CDHPlayerStats::OnEnterWorld(int n)
{
	if (!g_pLTClient) return;
	DieHard_HaveClientShell();
}

// NOLF's UpdateWeapon without the HUD work.
void CDHPlayerStats::UpdateWeapon(uint8 nWeaponId, uint8 nAmmoId, int bForce)
{
	if (!DieHard_HaveClientShell()) return;
	if (!g_pWeaponMgr->IsValidWeapon(nWeaponId)) return;

	if (bForce || m_nCurWeapon != nWeaponId || m_nCurAmmo != nAmmoId)
	{
		m_nCurWeapon = nWeaponId;
		m_nCurAmmo = nAmmoId;
	}
}

// The shell's message handler sets it
void CDHPlayerStats::UpdateHealth(int nHealth)
{
	m_nHealth = nHealth;
}

void CDHPlayerStats::UpdateStamina(int nStamina)
{
	m_nStamina = nStamina;
}

void CDHPlayerStats::UpdateMorale(int nMorale)
{
	m_nMorale = nMorale;
}

// NOLF's UpdateAmmo without the mission's one time weapons, the mods, the automatic switch or the pickup messages.
// A pickup of weapon 0 clears the secondary, the first of weapons 1 to 4 becomes the primary, and weapon 6 has its clip filled at once.
void CDHPlayerStats::UpdateAmmo(uint8 nWeaponId, uint8 nAmmoId, uint32 nAmmo,
								LTBOOL bPickedup, LTBOOL bDisplayMsg)
{
	if (!g_pLTClient || !g_pWeaponMgr) return;
	if (!m_pnAmmo || !m_pnClip || !m_pbHaveWeapon) return;

	LTBOOL bHadWeapon = LTFALSE;
	if (g_pWeaponMgr->IsValidWeapon(nWeaponId) && m_pbHaveWeapon[nWeaponId])
	{
		bHadWeapon = LTTRUE;
	}

	WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(nWeaponId);
	AMMO* pAmmo = g_pWeaponMgr->GetAmmo(nAmmoId);

	if (bPickedup && g_pWeaponMgr->IsValidWeapon(nWeaponId))
	{
		m_pbHaveWeapon[nWeaponId] = LTTRUE;

		if (nWeaponId == 13)
		{
			g_DieHardRadio.SetHaveWeapon(LTTRUE);
		}

		if (nWeaponId == 0)
		{
			m_nSecondary = 0;
		}

		if (m_nPrimary == 0xff)
		{
			if (nWeaponId == 1 || nWeaponId == 2 || nWeaponId == 3 || nWeaponId == 4)
			{
				m_n40 = 0;
				m_nPrimary = nWeaponId;
			}
		}
	}

	volatile LTBOOL bInfiniteAmmo = pWeapon ? pWeapon->bInfiniteAmmo : LTFALSE;

	if (pAmmo && !bInfiniteAmmo)
	{
		uint32 nMaxAmmo = pAmmo->GetMaxAmount(LTNULL) - m_pnAmmo[nAmmoId];
		uint32 nRoom = nMaxAmmo;

		if (nWeaponId == 6)
		{
			nRoom = pAmmo->GetMaxAmount(LTNULL) - GetClipCount(6);
		}

		if (nAmmo > nRoom) nAmmo = nRoom;

		m_pnAmmo[nAmmoId] += nAmmo;
		if (nAmmo > 0)
		{
			m_pbHaveAmmo[nAmmoId] = LTTRUE;
		}

		if (nWeaponId == 6)
		{
			FillClip(pWeapon->nId, pWeapon->aAmmoTypes[0], nMaxAmmo);
		}
	}

	if (!bHadWeapon && pAmmo && pWeapon && bPickedup)
	{
		FillClip(pWeapon->nId, pWeapon->aAmmoTypes[0],
			nAmmo > (uint32)pWeapon->nShotsPerClip ? pWeapon->nShotsPerClip : nAmmo);
	}
}

// NOLF's Save, on Die Hard's fields.
// The ammo loop writes the clip array by ammo id, and five slot words, one more than the array holds.
void CDHPlayerStats::Save(HMESSAGEWRITE hWrite)
{
	if (!g_pLTClient || !g_pWeaponMgr) return;

	int nNumAmmoTypes = g_pWeaponMgr->GetNumAmmoTypes();
	uint8 i;
	for (i = 0; i < nNumAmmoTypes; i++)
	{
		g_pLTClient->WriteToMessageByte(hWrite, m_pbHaveAmmo[i]);
		g_pLTClient->WriteToMessageDWord(hWrite, m_pnAmmo[i]);
		g_pLTClient->WriteToMessageDWord(hWrite, m_pnClip[i]);
	}

	int nNumWeapons = g_pWeaponMgr->GetNumWeapons();
	for (i = 0; i < nNumWeapons; i++)
	{
		g_pLTClient->WriteToMessageByte(hWrite, m_pbHaveWeapon[i]);
	}

	g_pLTClient->WriteToMessageByte(hWrite, m_nCurWeapon);
	g_pLTClient->WriteToMessageByte(hWrite, m_nCurAmmo);
	g_pLTClient->WriteToMessageByte(hWrite, m_nPrimary);
	g_pLTClient->WriteToMessageByte(hWrite, m_nSecondary);

	int j;
	for (j = 0; j < 5; j++)
	{
		g_pLTClient->WriteToMessageWord(hWrite, m_an24[j]);
	}
	for (j = 0; j < 3; j++)
	{
		g_pLTClient->WriteToMessageWord(hWrite, m_an34[j]);
	}

	g_pLTClient->WriteToMessageByte(hWrite, m_nHealth);
	g_pLTClient->WriteToMessageByte(hWrite, m_nStamina);
	g_pLTClient->WriteToMessageByte(hWrite, m_nMorale);
	g_pLTClient->WriteToMessageFloat(hWrite, m_f0c);
}

// NOLF's Load, mirroring Save. It clears weapon 0's infinite ammo flag first.
void CDHPlayerStats::Load(HMESSAGEREAD hRead)
{
	if (!g_pLTClient || !g_pWeaponMgr) return;

	g_pWeaponMgr->GetWeapon(0)->bInfiniteAmmo = LTFALSE;

	uint8 i;
	int nNumAmmoTypes = g_pWeaponMgr->GetNumAmmoTypes();
	for (i = 0; i < nNumAmmoTypes; i++)
	{
		m_pbHaveAmmo[i]	= g_pLTClient->ReadFromMessageByte(hRead);
		m_pnAmmo[i]		= g_pLTClient->ReadFromMessageDWord(hRead);
		m_pnClip[i]		= g_pLTClient->ReadFromMessageDWord(hRead);
	}

	int nNumWeapons = g_pWeaponMgr->GetNumWeapons();
	for (i = 0; i < nNumWeapons; i++)
	{
		m_pbHaveWeapon[i] = g_pLTClient->ReadFromMessageByte(hRead);
	}

	g_DieHardRadio.SetHaveWeapon(m_pbHaveWeapon[13]);

	m_nCurWeapon	= g_pLTClient->ReadFromMessageByte(hRead);
	m_nCurAmmo		= g_pLTClient->ReadFromMessageByte(hRead);
	m_nPrimary		= g_pLTClient->ReadFromMessageByte(hRead);
	m_nSecondary	= g_pLTClient->ReadFromMessageByte(hRead);

	if (m_pbHaveWeapon[1] || m_pbHaveWeapon[2] || m_pbHaveWeapon[3] || m_pbHaveWeapon[4])
	{
		m_n40 = 1;
	}

	int j;
	for (j = 0; j < 5; j++)
	{
		m_an24[j] = (int16)g_pLTClient->ReadFromMessageWord(hRead);
	}
	for (j = 0; j < 3; j++)
	{
		m_an34[j] = (int16)g_pLTClient->ReadFromMessageWord(hRead);
	}

	m_nHealth	= g_pLTClient->ReadFromMessageByte(hRead);
	m_nStamina	= g_pLTClient->ReadFromMessageByte(hRead);
	m_nMorale	= g_pLTClient->ReadFromMessageByte(hRead);
	m_f0c		= g_pLTClient->ReadFromMessageFloat(hRead);
}

uint32 CDHPlayerStats::GetAmmoCount(uint8 nAmmoId)
{
	if (m_pnAmmo && g_pWeaponMgr->IsValidAmmoType(nAmmoId))
	{
		return m_pnAmmo[nAmmoId];
	}

	return 0;
}

void CDHPlayerStats::SetAmmoCount(uint8 nAmmoId, uint32 nAmmo)
{
	if (m_pnAmmo && g_pWeaponMgr->IsValidAmmoType(nAmmoId))
	{
		m_pnAmmo[nAmmoId] = nAmmo;
	}
}

// Moves rounds from the ammo pool into the weapon's clip, up to nClipSize, and tells the server
void CDHPlayerStats::FillClip(int nWeaponId, int nAmmoId, int nClipSize)
{
	uint32 nAmmo = GetAmmoCount(nAmmoId);
	uint32 nTotal = GetAmmoCount(nAmmoId);

	uint32 nNeeded = nClipSize - GetClipCount(nWeaponId);
	if (nAmmo >= nNeeded) nAmmo = nNeeded;

	SetAmmoCount(nAmmoId, GetAmmoCount(nAmmoId) - nAmmo);

	if (nTotal >= nClipSize)
	{
		SetClipCount(nWeaponId, nClipSize);
	}
	else if (GetClipCount(nWeaponId) + nTotal >= nClipSize)
	{
		SetClipCount(nWeaponId, nClipSize);
	}
	else
	{
		SetClipCount(nWeaponId, GetClipCount(nWeaponId) + nTotal);
	}

	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0x85);
	g_pLTClient->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
}

int CDHPlayerStats::GetClipCount(uint8 nWeaponId)
{
	if (m_pnClip && g_pWeaponMgr->IsValidWeapon(nWeaponId))
	{
		return m_pnClip[nWeaponId];
	}

	return 0;
}

void CDHPlayerStats::SetClipCount(uint8 nWeaponId, int nAmmo)
{
	if (m_pnClip && g_pWeaponMgr->IsValidWeapon(nWeaponId))
	{
		m_pnClip[nWeaponId] = nAmmo;
	}
}

void CDHPlayerStats::AddWeaponSlot(uint8 nWeaponId)
{
	switch (nWeaponId)
	{
		case 0: m_an34[0] = 0; break;
		case 1: m_an24[0] = 1; break;
		case 2: m_an24[1] = 2; break;
		case 3: m_an24[2] = 3; break;
		case 4: m_an24[3] = 4; break;
		case 6: m_an34[2] = 6; break;
		case 7: m_an34[1] = 7; break;
	}
}

LTBOOL CDHPlayerStats::HaveWeapon(uint8 nWeaponId)
{
	if (!m_pbHaveWeapon) return LTFALSE;
	if (!g_pWeaponMgr->IsValidWeapon(nWeaponId)) return LTFALSE;
	return m_pbHaveWeapon[nWeaponId];
}

// NOLF's Setup: only on the mission's first level. The third loop fills
// each weapon's clip, passing the ammo count where the ammo id belongs.
void CDHPlayerStats::Setup(CMissionData* pMissionData, LTBOOL bFillClips)
{
	if (!pMissionData || pMissionData->GetLevelNum() > 0) return;

	if (!m_pnAmmo || !m_pbHaveWeapon) return;

	DropInventory();

	CWeaponData* weapons[100];
	int nNumWeapons = pMissionData->GetWeapons(weapons, 100);

	int i;
	for (i = 0; i < nNumWeapons; i++)
	{
		UpdateAmmo(weapons[i]->m_nID, 0xff, 0, LTTRUE, LTTRUE);
		AddWeaponSlot(weapons[i]->m_nID);
	}

	CAmmoData* ammo[100];
	int nNum = pMissionData->GetAmmo(ammo, 100);

	for (i = 0; i < nNum; i++)
	{
		UpdateAmmo(0xff, ammo[i]->m_nID, ammo[i]->m_nCount, LTFALSE, LTTRUE);
	}

	for (i = 0; i < nNumWeapons; i++)
	{
		WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(weapons[i]->m_nID);
		if (!pWeapon->bInfiniteAmmo && bFillClips)
		{
			FillClip(pWeapon->nId, nNum, pWeapon->nShotsPerClip);
		}
	}
}

void CDHPlayerStats::DropInventory()
{
	int nNumAmmoTypes = g_pWeaponMgr->GetNumAmmoTypes();
	if (nNumAmmoTypes > 0)
	{
		memset(m_pnAmmo, 0, sizeof(uint32) * nNumAmmoTypes);
		memset(m_pbHaveAmmo, 0, sizeof(uint32) * nNumAmmoTypes);
	}

	int nNumWeapons = g_pWeaponMgr->GetNumWeapons();
	if (nNumWeapons > 0)
	{
		memset(m_pbHaveWeapon, 0, sizeof(uint32) * nNumWeapons);
		memset(m_pnClip, 0, sizeof(uint32) * nNumWeapons);
	}

	m_nPrimary		= 0xff;
	m_nSecondary	= 0xff;
	m_nCurWeapon	= 0xff;
	m_nCurAmmo		= 0xff;

	int i;
	for (i = 0; i < 5; i++)
	{
		m_an24[i] = -1;
	}
	for (i = 0; i < 3; i++)
	{
		m_an34[i] = -1;
	}
}

int CDHPlayerStats::GetNumPrimaryWeapons()
{
	int nCount = 0;
	for (int i = 0; i < 4; i++)
	{
		if (HaveWeapon(i + 1)) nCount++;
	}
	return nCount;
}

int CDHPlayerStats::GetNumSecondaryWeapons()
{
	int nCount = 0;
	if (HaveWeapon(0)) nCount++;
	if (HaveWeapon(7)) nCount++;
	if (HaveWeapon(6)) nCount++;
	return nCount;
}

// An empty member the shell calls from Update and OnExitWorld
void CDHPlayerStats::Update()
{
}
