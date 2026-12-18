// CWeaponModel's animation choosers and tests, HandleFireKeyDown, SetState, the swing sound and bullet pieces, and the CDHOverlayModel class

#include "WeaponModel_dh.h"

uint32 CWeaponModel::GetIdleAni()
{
	int nNumValid = 0;

	if (m_bUsingAltFireAnis)
	{
        uint32 dwValidAltIdleAnis[3];

		// Note that we skip the first ani, this is reserved for
		// the subtle idle ani...

		for (int i=1; i < 3; i++)
		{
			if (m_nAltIdleAnis[i] != INVALID_ANI)
			{
				dwValidAltIdleAnis[nNumValid] = m_nAltIdleAnis[i];
				nNumValid++;
			}
		}

		if (nNumValid > 0)
		{
			return dwValidAltIdleAnis[GetRandom(0, nNumValid-1)];
		}
	}
	else  // Normal idle anis
	{
        uint32 dwValidIdleAnis[3];

		for (int i=1; i < 3; i++)
		{
			if (m_nIdleAnis[i] != INVALID_ANI)
			{
				dwValidIdleAnis[nNumValid] = m_nIdleAnis[i];
				nNumValid++;
			}
		}

		if (nNumValid > 0)
		{
			return dwValidIdleAnis[GetRandom(0, nNumValid-1)];
		}
	}


	return INVALID_ANI;
}

uint32 CWeaponModel::GetSelectAni()
{
	// DIEHARD: weapon 0 has a select animation of its own while the overlay model is active
	if (m_nWeaponId == 0)
	{
		if (DH_SHELL()->m_OverlayModel.m_bActive)
		{
			return m_nDieHardSelectAni;
		}
	}
	else if (m_bUsingAltFireAnis)
	{
		return m_nAltSelectAni;
	}

	return m_nSelectAni;
}

uint32 CWeaponModel::GetDeselectAni()
{
    uint32 dwAni = INVALID_ANI;


	if (m_bUsingAltFireAnis)
	{
		// If we're actually changing weapons make sure we use the
		// currect AltDeselect animation...

		if (m_nRequestedWeaponId != WMGR_INVALID_ID &&
			m_nRequestedWeaponId != m_nWeaponId)
		{
			dwAni = m_nAltDeselect2Ani;
		}
		else
		{
			dwAni = m_nAltDeselectAni;
		}
	}
	else
	{
		dwAni = m_nDeselectAni;
	}

	return dwAni;
}

LTBOOL CWeaponModel::IsFireAni(uint32 dwAni)
{
	// DIEHARD: weapon 6 names its fire animations
	if (m_nWeaponId == 6)
	{
		if (dwAni == g_pLTClient->GetAnimIndex(m_hObject, "Fire")) return LTTRUE;
		return (dwAni == g_pLTClient->GetAnimIndex(m_hObject, "Fire_Last"));
	}

    if (dwAni == INVALID_ANI) return LTFALSE;

    int i;
    for (i=0; i < 3; i++)
	{
		if (m_nFireAnis[i] == dwAni)
		{
            return LTTRUE;
		}
	}

	for (i=0; i < 3; i++)
	{
		if (m_nAltFireAnis[i] == dwAni)
		{
            return LTTRUE;
		}
	}

    return LTFALSE;
}

LTBOOL CWeaponModel::IsIdleAni(uint32 dwAni)
{
    if (dwAni == INVALID_ANI) return LTFALSE;

    int i;
    for (i=1; i < 3; i++)
	{
		if (m_nIdleAnis[i] == dwAni)
		{
            return LTTRUE;
		}
	}

	for (i=1; i < 3; i++)
	{
		if (m_nAltIdleAnis[i] == dwAni)
		{
            return LTTRUE;
		}
	}

    return LTFALSE;
}

void CWeaponModel::HandleFireKeyDown()
{
	// Only handle alt-fire case on weapons that have special
	// Alt-fire animations...

	if (m_eLastFireType != FT_ALT_FIRE || !CanUseAltFireAnis()) return;

    uint32 dwAni = g_pLTClient->GetModelAnimation(m_hObject);

	if (IsSelectAni(dwAni) || IsDeselectAni(dwAni) || IsFireAni(dwAni))
	{
		return;
	}

	if (!m_bUsingAltFireAnis)
	{
		m_bUsingAltFireAnis = !m_bUsingAltFireAnis;

		Select();
	}
	else
	{
		Deselect(LTFALSE);

		m_bUsingAltFireAnis = !m_bUsingAltFireAnis;
	}
}

WeaponState CWeaponModel::SetState(WeaponState eNewState)
{
	WeaponState eOldState = m_eState;

	m_eState = eNewState;

	if (eNewState == W_IDLE)
	{
		// Earliest we can play a non-subtle idle ani...

		m_fNextIdleTime	= g_pLTClient->GetTime() + GetRandom(WEAPON_MIN_IDLE_TIME, WEAPON_MAX_IDLE_TIME);
	}

	return eOldState;
}

void CWeaponModel::DieHard_PlaySwingSound()
{
	if (m_pWeapon->szSwingSound)
	{
		g_pClientSoundMgr->PlaySoundLocal(m_pWeapon->szSwingSound, SOUNDPRIORITY_PLAYER_HIGH);
	}

	m_bDieHard1a78 = LTFALSE;
}

// Weapon 9 keeps a sound playing while it fires, and this stops it and tells the server with message 0xd0, byte 10
void CWeaponModel::DieHard_StopWeapon9Sound()
{
	if (m_pWeapon && m_pWeapon->nId == 9 && m_hDieHardSound)
	{
		g_pLTClient->KillSound(m_hDieHardSound);
		m_bDieHard1a74	= LTFALSE;
		m_hDieHardSound	= LTNULL;

        HMESSAGEWRITE hWrite = g_pLTClient->StartMessage(0xd0);
        g_pLTClient->WriteToMessageByte(hWrite, 10);
        g_pLTClient->EndMessage(hWrite);
	}
}

// Weapon 4's model shows its rounds as six pieces, Bullet01 to Bullet06.
// While reloading, the clip and the reserve of ammo 3 together count the rounds shown, and otherwise the clip alone, less two.
void CWeaponModel::DieHard_UpdateBulletPieces()
{
	if (m_nWeaponId != 4) return;

	CDHPlayerStats* pStats = DH_PLAYERSTATS();
	int nInClip = pStats->GetClipCount(4);
	int nTotal = pStats->GetAmmoCount(3) + nInClip;

	ILTModel* pModelLT = g_pLTClient->GetModelLT();

	HMODELPIECE hPiece0, hPiece1, hPiece2, hPiece3, hPiece4, hPiece5;
	pModelLT->GetPiece(m_hObject, "Bullet01", hPiece0);
	pModelLT->GetPiece(m_hObject, "Bullet02", hPiece1);
	pModelLT->GetPiece(m_hObject, "Bullet03", hPiece2);
	pModelLT->GetPiece(m_hObject, "Bullet04", hPiece3);
	pModelLT->GetPiece(m_hObject, "Bullet05", hPiece4);
	pModelLT->GetPiece(m_hObject, "Bullet06", hPiece5);

	LTBOOL bHide = LTFALSE;

	if (m_eState == W_RELOADING)
	{
		pModelLT->SetPieceHideStatus(m_hObject, hPiece0, LTFALSE);
		pModelLT->SetPieceHideStatus(m_hObject, hPiece1, LTFALSE);
		pModelLT->SetPieceHideStatus(m_hObject, hPiece2, LTFALSE);
		pModelLT->SetPieceHideStatus(m_hObject, hPiece3, LTFALSE);
		pModelLT->SetPieceHideStatus(m_hObject, hPiece4, LTFALSE);
		pModelLT->SetPieceHideStatus(m_hObject, hPiece5, LTFALSE);

		switch (nTotal)
		{
			case 0:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece0, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece1, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece2, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece3, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			case 1:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece1, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece2, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece3, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			case 2:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece2, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece3, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			case 3:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece3, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			case 4:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			case 5:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			default:
				pModelLT->SetPieceHideStatus(m_hObject, hPiece0, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece1, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece2, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece3, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
		}
	}
	else
	{
		switch (nInClip)
		{
			case 0:
			case 1:
			case 2:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece0, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece1, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece2, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece3, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			case 3:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece1, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece2, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece3, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			case 4:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece2, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece3, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			case 5:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece3, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			case 6:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			case 7:
				bHide = LTTRUE;
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
			default:
				pModelLT->SetPieceHideStatus(m_hObject, hPiece0, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece1, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece2, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece3, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece4, bHide);
				pModelLT->SetPieceHideStatus(m_hObject, hPiece5, bHide);
				break;
		}
	}
}

// Shows all six BulletNN pieces
void CWeaponModel::DieHard_ShowBulletPieces()
{
	ILTModel* pModelLT = g_pLTClient->GetModelLT();

	HMODELPIECE hPiece1, hPiece2, hPiece3, hPiece4, hPiece5, hPiece6;
	pModelLT->GetPiece(m_hObject, "Bullet01", hPiece1);
	pModelLT->GetPiece(m_hObject, "Bullet02", hPiece2);
	pModelLT->GetPiece(m_hObject, "Bullet03", hPiece3);
	pModelLT->GetPiece(m_hObject, "Bullet04", hPiece4);
	pModelLT->GetPiece(m_hObject, "Bullet05", hPiece5);
	pModelLT->GetPiece(m_hObject, "Bullet06", hPiece6);

	pModelLT->SetPieceHideStatus(m_hObject, hPiece1, LTFALSE);
	pModelLT->SetPieceHideStatus(m_hObject, hPiece2, LTFALSE);
	pModelLT->SetPieceHideStatus(m_hObject, hPiece3, LTFALSE);
	pModelLT->SetPieceHideStatus(m_hObject, hPiece4, LTFALSE);
	pModelLT->SetPieceHideStatus(m_hObject, hPiece5, LTFALSE);
	pModelLT->SetPieceHideStatus(m_hObject, hPiece6, LTFALSE);
}

CDHOverlayModel::CDHOverlayModel()
{
	ResetAll(LTFALSE);
}

CDHOverlayModel::~CDHOverlayModel()
{
	ResetAll(LTTRUE);
}

void CDHOverlayModel::ResetAll(LTBOOL bRemoveModel)
{
	Reset(bRemoveModel);

	m_bVisible	= LTTRUE;
	m_nWeaponId	= WMGR_INVALID_ID;
	m_nAmmoId	= WMGR_INVALID_ID;
	m_pWeapon	= LTNULL;
	m_pAmmo		= LTNULL;
	m_bDieHard40 = LTFALSE;
}

#pragma intrinsic(memset)

void CDHOverlayModel::Reset(LTBOOL bRemoveModel)
{
	if (bRemoveModel && m_hObject)
	{
		g_pLTClient->DeleteObject(m_hObject);
	}

	m_nPendingWeaponId	= WMGR_INVALID_ID;
	m_hObject			= LTNULL;
	m_eState			= (WeaponState)9;
	m_eNextState		= (WeaponState)9;
	m_bActive			= LTFALSE;
	m_bDieHard3c		= LTFALSE;
	m_bDieHard44		= LTFALSE;
	m_bPendingDieHard	= LTFALSE;
	m_bDieHard160c		= LTFALSE;

	memset(m_nSelectAnis, 0xff, sizeof(m_nSelectAnis));
	memset(m_nDeselectAnis, 0xff, sizeof(m_nDeselectAnis));
	memset(m_nIdleAnis, 0xff, sizeof(m_nIdleAnis));

	m_PVFXMgr.Term();
}

LTBOOL CDHOverlayModel::Init(uint8 nWeaponId, uint8 nAmmoId)
{
	ResetAll(LTTRUE);

	m_nWeaponId = nWeaponId;
	m_pWeapon = (DHWEAPON*)g_pWeaponMgr->GetWeapon(m_nWeaponId);
	if (!m_pWeapon) return LTFALSE;

	m_nAmmoId = nAmmoId;
	m_pAmmo = (DHAMMO*)g_pWeaponMgr->GetAmmo(m_nAmmoId);

	return (m_pAmmo != LTNULL);
}

LTBOOL CDHOverlayModel::Create()
{
	Reset(LTFALSE);

	if (CreateModel())
	{
		Reset(LTFALSE);
		return LTFALSE;
	}

	m_PVFXMgr.Init(m_hObject, (WEAPON*)m_pWeapon);

	InitAnimations();

	return LTTRUE;
}

// Answers TRUE when no model was made
LTBOOL CDHOverlayModel::CreateModel()
{
	if (!m_pWeapon) return LTTRUE;

	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

	SAFE_STRCPY(createStruct.m_Filename, m_pWeapon->szPVModel);
	SAFE_STRCPY(createStruct.m_SkinNames[0], m_pWeapon->szPVSkin);
	SAFE_STRCPY(createStruct.m_SkinNames[1], m_pWeapon->szPVSkin2);

	m_hObject = CreateModelObject(m_hObject, createStruct);

	return (m_hObject == LTNULL);
}

HOBJECT CDHOverlayModel::CreateModelObject(HOBJECT hOldObj, ObjectCreateStruct & createStruct)
{
    if (!m_pWeapon) return LTNULL;

	HOBJECT hObj = hOldObj;

	if (!hObj)
	{
		createStruct.m_ObjectType = OT_MODEL;
        createStruct.m_Flags     |= FLAG_VISIBLE | FLAG_REALLYCLOSE;
		createStruct.m_Flags2	 |= FLAG2_PORTALINVISIBLE | FLAG2_DYNAMICDIRLIGHT;

        hObj = g_pLTClient->CreateObject(&createStruct);
        if (!hObj) return LTNULL;

        g_pLTClient->SetObjectColor(hObj, 1.0f, 1.0f, 1.0f, 1.0f);
	}

    g_pLTClient->Common()->SetObjectFilenames(hObj, &createStruct);

	if (m_pWeapon->bEnvironmentMap)
	{
        uint32 dwFlags = g_pLTClient->GetObjectFlags(hObj);
        g_pLTClient->SetObjectFlags(hObj, dwFlags | FLAG_ENVIRONMENTMAP);
	}

    uint32 dwCFlags = g_pLTClient->GetObjectClientFlags(hObj);
    g_pLTClient->SetObjectClientFlags(hObj, dwCFlags | CF_NOTIFYMODELKEYS);

    g_pLTClient->SetModelLooping(hObj, LTFALSE);
    g_pLTClient->SetModelAnimation(hObj, 0);

	return hObj;
}

void CDHOverlayModel::InitAnimations()
{
	if (!m_hObject) return;

	char buf[32];
	int i;

	for (i=0; i < 2; i++)
	{
		sprintf(buf, "Idle_%d", i);
		m_nIdleAnis[i] = g_pLTClient->GetAnimIndex(m_hObject, buf);
	}

	for (i=0; i < 2; i++)
	{
		sprintf(buf, "Select_%d", i);
		m_nSelectAnis[i] = g_pLTClient->GetAnimIndex(m_hObject, buf);
	}

	for (i=0; i < 2; i++)
	{
		sprintf(buf, "Deselect_%d", i);
		m_nDeselectAnis[i] = g_pLTClient->GetAnimIndex(m_hObject, buf);
	}
}

void CDHOverlayModel::Toggle()
{
	if (!m_bActive)
	{
		Create();
		m_eState = W_SELECT;
		m_bActive = LTTRUE;
	}
	else
	{
		m_eNextState = W_DESELECT;
	}
}

void CDHOverlayModel::Activate()
{
	if (!m_bActive)
	{
		Toggle();
	}
}

void CDHOverlayModel::ActivateWhenHolstered()
{
	if (!m_bActive)
	{
		m_bDieHard3c = LTTRUE;
	}
}

void CDHOverlayModel::Deactivate()
{
	if (m_bActive == LTTRUE)
	{
		Toggle();
	}
}

void CDHOverlayModel::DeactivateForReload()
{
	if (m_bActive == LTTRUE)
	{
		Toggle();
	}

	m_bDieHard44 = LTFALSE;
	m_bDieHard40 = LTTRUE;
}

// The camera arguments are not used
WeaponState CDHOverlayModel::UpdateModel(LTRotation rCamRot, LTVector vCamPos)
{
	if ((m_bDieHard3c == LTTRUE || m_bDieHard40 == LTTRUE) && m_bDieHard44)
	{
		if (!m_bActive)
		{
			Toggle();
		}

		m_bDieHard3c = LTFALSE;
		m_bDieHard40 = LTFALSE;
		m_bDieHard44 = LTFALSE;
	}

	switch (m_eState)
	{
		case W_IDLE:		m_eState = UpdateIdle();		break;
		case W_SELECT:		m_eState = UpdateSelect();		break;
		case W_DESELECT:	m_eState = UpdateDeselect();	break;
		default:			return (WeaponState)9;
	}

	if (m_hObject)
	{
		m_PVFXMgr.Update();
	}

	return m_eState;
}

// DIEHARD: put away at once when the weapon model holds a weapon other than 0, 0xff or 11
WeaponState CDHOverlayModel::UpdateSelect()
{
	int nWeaponId = DH_WEAPONMODEL()->m_nWeaponId;
	if (nWeaponId && nWeaponId != WMGR_INVALID_ID && nWeaponId != 11)
	{
		Reset(LTTRUE);
		return (WeaponState)9;
	}

    uint32 dwAni    = g_pLTClient->GetModelAnimation(m_hObject);
    uint32 dwState  = g_pLTClient->GetModelPlaybackState(m_hObject);

	if (IsSelectAni(dwAni))
	{
		return (dwState & MS_PLAYDONE) ? W_IDLE : W_SELECT;
	}

	uint32 dwSelectAni = m_nSelectAnis[0];
	if (dwSelectAni == INVALID_ANI) return W_IDLE;

    g_pLTClient->SetModelLooping(m_hObject, LTFALSE);
    g_pLTClient->SetModelAnimation(m_hObject, dwSelectAni);
    g_pLTClient->ResetModelAnimation(m_hObject);

    HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(MID_PLAYER_CLIENTMSG);
    g_pLTClient->WriteToMessageByte(hMessage, CP_WEAPON_STATUS);
    g_pLTClient->WriteToMessageByte(hMessage, WS_SELECT);
    g_pLTClient->EndMessage(hMessage);

	return W_SELECT;
}

// When the deselect has played, hands a pending weapon change to the weapon model and reloads it if asked, then goes away
WeaponState CDHOverlayModel::UpdateDeselect()
{
    uint32 dwAni    = g_pLTClient->GetModelAnimation(m_hObject);
    uint32 dwState  = g_pLTClient->GetModelPlaybackState(m_hObject);

	if (IsDeselectAni(dwAni))
	{
		if (!(dwState & MS_PLAYDONE)) return W_DESELECT;

		if (m_nPendingWeaponId != WMGR_INVALID_ID)
		{
			DH_WEAPONMODEL()->DoWeaponChange(m_nPendingWeaponId, m_bPendingDieHard);
			m_nPendingWeaponId = WMGR_INVALID_ID;
		}

		if (m_bDieHard160c == LTTRUE)
		{
			DH_WEAPONMODEL()->ReloadClip(LTTRUE, -1, LTFALSE);
			m_bDieHard160c = LTFALSE;
		}

		Reset(LTFALSE);
		m_bActive = LTFALSE;
		return (WeaponState)9;
	}

	uint32 dwDeselectAni = m_nDeselectAnis[0];
	if (dwDeselectAni == INVALID_ANI)
	{
		if (m_nPendingWeaponId != WMGR_INVALID_ID)
		{
			DH_WEAPONMODEL()->HandleInternalWeaponChange(m_nPendingWeaponId, m_bPendingDieHard);
			m_nPendingWeaponId = WMGR_INVALID_ID;

			if (m_bDieHard160c == LTTRUE)
			{
				DH_WEAPONMODEL()->ReloadClip(LTTRUE, -1, LTFALSE);
				m_bDieHard160c = LTFALSE;
			}
		}

		Reset(LTFALSE);
		m_bActive = LTFALSE;
		return (WeaponState)9;
	}

    g_pLTClient->SetModelLooping(m_hObject, LTFALSE);
    g_pLTClient->SetModelAnimation(m_hObject, dwDeselectAni);
    g_pLTClient->ResetModelAnimation(m_hObject);

    HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(MID_PLAYER_CLIENTMSG);
    g_pLTClient->WriteToMessageByte(hMessage, CP_WEAPON_STATUS);
    g_pLTClient->WriteToMessageByte(hMessage, WS_DESELECT);
    g_pLTClient->EndMessage(hMessage);

	return W_DESELECT;
}

// The idle state: replays one of the two idle animations when the current one is not an idle or has finished
WeaponState CDHOverlayModel::UpdateIdle()
{
	WeaponState eState = m_eNextState;

	if (eState == (WeaponState)9)
	{
	    uint32 dwAni    = g_pLTClient->GetModelAnimation(m_hObject);
	    uint32 dwState  = g_pLTClient->GetModelPlaybackState(m_hObject);

		if (!IsIdleAni(dwAni) || (dwState & MS_PLAYDONE))
		{
			uint32 dwIdleAni = m_nIdleAnis[rand() % 2];
			if (dwIdleAni == INVALID_ANI) return W_IDLE;
		    g_pLTClient->SetModelLooping(m_hObject, LTFALSE);
		    g_pLTClient->SetModelAnimation(m_hObject, dwIdleAni);
		    g_pLTClient->ResetModelAnimation(m_hObject);
		}
		return W_IDLE;
	}

	m_eNextState = (WeaponState)9;
	return eState;
}

// NOLF's CWeaponModel::OnModelKey, sound and FX keys only.
void CDHOverlayModel::OnModelKey(HLOCALOBJ hObj, ArgList* pArgList)
{
	if (!hObj || (hObj != m_hObject) || !pArgList || !pArgList->argv || pArgList->argc == 0) return;
	if (!m_pWeapon) return;

	char* pKey = (char*)pArgList->argv[0];
	if (!pKey) return;

	if (stricmp(pKey, WEAPON_KEY_SOUND) == 0)
	{
		if (pArgList->argc > 1 && pArgList->argv[1])
		{
            char* pBuf = LTNULL;

			PlayerSoundId nId = (PlayerSoundId)atoi(pArgList->argv[1]);
			switch (nId)
			{
				case PSI_RELOAD:
				case PSI_RELOAD2:
				case PSI_RELOAD3:
				{
					pBuf = m_pWeapon->szReloadSounds[nId - PSI_RELOAD];
				}
				break;
				case PSI_SELECT:
					pBuf = m_pWeapon->szSelectSound;
				break;
				case PSI_DESELECT:
					pBuf = m_pWeapon->szDeselectSound;
				break;

				case PSI_INVALID:
				default : break;
			}

			if (pBuf && pBuf[0])
			{
				g_pClientSoundMgr->PlaySoundLocal(pBuf, SOUNDPRIORITY_PLAYER_HIGH);

                uint32 dwId;
                g_pLTClient->GetLocalClientID(&dwId);

                HMESSAGEWRITE hWrite = g_pLTClient->StartMessage(MID_WEAPON_SOUND);
                g_pLTClient->WriteToMessageByte(hWrite, nId);
                g_pLTClient->WriteToMessageByte(hWrite, m_nWeaponId);
                g_pLTClient->WriteToMessageByte(hWrite, (uint8)dwId);
                g_pLTClient->EndMessage2(hWrite, MESSAGE_NAGGLEFAST);
			}
		}
	}
	else if (stricmp(pKey, WEAPON_KEY_FX) == 0)
	{
		m_PVFXMgr.HandleFXKey(pArgList);
	}
}

void CDHOverlayModel::SetPendingWeapon(uint8 nWeaponId, LTBOOL bDieHard)
{
	m_nPendingWeaponId	= nWeaponId;
	m_bPendingDieHard	= bDieHard;
}

void CDHOverlayModel::SetVisible(LTBOOL bVis)
{
	if (!m_hObject) return;

	m_bVisible = bVis;

	if (!m_bActive) return;

    uint32 dwFlags = g_pLTClient->GetObjectFlags(m_hObject);
	if (bVis)
	{
		dwFlags |= FLAG_VISIBLE;
	}
	else
	{
		dwFlags &= ~FLAG_VISIBLE;
	}

    g_pLTClient->SetObjectFlags(m_hObject, dwFlags);
}

void CDHOverlayModel::Save(HMESSAGEWRITE hWrite)
{
	g_pLTClient->WriteToMessageDWord(hWrite, m_bActive);
}

void CDHOverlayModel::Load(HMESSAGEREAD hRead)
{
	m_PVFXMgr.Term();
	Reset(LTTRUE);

	m_bActive = g_pLTClient->ReadFromMessageDWord(hRead);

	if (m_bActive)
	{
		Create();
		m_eState = W_SELECT;
		m_bActive = LTTRUE;
	}
	else
	{
		Reset(LTFALSE);
	}
}

void CDHOverlayModel::Term()
{
	m_PVFXMgr.Term();
	Reset(LTTRUE);
}

// WeaponModel_dh.h's definition, which both weapon units include, defined once here
LTBOOL g_bDieHardInfiniteAmmo;
