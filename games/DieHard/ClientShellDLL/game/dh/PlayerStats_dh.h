// The player stats class PlayerStats_dh.cpp implements, in its own header so other units can use it

#ifndef __PLAYERSTATS_DH_H__
#define __PLAYERSTATS_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"

// The player's stats. Names follow NOLF's CPlayerStats where the role is NOLF's.
class CMissionData;
class CDHPlayerStats
{
public:
	CDHPlayerStats();
	~CDHPlayerStats();
	uint8	GetPrimary();
	uint8	GetSecondary();
	void	SetPrimary(uint8 nWeaponId);
	void	SetSecondary(uint8 nWeaponId);
	void	ResetInventory();
	LTBOOL	Init();
	void	Term();					// called from OnEngineTerm
	void	OnEnterWorld(int n);
	void	UpdateWeapon(uint8 nWeaponId, uint8 nAmmoId, int bForce);
	void	UpdateHealth(int nHealth);
	void	UpdateStamina(int nStamina);
	void	UpdateMorale(int nMorale);
	void	UpdateAmmo(uint8 nWeaponId, uint8 nAmmoId, uint32 nAmmo, LTBOOL bPickedup, LTBOOL bDisplayMsg);
	void	Save(HMESSAGEWRITE hWrite);
	void	Load(HMESSAGEREAD hRead);
	uint32	GetAmmoCount(uint8 nAmmoId);
	void	SetAmmoCount(uint8 nAmmoId, uint32 nAmmo);
	void	FillClip(int nWeaponId, int nAmmoId, int nClipSize);
	int		GetClipCount(uint8 nWeaponId);
	void	SetClipCount(uint8 nWeaponId, int nAmmo);
	void	AddWeaponSlot(uint8 nWeaponId);
	LTBOOL	HaveWeapon(uint8 nWeaponId);
	void	Setup(CMissionData* pMissionData, LTBOOL bFillClips);
	void	DropInventory();
	int		GetNumPrimaryWeapons();			// weapons 1 to 4 held
	int		GetNumSecondaryWeapons();		// weapons 0, 7 and 6 held
	void	Update();

	int		m_nHealth;
	int		m_nStamina;
	int		m_nMorale;
	float	m_f0c;
	uint32*	m_pnAmmo;						// one per ammo type
	uint32*	m_pnClip;						// one per weapon: the rounds in its clip
	uint32*	m_pbHaveAmmo;					// one per ammo type
	uint32*	m_pbHaveWeapon;					// one per weapon
	uint8	m_nCurWeapon;
	uint8	m_nCurAmmo;
	uint8	m_nPrimary;
	uint8	m_nSecondary;
		// Save, Load and Reset run m_an24 to index 4, which is m_an34[0], so the union makes that defined for GCC
	union
	{
		int	m_an24[7];
		struct { int m_an24Pad[4]; int m_an34[3]; };
	};
	int		m_n40;
};

#endif // __PLAYERSTATS_DH_H__
