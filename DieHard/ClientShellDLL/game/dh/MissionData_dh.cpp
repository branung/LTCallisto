// Die Hard's CMissionData on the client, after NOLF's MissionData.cpp: WriteToMessage through the client
// interface and no ReadFromMessage, and of the searches only FindAmmo and FindWeapon

#include "ltbasedefs.h"
#include "iltclient.h"
#include <string.h>

#define WMGR_INVALID_ID		255


#include "WeaponMgr_dh.h"
extern CWeaponMgr* g_pWeaponMgr;

#include "MissionData_dh.h"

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

unsigned CMissionData::FindAmmo(int nID)
{
	unsigned i;
	for (i = 0; i < (unsigned)m_Ammo.GetSize(); i++)
	{
		if (m_Ammo[i]->m_nID == nID) break;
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

// The player's inventory to the server. NOLF's, through the client interface.
void CMissionData::WriteToMessage(HMESSAGEWRITE hMessage)
{
	if (!hMessage) return;

	g_pLTClient->WriteToMessageFloat(hMessage, (LTFLOAT)m_nMission);
	g_pLTClient->WriteToMessageFloat(hMessage, (LTFLOAT)m_nLevel);

	int nSize = m_Weapons.GetSize();

	g_pLTClient->WriteToMessageDWord(hMessage, (uint32)nSize);

	int i;
	for (i = 0; i < nSize; i++)
	{
		CWeaponData *pWeapon = m_Weapons[i];
		if (pWeapon)
		{
			pWeapon->WriteToMessage(hMessage);
		}
	}

	nSize = m_Ammo.GetSize();
	g_pLTClient->WriteToMessageDWord(hMessage, (uint32)nSize);

	for (i = 0; i < nSize; i++)
	{
		CAmmoData *pAmmo = m_Ammo[i];
		if (pAmmo)
		{
			pAmmo->WriteToMessage(hMessage);
		}
	}

	nSize = m_Mods.GetSize();
	g_pLTClient->WriteToMessageDWord(hMessage, (uint32)nSize);

	for (i = 0; i < nSize; i++)
	{
		CModData *pMods = m_Mods[i];
		if (pMods)
		{
			pMods->WriteToMessage(hMessage);
		}
	}

	nSize = m_Gear.GetSize();
	g_pLTClient->WriteToMessageDWord(hMessage, (uint32)nSize);

	for (i = 0; i < nSize; i++)
	{
		CGearData *pGear = m_Gear[i];
		if (pGear)
		{
			pGear->WriteToMessage(hMessage);
		}
	}
}

void CAmmoData::WriteToMessage(HMESSAGEWRITE hWrite)
{
	g_pLTClient->WriteToMessageFloat(hWrite, (LTFLOAT)m_nID);
	g_pLTClient->WriteToMessageFloat(hWrite, (LTFLOAT)m_nCount);
}

