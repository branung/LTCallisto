// The classes of missiondata_dh.cpp
#ifndef __DH_MISSIONDATA_H__
#define __DH_MISSIONDATA_H__

#include "ltbasedefs.h"
#include "iltserver.h"

#ifndef WMGR_INVALID_ID
#define WMGR_INVALID_ID		255
#endif

// Set by CreateServerShell
extern ILTServer* g_pDHServerDE;

// Die Hard's growable array of pointers.
template <class T>
class CDHArray
{
public:
	CDHArray()
	{
		m_nSize = 0;
		m_nGrowBy = 0x80;
		m_pData = LTNULL;
		m_nCapacity = 0;
	}

	~CDHArray()
	{
		delete m_pData;
		m_pData = LTNULL;
		m_nCapacity = 0;
		m_nSize = 0;
	}

	void	SetSize(int nSize);
	void	Add(T toAdd);
	void	Remove(int nIndex);
	LTBOOL	Grow();

	int		GetSize() const { return m_nSize; }

	T& operator[](int nIndex)
	{
		while (nIndex >= m_nCapacity)
		{
			Grow();
		}
		return m_pData[nIndex];
	}

	T*		m_pData;
	int		m_nCapacity;
	int		m_nGrowBy;
	int		m_nSize;
};

template <class T>
void CDHArray<T>::SetSize(int nSize)
{
	if (nSize == 0)
	{
		delete m_pData;
		m_pData = LTNULL;
		m_nCapacity = 0;
		m_nSize = 0;
	}
	else if (m_nCapacity < nSize)
	{
		int nGrowBy = m_nGrowBy;
		m_nGrowBy = nSize - m_nCapacity;
		Grow();
		m_nGrowBy = nGrowBy;
	}

	m_nCapacity = 0;
}

template <class T>
void CDHArray<T>::Add(T toAdd)
{
	if (m_nSize == m_nCapacity)
	{
		Grow();
	}

	m_pData[m_nSize] = toAdd;
	m_nSize++;
}

template <class T>
void CDHArray<T>::Remove(int nIndex)
{
	if (nIndex < 0 || nIndex >= m_nSize) return;

	for (; nIndex < m_nSize - 1; nIndex++)
	{
		m_pData[nIndex] = m_pData[nIndex + 1];
	}

	m_nSize--;
}

template <class T>
LTBOOL CDHArray<T>::Grow()
{
	T* pNew = (T*)operator new((m_nCapacity + m_nGrowBy) * sizeof(T));
	if (!pNew) return LTFALSE;

	if (m_nSize)
	{
		memcpy(pNew, m_pData, m_nCapacity * sizeof(T));
	}
	else
	{
		for (int i = 0; i < m_nCapacity; i++)
		{
			pNew[i] = m_pData[i];
		}
	}

	delete m_pData;
	m_nCapacity += m_nGrowBy;
	m_pData = pNew;
	return LTTRUE;
}

class CAmmoData
{
  public:
	 CAmmoData() {m_nID = WMGR_INVALID_ID; m_nCount = 0;}
	virtual ~CAmmoData() {}

	void ReadFromMessage(HMESSAGEREAD hRead);

	int		m_nID;
	int		m_nCount;
};

class CWeaponData
{
  public:
	CWeaponData() {m_nID = WMGR_INVALID_ID;}
	virtual ~CWeaponData() {}

	void ReadFromMessage(HMESSAGEREAD hRead)
	{
		m_nID = (int) g_pDHServerDE->ReadFromMessageFloat(hRead);
	}

	int		m_nID;
};

class CModData
{
  public:
	CModData() {m_nID = WMGR_INVALID_ID;}
	virtual ~CModData() {}

	void ReadFromMessage(HMESSAGEREAD hRead)
	{
		m_nID = (int) g_pDHServerDE->ReadFromMessageFloat(hRead);
	}

	int		m_nID;
};

class CGearData
{
  public:
	CGearData() {m_nID = WMGR_INVALID_ID;}
	virtual ~CGearData() {}

	void ReadFromMessage(HMESSAGEREAD hRead)
	{
		m_nID = (int) g_pDHServerDE->ReadFromMessageFloat(hRead);
	}

	int		m_nID;
};

class CMissionData
{
public:
	CMissionData();
	virtual ~CMissionData();

	void		ReadFromMessage(HMESSAGEREAD hRead);

	void		ClearWeapons();
	LTBOOL		AddWeapon(int weaponID);
	int			GetWeapons(CWeaponData **weapons, int nArraySize);
	CWeaponData* GetWeaponData(int nID);

	void		ClearAmmo();
	LTBOOL		AddAmmo(int ammoID, int count);
	int			GetAmmo(CAmmoData **ammo, int nArraySize);
	CAmmoData*	GetAmmoData(int nID);

	void		ClearMods();
	LTBOOL		AddMod(int modID);
	CModData*	GetModData(int nID);

	void		ClearGear();
	LTBOOL		AddGear(int gearID);
	CGearData*	GetGearData(int nID);

	void		Clear();

private:
	unsigned	FindAmmo(int nID);
	unsigned	FindMod(int nID);
	unsigned	FindGear(int nID);
	unsigned	FindWeapon(int nID);

public:
	int m_nMission;
	int m_nLevel;
	CDHArray<CWeaponData*>	m_Weapons;
	CDHArray<CAmmoData*>	m_Ammo;
	CDHArray<CModData*>		m_Mods;
	CDHArray<CGearData*>	m_Gear;
};

#endif
