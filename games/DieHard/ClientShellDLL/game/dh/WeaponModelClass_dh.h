// Die Hard's CWeaponModel, apart from WeaponModel_dh.h so the client shell can hold the real class

#ifndef __DH_WEAPONMODELCLASS_DH_H__
#define __DH_WEAPONMODELCLASS_DH_H__

#include "WeaponModelPort_dh.h"

class CWeaponModel
{
	public :

		CWeaponModel();
		virtual ~CWeaponModel();

		LTBOOL Init();							// TRUE

		// NOLF's Create, with a fifth argument: for weapon 11 it lights the lighter instead of playing the select.
		// dwAmmo is not read.
		LTBOOL Create(ILTClient* pClientDE, uint8 nWeaponId, uint8 nAmmoId, uint32 dwAmmo, LTBOOL bLighterOn);

		void UpdateBob(LTFLOAT fWidth, LTFLOAT fHeight);
		void InitAnimations();
		void Reset();
		void RemoveModel();
		void Disable(LTBOOL bDisable);
		void SetVisible(LTBOOL bVis);
		void CreateFlash();
		void CreateModel();
		HOBJECT CreateModelObject(HOBJECT hOldObj, ObjectCreateStruct & createStruct);
		void UpdateFlash(int eState);
		LTVector GetModelPos() const;
		LTRotation GetModelRot() const;
		WeaponState UpdateModelState(LTBOOL bFire);
		int GetRequestedWeaponId();
		WeaponState Fire(LTBOOL bUpdateAmmo);
		void DecrementAmmo();
		void UpdateFiring();
		void UpdateNonFiring();
		void HandleInternalWeaponChange(uint8 nWeaponId, LTBOOL bDieHard);
		void DoWeaponChange(uint8 nWeaponId, LTBOOL bDieHard);
		void ReloadClip(LTBOOL bPlayReload, int nNewAmmo, LTBOOL bForce);
		void DoSpecialWeaponChange();
		LTBOOL IsOutOfAmmo(uint8 nWeaponId);
		LTBOOL GetBestAvailableAmmoType(uint8 nWeaponId, int & nAmmoType);
		LTVector GetShellEjectPos(LTVector & vOriginalPos);
		uint32 GetSelectAni();
		uint32 GetDeselectAni();
		LTBOOL IsFireAni(uint32 dwAni);
		LTBOOL IsIdleAni(uint32 dwAni);
		uint32 GetFireAni(FireType eFireType);
		uint32 GetIdleAni();
		void Select();
		void Deselect(LTBOOL bNoAni);
		void HandleFireKeyDown();
		WeaponState UpdateWeaponModel(LTRotation rCamRot, LTVector vCamPos, LTBOOL bFire, FireType eFireType);
		LTVector GetWeaponOffset()
		{
		    LTVector vRet;
			vRet.Init();

			if (!m_pWeapon) return vRet;
			return m_pWeapon->vPos;
		}
		LTVector GetMuzzleOffset()
		{
		    LTVector vRet;
			vRet.Init();

			if (!m_pWeapon) return vRet;
			return m_pWeapon->vMuzzlePos;
		}
		void ClientFire(LTVector & vPath, LTVector & vFirePos);
		void DoProjectile();
		void DoVector();
		HLOCALOBJ CreateServerObj();
		void SendFireMsg();
		void AddImpact(HLOCALOBJ hObj, LTVector & vImpactPoint, LTVector & vNormal, SurfaceType eType, HOBJECT hUserFlagsObj);
		LTBOOL HandleVectorImpact(IntersectQuery & qInfo, IntersectInfo & iInfo);

		LTBOOL PlaySelectAnimation();
		LTBOOL PlayDeselectAnimation();
		LTBOOL PlayFireAnimation(LTBOOL bResetAni);
		LTBOOL DieHard_PlayDryFireAnimation();
		LTBOOL PlayReloadAnimation();
		LTBOOL PlayIdleAnimation();
		void ResetWeaponData();
		uint32 GetReloadAni() { return m_bUsingAltFireAnis ? m_nAltReloadAni : m_nReloadAni; }
		LTBOOL IsReloadAni(uint32 dwAni)
		{
			if (dwAni == INVALID_ANI) return LTFALSE;

			if (dwAni == m_nReloadAni || dwAni == m_nAltReloadAni)
			{
				return LTTRUE;
			}

			return LTFALSE;
		}
		LTBOOL CanChangeToWeapon(uint8 nWeaponId, LTBOOL bDieHard);
		void ChangeWeapon(uint8 nWeaponId, LTBOOL bCanDeselect, LTBOOL bDieHard);
		void ToggleHolster();
		void OnModelKey(HLOCALOBJ hObj, ArgList* pArgList);

		void DieHard_UpdateBulletPieces();
		void DieHard_ShowBulletPieces();
		WeaponState SetState(WeaponState eNewState);
		void DieHard_PlaySwingSound();
		void DieHard_StopWeapon9Sound();

		// Weapon 0 with mode 1 never uses ammo
		LTBOOL DieHard_IsFreeWeapon() const { return (m_nWeaponId == 0 && m_eLastFireType == FT_ALT_FIRE); }

		LTBOOL CanUseAltFireAnis() { return (m_nAltSelectAni != INVALID_ANI); }

		// DIEHARD: the Die Hard select animation counts as a select
		LTBOOL IsSelectAni(uint32 dwAni)
		{
			if (dwAni == INVALID_ANI) return LTFALSE;

			if (dwAni == m_nSelectAni || dwAni == m_nAltSelectAni || dwAni == m_nDieHardSelectAni)
			{
				return LTTRUE;
			}

			return LTFALSE;
		}

		LTBOOL IsDeselectAni(uint32 dwAni)
		{
			if (dwAni == INVALID_ANI) return LTFALSE;

			if (dwAni == m_nDeselectAni ||
				dwAni == m_nAltDeselectAni ||
				dwAni == m_nAltDeselect2Ani)
			{
				return LTTRUE;
			}

			return LTFALSE;
		}

		LTFLOAT			m_fMovementPerturb;		// SendFireMsg's perturb; UpdateWeaponModel makes it the time the fire key has been held
		LTFLOAT			m_fFireKeyDownTime;
		int				m_nDieHard0c;			// set for weapon 6 on a fire press, sent by SendFireMsg and then cleared
		int				m_nDieHard10;			// set to 1 for weapon 0 when nonzero
		HOBJECT			m_hObject;
		HMODELSOCKET	m_hBreachSocket;
		HOBJECT			m_hSilencerModel;
		HOBJECT			m_hLaserModel;
		HOBJECT			m_hScopeModel;
		HMODELSOCKET	m_hSilencerSocket;
		HMODELSOCKET	m_hLaserSocket;
		HMODELSOCKET	m_hScopeSocket;
		LTBOOL			m_bHaveSilencer;
		LTBOOL			m_bHaveLaser;
		LTBOOL			m_bHaveScope;
		CPVFXMgr		m_PVFXMgr;
		int				m_nWeaponId;
		int				m_nAmmoId;
		DHWEAPON*		m_pWeapon;
		DHAMMO*			m_pAmmo;
		LTVector		m_vFlashOffset;
		LTVector		m_vFlashPos;
		LTFLOAT			m_fFlashStartTime;
		CMuzzleFlashFX	m_MuzzleFlash;
		LTFLOAT			m_fBobHeight;
		LTFLOAT			m_fBobWidth;
		LTFLOAT			m_fDieHard1984;			// 0 in the constructor, read nowhere else here
		int				m_eLastFireType;		// FT_ALT_FIRE makes weapon 0 free
		LTBOOL			m_bCanSetLastFire;
		LTFLOAT			m_fNextIdleTime;
		LTBOOL			m_bFire;
		int				m_nAmmoInClip;
		WeaponState		m_eState;
		WeaponState		m_eLastWeaponState;
		LTBOOL			m_bDieHard19a4;			// set by ReloadClip
		HMODELANIM		m_nDryFireAni;			// played out of ammo

		HMODELANIM		m_nSelectAni;
		HMODELANIM		m_nDeselectAni;
		HMODELANIM		m_nReloadAni;
		HMODELANIM		m_nDieHardSelectAni;	// weapon 0's select while the overlay model is active
		HMODELANIM		m_nIdleAnis[3];
		HMODELANIM		m_nFireAnis[3];
		HMODELANIM		m_nAltSelectAni;
		HMODELANIM		m_nAltDeselectAni;
		HMODELANIM		m_nAltDeselect2Ani;
		HMODELANIM		m_nAltReloadAni;
		HMODELANIM		m_nAltIdleAnis[3];
		HMODELANIM		m_nAltFireAnis[3];
		LTBOOL			m_bUsingAltFireAnis;
		LTBOOL			m_bDieHard1a00;			// weapon 6's tracker is paused
		LTVector		m_vPath;
		LTVector		m_vFirePos;
		LTVector		m_vEndPos;
		uint16			m_wIgnoreFX;
		uint8			m_nRequestedWeaponId;
		LTBOOL			m_bWeaponDeselected;
		LTBOOL			m_bDisabled;
		LTBOOL			m_bVisible;
		LTRotation		m_rCamRot;
		LTVector		m_vCamPos;
		int				m_nDieHard1a54;			// cleared by Select
		uint8			m_nDieHardLastWeaponId;	// the weapon ChangeWeapon leaves
		int				m_nDieHard1a5c;			// cleared by ClientFire
		int				m_nDieHard1a60;
		LTVector		m_vDieHard1a64;			// where a bullet entered a character

		HLTSOUND		m_hDieHardSound;		// weapon 9's sound
		LTBOOL			m_bDieHard1a74;
		LTBOOL			m_bDieHard1a78;			// SWING_KEY
		LTBOOL			m_bDieHard1a7c;			// WINDUP_KEY
};

#endif // __DH_WEAPONMODELCLASS_DH_H__
