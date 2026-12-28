// The camera's light add slots (CameraLightAdd_dh.cpp)

#ifndef __CAMERALIGHTADD_DH_H__
#define __CAMERALIGHTADD_DH_H__

#include "ltbasedefs.h"

#define DH_NUM_LIGHTADD_SLOTS	10

class CDHCameraLightAdd
{
public:
	CDHCameraLightAdd();
	~CDHCameraLightAdd();	// Empty

	void	Update();
	void	SetSlot(int nSlot, const LTVector & vColor);
	void	ClearSlot(int nSlot);
	void	ClearAll();
	void	Save();
	void	Restore();
	void	ForgetSaved();

	LTVector	m_avSlots[DH_NUM_LIGHTADD_SLOTS];
	LTVector	m_avSaved[DH_NUM_LIGHTADD_SLOTS];
	LTBOOL		m_bDirty;
	LTBOOL		m_bSaved;	// Set from Save until Restore
};

#endif // __CAMERALIGHTADD_DH_H__
