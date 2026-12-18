// Die Hard's MissionData, after NOLF's MissionData.cpp and .h, whose class and member names
// it keeps. Its differences from NOLF:
//  * The four lists are not NOLF's CMoArray but a plain growable array of pointers.
//    Indexing grows the array until the index fits.
//  * No WriteToMessage. ReadFromMessage takes the message only and reads
//    through the server interface.
//  * AddAmmo checks the ammo type with the weapon manager after adding the
//    record, and an id search per list backs the Get*Data functions.

#include "ltbasedefs.h"
#include "iltserver.h"
#include <string.h>

#include "dh/WeaponMgr_dh.h"

#include "missiondata_dh.h"


CMissionData::CMissionData()
{
	m_nMission = -1;
	m_nLevel = -1;

	m_Weapons.SetSize(0);
	m_Ammo.SetSize(0);
}

CMissionData::~CMissionData()
{
	Clear();
}

void CMissionData::Clear()
{
	m_nMission = -1;
	m_nLevel = -1;
	ClearWeapons();
	ClearAmmo();
	ClearMods();
	ClearGear();
}

void CMissionData::ClearWeapons()
{
	while (m_Weapons.GetSize() > 0)
	{
		CWeaponData* pData = m_Weapons[0];
		if (pData)
		{
			delete pData;
		}
		m_Weapons.Remove(0);
	}
}

LTBOOL CMissionData::AddWeapon(int weaponID)
{
	if (!GetWeaponData(weaponID))
	{
		CWeaponData* pData = new CWeaponData;
		m_Weapons.Add(pData);
		pData->m_nID = weaponID;
		return LTTRUE;
	}

	return LTFALSE;
}

int CMissionData::GetWeapons(CWeaponData **weapons, int nArraySize)
{
	int i;
	for (i = 0; i < nArraySize && i < m_Weapons.GetSize(); i++)
	{
		*weapons++ = m_Weapons[i];
	}

	return i;
}

CWeaponData* CMissionData::GetWeaponData(int nID)
{
	unsigned index = FindWeapon(nID);
	if (index >= (unsigned)m_Weapons.GetSize()) return LTNULL;

	return m_Weapons[index];
}

void CMissionData::ClearAmmo()
{
	while (m_Ammo.GetSize() > 0)
	{
		CAmmoData* pData = m_Ammo[0];
		if (pData)
		{
			delete pData;
		}
		m_Ammo.Remove(0);
	}
}

LTBOOL CMissionData::AddAmmo(int ammoID, int count)
{
	if (!count) return LTFALSE;

	CAmmoData* pData = GetAmmoData(ammoID);
	if (!pData)
	{
		pData = new CAmmoData;
		m_Ammo.Add(pData);
		pData->m_nID = ammoID;
	}

	if (!g_pWeaponMgr->IsValidAmmoType(ammoID)) return LTFALSE;

	pData->m_nCount += count;
	return LTTRUE;
}

int CMissionData::GetAmmo(CAmmoData **ammo, int nArraySize)
{
	int i;
	for (i = 0; i < nArraySize && i < m_Ammo.GetSize(); i++)
	{
		*ammo++ = m_Ammo[i];
	}

	return i;
}

CAmmoData* CMissionData::GetAmmoData(int nID)
{
	unsigned index = FindAmmo(nID);
	if (index >= (unsigned)m_Ammo.GetSize()) return LTNULL;

	return m_Ammo[index];
}

void CMissionData::ClearMods()
{
	while (m_Mods.GetSize() > 0)
	{
		CModData* pData = m_Mods[0];
		if (pData)
		{
			delete pData;
		}
		m_Mods.Remove(0);
	}
}

LTBOOL CMissionData::AddMod(int modID)
{
	if (!GetModData(modID))
	{
		CModData* pData = new CModData;
		m_Mods.Add(pData);
		pData->m_nID = modID;
		return LTTRUE;
	}

	return LTFALSE;
}

CModData* CMissionData::GetModData(int nID)
{
	unsigned index = FindMod(nID);
	if (index >= (unsigned)m_Mods.GetSize()) return LTNULL;

	return m_Mods[index];
}

void CMissionData::ClearGear()
{
	while (m_Gear.GetSize() > 0)
	{
		CGearData* pData = m_Gear[0];
		if (pData)
		{
			delete pData;
		}
		m_Gear.Remove(0);
	}
}

LTBOOL CMissionData::AddGear(int gearID)
{
	if (!GetGearData(gearID))
	{
		CGearData* pData = new CGearData;
		m_Gear.Add(pData);
		pData->m_nID = gearID;
		return LTTRUE;
	}

	return LTFALSE;
}

CGearData* CMissionData::GetGearData(int nID)
{
	unsigned index = FindGear(nID);
	if (index >= (unsigned)m_Gear.GetSize()) return LTNULL;

	return m_Gear[index];
}

unsigned CMissionData::FindAmmo(int nID)
{
	unsigned i;
	for (i = 0; i < (unsigned)m_Ammo.GetSize(); i++)
	{
		if (m_Ammo[i]->m_nID == nID) break;
	}
	return i;
}

unsigned CMissionData::FindMod(int nID)
{
	unsigned i;
	for (i = 0; i < (unsigned)m_Mods.GetSize(); i++)
	{
		if (m_Mods[i]->m_nID == nID) break;
	}
	return i;
}

unsigned CMissionData::FindGear(int nID)
{
	unsigned i;
	for (i = 0; i < (unsigned)m_Gear.GetSize(); i++)
	{
		if (m_Gear[i]->m_nID == nID) break;
	}
	return i;
}

unsigned CMissionData::FindWeapon(int nID)
{
	unsigned i;
	for (i = 0; i < (unsigned)m_Weapons.GetSize(); i++)
	{
		if (m_Weapons[i]->m_nID == nID) break;
	}
	return i;
}

void CMissionData::ReadFromMessage(HMESSAGEREAD hRead)
{
	if (!hRead) return;

	Clear();

	m_nMission = (int) g_pDHServerDE->ReadFromMessageFloat(hRead);
	m_nLevel = (int) g_pDHServerDE->ReadFromMessageFloat(hRead);

	int i;
	int numWeapons = g_pDHServerDE->ReadFromMessageDWord(hRead);
	CWeaponData weapon;
	for (i = 0; i < numWeapons; i++)
	{
		weapon.ReadFromMessage(hRead);
		AddWeapon(weapon.m_nID);
	}

	int numAmmo = g_pDHServerDE->ReadFromMessageDWord(hRead);
	CAmmoData ammo;
	for (i = 0; i < numAmmo; i++)
	{
		ammo.ReadFromMessage(hRead);
		AddAmmo(ammo.m_nID, ammo.m_nCount);
	}

	int numMods = g_pDHServerDE->ReadFromMessageDWord(hRead);
	CModData mod;
	for (i = 0; i < numMods; i++)
	{
		mod.ReadFromMessage(hRead);
		AddMod(mod.m_nID);
	}

	int numGear = g_pDHServerDE->ReadFromMessageDWord(hRead);
	CGearData gear;
	for (i = 0; i < numGear; i++)
	{
		gear.ReadFromMessage(hRead);
		AddGear(gear.m_nID);
	}
}

void CAmmoData::ReadFromMessage(HMESSAGEREAD hRead)
{
	m_nID    = (int) g_pDHServerDE->ReadFromMessageFloat(hRead);
	m_nCount = (int) g_pDHServerDE->ReadFromMessageFloat(hRead);
}
