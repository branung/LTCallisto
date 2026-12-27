// Die Hard's player view weapon model, written against NOLF's WeaponModel.cpp, whose function names it keeps where the body is NOLF's.
// CDHOverlayModel and the rest of CWeaponModel are in WeaponModel2_dh.cpp, and WeaponModel_dh.h has the declarations both use.

#include "WeaponModel_dh.h"	// the declarations shared with WeaponModel2_dh.cpp
#include "GameSettings_dh.h"	// g_DHGameSettings

// File statics, not NOLF's anonymous namespace
static VarTrack	g_vtFastTurnRate;
static VarTrack	g_vtPerturbRotationEffect;
static VarTrack	g_vtPerturbIncreaseSpeed;
static VarTrack	g_vtPerturbDecreaseSpeed;
static VarTrack	g_vtPerturbWalkPercent;

// NOLF's file static, the fire seed SendFireMsg reads and writes
static uint8	g_nRandomWeaponSeed;

// The weapon states' names, W_IDLE to W_NONE in WeaponState's order, which no code reads
char* g_aszDieHardWeaponStates[] =
{
	"W_IDLE",
	"W_BEGIN_FIRING",
	"W_FIRING",
	"W_FIRED",
	"W_END_FIRING",
	"W_RELOADING",
	"W_FIRING_NOAMMO",
	"W_SELECT",
	"W_DESELECT",
	"W_NONE",
};

CWeaponModel::CWeaponModel()
{
	m_nWeaponId			= WMGR_INVALID_ID;
	m_nAmmoId			= WMGR_INVALID_ID;
    m_hObject           = LTNULL;
	m_nDieHardLastWeaponId = 0;

    m_hSilencerModel    = LTNULL;
    m_hLaserModel       = LTNULL;
    m_hScopeModel       = LTNULL;

	m_hBreachSocket		= INVALID_MODEL_SOCKET;
	m_hLaserSocket		= INVALID_MODEL_SOCKET;
	m_hSilencerSocket	= INVALID_MODEL_SOCKET;
	m_hScopeSocket		= INVALID_MODEL_SOCKET;

    m_bHaveSilencer     = LTFALSE;
    m_bHaveLaser        = LTFALSE;
    m_bHaveScope        = LTFALSE;

	m_fBobHeight		= 0.0f;
	m_fBobWidth			= 0.0f;
	m_fFlashStartTime	= 0.0f;

	m_vFlashPos.Init();
	m_vFlashOffset.Init();

	m_nDieHard0c			= 0;
	m_fMovementPerturb		= 0.0f;
	m_nDieHard10			= 1;
	m_fFireKeyDownTime		= 0.0f;

	m_fNextIdleTime			= 0.0f;
	m_nAmmoInClip			= 0;
    m_bFire                 = LTFALSE;
	m_eState				= W_IDLE;
	m_eLastWeaponState		= W_IDLE;
	m_eLastFireType			= FT_NORMAL_FIRE;
    m_bCanSetLastFire       = LTTRUE;

    m_bUsingAltFireAnis         = LTFALSE;
    m_bDieHard1a00				= LTFALSE;

	m_nDryFireAni			= INVALID_ANI;
	m_nSelectAni			= INVALID_ANI;
	m_nDeselectAni			= INVALID_ANI;
	m_nReloadAni			= INVALID_ANI;
	m_nDieHardSelectAni		= INVALID_ANI;

	m_nAltSelectAni			= INVALID_ANI;
	m_nAltDeselectAni		= INVALID_ANI;
	m_nAltDeselect2Ani		= INVALID_ANI;
	m_nAltReloadAni			= INVALID_ANI;

    int i;
    for (i=0; i < 3; i++)
	{
		m_nFireAnis[i] = INVALID_ANI;
	}

	for (i=0; i < 3; i++)
	{
		m_nIdleAnis[i] = INVALID_ANI;
	}

	for (i=0; i < 3; i++)
	{
		m_nAltFireAnis[i] = INVALID_ANI;
	}

	for (i=0; i < 3; i++)
	{
		m_nAltIdleAnis[i] = INVALID_ANI;
	}

	m_vPath.Init();
	m_vFirePos.Init();
	m_vEndPos.Init();

	m_fDieHard1984			= 0.0f;
	m_wIgnoreFX				= 0;
	m_nRequestedWeaponId	= WMGR_INVALID_ID;
    m_bWeaponDeselected     = LTFALSE;

    m_pWeapon   = LTNULL;
    m_pAmmo     = LTNULL;

	m_bDieHard19a4			= LTFALSE;

    m_bDisabled             = LTFALSE;
    m_bVisible              = LTTRUE;

	m_rCamRot.Init();
	m_vCamPos.Init();

	m_nDieHard1a54			= 0;
	m_hDieHardSound			= LTNULL;
	m_bDieHard1a74			= LTFALSE;
	m_bDieHard1a78			= LTFALSE;
	m_bDieHard1a7c			= LTFALSE;
}

CWeaponModel::~CWeaponModel()
{
	if (m_hObject)
	{
        g_pLTClient->DeleteObject(m_hObject);
        m_hObject = LTNULL;
	}

	// DIEHARD: no RemoveMods

	m_PVFXMgr.Term();
}

LTBOOL CWeaponModel::Create(ILTClient* pClientDE, uint8 nWeaponId, uint8 nAmmoId,
                           uint32 dwAmmo, LTBOOL bLighterOn)
{
    if (!pClientDE) return LTFALSE;

	m_nWeaponId	= nWeaponId;
	m_pWeapon = (DHWEAPON*)g_pWeaponMgr->GetWeapon(nWeaponId);
    if (!m_pWeapon) return LTFALSE;

	m_nAmmoId = nAmmoId;
	m_pAmmo	= (DHAMMO*)g_pWeaponMgr->GetAmmo(nAmmoId);
    if (!m_pAmmo) return LTFALSE;

	// Important to update this before we access PlayerStats...
	// DIEHARD: the player stats' own update, with 0 for the ammo

	DH_PLAYERSTATS()->UpdateWeapon(nWeaponId, nAmmoId, 0);

	ResetWeaponData();
	CreateModel();
	CreateFlash();

	m_PVFXMgr.Init(m_hObject, (WEAPON*)m_pWeapon);

	InitAnimations();

	// DIEHARD: weapon 11 comes up with its flame lit, through the FX key a model key would send
	if (nWeaponId == 11 && bLighterOn)
	{
		ArgList args;
		// Jupiter's ArgList::argv is const char**
		args.argv = (const char**)malloc(3 * sizeof(char*));
		args.argv[0] = "FX_KEY";
		args.argv[1] = "LighterFlame";
		args.argv[2] = "On";
		args.argc = 3;

		OnModelKey(m_hObject, &args);

		free(args.argv);
	}
	else
	{
		Select();	// Select the weapon
	}

    return LTTRUE;
}

void CWeaponModel::UpdateBob(LTFLOAT fWidth, LTFLOAT fHeight)
{
	m_fBobWidth		= fWidth;
	m_fBobHeight	= fHeight;
}


void CWeaponModel::Disable(LTBOOL bDisable)
{
	LTBOOL bVisible = m_bVisible;

	if (bDisable)
	{
		SetVisible(LTFALSE);
		m_bVisible	= bVisible;
		m_bDisabled	= LTTRUE;
	}
	else
	{
		m_bDisabled = LTFALSE;
		SetVisible(bVisible);
	}
}

// DIEHARD: only the model and the flash, with no silencer, laser or scope
void CWeaponModel::SetVisible(LTBOOL bVis)
{
	if (!m_hObject) return;

	m_bVisible = bVis;

	if (m_bDisabled) return;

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

	m_MuzzleFlash.Hide();
}

void CWeaponModel::CreateFlash()
{
	if (!m_pWeapon) return;

	m_hBreachSocket = INVALID_MODEL_SOCKET;
	if (m_hObject)
	{
		if (g_pModelLT->GetSocket(m_hObject, "Breach", m_hBreachSocket) != LT_OK)
		{
			m_hBreachSocket = INVALID_MODEL_SOCKET;
		}
	}

	MUZZLEFLASHCREATESTRUCT mf;

    mf.bPlayerView  = LTTRUE;
	mf.hParent		= m_hObject;
	mf.pWeapon		= (WEAPON*)m_pWeapon;
	mf.vPos			= GetModelPos();
	mf.rRot			= GetModelRot();

	m_MuzzleFlash.Setup(mf);
	m_MuzzleFlash.Hide();
}

// DIEHARD: the model and two skins straight from the record, with no hand skins
void CWeaponModel::CreateModel()
{
	if (!m_pWeapon) return;

	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

	SAFE_STRCPY(createStruct.m_Filename, m_pWeapon->szPVModel);
	SAFE_STRCPY(createStruct.m_SkinNames[0], m_pWeapon->szPVSkin);
	SAFE_STRCPY(createStruct.m_SkinNames[1], m_pWeapon->szPVSkin2);

	m_hObject = CreateModelObject(m_hObject, createStruct);
}

HOBJECT CWeaponModel::CreateModelObject(HOBJECT hOldObj, ObjectCreateStruct & createStruct)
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

		// DIEHARD: live, where NOLF's is commented out
        g_pLTClient->SetObjectColor(hObj, 1.0f, 1.0f, 1.0f, 1.0f);
	}

    g_pLTClient->Common()->SetObjectFilenames(hObj, &createStruct);

	// DIEHARD: sets the flag but never clears it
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

// DIEHARD: the flash follows the model's "Flash" socket when it has one, and is aligned to its forward vector either way
void CWeaponModel::UpdateFlash(int eState)
{
	if (!m_pWeapon || !m_pWeapon->pPVMuzzleFX) return;

    uint32 dwFlags = g_pLTClient->GetObjectFlags(m_hObject);

	if (!(dwFlags & FLAG_VISIBLE) || !m_pWeapon->pPVMuzzleFX)
	{
		m_MuzzleFlash.Hide();
		return;
	}

    LTFLOAT fCurTime = g_pLTClient->GetTime();
    LTFLOAT fFlashDuration = m_pWeapon->pPVMuzzleFX->fDuration;

	if (fCurTime >= m_fFlashStartTime + fFlashDuration)
	{
		m_MuzzleFlash.Hide();
	}
	else
	{
		m_MuzzleFlash.Show();

		HMODELSOCKET hSocket;
		if (g_pModelLT->GetSocket(m_hObject, "Flash", hSocket) != LT_OK)
		{
			LTRotation rRot = GetModelRot();
			LTVector vU, vR, vF;
			g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);
			g_pLTClient->AlignRotation(&rRot, &vF, LTNULL);

			m_MuzzleFlash.Show();
			m_MuzzleFlash.SetPos(m_vFlashPos, m_vFlashOffset);
			m_MuzzleFlash.SetRot(rRot);
			m_MuzzleFlash.Update();
		}
		else
		{
			LTVector vOffset(0.0f, 0.0f, 0.0f);
			LTVector vPos;

			LTransform transform;
			if (g_pModelLT->GetSocketTransform(m_hObject, hSocket, transform, LTTRUE) == LT_OK)
			{
				g_pTransLT->GetPos(transform, vPos);
				vOffset = DieHard_CameraToWorld(vPos);
			}

			m_MuzzleFlash.SetPos(vOffset, vPos);

			LTRotation rRot = GetModelRot();
			g_pTransLT->GetRot(transform, rRot);

			LTVector vU, vR, vF;
			g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);
			g_pLTClient->AlignRotation(&rRot, &vF, LTNULL);

			m_MuzzleFlash.SetRot(rRot);
			m_MuzzleFlash.Update();
		}
	}
}

LTVector CWeaponModel::GetModelPos() const
{
    LTVector vPos;
	vPos.Init();

	if (m_hObject)
	{
        g_pLTClient->GetObjectPos(m_hObject, &vPos);
		vPos += m_vCamPos;
	}

	return vPos;
}

LTRotation CWeaponModel::GetModelRot() const
{
	return m_rCamRot;
}

WeaponState CWeaponModel::UpdateModelState(LTBOOL bFire)
{
	WeaponState eRet = W_IDLE;

	// Determine what we should be doing...

	if (bFire)
	{
		UpdateFiring();
	}
	else
	{
		UpdateNonFiring();
	}


	if (m_bFire)
	{
		eRet = Fire((m_pAmmo->eType != GADGET));
	}


	// See if we just finished deselecting the weapon...

	if (m_bWeaponDeselected)
	{
        m_bWeaponDeselected = LTFALSE;

		if (m_nRequestedWeaponId != m_nWeaponId)
		{
			HandleInternalWeaponChange(m_nRequestedWeaponId, LTFALSE);
			m_nRequestedWeaponId = WMGR_INVALID_ID;	// DIEHARD
		}
	}

	return eRet;
}

int CWeaponModel::GetRequestedWeaponId()
{
	if (m_nRequestedWeaponId == WMGR_INVALID_ID)
	{
		return m_nWeaponId;
	}

	return m_nRequestedWeaponId;
}

// DIEHARD: the ammo that matters is the clip count the stats keep per weapon
WeaponState CWeaponModel::Fire(LTBOOL bUpdateAmmo)
{
	WeaponState eRet = W_IDLE;

	CDHPlayerStats* pStats = DH_PLAYERSTATS();
	if (!pStats) return W_IDLE;

	g_bDieHardInfiniteAmmo = g_bInfiniteAmmo;

    LTBOOL bInfiniteAmmo = (g_bDieHardInfiniteAmmo || m_pWeapon->bInfiniteAmmo || DieHard_IsFreeWeapon());
	int nAmmo = bInfiniteAmmo ? INFINITE_AMMO_AMOUNT : pStats->GetClipCount(m_nWeaponId);

	// If this weapon uses ammo, make sure we have ammo...

	if (nAmmo > 0)
	{
		eRet = W_FIRED;

		if (bUpdateAmmo && !DieHard_IsFreeWeapon() && !g_bDieHardInfiniteAmmo)
		{
			DecrementAmmo();
		}
	}
	else  // NO AMMO
	{
		DieHard_StopWeapon9Sound();
		SetState(W_FIRING_NOAMMO);

		// Play dry-fire sound...

		if (m_pWeapon->szDryFireSound)
		{
			g_pClientSoundMgr->PlaySoundLocal(m_pWeapon->szDryFireSound, SOUNDPRIORITY_PLAYER_HIGH);
		}


		// Send message to Server so that other client's can hear this sound...

        uint32 dwId;
        g_pLTClient->GetLocalClientID(&dwId);

        HMESSAGEWRITE hWrite = g_pLTClient->StartMessage(MID_WEAPON_SOUND);
        g_pLTClient->WriteToMessageByte(hWrite, PSI_DRY_FIRE);
        g_pLTClient->WriteToMessageByte(hWrite, m_nWeaponId);
        g_pLTClient->WriteToMessageByte(hWrite, (uint8)dwId);
        g_pLTClient->WriteToMessageVector(hWrite, &m_vFlashPos);
        g_pLTClient->EndMessage2(hWrite, MESSAGE_NAGGLEFAST);
	}

    m_bFire = LTFALSE;

	return eRet;
}

void CWeaponModel::DecrementAmmo()
{
	CDHPlayerStats* pStats = DH_PLAYERSTATS();
	if (!pStats) return;

	if (!g_bDieHardInfiniteAmmo && !m_pWeapon->bInfiniteAmmo)
	{
		pStats->GetAmmoCount(m_nAmmoId);
	}

	int nShotsPerClip = m_pWeapon->nShotsPerClip;
	int nAmmoInClip = pStats->GetClipCount(m_pWeapon->nId);

	if (nAmmoInClip > 0 && nShotsPerClip > 0)
	{
		nAmmoInClip--;
	}

	pStats->SetClipCount(m_pWeapon->nId, nAmmoInClip);
}

// DIEHARD: a nonzero weapon goes through the shell's weapon chooser while the overlay model is active
void CWeaponModel::HandleInternalWeaponChange(uint8 nWeaponId, LTBOOL bDieHard)
{
	if (DH_SHELL()->m_OverlayModel.m_bActive && nWeaponId)
	{
		DH_SHELL()->m_OverlayModel.SetPendingWeapon(nWeaponId, bDieHard);
		DH_SHELL()->m_OverlayModel.Deactivate();
	}
	else
	{
		DoWeaponChange(nWeaponId, bDieHard);
	}
}

void CWeaponModel::DoWeaponChange(uint8 nWeaponId, LTBOOL bDieHard)
{
	CDHPlayerStats* pStats = DH_PLAYERSTATS();
	if (!pStats) return;

	if (pStats->HaveWeapon(nWeaponId))
	{
		int nAmmoId = WMGR_INVALID_ID;
		if (GetBestAvailableAmmoType(nWeaponId, nAmmoId) && (nAmmoId != WMGR_INVALID_ID))
		{
			DieHard_ShowBulletPieces();	// DIEHARD: not NOLF's DoSpecialWeaponChange
			DH_SHELL()->ChangeWeapon(nWeaponId, nAmmoId, pStats->GetAmmoCount(nAmmoId), bDieHard);
		}
	}
}

LTBOOL CWeaponModel::IsOutOfAmmo(uint8 nWeaponId)
{
	DHWEAPON* pWeapon = (DHWEAPON*)g_pWeaponMgr->GetWeapon(nWeaponId);
    if (!pWeapon) return LTTRUE;

	CDHPlayerStats* pStats = DH_PLAYERSTATS();
    if (!pStats) return LTTRUE;

	if (pWeapon->bInfiniteAmmo)
	{
        return LTFALSE;
	}
	else
	{
		for (int i=0; i < pWeapon->nNumAmmoTypes; i++)
		{
			if (pStats->GetAmmoCount(pWeapon->aAmmoTypes[i]) > 0)
			{
                return LTFALSE;
			}

			// DIEHARD: a loaded clip counts too
			if ((uint32)pStats->GetClipCount(nWeaponId) > 0)
			{
                return LTFALSE;
			}
		}
	}

    return LTTRUE;
}

// DIEHARD: no priorities. The default ammo for weapons with infinite ammo, else the first type.
LTBOOL CWeaponModel::GetBestAvailableAmmoType(uint8 nWeaponId, int & nAmmoType)
{
	nAmmoType = WMGR_INVALID_ID;

	DHWEAPON* pWeapon = (DHWEAPON*)g_pWeaponMgr->GetWeapon(nWeaponId);
    if (!pWeapon) return LTFALSE;

	CDHPlayerStats* pStats = DH_PLAYERSTATS();

	if (pWeapon->bInfiniteAmmo)
	{
		nAmmoType = pWeapon->nDefaultAmmoType;
		return LTTRUE;
	}

    if (!pStats) return LTFALSE;

	nAmmoType = pWeapon->aAmmoTypes[0];
	return LTTRUE;
}

// DIEHARD: the socket position goes through DieHard_CameraToWorld
LTVector CWeaponModel::GetShellEjectPos(LTVector & vOriginalPos)
{
    LTVector vPos = vOriginalPos;

	if (m_hObject && m_hBreachSocket != INVALID_MODEL_SOCKET)
	{
		LTransform transform;
        if (g_pModelLT->GetSocketTransform(m_hObject, m_hBreachSocket, transform, LTTRUE) == LT_OK)
		{
			g_pTransLT->GetPos(transform, vPos);
			vPos = DieHard_CameraToWorld(vPos);
		}
	}

	return vPos;
}

// DIEHARD: weapon 6 picks "Fire" or "Fire_Last" by the rounds left in its clip
uint32 CWeaponModel::GetFireAni(FireType eFireType)
{
	if (m_nWeaponId == 6)
	{
		if (DH_PLAYERSTATS()->GetClipCount(6) > 1)
		{
			return g_pLTClient->GetAnimIndex(m_hObject, "Fire");
		}
		else
		{
			return g_pLTClient->GetAnimIndex(m_hObject, "Fire_Last");
		}
	}

	int nNumValid = 0;

	if ((eFireType == FT_ALT_FIRE && !CanUseAltFireAnis()) ||
		(m_bUsingAltFireAnis && eFireType == FT_NORMAL_FIRE))
	{
        uint32 dwValidAltFireAnis[3];

		for (int i=0; i < 3; i++)
		{
			if (m_nAltFireAnis[i] != INVALID_ANI)
			{
				dwValidAltFireAnis[nNumValid] = m_nAltFireAnis[i];
				nNumValid++;
			}
		}

		if (nNumValid > 0)
		{
			return dwValidAltFireAnis[GetRandom(0, nNumValid-1)];
		}
	}
	else if (eFireType == FT_NORMAL_FIRE)
	{
        uint32 dwValidFireAnis[3];

		for (int i=0; i < 3; i++)
		{
			if (m_nFireAnis[i] != INVALID_ANI)
			{
				dwValidFireAnis[nNumValid] = m_nFireAnis[i];
				nNumValid++;
			}
		}

		if (nNumValid > 0)
		{
			return dwValidFireAnis[GetRandom(0, nNumValid-1)];
		}
	}

	return INVALID_ANI;
}

// DIEHARD: no ReloadClip and no zip cord, and clears m_nDieHard1a54 instead
void CWeaponModel::Select()
{
	SetState(W_SELECT);

    uint32 dwSelectAni = GetSelectAni();

	m_nDieHard1a54 = 0;

	if (m_hObject && dwSelectAni != INVALID_ANI)
	{
        uint32 dwAni = g_pLTClient->GetModelAnimation(m_hObject);

		if (!IsSelectAni(dwAni))
		{
            g_pLTClient->SetModelLooping(m_hObject, LTFALSE);
            g_pLTClient->SetModelAnimation(m_hObject, dwSelectAni);
            g_pLTClient->ResetModelAnimation(m_hObject);
		}

		// Tell the server we're playing the select animation...

        HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(MID_PLAYER_CLIENTMSG);
        g_pLTClient->WriteToMessageByte(hMessage, CP_WEAPON_STATUS);
        g_pLTClient->WriteToMessageByte(hMessage, WS_SELECT);
        g_pLTClient->EndMessage(hMessage);
	}
}

// DIEHARD: an argument that suppresses the animation, and weapon 6 with an empty clip skips straight to deselected
void CWeaponModel::Deselect(LTBOOL bNoAni)
{
    uint32 dwDeselectAni = GetDeselectAni();
    LTBOOL bPlayDeselectAni = (m_hObject && dwDeselectAni != INVALID_ANI);

	if (bNoAni == LTTRUE)
	{
		bPlayDeselectAni = LTFALSE;
	}

	// Special case for gadgets...

	if (m_pAmmo && m_pAmmo->eType == GADGET && IsOutOfAmmo(m_nWeaponId))
	{
        bPlayDeselectAni = LTFALSE;
	}

	if (bPlayDeselectAni)
	{
        uint32 dwAni = g_pLTClient->GetModelAnimation(m_hObject);

		SetState(W_DESELECT);

		if (!IsDeselectAni(dwAni))
		{
			if (m_nWeaponId == 6 && DH_PLAYERSTATS()->GetClipCount(6) < 1)
			{
				m_bWeaponDeselected = LTTRUE;
			}
			else
			{
	            g_pLTClient->SetModelLooping(m_hObject, LTFALSE);
	            g_pLTClient->SetModelAnimation(m_hObject, dwDeselectAni);
	            g_pLTClient->ResetModelAnimation(m_hObject);
			}
		}

		// Tell the server we're playing the deselect animation...

        HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(MID_PLAYER_CLIENTMSG);
        g_pLTClient->WriteToMessageByte(hMessage, CP_WEAPON_STATUS);
        g_pLTClient->WriteToMessageByte(hMessage, WS_DESELECT);
        g_pLTClient->EndMessage(hMessage);
	}
	else
	{
        m_bWeaponDeselected = LTTRUE;
	}
}

#pragma intrinsic(memset)

// DIEHARD: no dead or spectator test and no out of ammo message, and weapon 13 asks g_DieHardRadio.
// The second argument lets a missing stats object through to HaveWeapon.
LTBOOL CWeaponModel::CanChangeToWeapon(uint8 nWeaponId, LTBOOL bDieHard)
{
	CDHPlayerStats* pStats = DH_PLAYERSTATS();
	if (!pStats && !bDieHard) return LTFALSE;

	if (!pStats->HaveWeapon(nWeaponId)) return LTFALSE;

	if (pStats->m_nCurWeapon == 13 || nWeaponId == 13)
	{
		if (!g_DieHardRadio.CanChangeWeapon()) return LTFALSE;
	}

	return LTTRUE;
}

// DIEHARD: weapon ids, not command ids. Weapons 8 and 9 never play a deselect, a second press of 11 or 12 goes back to the last weapon,
// and while the overlay model is up, the change goes through it.
void CWeaponModel::ChangeWeapon(uint8 nWeaponId, LTBOOL bCanDeselect, LTBOOL bDieHard)
{
	if (nWeaponId == WMGR_INVALID_ID || m_nDieHard1a54)
	{
		g_bDieHardHolstering = LTTRUE;
	}
	else
	{
		g_bDieHardHolstering = LTFALSE;
	}

	CDHPlayerStats* pStats = DH_PLAYERSTATS();

	if (!CanChangeToWeapon(nWeaponId, LTFALSE)) return;

	if (DH_SHELL()->m_568.m_bHoldCamera && !bCanDeselect) return;
	if (DH_SHELL()->m_InterfaceMgr.m_bLetterBox && !bCanDeselect) return;

    LTBOOL bDeselectWeapon = (m_nWeaponId != WMGR_INVALID_ID);

	LTBOOL bOverlay = LTFALSE;
	if (nWeaponId && nWeaponId != WMGR_INVALID_ID && DH_SHELL()->m_OverlayModel.m_bActive)
	{
		bOverlay = LTTRUE;
	}

	if (pStats->m_nCurWeapon == 8 || pStats->m_nCurWeapon == 9)
	{
		bDeselectWeapon = LTFALSE;
	}

	if (nWeaponId == 8 || nWeaponId == 9)
	{
		bDeselectWeapon = LTFALSE;
	}

	uint8 nNewWeaponId = nWeaponId;

	if (nWeaponId != m_nWeaponId)
	{
		DieHard_StopWeapon9Sound();
	}

	if ((nWeaponId == 11 && m_nWeaponId == 11) || (nWeaponId == 12 && m_nWeaponId == 12))
	{
		nNewWeaponId = pStats->GetSecondary();
	}
	else if (m_nRequestedWeaponId == WMGR_INVALID_ID)
	{
		if (nWeaponId == m_nWeaponId) return;
	}
	else if (nWeaponId == m_nRequestedWeaponId)
	{
		return;
	}


	if (m_nWeaponId == 6 && m_bDieHard1a00)
	{
		ILTModel* pModelLT = g_pLTClient->GetModelLT();

		LTAnimTracker* pTracker;
		pModelLT->GetMainTracker(m_hObject, pTracker);
		pModelLT->SetPlaying(pTracker, LTTRUE);

		m_bDieHard1a7c = LTFALSE;
	}

	m_nDieHardLastWeaponId = m_nWeaponId;

	if (m_nDieHard1a54)
	{
		m_nDieHard1a54 = 0;
	}

	if (!bDeselectWeapon && !bOverlay)
	{
		HandleInternalWeaponChange(nNewWeaponId, bDieHard);
	}
	else if (bDeselectWeapon)
	{
		if (bOverlay != LTFALSE)
		{
			m_nRequestedWeaponId = nNewWeaponId;
			ToggleHolster();

			DH_SHELL()->m_OverlayModel.SetPendingWeapon(nNewWeaponId, bDieHard);
			DH_SHELL()->m_OverlayModel.Deactivate();
		}
		else
		{
			m_nRequestedWeaponId = nNewWeaponId;
			Deselect(LTFALSE);
		}
	}
	else if (bOverlay == LTTRUE)
	{
		DH_SHELL()->m_OverlayModel.SetPendingWeapon(nNewWeaponId, bDieHard);
		DH_SHELL()->m_OverlayModel.Deactivate();
	}


}

// Puts the weapon away (deselect, the shell's weapon change, no weapon) or, when it is away, brings it back out.
// Not for no weapon or weapons 11 to 13, and named after NOLF's ToggleHolster.
void CWeaponModel::ToggleHolster()
{
	if (m_nWeaponId == WMGR_INVALID_ID || m_nWeaponId == 11 ||
		m_nWeaponId == 12 || m_nWeaponId == 13) return;

	if (m_nDieHard1a54)
	{
		Select();
		m_nDieHard1a54 = 0;
		g_bDieHardHolstering = LTFALSE;
		return;
	}

	g_bDieHardHolstering = LTTRUE;
	Deselect(LTFALSE);
	DH_SHELL()->EndZoom();
	m_nDieHard1a54 = 1;
	m_nWeaponId = WMGR_INVALID_ID;
}

// DIEHARD: a fire key tells the server at once, the select sound is skipped while the camera is held or a cinematic starts, and SWING_KEY and WINDUP_KEY are new
void CWeaponModel::OnModelKey(HLOCALOBJ hObj, ArgList* pArgList)
{
	if (!hObj || (hObj != m_hObject) || !pArgList || !pArgList->argv || pArgList->argc == 0) return;
	if (!m_pWeapon) return;

	char* pKey = (char*)pArgList->argv[0];
	if (!pKey) return;

	if (stricmp(pKey, WEAPON_KEY_FIRE) == 0)
	{
		m_bFire = LTTRUE;

        uint32 dwId;
        g_pLTClient->GetLocalClientID(&dwId);

        HMESSAGEWRITE hWrite = g_pLTClient->StartMessage(MID_WEAPON_SOUND);
        g_pLTClient->WriteToMessageByte(hWrite, PSI_FIRE);
        g_pLTClient->WriteToMessageByte(hWrite, m_nWeaponId);
        g_pLTClient->WriteToMessageByte(hWrite, (uint8)dwId);
        g_pLTClient->WriteToMessageVector(hWrite, &m_vFlashPos);
        g_pLTClient->EndMessage2(hWrite, MESSAGE_NAGGLEFAST);
	}
	else if (stricmp(pKey, WEAPON_KEY_SOUND) == 0)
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
					if (DieHard_IsCameraHeld() || DieHard_GetCinematicStart()) return;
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
                g_pLTClient->WriteToMessageVector(hWrite, &m_vFlashPos);
                g_pLTClient->EndMessage2(hWrite, MESSAGE_NAGGLEFAST);
			}
		}
	}
	else if (stricmp(pKey, WEAPON_KEY_FX) == 0)
	{
		m_PVFXMgr.HandleFXKey(pArgList);
	}
	else if (stricmp(pKey, WEAPON_KEY_FIREFX) == 0)
	{
		m_bFire = LTTRUE;

		m_PVFXMgr.HandleFXKey(pArgList);
	}
	else if (stricmp(pKey, "SWING_KEY") == 0)
	{
		m_bDieHard1a78 = LTTRUE;
	}
	else if (stricmp(pKey, "WINDUP_KEY") == 0)
	{
		m_bDieHard1a7c = LTTRUE;
	}
}

// DIEHARD: no gadget reload or interface update. The clip is counted per weapon in the stats,
// and a clip that is part full takes only the difference.
void CWeaponModel::ReloadClip(LTBOOL bPlayReload, int nNewAmmo, LTBOOL bForce)
{
	CDHPlayerStats* pStats = DH_PLAYERSTATS();
	if (!pStats) return;

	if (!m_pWeapon) return;

	if (m_eState == W_RELOADING || m_eState == W_SELECT || m_eState == W_DESELECT) return;

	int nAmmoCount = pStats->GetAmmoCount(m_nAmmoId);
	int nAmmo = nNewAmmo >= 0 ? nNewAmmo : nAmmoCount;
	int nShotsPerClip = m_pWeapon->nShotsPerClip;
	int nAmmoInClip = pStats->GetClipCount(m_pWeapon->nId);

	if (!bForce)
	{
		if (m_hObject && (m_eState == W_RELOADING))
		{
			return;
		}

		if (nAmmoInClip == 0 && nAmmoCount == 0)
		{
			return;
		}
	}

	if (nAmmo > 0 && nShotsPerClip > 0 && nAmmoInClip != nShotsPerClip)
	{
		if (nAmmoInClip == 0)
		{
			if (nAmmo < nShotsPerClip) nShotsPerClip = nAmmo;
		}
		else if (nShotsPerClip - nAmmoInClip > nAmmo)
		{
			nShotsPerClip = nAmmoInClip + nAmmo;
		}

		int* pClip = &m_nAmmoInClip;
		*pClip = nShotsPerClip;

		if (bPlayReload && GetReloadAni() != INVALID_ANI)
		{
			SetState(W_RELOADING);

			if (DH_SHELL()->m_n324)
			{
				DH_SHELL()->EndZoom();
				m_bDieHard19a4 = LTTRUE;
			}
			return;
		}

		pStats->FillClip(m_pWeapon->nId, m_nAmmoId, m_nAmmoInClip);
	}

	pStats->UpdateWeapon(m_nWeaponId, m_nAmmoId, 0);
}

// DIEHARD: the state changes set the overlay model's flags, a deselect into the holster removes the model,
// and out of ammo either reloads (when g_DHGameSettings.m_bAutoReload is set) or plays the dry fire animation.
void CWeaponModel::UpdateFiring()
{
    m_bCanSetLastFire = LTTRUE;

	CDHPlayerStats* pStats = DH_PLAYERSTATS();
	int nAmmoInClip = pStats->GetClipCount(m_nWeaponId);

	if (m_eState == W_RELOADING)
	{
		if (!PlayReloadAnimation())
		{
			SetState(W_FIRING);

			if (m_nWeaponId == 0 && (DH_SHELL()->m_OverlayModel.m_bDieHard3c || DH_SHELL()->m_OverlayModel.m_bDieHard40))
			{
				DH_SHELL()->m_OverlayModel.m_bDieHard44 = LTTRUE;
			}

			if (m_bDieHard19a4)
			{
				m_bDieHard19a4 = LTFALSE;
				DH_SHELL()->ZoomIn();
			}
		}
	}
	if (m_eState == W_IDLE)
	{
		SetState(W_FIRING);
	}
	if (m_eState == W_SELECT)
	{
		if (!PlaySelectAnimation())
		{
			if (DH_SHELL()->m_OverlayModel.m_bDieHard3c)
			{
				DH_SHELL()->m_OverlayModel.m_bDieHard44 = LTTRUE;
			}

			SetState(W_FIRING);
		}
	}
	if (m_eState == W_DESELECT)
	{
		if (!PlayDeselectAnimation())
		{
			if (m_nDieHard1a54)
			{
				if (DH_SHELL()->m_OverlayModel.m_bDieHard3c)
				{
					DH_SHELL()->m_OverlayModel.m_bDieHard44 = LTTRUE;
				}

				ResetWeaponData();

				if (m_hObject)
				{
					g_pLTClient->DeleteObject(m_hObject);
					m_hObject = LTNULL;
				}

				m_nDieHard1a54 = 0;
			}

			SetState(W_FIRING);
		}
	}
	if (m_eState == W_FIRING)
	{
		if (PlayFireAnimation(LTTRUE))
		{
            m_bCanSetLastFire = LTFALSE;
		}
	}
	if (m_eState == W_FIRING_NOAMMO && !g_bInfiniteAmmo)
	{
		if (g_DHGameSettings.m_bAutoReload && pStats->GetAmmoCount(m_nAmmoId) > 0)
		{
			if (m_nWeaponId == 0 && DH_SHELL()->m_OverlayModel.m_bActive &&
				(uint32)DH_PLAYERSTATS()->GetClipCount(0) < 17)
			{
				DH_SHELL()->m_OverlayModel.DeactivateForReload();
				DH_SHELL()->m_OverlayModel.m_bDieHard160c = LTTRUE;
			}
			else
			{
				ReloadClip(LTTRUE, -1, LTFALSE);
			}
		}
		else if (!DieHard_PlayDryFireAnimation())
		{
			SetState(W_FIRING);
		}
	}
}

// DIEHARD: an empty clip after firing reloads or dry fires at once, and weapon 6, fired dry, goes back to weapon 0
void CWeaponModel::UpdateNonFiring()
{
    m_bCanSetLastFire = LTTRUE;

	CDHPlayerStats* pStats = DH_PLAYERSTATS();
	int nAmmoInClip = pStats->GetClipCount(m_nWeaponId);

	if (nAmmoInClip < 1 && m_eLastWeaponState == W_FIRING && m_nWeaponId != 6 &&
		!(m_nWeaponId == 0 && m_eLastFireType == FT_ALT_FIRE) && !g_bInfiniteAmmo)
	{
		if (g_DHGameSettings.m_bAutoReload && pStats->GetAmmoCount(m_nAmmoId) > 0)
		{
			if (m_nWeaponId == 0 && DH_SHELL()->m_OverlayModel.m_bActive &&
				(uint32)DH_PLAYERSTATS()->GetClipCount(0) < 17)
			{
				DH_SHELL()->m_OverlayModel.DeactivateForReload();
				DH_SHELL()->m_OverlayModel.m_bDieHard160c = LTTRUE;
			}
			else
			{
				ReloadClip(LTTRUE, -1, LTFALSE);
			}
		}
		else
		{
			SetState(W_FIRING_NOAMMO);
			DieHard_PlayDryFireAnimation();
			m_bCanSetLastFire = LTFALSE;
		}
	}

	if (m_eState == W_FIRING)
	{
        if (!PlayFireAnimation(LTFALSE))
		{
			if (m_nWeaponId == 6)
			{
				CDHPlayerStats* pStats6 = DH_PLAYERSTATS();
				if (pStats6->GetClipCount(6) < 1)
				{
					ChangeWeapon(0, LTFALSE, LTFALSE);
					pStats6->SetSecondary(0);
					// m_pbHaveWeapon is the array of held weapons, and element 6 is weapon 6's
					pStats6->m_pbHaveWeapon[6] = 0;
				}
				else
				{
					SetState(W_IDLE);
				}
			}
			else
			{
				SetState(W_IDLE);
			}
		}
		else
		{
            m_bCanSetLastFire = LTFALSE;
		}
	}
	if (m_eState == W_RELOADING)
	{
		if (!PlayReloadAnimation())
		{
			SetState(W_IDLE);

			if (m_nWeaponId == 0 && (DH_SHELL()->m_OverlayModel.m_bDieHard3c || DH_SHELL()->m_OverlayModel.m_bDieHard40))
			{
				DH_SHELL()->m_OverlayModel.m_bDieHard44 = LTTRUE;
			}

			if (m_bDieHard19a4)
			{
				m_bDieHard19a4 = LTFALSE;
				DH_SHELL()->ZoomIn();
			}
		}
	}
	if (m_eState == W_SELECT)
	{
		if (!PlaySelectAnimation())
		{
			if (DH_SHELL()->m_OverlayModel.m_bDieHard3c)
			{
				DH_SHELL()->m_OverlayModel.m_bDieHard44 = LTTRUE;
			}

			SetState(W_IDLE);
		}
	}
	if (m_eState == W_DESELECT)
	{
		if (!PlayDeselectAnimation())
		{
            m_bWeaponDeselected = LTTRUE;

			if (m_nDieHard1a54)
			{
				if (DH_SHELL()->m_OverlayModel.m_bDieHard3c)
				{
					DH_SHELL()->m_OverlayModel.m_bDieHard44 = LTTRUE;
				}

				ResetWeaponData();

				if (m_hObject)
				{
					g_pLTClient->DeleteObject(m_hObject);
					m_hObject = LTNULL;
				}

				m_nDieHard1a54 = 0;
			}

			SetState(W_IDLE);
		}
	}
	if (m_eState == W_IDLE)
	{
		PlayIdleAnimation();
	}
}

// DIEHARD: tells the server it is selecting, where NOLF's message is commented out
LTBOOL CWeaponModel::PlaySelectAnimation()
{
    uint32 dwSelectAni = GetSelectAni();

    if (!m_hObject || dwSelectAni == INVALID_ANI) return LTFALSE;

    uint32 dwAni    = g_pLTClient->GetModelAnimation(m_hObject);
    uint32 dwState  = g_pLTClient->GetModelPlaybackState(m_hObject);

    LTBOOL bIsSelectAni = IsSelectAni(dwAni);
	if (bIsSelectAni && (dwState & MS_PLAYDONE))
	{
        return LTFALSE;
	}
	else if (!bIsSelectAni)
	{
        g_pLTClient->SetModelLooping(m_hObject, LTFALSE);
        g_pLTClient->SetModelAnimation(m_hObject, dwSelectAni);

		// Tell the server we're playing the select animation...

        HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(MID_PLAYER_CLIENTMSG);
        g_pLTClient->WriteToMessageByte(hMessage, CP_WEAPON_STATUS);
        g_pLTClient->WriteToMessageByte(hMessage, WS_SELECT);
        g_pLTClient->EndMessage(hMessage);
	}

    return LTTRUE;  // Animation playing
}

LTBOOL CWeaponModel::PlayDeselectAnimation()
{
    uint32 dwAni;
    uint32 dwDeselectAni = GetDeselectAni();

	if (!m_hObject || dwDeselectAni == INVALID_ANI)
	{
        m_bWeaponDeselected = LTTRUE;
        return LTFALSE;
	}

    dwAni    = g_pLTClient->GetModelAnimation(m_hObject);

    uint32 dwState  = g_pLTClient->GetModelPlaybackState(m_hObject);

    LTBOOL bIsDeselectAni = IsDeselectAni(dwAni);

	if (bIsDeselectAni && (dwState & MS_PLAYDONE))
	{
        m_bWeaponDeselected = LTTRUE;
        return LTFALSE;
	}

    return LTTRUE;  // Animation playing
}

// DIEHARD: no DoSpecialEndFire
LTBOOL CWeaponModel::PlayFireAnimation(LTBOOL bResetAni)
{
    if (!m_hObject) return LTFALSE;

    uint32 dwAni    = g_pLTClient->GetModelAnimation(m_hObject);
    uint32 dwState  = g_pLTClient->GetModelPlaybackState(m_hObject);

    LTBOOL bIsFireAni = IsFireAni(dwAni);

	if (!bIsFireAni || (dwState & MS_PLAYDONE))
	{
		if (bResetAni)
		{
            uint32 dwFireAni = GetFireAni((FireType)m_eLastFireType);
            if (dwFireAni == INVALID_ANI) return LTFALSE;

            g_pLTClient->SetModelLooping(m_hObject, LTFALSE);
            g_pLTClient->SetModelAnimation(m_hObject, dwFireAni);
            g_pLTClient->ResetModelAnimation(m_hObject);  // Start from beginning
		}

		if (bIsFireAni && (dwState & MS_PLAYDONE))
		{
            return LTFALSE;
		}
	}

    return LTTRUE;
}

// Plays the dry fire animation while out of ammo, but not for weapon 0 in alt fire
LTBOOL CWeaponModel::DieHard_PlayDryFireAnimation()
{
    if (!m_hObject) return LTFALSE;

    uint32 dwAni    = g_pLTClient->GetModelAnimation(m_hObject);
    uint32 dwState  = g_pLTClient->GetModelPlaybackState(m_hObject);

	LTBOOL bIsDryFireAni = LTFALSE;
	if (dwAni != INVALID_ANI)
	{
		bIsDryFireAni = (dwAni == m_nDryFireAni);
	}

	if (DieHard_IsFreeWeapon()) return LTFALSE;

	if (bIsDryFireAni && !(dwState & MS_PLAYDONE))
	{
		return LTTRUE;
	}

	uint32 dwDryFireAni = m_nDryFireAni;
	if (dwDryFireAni == INVALID_ANI) return LTFALSE;

    g_pLTClient->SetModelLooping(m_hObject, LTFALSE);
    g_pLTClient->SetModelAnimation(m_hObject, dwDryFireAni);
    g_pLTClient->ResetModelAnimation(m_hObject);

	return LTTRUE;
}

// DIEHARD: the finished reload goes to the stats, and the message is sent through the second interface pointer
LTBOOL CWeaponModel::PlayReloadAnimation()
{
    uint32 dwReloadAni = GetReloadAni();

    if (!m_hObject || dwReloadAni == INVALID_ANI) return LTFALSE;

    uint32 dwAni    = g_pLTClient->GetModelAnimation(m_hObject);
    uint32 dwState  = g_pLTClient->GetModelPlaybackState(m_hObject);

    LTBOOL bCanPlay  = (!IsFireAni(dwAni) || g_pLTClient->GetModelLooping(m_hObject) || (dwState & MS_PLAYDONE));

    LTBOOL bIsReloadAni = IsReloadAni(dwAni);

	if (bIsReloadAni && (dwState & MS_PLAYDONE))
	{
		CDHPlayerStats* pStats = DH_PLAYERSTATS();
		if (pStats)
		{
			pStats->FillClip(m_pWeapon->nId, m_nAmmoId, m_nAmmoInClip);
			pStats->UpdateWeapon(m_nWeaponId, m_nAmmoId, 0);
		}

        return LTFALSE;
	}
	else if (!bIsReloadAni && bCanPlay)
	{
        g_pLTClient->SetModelLooping(m_hObject, LTFALSE);
        g_pLTClient->SetModelAnimation(m_hObject, dwReloadAni);

		// Tell the server we're playing the reload ani...

        HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(MID_PLAYER_CLIENTMSG);
        g_pLTClient->WriteToMessageByte(hMessage, CP_WEAPON_STATUS);
        g_pLTClient->WriteToMessageByte(hMessage, WS_RELOADING);
        g_pLTClient->EndMessage(hMessage);
	}

    return LTTRUE;  // Animation playing
}

// DIEHARD: no zoom test, and the movement test is made and ignored
LTBOOL CWeaponModel::PlayIdleAnimation()
{
    LTBOOL bCurAniDone = (g_pLTClient->GetModelPlaybackState(m_hObject) & MS_PLAYDONE);

	// Make sure idle animation is done if one is currently playing...

    uint32 dwAni = g_pLTClient->GetModelAnimation(m_hObject);
	if (IsIdleAni(dwAni))
	{
		if (!bCurAniDone)
		{
            return LTTRUE;
		}
	}

    LTBOOL bMoving = LTFALSE;
	if (DH_SHELL()->m_334.GetVelMagnitude() > 0.1f)
	{
	}

    LTFLOAT fTime = g_pLTClient->GetTime();

    LTBOOL bPlayIdle = LTFALSE;

	if (fTime > m_fNextIdleTime && bCurAniDone)
	{
		bPlayIdle = !bMoving;
		m_fNextIdleTime	= g_pLTClient->GetTime() + GetRandom(WEAPON_MIN_IDLE_TIME, WEAPON_MAX_IDLE_TIME);
	}

    uint32 nSubleIdleAni = m_bUsingAltFireAnis ? m_nAltIdleAnis[0] : m_nIdleAnis[0];

	if (bPlayIdle)
	{
        uint32 nAni = GetIdleAni();

		if (nAni == INVALID_ANI)
		{
			nAni = DEFAULT_ANI;
		}

        g_pLTClient->SetModelLooping(m_hObject, LTFALSE);
        g_pLTClient->SetModelAnimation(m_hObject, nAni);

        return LTTRUE;
	}
	else if (nSubleIdleAni != INVALID_ANI)
	{
		// Play subtle idle...

		if (dwAni != nSubleIdleAni || bCurAniDone)
		{
            g_pLTClient->SetModelLooping(m_hObject, LTFALSE /*LTTRUE*/);
            g_pLTClient->SetModelAnimation(m_hObject, nSubleIdleAni);
            g_pLTClient->ResetModelAnimation(m_hObject);
		}

        return LTTRUE;
	}

    return LTFALSE;
}

// DIEHARD: gadgets do nothing here. Every shot rolls the muzzle flash, weapon 0 kicks the view with the record's recoil,
// and both kinds of shot are processed in single player too.
void CWeaponModel::ClientFire(LTVector & vPath, LTVector & vFirePos)
{
	m_vPath		= vPath;
	m_vFirePos	= vFirePos;

	if (m_pAmmo->eType == GADGET) return;

	m_MuzzleFlash.DieHard_NewRoll();

	if (m_nWeaponId == 0)
	{
		DH_SHELL()->m_568.SetRecoil(m_pWeapon->vRecoil);
		DH_SHELL()->m_568.AddRecoilPitch(m_pWeapon->fFireRecoilPitch);
		DH_SHELL()->m_568.SetRecoilDecay(m_pWeapon->fFireRecoilDecay);
	}

	m_nDieHard1a5c = 0;
	m_nDieHard1a60 = 0;

	switch (m_pAmmo->eType)
	{
		case PROJECTILE :
		{
			DoProjectile();
		}
		break;

		case VECTOR :
		case 2 :
		{
			DoVector();
		}
		break;

		default :
		{
            g_pLTClient->CPrint("ERROR in CWeaponModel::ClientFire().  Invalid Ammo Type!");
		}
		break;
	}
}

// The out of line constructor DoProjectile calls, which ProjectileFX.h explains
PROJECTILECREATESTRUCT::PROJECTILECREATESTRUCT()
{
	nShooterId	= -1;
	nWeaponId	= WMGR_INVALID_ID;
	nAmmoId		= WMGR_INVALID_ID;
    bLocal      = LTFALSE;
    bAltFire    = LTFALSE;
}

// DIEHARD: live, where NOLF returns at once

void CWeaponModel::DoProjectile()
{
	if (!m_hObject) return;

	CSFXMgr* psfxMgr = &DH_SHELL()->m_sfxMgr;
	if (!psfxMgr) return;

	PROJECTILECREATESTRUCT projectile;

    uint32 dwId;
    g_pLTClient->GetLocalClientID(&dwId);

	projectile.hServerObj = CreateServerObj();
	projectile.nWeaponId  = m_nWeaponId;
    projectile.nShooterId = (uint8)dwId;
    projectile.bLocal     = LTTRUE;
	projectile.bAltFire	  = !!(m_eLastFireType == FT_ALT_FIRE);
	projectile.nAmmoId	  = m_nAmmoId;


	psfxMgr->CreateSFX(SFX_PROJECTILE_ID, &projectile, 0, 0);
}


// Die Hard's PROJECTILEFX keeps dwObjectFlags
#define DH_PROJECTILEFX_OBJFLAGS(p)	((p)->dwObjectFlags)

HLOCALOBJ CWeaponModel::CreateServerObj()
{
    if (!m_hObject) return LTNULL;

    LTRotation rRot;
    g_pLTClient->AlignRotation(&rRot, &m_vPath, LTNULL);

	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

    uint32 dwFlags = FLAG_POINTCOLLIDE | FLAG_NOSLIDING | FLAG_TOUCH_NOTIFY;
	dwFlags |= m_pAmmo->pProjectileFX ? DH_PROJECTILEFX_OBJFLAGS(m_pAmmo->pProjectileFX) : 0;

	createStruct.m_ObjectType = OT_NORMAL;
	createStruct.m_Flags = dwFlags;
	createStruct.m_Pos = m_vFirePos;
	createStruct.m_Rotation = rRot;

    HLOCALOBJ hObj = g_pLTClient->CreateObject(&createStruct);

    g_pLTClient->Physics()->SetForceIgnoreLimit(hObj, 0.0f);

	return hObj;
}

// DIEHARD: nothing in alt fire. The effects start from the fire position, not the flash,
// and a fifth argument, the object whose user flags are read, goes to the impact.
void CWeaponModel::AddImpact(HLOCALOBJ hObj, LTVector & vImpactPoint,
                             LTVector & vNormal, SurfaceType eType, HOBJECT hUserFlagsObj)
{
	if (m_eLastFireType == FT_ALT_FIRE) return;

	uint32 dwUserFlags = 0;
	g_pLTClient->GetObjectUserFlags(hUserFlagsObj, &dwUserFlags);

	if ((dwUserFlags & 4) && (dwUserFlags & 0x800000))
	{
		m_wIgnoreFX |= 0x201;
	}

	m_wIgnoreFX |= 0x40;

	DieHard_AddLocalImpactFX(hObj, m_vFirePos, vImpactPoint, vNormal, eType,
					   m_vPath, m_nWeaponId, m_nAmmoId, m_wIgnoreFX, hUserFlagsObj, m_nDieHard1a60);

	m_wIgnoreFX |= 0x10f0;

	if (m_nDieHard1a60)
	{
		m_nDieHard1a5c = 0;
		m_nDieHard1a60 = 0;
		m_wIgnoreFX = 0x4000;
	}
}

// The prop type manager and its records, and the record's hit test, which HandleVectorImpact asks

// DIEHARD: nothing of NOLF's. The user flags decide whether the bullet is passed through, stopped by a prop's hit test, or kept for a character's exit impact.
// Returns whether the bullet goes on: surface 5, type 0x200 and shoot through surfaces.
LTBOOL CWeaponModel::HandleVectorImpact(IntersectQuery & qInfo, IntersectInfo & iInfo)
{
	LTBOOL bPolySurface = LTFALSE;

	uint32 dwUserFlags;
	g_pLTClient->GetObjectUserFlags(iInfo.m_hObject, &dwUserFlags);

	uint32 eType = GetSurfaceType(iInfo.m_hPoly);
	if (!eType)
	{
		eType = GetSurfaceType(iInfo.m_hObject);
	}
	else
	{
		bPolySurface = LTTRUE;
	}

	if (!eType)
	{
		uint32 dwFlags;
		g_pLTClient->GetObjectUserFlags(iInfo.m_hObject, &dwFlags);
		eType = dwFlags;
	}

	if ((dwUserFlags & 0xff00) == 0x700) return LTTRUE;

	if ((dwUserFlags & 0xff00) == 0x100)
	{
		uint32 dwFlags;
		g_pLTClient->GetObjectUserFlags(iInfo.m_hObject, &dwFlags);
		dwFlags >>= 24;

		PROPTYPE* pPropType = g_pPropTypeMgr->GetPropType((int)dwFlags);
		if (!pPropType) return LTTRUE;

		LTBOOL bHit = pPropType->pHitBoxes ?
			pPropType->pHitBoxes->Test(iInfo.m_hObject, &qInfo.m_From, &qInfo.m_To, &iInfo) : LTTRUE;

		if (!pPropType->bCanBreak && !pPropType->bCanMove && pPropType->nSurfaceType)
		{
			eType = pPropType->nSurfaceType;
		}

		if (bHit) return LTFALSE;
	}

	if (dwUserFlags & 0x80000)
	{
		static PROPTYPE* s_pCharacter = g_pPropTypeMgr->GetPropType("Character");
		if (s_pCharacter)
		{
			LTBOOL bHit = s_pCharacter->pHitBoxes ?
				s_pCharacter->pHitBoxes->Test(iInfo.m_hObject, &qInfo.m_From, &qInfo.m_To, &iInfo) : LTTRUE;
			if (!bHit) return LTTRUE;
		}

		m_nDieHard1a5c = LTTRUE;
		m_vDieHard1a64 = iInfo.m_Point;
		return LTTRUE;
	}

	if (dwUserFlags & 0x20000)
	{
		if (m_nDieHard1a5c)
		{
			m_nDieHard1a5c = LTFALSE;
		}
	}

	if (!((dwUserFlags & 0xff00) == 0x500 && m_pAmmo->eType == 2) &&
		bPolySurface && m_nDieHard1a5c == LTTRUE)
	{
		LTVector vDiff = iInfo.m_Point - m_vDieHard1a64;
		if (vDiff.Mag() < 128.0f)
		{
			m_nDieHard1a60 = LTTRUE;
			AddImpact(iInfo.m_hObject, iInfo.m_Point, iInfo.m_Plane.m_Normal, (SurfaceType)dwUserFlags, LTNULL);
			m_nDieHard1a60 = LTFALSE;
		}
		else
		{
			m_nDieHard1a5c = LTFALSE;
			m_nDieHard1a60 = LTFALSE;
		}
	}

	if ((eType & 0xff) == 5) return LTTRUE;
	if ((dwUserFlags & 0xff00) == 0x200) return LTTRUE;

	SURFACE* pSurf = g_pSurfaceMgr->GetSurface((SurfaceType)(eType & 0xff));

	if (m_nDieHard1a5c == LTTRUE && (dwUserFlags & 0x80000)) return LTTRUE;

	return (pSurf && pSurf->bCanShootThrough);
}

// DoVector's filter: only objects with flag 0x2000, a character's user flag or surface 5 can stop a bullet, and never one in the list
static bool DieHard_VectorFilterFn(HOBJECT hObj, void *pUserData)
{
	uint32 dwUserFlags;
	g_pLTClient->GetObjectUserFlags(hObj, &dwUserFlags);

	if (!((g_pLTClient->GetObjectFlags(hObj) & 0x2000) ||
		(dwUserFlags & 0x80000) || (dwUserFlags & 0xff00) == 0x500))
	{
		return LTFALSE;
	}

	HOBJECT *hList = (HOBJECT*)pUserData;
	while (hList && *hList)
	{
		if (hObj == *hList) return LTFALSE;
		++hList;
	}

	return LTTRUE;
}

bool DieHard_OnlyObjectFilterFn(HOBJECT hObj, void *pUserData);	// in BulletTrailFX.cpp

// DIEHARD: a bullet goes through up to three objects, and weapons of ammo type 2 end where they hit.
// With a shell flag set the first test is also made backwards from the end, against the container the shot starts in.
void CWeaponModel::DoVector()
{
	if (!m_hObject) return;

    HOBJECT hFilterList[5];
	IntersectInfo iInfo;
	IntersectQuery qInfo;
	qInfo.m_Flags = INTERSECT_OBJECTS | INTERSECT_HPOLY;


	IntersectInfo iInfo2;
	IntersectQuery qInfo2;
	qInfo2.m_Flags = INTERSECT_OBJECTS;

    LTVector vTemp;
	VEC_MULSCALAR(vTemp, m_vPath, m_pWeapon->nRange);
	VEC_ADD(m_vEndPos, m_vFirePos, vTemp);

    hFilterList[0] = g_pLTClient->GetClientObject();
    hFilterList[1] = DH_SHELL()->m_334.m_hObject;
    hFilterList[2] = LTNULL;
    hFilterList[3] = LTNULL;
    hFilterList[4] = LTNULL;


	int nHits = 0;

	HOBJECT hContainer;
	g_pLTClient->GetPointContainers(&m_vFirePos, &hContainer, 1);

	qInfo.m_FilterFn  = DieHard_VectorFilterFn;
	qInfo.m_pUserData = hFilterList;

	qInfo.m_From = m_vFirePos;
	qInfo.m_To = m_vEndPos;

	qInfo2.m_pUserData = hContainer;
	qInfo2.m_FilterFn  = DieHard_OnlyObjectFilterFn;

	HOBJECT* pNextFilter = &hFilterList[2];

	do
	{
	    if (!g_pLTClient->IntersectSegment(&qInfo, &iInfo))
		{
	        LTVector vUp;
			vUp.Init(0.0f, 1.0f, 0.0f);
	        AddImpact(LTNULL, m_vEndPos, vUp, (SurfaceType)6, LTNULL);	// DIEHARD: the sky is surface 6

			return;
		}

		if (nHits == 0 && DH_SHELL()->m_n33d80 == 1)
		{
			qInfo2.m_From = qInfo.m_To;
			qInfo2.m_To = qInfo.m_From;

			if (g_pLTClient->IntersectSegment(&qInfo2, &iInfo2))
			{
				// The squares are summed y, z, x, as retail does
				LTFLOAT fDist = (LTFLOAT)sqrt(
					(iInfo.m_Point.y - iInfo2.m_Point.y) * (iInfo.m_Point.y - iInfo2.m_Point.y) +
					(iInfo.m_Point.z - iInfo2.m_Point.z) * (iInfo.m_Point.z - iInfo2.m_Point.z) +
					(iInfo.m_Point.x - iInfo2.m_Point.x) * (iInfo.m_Point.x - iInfo2.m_Point.x));

				if (!(fDist < 0.01f))

				{
					HandleVectorImpact(qInfo2, iInfo2);
				}
			}
		}

		LTBOOL bContinue = HandleVectorImpact(qInfo, iInfo);

		if (m_pAmmo->eType == 2)
		{
			m_vEndPos = iInfo.m_Point;
		}

		nHits++;

		if (!bContinue) return;
		if (nHits >= 3) return;

		if (iInfo.m_hObject)
		{
			VEC_COPY(m_vFirePos, iInfo.m_Point);
			*pNextFilter++ = iInfo.m_hObject;
		}
	}
	while (LTTRUE);
}


// DIEHARD: no gadget test. The seed is fed to srand before every vector, where NOLF has those lines commented out,
// the fire sound is played here, and the message carries the movement perturb and m_nDieHard0c instead of the time.
void CWeaponModel::SendFireMsg()
{
	if (!m_hObject) return;

	LTVector vU, vR, vF, vFirePos;
	LTRotation rRot;
    LTFLOAT fPerturb = DH_SHELL()->m_n324 ? 0.01f : m_fMovementPerturb;

	DH_SHELL()->m_568.GetCameraPosRot(&vFirePos, &rRot);
	g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

	// Make sure we always ignore the fire sounds...

	m_wIgnoreFX = WFX_FIRESOUND | WFX_ALTFIRESND;

	if (!m_bHaveSilencer)
	{
		m_wIgnoreFX |= WFX_SILENCED;
	}

    uint8 nRandomSeed = GetRandom(2, 255);

	g_nRandomWeaponSeed = nRandomSeed;

	WeaponPath wp;
	wp.nWeaponId = m_nWeaponId;
	wp.vU		 = vU;
	wp.vR		 = vR;
	wp.fPerturbR = fPerturb;
	wp.fPerturbU = wp.fPerturbR;

	for (int i=0; i < m_pWeapon->nVectorsPerRound; i++)
	{
		wp.vPath = vF;

		srand(g_nRandomWeaponSeed);
		g_nRandomWeaponSeed = GetRandom(2, 255);

		if (!DH_SHELL()->m_n324)
		{
			DH_WEAPONMGR()->CalculateWeaponPath(wp, LTFALSE, 0);
		}
		else
		{
			DH_WEAPONMGR()->CalculateWeaponPath(wp, LTTRUE, 0);
		}

		ClientFire(wp.vPath, vFirePos);
	}

	// Play Fire sound...

	uint32 dwFlags = 0;
	if (m_pWeapon->nId == 9)
	{
		dwFlags = PLAYSOUND_LOOP | PLAYSOUND_GETHANDLE;
	}

	char* pSound = m_pWeapon->szFireSound;
	if (!m_bHaveSilencer)
	{
		if (m_eLastFireType == FT_ALT_FIRE) pSound = m_pWeapon->szAltFireSound;
	}
	else
	{
		pSound = m_pWeapon->szSilencedFireSound;
	}



	if (pSound && !m_bDieHard1a74)
	{
		if (m_hDieHardSound)
		{
			g_pLTClient->KillSound(m_hDieHardSound);
			m_bDieHard1a74	= LTFALSE;
			m_hDieHardSound	= LTNULL;
		}

		m_hDieHardSound = g_pClientSoundMgr->PlaySoundLocal(pSound, SOUNDPRIORITY_PLAYER_HIGH, dwFlags);

		if (m_pWeapon->nId == 9)
		{
			m_bDieHard1a74 = LTTRUE;
		}
		else
		{
			m_hDieHardSound = LTNULL;
		}
	}

	// Send Fire message to server...

    HMESSAGEWRITE hWrite = g_pLTClient->StartMessage(MID_WEAPON_FIRE);
    g_pLTClient->WriteToMessageVector(hWrite, &m_vFlashPos);
    g_pLTClient->WriteToMessageVector(hWrite, &vFirePos);
    g_pLTClient->WriteToMessageVector(hWrite, &vF);
    g_pLTClient->WriteToMessageByte(hWrite, nRandomSeed);
    g_pLTClient->WriteToMessageByte(hWrite, m_nWeaponId);
    g_pLTClient->WriteToMessageByte(hWrite, m_nAmmoId);
    g_pLTClient->WriteToMessageByte(hWrite, (LTBOOL) (m_eLastFireType == FT_ALT_FIRE));
    // Through int, because a float converted to uint8 wraps on x86 and saturates on arm64
    g_pLTClient->WriteToMessageByte(hWrite, (uint8)(int)(fPerturb * 255.0f));
    g_pLTClient->WriteToMessageFloat(hWrite, m_fMovementPerturb);
    g_pLTClient->WriteToMessageByte(hWrite, m_nDieHard0c);
    g_pLTClient->EndMessage2(hWrite, MESSAGE_NAGGLEFAST);

	m_nDieHard0c = 0;
	m_fMovementPerturb = 0.0f;
}

// DIEHARD: no mod models, laser beam or new clip count, and the Die Hard select animation is reset with the others
void CWeaponModel::ResetWeaponData()
{
	m_hBreachSocket		= INVALID_MODEL_SOCKET;
	m_hLaserSocket		= INVALID_MODEL_SOCKET;
	m_hSilencerSocket	= INVALID_MODEL_SOCKET;
	m_hScopeSocket		= INVALID_MODEL_SOCKET;

    m_bHaveSilencer     = LTFALSE;
    m_bHaveLaser        = LTFALSE;
    m_bHaveScope        = LTFALSE;

	m_fBobHeight		= 0.0f;
	m_fBobWidth			= 0.0f;
	m_fFlashStartTime	= 0.0f;

	m_vFlashPos.Init();
	m_vFlashOffset.Init();

	m_nAmmoInClip			= 0;
    m_bFire                 = LTFALSE;
	m_eState				= W_IDLE;
	m_eLastWeaponState		= W_IDLE;
	m_eLastFireType			= FT_NORMAL_FIRE;
    m_bCanSetLastFire       = LTTRUE;

	m_nSelectAni			= INVALID_ANI;
	m_nDeselectAni			= INVALID_ANI;
	m_nReloadAni			= INVALID_ANI;

	m_nAltSelectAni			= INVALID_ANI;
	m_nAltDeselectAni		= INVALID_ANI;
	m_nAltDeselect2Ani		= INVALID_ANI;
	m_nAltReloadAni			= INVALID_ANI;

	m_nDieHardSelectAni		= INVALID_ANI;

    int i;
    for (i=0; i < 3; i++)
	{
		m_nFireAnis[i] = INVALID_ANI;
	}

	for (i=0; i < 3; i++)
	{
		m_nIdleAnis[i] = INVALID_ANI;
	}

	for (i=0; i < 3; i++)
	{
		m_nAltFireAnis[i] = INVALID_ANI;
	}

	for (i=0; i < 3; i++)
	{
		m_nAltIdleAnis[i] = INVALID_ANI;
	}

	m_vPath.Init();
	m_vFirePos.Init();
	m_vEndPos.Init();

	m_wIgnoreFX				= 0;
	m_nRequestedWeaponId	= WMGR_INVALID_ID;
    m_bWeaponDeselected     = LTFALSE;

	m_nAmmoInClip		= 0;

    m_bHaveSilencer     = LTFALSE;
    m_bHaveLaser        = LTFALSE;
    m_bHaveScope        = LTFALSE;

    m_bUsingAltFireAnis         = LTFALSE;
    m_bDieHard1a00				= LTFALSE;
}

// DIEHARD: no ammo override, and adds "Dry_Fire" and "1hSelect"
void CWeaponModel::InitAnimations()
{
	if (!m_hObject) return;

    m_nSelectAni    = g_pLTClient->GetAnimIndex(m_hObject, "Select");
    m_nDeselectAni  = g_pLTClient->GetAnimIndex(m_hObject, "Deselect");
    m_nReloadAni    = g_pLTClient->GetAnimIndex(m_hObject, "Reload");
    m_nDryFireAni   = g_pLTClient->GetAnimIndex(m_hObject, "Dry_Fire");

    m_nAltSelectAni     = g_pLTClient->GetAnimIndex(m_hObject, "AltSelect");
    m_nAltDeselectAni   = g_pLTClient->GetAnimIndex(m_hObject, "AltDeselect");
    m_nAltDeselect2Ani  = g_pLTClient->GetAnimIndex(m_hObject, "AltDeselect2");
    m_nAltReloadAni     = g_pLTClient->GetAnimIndex(m_hObject, "AltReload");

    m_nDieHardSelectAni = g_pLTClient->GetAnimIndex(m_hObject, "1hSelect");

	char buf[30];

    int i;
    for (i=0; i < 3; i++)
	{
		sprintf(buf, "Idle_%d", i);
        m_nIdleAnis[i] = g_pLTClient->GetAnimIndex(m_hObject, buf);
    }


	for (i=0; i < 3; i++)
	{
		if (i > 0)
		{
			sprintf(buf, "Fire%d", i);
		}
		else
		{
			sprintf(buf, "Fire");
		}

        m_nFireAnis[i] = g_pLTClient->GetAnimIndex(m_hObject, buf);
	}

	for (i=0; i < 3; i++)
	{
		sprintf(buf, "AltIdle_%d", i);
        m_nAltIdleAnis[i] = g_pLTClient->GetAnimIndex(m_hObject, buf);
	}

	for (i=0; i < 3; i++)
	{
		if (i > 0)
		{
			sprintf(buf, "AltFire%d", i);
		}
		else
		{
			sprintf(buf, "AltFire");
		}

        m_nAltFireAnis[i] = g_pLTClient->GetAnimIndex(m_hObject, buf);
	}
}

// DIEHARD: no holster weapon or clip count
void CWeaponModel::Reset()
{
	if (!m_hObject) return;

	RemoveModel();

	m_nRequestedWeaponId	= WMGR_INVALID_ID;
    m_bFire                 = LTFALSE;
    m_bWeaponDeselected     = LTFALSE;

    m_bUsingAltFireAnis         = LTFALSE;
    m_bDieHard1a00				= LTFALSE;

	m_nWeaponId				= WMGR_INVALID_ID;

	m_PVFXMgr.Term();
}

// DIEHARD: no mods, and the flash is hidden, not removed
void CWeaponModel::RemoveModel()
{
	if (!m_hObject) return;

    g_pLTClient->DeleteObject(m_hObject);
    m_hObject   = LTNULL;

	m_MuzzleFlash.Hide();
}

// DIEHARD: weapon 0's range and infinite ammo follow the fire type, recoil only moves the flash, and there are no mods or perturb update.
// The bullet pieces, the swing sound and the wind up hold, which pauses the main tracker while fire is held, are new.
WeaponState CWeaponModel::UpdateWeaponModel(LTRotation rCamRot, LTVector vCamPos,
                                            LTBOOL bFire, FireType eFireType)
{
	if (!m_hObject) return W_IDLE;

	// Store current camera pos/rot...

	m_rCamRot = rCamRot;
	m_vCamPos = vCamPos;

	LTFLOAT fTime = g_pLTClient->GetTime();

	if (m_bDisabled)
	{
		return W_IDLE;
	}

	int eOldLastFireType = m_eLastFireType;

	if (bFire && m_bCanSetLastFire)
	{
		m_eLastFireType	= eFireType;
	}

	if (m_bDieHard1a00 && !bFire && m_eLastFireType == FT_ALT_FIRE &&
		m_nWeaponId == 3 && !m_nDieHard1a54)
	{
		int n = DH_SHELL()->m_n33d80;
		if (n != 1 && n != 2 && n != 4)
		{
			DH_SHELL()->ToggleZoom();
		}
	}

	if (!m_bDieHard1a00 && bFire)
	{
		m_MuzzleFlash.DieHard_NewRoll();
	}

	if (m_nWeaponId == 0)
	{
		if (m_eLastFireType == FT_ALT_FIRE)
		{
			m_pWeapon->nRange = 50;
			m_pWeapon->bInfiniteAmmo = LTTRUE;
		}
		else
		{
			m_pWeapon->nRange = 3000;
			m_pWeapon->bInfiniteAmmo = LTFALSE;
		}
	}

	if (m_nWeaponId == 0 && m_nDieHard10)
	{
		m_nDieHard10 = 1;
	}

	// See if we just started/stopped firing...

	if (!m_bDieHard1a00 && bFire)
	{
		HandleFireKeyDown();

		m_fFireKeyDownTime = g_pLTClient->GetTime();

		if (m_nWeaponId == 6)
		{
			m_nDieHard0c = 1;
		}
		else
		{
			m_nDieHard0c = 0;
		}
	}
	else if (m_bDieHard1a00 && !bFire)
	{
		DieHard_StopWeapon9Sound();
	}
	else if (m_bDieHard1a00 && bFire)
	{
		m_fMovementPerturb = fTime - m_fFireKeyDownTime;
	}

	LTBOOL bFireKeyDown = bFire;
	m_eLastWeaponState = m_eState;


	if (m_bDieHard1a00 && bFire && eOldLastFireType == FT_NORMAL_FIRE &&
		m_nWeaponId == 3 && DH_SHELL()->m_n324)
	{
		bFire = LTFALSE;
	}

	m_bDieHard1a00 = bFireKeyDown;

	// Selecting Alt-fire does not fire the weapon if we are using
	// alt fire animations...

	if (m_bUsingAltFireAnis && m_eLastFireType == FT_ALT_FIRE)
	{
        bFire = LTFALSE;
	}

	if (m_nWeaponId == 6 && DH_PLAYERSTATS()->GetClipCount(6) < 1)
	{
		bFire = LTFALSE;
	}

	// Update the state of the model...

	WeaponState eState = UpdateModelState(bFire);


	// Compute offset for WeaponModel and move the model to the
	// correct position (this is all now camera-relative)

    LTVector vOffset         = GetWeaponOffset();
    LTVector vMuzzleOffset   = GetMuzzleOffset();
    LTVector vRecoil         = m_pWeapon->vRecoil;

    LTVector vNewPos(0, 0, 0);
    LTRotation rNewRot;
	rNewRot.Init();
    g_pLTClient->SetObjectRotation(m_hObject, &rNewRot);

    LTVector vU, vR, vF;
    g_pLTClient->GetRotationVectors(&rNewRot, &vU, &vR, &vF);

    LTVector vCamU, vCamR, vCamF;
    g_pLTClient->GetRotationVectors(&m_rCamRot, &vCamU, &vCamR, &vCamF);

    vNewPos += vR * (vOffset.x + m_fBobWidth);
    vNewPos += vU * (vOffset.y + m_fBobHeight);
    vNewPos += vF * vOffset.z;

	LTVector vTemp(0, 0, 0);
	m_vFlashOffset.Init();

	m_vFlashOffset.x = (vOffset.x + vMuzzleOffset.x + m_fBobWidth);
	m_vFlashOffset.y = (vOffset.y + vMuzzleOffset.y + m_fBobHeight);
	m_vFlashOffset.z = (vOffset.z + vMuzzleOffset.z);

	vTemp = vCamR  * m_vFlashOffset.x;
	vTemp += vCamU * m_vFlashOffset.y;
	vTemp += vCamF * m_vFlashOffset.z;

	DieHard_UpdateBulletPieces();

	if (FiredWeapon(eState))
	{
        LTFLOAT xRand = GetRandom(-vRecoil.x, vRecoil.x);
        LTFLOAT yRand = GetRandom(-vRecoil.y, vRecoil.y);
        LTFLOAT zRand = GetRandom(-vRecoil.z, vRecoil.z);

		m_vFlashOffset.x += yRand;
		m_vFlashOffset.y += xRand;
		m_vFlashOffset.z += zRand;

		vTemp = vCamR  * m_vFlashOffset.x;
		vTemp += vCamU * m_vFlashOffset.y;
		vTemp += vCamF * m_vFlashOffset.z;

        g_pLTClient->SetObjectPos(m_hObject, &vNewPos, LTTRUE);

		if (!m_bHaveSilencer && !DieHard_IsFreeWeapon())
		{
			m_fFlashStartTime = g_pLTClient->GetTime();
		}

		// Send message to server telling player to fire...

		SendFireMsg();
	}
	else
	{
        g_pLTClient->SetObjectPos(m_hObject, &vNewPos, LTTRUE);
	}


	m_vFlashPos = m_vCamPos + vTemp;


	// Update the muzzle flash...

	if (!m_bHaveSilencer && g_bDieHardWeaponFX)
	{
		UpdateFlash(eState);
	}

	// Update any player-view fx...

	if (g_bDieHardWeaponFX)
	{
		m_PVFXMgr.Update();
	}

	if (m_bDieHard1a78)
	{
		DieHard_PlaySwingSound();
	}

	if (m_bDieHard1a7c)
	{
		ILTModel* pModelLT = g_pLTClient->GetModelLT();

		LTAnimTracker* pTracker;
		pModelLT->GetMainTracker(m_hObject, pTracker);

		if (bFire == LTTRUE)
		{
			pModelLT->SetPlaying(pTracker, LTFALSE);
		}
		else
		{
			pModelLT->SetPlaying(pTracker, LTTRUE);
			m_bDieHard1a7c = LTFALSE;
		}
	}

	return eState;
}

// Die Hard's Init answers TRUE and does nothing else
LTBOOL CWeaponModel::Init()
{
	return LTTRUE;
}
