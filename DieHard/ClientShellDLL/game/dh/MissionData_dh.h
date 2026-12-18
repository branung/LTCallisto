// Die Hard's mission record and its array, the classes MissionData_dh.cpp implements

#ifndef __MISSIONDATA_DH_H__
#define __MISSIONDATA_DH_H__

#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#ifndef WMGR_INVALID_ID
#define WMGR_INVALID_ID		255
#endif
#include "DHArray.h"

class CAmmoData
{
  public:
	 CAmmoData() {m_nID = WMGR_INVALID_ID; m_nCount = 0;}
	virtual ~CAmmoData() {}

	void WriteToMessage(HMESSAGEWRITE hWrite);

	int		m_nID;
	int		m_nCount;
};

class CWeaponData
{
  public:
	CWeaponData() {m_nID = WMGR_INVALID_ID;}
	virtual ~CWeaponData() {}

	void WriteToMessage(HMESSAGEWRITE hWrite)
	{
		g_pLTClient->WriteToMessageFloat(hWrite, (LTFLOAT)m_nID);
	}

	int		m_nID;
};

class CModData
{
  public:
	CModData() {m_nID = WMGR_INVALID_ID;}
	virtual ~CModData() {}

	void WriteToMessage(HMESSAGEWRITE hWrite)
	{
		g_pLTClient->WriteToMessageFloat(hWrite, (LTFLOAT)m_nID);
	}

	int		m_nID;
};

class CGearData
{
  public:
	CGearData() {m_nID = WMGR_INVALID_ID;}
	virtual ~CGearData() {}

	void WriteToMessage(HMESSAGEWRITE hWrite)
	{
		g_pLTClient->WriteToMessageFloat(hWrite, (LTFLOAT)m_nID);
	}

	int		m_nID;
};

class CMissionData
{
public:
	CMissionData();
	virtual ~CMissionData();

	void		WriteToMessage(HMESSAGEWRITE hWrite);

	void		ClearWeapons();
	LTBOOL		AddWeapon(int weaponID);
	int			GetWeapons(CWeaponData **weapons, int nArraySize);
	CWeaponData* GetWeaponData(int nID);

	void		ClearAmmo();
	LTBOOL		AddAmmo(int ammoID, int count);
	int			GetAmmo(CAmmoData **ammo, int nArraySize);
	CAmmoData*	GetAmmoData(int nID);

	void		ClearMods();
	void		ClearGear();

	void		Clear();
	int			GetLevelNum() const { return m_nLevel; }

private:
	unsigned	FindAmmo(int nID);
	unsigned	FindWeapon(int nID);

	int m_nMission;
	int m_nLevel;
	CDHArray<CWeaponData*>	m_Weapons;
	CDHArray<CAmmoData*>	m_Ammo;
	CDHArray<CModData*>		m_Mods;
	CDHArray<CGearData*>	m_Gear;
};

#endif // __MISSIONDATA_DH_H__
