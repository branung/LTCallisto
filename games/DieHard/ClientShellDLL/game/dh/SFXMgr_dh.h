// The client's special effect manager, the class SFXMgr_dh.cpp implements

#ifndef __SFXMGR_DH_H__
#define __SFXMGR_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "SpecialFX.h"
#include "SpecialFXList.h"
#define SFX_DH_SPOTLIGHT_ID		0x33
#define SFX_DH_TOTAL_NUMBER		SFX_DH_SPOTLIGHT_ID
#define DYN_ARRAY_SIZE		(SFX_DH_TOTAL_NUMBER + 1)

// ----------------------------------------------------------------------- //
// The manager.
// ----------------------------------------------------------------------- //

class CSFXMgr
{
	public :

		LTBOOL	Init(ILTClient* pClientDE);

		CSpecialFX* FindSpecialFX(uint8 nType, HLOCALOBJ hObj);

		void	RemoveSpecialFX(HLOCALOBJ hObj);
		void	UpdateSpecialFX();
		void	HandleSFXMsg(uint8 nId, HLOCALOBJ hObj, HMESSAGEREAD hMessage);

		void	RemoveAll();

		CSpecialFX* CreateSFX(uint8 nId, SFXCREATESTRUCT *psfxCreateStruct,
			HMESSAGEREAD hMessage=LTNULL, HOBJECT hServerObj=LTNULL);

		void	OnTouchNotify(HOBJECT hMain, CollisionInfo *pInfo, float forceMag);
		void	OnModelKey(HLOCALOBJ hObj, ArgList *pArgs);
		void	OnSFXMessage(HMESSAGEREAD hMessage);

		// DIEHARD: Die Hard's own
		void	CreateButeFX(uint8 nType, char* szName, HMESSAGEREAD hMessage);
		void	AdjustUpdateTimes(LTFLOAT fDelta);
		void	RemoveMarksOn(HOBJECT hObj);
		void	RemoveAllMarks();
		void	SetShowMarks(int nShowMarks);		// the decal switch's setter
		// the accessors InterfaceMgr_dh.cpp's debug display and ShellCamera_dh.cpp use
		CSFXMgr();						// in GameClientShell2_dh.cpp
		~CSFXMgr();
		CSpecialFXList* GetFXList(uint8 nType)
		{
			if (nType < 0 || nType >= DYN_ARRAY_SIZE) return LTNULL;
			return &m_dynSFXLists[nType];
		}
		CSpecialFXList*	GetCameraList() { return &m_cameraSFXList; }

	private :

		void	AddDynamicSpecialFX(CSpecialFX* pSFX, uint8 nId);
		void	UpdateDynamicSpecialFX();
		void	RemoveDynamicSpecialFX(HOBJECT hObj);
		void	RemoveAllDynamicSpecialFX();

		int		GetDynArrayIndex(uint8 nFXId)
		{
			if (nFXId < 0 || nFXId >= DYN_ARRAY_SIZE)
			{
				return 0;
			}

			return nFXId;
		}

		unsigned int GetDynArrayMaxNum(uint8 nIndex);

	public :

		LTBOOL			m_bShowMarks;					// the decal setting
		ILTClient*		m_pClientDE;
		CSpecialFXList	m_dynSFXLists[DYN_ARRAY_SIZE];
		CSpecialFXList	m_cameraSFXList;
};

#endif // __SFXMGR_DH_H__
