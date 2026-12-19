// The fire manager (fire_dh.cpp): every fire, and the fire sound

#ifndef __FIRE_DH_H__
#define __FIRE_DH_H__

#include "ltbasedefs.h"
#include "dh/TemplateList.h"

class CFire;

class CFireMgr
{
public:
	CFireMgr();
	~CFireMgr();

	void	RemoveAll();
	void	Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void	Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	void	StartSound();
	void	StopSound();
	void	SetVolume();
	void	UpdateSound();
	void	Update();
	void	Spray(LTVector* pvPos, LTVector* pvDir);
	LTBOOL	FindSpreadPos(CFire* pFire, LTVector* pvPos, int* pnIndex, LTFLOAT fDist);
	LTBOOL	IsInFire(LTVector* pvPos);

	CTList<CFire*>	m_Fires;
	uint8		m_b18;
	uint8		m_b19[3];	// saved raw from here
	LTBOOL		m_bRemoving;		// RemoveAll is removing the fires
	int			m_n20;				// 100
	LTFLOAT		m_fLastUpdate;
	LTFLOAT		m_f28;
	LTFLOAT		m_fLastSound;
	LTFLOAT		m_fVolume;
	LTFLOAT		m_fVolumeDir;		// 1 rising, -1 falling, 0 steady
	LTFLOAT		m_fVolumeTarget;
};

extern CFireMgr g_FireMgr;

#endif // __FIRE_DH_H__
