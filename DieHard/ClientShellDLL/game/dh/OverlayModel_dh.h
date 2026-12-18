// Die Hard's CDHOverlayModel, out of WeaponModel_dh.h so that the client shell can hold the class

#ifndef __DH_OVERLAYMODEL_DH_H__
#define __DH_OVERLAYMODEL_DH_H__

#include "WeaponModelPort_dh.h"

class CDHOverlayModel
{
	public :

		CDHOverlayModel();
		virtual ~CDHOverlayModel();

		void		ResetAll(LTBOOL bRemoveModel);
		void		Reset(LTBOOL bRemoveModel);
		LTBOOL		Init(uint8 nWeaponId, uint8 nAmmoId);
		LTBOOL		Create();
		LTBOOL		CreateModel();
		HOBJECT		CreateModelObject(HOBJECT hOldObj, ObjectCreateStruct & createStruct);
		void		InitAnimations();
		void		Toggle();
		void		Activate();
		void		ActivateWhenHolstered();
		void		Deactivate();
		void		DeactivateForReload();
		WeaponState	UpdateModel(LTRotation rCamRot, LTVector vCamPos);
		WeaponState	UpdateSelect();
		WeaponState	UpdateDeselect();
		WeaponState	UpdateIdle();
		void		OnModelKey(HLOCALOBJ hObj, ArgList* pArgList);
		void		SetPendingWeapon(uint8 nWeaponId, LTBOOL bDieHard);
		void		SetVisible(LTBOOL bVis);
		void		Save(HMESSAGEWRITE hWrite);
		void		Load(HMESSAGEREAD hRead);
		void		Term();

		LTBOOL IsSelectAni(uint32 dwAni)
		{
			LTBOOL bRet = LTFALSE;
			for (int i=0; i < 2; i++)
			{
				if (dwAni == m_nSelectAnis[i]) bRet = LTTRUE;
			}
			return bRet;
		}

		LTBOOL IsDeselectAni(uint32 dwAni)
		{
			LTBOOL bRet = LTFALSE;
			for (int i=0; i < 2; i++)
			{
				if (dwAni == m_nDeselectAnis[i]) bRet = LTTRUE;
			}
			return bRet;
		}

		LTBOOL IsIdleAni(uint32 dwAni)
		{
			LTBOOL bRet = LTFALSE;
			for (int i=0; i < 2; i++)
			{
				if (dwAni == m_nIdleAnis[i]) bRet = LTTRUE;
			}
			return bRet;
		}

		HOBJECT			m_hObject;
		HMODELANIM		m_nSelectAnis[2];
		HMODELANIM		m_nDeselectAnis[2];
		HMODELANIM		m_nIdleAnis[2];
		int				m_nWeaponId;
		int				m_nAmmoId;
		DHWEAPON*		m_pWeapon;
		DHAMMO*			m_pAmmo;
		WeaponState		m_eState;				// 0, W_SELECT, W_DESELECT or 9 (none)
		WeaponState		m_eNextState;
		LTBOOL			m_bActive;
		LTBOOL			m_bDieHard3c;
		LTBOOL			m_bDieHard40;
		LTBOOL			m_bDieHard44;
		CPVFXMgr		m_PVFXMgr;
		uint8			m_nPendingWeaponId;
		LTBOOL			m_bPendingDieHard;
		LTBOOL			m_bDieHard160c;
		LTBOOL			m_bVisible;
};

#endif // __DH_OVERLAYMODEL_DH_H__
