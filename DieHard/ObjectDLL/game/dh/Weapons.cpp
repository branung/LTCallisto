// Die Hard's copy of NOLF's Weapons.cpp, with changes marked DIEHARD:. The class is Weapons_dh.h's.

// ----------------------------------------------------------------------- //
//
// MODULE  : Weapons.cpp
//
// PURPOSE : Weapons container object - Implementation
//
// CREATED : 9/25/97
//
// (c) 1997-2001 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

// Die Hard's headers only. The names NOLF's dropped headers gave are declared below.
#include "dhweapon.h"	// DIEHARD: Die Hard's GameBase, CWeapon, CWeapons, CProjectile
#include "iltserver.h"
#include "HHWeaponModel.h"

const LTVector g_kvPlayerScubaCameraOffset(0.0, 30.0, 0.0);

// NOLF's ObjectMsgs.h and MsgIDs.h values
#define MID_AMMOBOX					1004
#define	MID_ADDWEAPON				1005
#define MID_PICKEDUP				1006
#define MID_PLAYER_INFOCHANGE		103
#define IC_WEAPON_PICKUP_ID			5
#define IC_WEAPON_OBTAIN_ID			17

LTBOOL IsPlayer(HOBJECT hObject);

// DIEHARD: Die Hard's CPlayerObj, as much of it as this unit uses: the client handle and the weapon change.
// The weapon change takes two arguments where NOLF's ChangeWeapon takes three.
#include "character_dh.h"
#include "playerobj_dh.h"
typedef CPlayerObj DHPlayerObj;

// DIEHARD: the statics below hold the last weapon pickup that did not change the weapon
void SetObjectFlagsChecked(HOBJECT hObj, uint32 dwFlags);

static LPBASECLASS s_pLastPickupObject;
static HOBJECT s_hLastPickupSender;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::CWeapons()
//
//	PURPOSE:	Initialization
//
// ----------------------------------------------------------------------- //

CWeapons::CWeapons()
{
    m_pWeapons   = LTNULL;
    m_pAmmo      = LTNULL;
	m_nCurWeapon = -1;
    m_hCharacter     = LTNULL;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::~CWeapons()
//
//	PURPOSE:	Destructor - deallocate weapons
//
// ----------------------------------------------------------------------- //

CWeapons::~CWeapons()
{
	DeleteWeapons();

	if (m_pAmmo)
	{
		debug_deletea(m_pAmmo);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::DeleteWeapons()
//
//	PURPOSE:	DIEHARD: out of line, over m_nNumWeapons
//
// ----------------------------------------------------------------------- //

void CWeapons::DeleteWeapons()
{
	if (m_pWeapons)
	{
		for (int i=0; i < m_nNumWeapons; i++)
		{
			if (m_pWeapons[i])
			{
				delete m_pWeapons[i];
			}
		}

		debug_deletea(m_pWeapons);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::Init()
//
//	PURPOSE:	Initialize weapons
//
// ----------------------------------------------------------------------- //

LTBOOL CWeapons::Init(HOBJECT hCharacter, HOBJECT hWeaponModel)
{
	m_hCharacter = hCharacter;
	m_hWeaponModel = hWeaponModel;

	DeleteWeapons();

	int nNumWeapons = g_pWeaponMgr->GetNumWeapons();
	m_nNumWeapons = nNumWeapons;
	if (nNumWeapons > 0)
	{
		m_pWeapons = debug_newa(CWeapon*, nNumWeapons);
		if (m_pWeapons)
		{
			memset(m_pWeapons, 0, sizeof(CWeapon*) * nNumWeapons);
		}
		else
		{
            return LTFALSE;
		}
	}

	int nNumAmmoTypes = g_pWeaponMgr->GetNumAmmoTypes();
	if (nNumAmmoTypes > 0)
	{
		m_pAmmo = debug_newa(int, nNumAmmoTypes);
		if (m_pAmmo)
		{
			memset(m_pAmmo, 0, sizeof(int) * nNumAmmoTypes);
		}
		else
		{
            return LTFALSE;
		}
	}

	CreateAllWeapons();

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::CreateWeapon()
//
//	PURPOSE:	Create the specified weapon
//
// ----------------------------------------------------------------------- //

void CWeapons::CreateWeapon(uint8 nWeaponId, uint8 nAmmoId)
{
	if (!IsValidIndex(nWeaponId) || !m_pWeapons || m_pWeapons[nWeaponId]) return;

	if (nAmmoId == AMMO_DEFAULT_ID)
	{
		WEAPON* pWeaponData = g_pWeaponMgr->GetWeapon(nWeaponId);
		if (!pWeaponData) return;

		nAmmoId = pWeaponData->nDefaultAmmoType;
	}

	// DIEHARD: operator new, not NOLF's CBankedList
	CWeapon* pWeapon = new CWeapon;
	if (pWeapon)
	{
		pWeapon->Init(this, m_hCharacter, nWeaponId, nAmmoId);
		m_pWeapons[nWeaponId] = pWeapon;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::CreateAllWeapons()
//
//	PURPOSE:	Set up the weapon arsenal
//
// ----------------------------------------------------------------------- //

void CWeapons::CreateAllWeapons()
{
	// Make sure we don't already have this arsenal...

	if (!m_pWeapons || m_pWeapons[0]) return;

	int nNumWeapons = g_pWeaponMgr->GetNumWeapons();

	for (int i=0; i <= nNumWeapons; i++)
	{
		CreateWeapon(i);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::ObjectMessageFn
//
//	PURPOSE:	Handle object-to-object messages
//
// ----------------------------------------------------------------------- //

uint32 CWeapons::ObjectMessageFn(LPBASECLASS pObject, HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	switch(messageID)
	{
		case MID_ADDWEAPON:
		{
			if (!AddWeapon(pObject, hSender, hRead)) return 0;
		}
		break;

		// DIEHARD: ammo boxes are not handled
		case MID_AMMOBOX:
		{
			if (!AddAmmoBox(pObject, hSender, hRead)) return 0;
		}
		break;

		default : break;
	}

	return 0;
}

// DIEHARD: the player's weapon change under NOLF's name, for AddWeapon and ObtainWeapon
#define ChangeWeapon(nCommandId, bAuto) DH_SendWeaponMsg(nCommandId, bAuto)

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::AddWeapon
//
//	PURPOSE:	Add a new weapon
//
//	DIEHARD: NOLF's two AddWeapon in one. Weapons 7-13, and the lower ones the character
//	does not have yet, are obtained, and any other pickup is only remembered. The sender is
//	told -1, the player's client gets the pickup, and the player changes to a weapon it did
//	not already hold.
//
// ----------------------------------------------------------------------- //

LTBOOL CWeapons::AddWeapon(LPBASECLASS pObject, HOBJECT hSender, HMESSAGEREAD hRead)
{
	LTBOOL	bHaveIt			= LTTRUE;
    uint8   nWeaponId		= g_pLTServer->ReadFromMessageByte(hRead);
    uint8   nAmmoId			= g_pLTServer->ReadFromMessageByte(hRead);
    int     nAmmo			= (int) g_pLTServer->ReadFromMessageFloat(hRead);
	int		nWeapon			= nWeaponId;

	if (!g_pWeaponMgr->IsValidWeapon(nWeaponId)) return LTTRUE;

	LTBOOL bNew;
	LTBOOL bPickedUp;

	if (m_pWeapons && m_pWeapons[nWeaponId] && m_pWeapons[nWeaponId]->Have())
	{
		bNew = LTFALSE;
		bPickedUp = nAmmo ? nAmmo : LTTRUE;
	}
	else if ((nWeaponId >= 7 && nWeaponId <= 13) || (nWeaponId <= 7 && !m_pWeapons[nWeaponId]->Have()))
	{
		bNew = LTTRUE;
		bPickedUp = LTTRUE;
		bHaveIt = LTFALSE;
		ObtainWeapon(nWeaponId, nAmmoId, nAmmo, LTFALSE);
	}
	else
	{
		s_pLastPickupObject = pObject;
		s_hLastPickupSender = hSender;
		bNew = bPickedUp = LTTRUE;
	}

	if (!bPickedUp) return LTTRUE;

	HMESSAGEWRITE hMessage = g_pLTServer->StartMessageToObject(pObject, hSender, MID_PICKEDUP);
	g_pLTServer->WriteToMessageFloat(hMessage, -1.0f);
	g_pLTServer->EndMessage(hMessage);

	DHPlayerObj* pPlayer = (DHPlayerObj*)g_pLTServer->HandleToObject(m_hCharacter);
	if (!pPlayer) return LTFALSE;

	HCLIENT hClient = pPlayer->GetClient();
	if (hClient)
	{
		hMessage = g_pLTServer->StartMessage(hClient, MID_PLAYER_INFOCHANGE);
		g_pLTServer->WriteToMessageByte(hMessage, IC_WEAPON_PICKUP_ID);
		g_pLTServer->WriteToMessageByte(hMessage, nWeaponId);
		g_pLTServer->WriteToMessageByte(hMessage, nAmmoId);
		g_pLTServer->WriteToMessageDWord(hMessage, nAmmo);
		g_pLTServer->WriteToMessageByte(hMessage, bNew);
		g_pLTServer->EndMessage(hMessage);
	}

	int nCurCommand = g_pWeaponMgr->GetCommandId(m_nCurWeapon);
	int nNewCommand = g_pWeaponMgr->GetCommandId(nWeapon);

	int nCur = m_nCurWeapon;
	if (nCur == 9 || nCur == 8 || nCur < 0)
	{
		pPlayer->ChangeWeapon(nNewCommand, LTTRUE);
	}
	else if (((nCurCommand < nNewCommand && nWeaponId != 7) ||
		nCur == 11 || nCur == 12 || nCur == 13 || nCur == 6) && !bHaveIt)
	{
		pPlayer->ChangeWeapon(nNewCommand, LTTRUE);
	}

	return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::AddAmmo
//
//	PURPOSE:	DIEHARD: answers the amount, or 1 for none, and adds nothing
//
// ----------------------------------------------------------------------- //

int CWeapons::AddAmmo(int nAmmoId, int nAmount)
{
	return nAmount ? nAmount : 1;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::SetAmmo
//
//	PURPOSE:	Set the ammount of ammo for a specific ammo type
//
// ----------------------------------------------------------------------- //

LTBOOL CWeapons::SetAmmo(int nAmmoId, int nAmount)
{
	AMMO* pAmmo = g_pWeaponMgr->GetAmmo(nAmmoId);
    if (!pAmmo) return LTFALSE;

	int nMaxAmmo = pAmmo->GetMaxAmount(m_hCharacter);

	// Set to max if less than 0...

	if (nAmount < 0)
	{
		nAmount = nMaxAmmo;
	}

	m_pAmmo[nAmmoId] = nAmount;

	if (m_pAmmo[nAmmoId] > nMaxAmmo)
	{
		m_pAmmo[nAmmoId] = nMaxAmmo;
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::ObtainWeapon()
//
//	PURPOSE:	Mark a specific weapon as aquired
//
// ----------------------------------------------------------------------- //

void CWeapons::ObtainWeapon(uint8 nWeaponId, int nAmmoId,
                            int nDefaultAmmo, LTBOOL bNotifyClient)
{
	if (!m_pWeapons || !IsValidIndex(nWeaponId)) return;


	// If necessary set the ammo type based on the weapon's default
	// ammo...

	if (nAmmoId == AMMO_DEFAULT_ID)
	{
		WEAPON* pWeaponData = g_pWeaponMgr->GetWeapon(nWeaponId);
		if (!pWeaponData) return;

		nAmmoId = pWeaponData->nDefaultAmmoType;
	}


	// Make sure we actually have the thing...

	if (!m_pWeapons[nWeaponId]) return;


	// Give us the weapon!

	m_pWeapons[nWeaponId]->Aquire();


	// DIEHARD: the default ammo is always added

	SetAmmo(nAmmoId, nDefaultAmmo + GetAmmoCount(nAmmoId));

	WEAPON* pWeaponData = g_pWeaponMgr->GetWeapon(nWeaponId);
	if (!pWeaponData) return;

	for (int m = 0; m < pWeaponData->nNumModTypes; m++)
	{
		CModData mod;
		mod.m_nID = pWeaponData->aModTypes[m];

		MOD* pModData = g_pWeaponMgr->GetMod(mod.m_nID);
		if (pModData)
		{
			if (pModData->bIntegrated)
			{
				m_pWeapons[nWeaponId]->AddMod(&mod);
			}
		}
	}



	// Notify the client if this is a player's weapon, and the flag
	// is set...

	if (bNotifyClient)
	{
		// DIEHARD: no IsPlayer test

		DHPlayerObj* pPlayer = (DHPlayerObj*)g_pLTServer->HandleToObject(m_hCharacter);
		if (!pPlayer) return;

		HCLIENT hClient = pPlayer->GetClient();
		if (hClient)
		{
			HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(hClient, MID_PLAYER_INFOCHANGE);
			g_pLTServer->WriteToMessageByte(hMessage, IC_WEAPON_OBTAIN_ID);
			g_pLTServer->WriteToMessageByte(hMessage, nWeaponId);
			g_pLTServer->WriteToMessageByte(hMessage, nAmmoId);
			g_pLTServer->WriteToMessageDWord(hMessage, nDefaultAmmo);
			g_pLTServer->EndMessage(hMessage);
		}

		// If there isn't currently a weapon selected, or we're
		// on our melee weapon, Select the new weapon..

		if (m_nCurWeapon < 0)
		{
			pPlayer->ChangeWeapon(g_pWeaponMgr->GetCommandId(nWeaponId), LTFALSE);
		}
	}
}
#undef ChangeWeapon


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::ChangeWeapon()
//
//	PURPOSE:	Change to a new weapon
//
// @parm the weapon to go to
// @rdef was the switch allowed?
//
// ----------------------------------------------------------------------- //

LTBOOL CWeapons::ChangeWeapon(uint8 nNewWeapon)
{
	// DIEHARD: a player keeps NOLF's checks. Another character changes to anything, and WMGR_INVALID_ID hides its weapon.

	if (IsPlayer(m_hCharacter))
	{
		if (nNewWeapon == m_nCurWeapon) return LTTRUE;

		if (!m_pWeapons) return LTFALSE;
		if (!IsValidWeapon(nNewWeapon)) return LTFALSE;
	}
	else if (nNewWeapon == WMGR_INVALID_ID)
	{
		DeselectCurWeapon();

		uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hWeaponModel);
		g_pLTServer->SetObjectFlags(m_hWeaponModel, dwFlags & ~FLAG_VISIBLE);
		return LTTRUE;
	}

	// Set this as our current weapon...

	m_nCurWeapon = nNewWeapon;

	// Change our weapon model to the newly selected weapon

	if (!IsPlayer(m_hCharacter) && g_pLTServer->HandleToObject(m_hCharacter))
	{
		WEAPON* pWeaponData = g_pWeaponMgr->GetWeapon(m_nCurWeapon);
		if (!pWeaponData) return LTFALSE;
		if (!pWeaponData->szHHModel[0]) return LTFALSE;

		g_pLTServer->SetModelFilenames(m_hWeaponModel, pWeaponData->szHHModel, pWeaponData->szHHSkin);
		SetObjectFlagsChecked(m_hWeaponModel, g_pLTServer->GetObjectFlags(m_hWeaponModel) | FLAG_VISIBLE);

		// Associated our hand held weapon with our weapon...

		if (m_hWeaponModel)
		{
			CHHWeaponModel* pModel = (CHHWeaponModel*)g_pLTServer->HandleToObject(m_hWeaponModel);
			if (pModel)
			{
				CWeapon* pWeapon = m_pWeapons[m_nCurWeapon];
				pModel->SetParent(pWeapon);
				pWeapon->SetModelObject(m_hWeaponModel);
				pWeapon->InitAnimations();
				pWeapon->CacheFiles();
			}
		}
	}

	// Select the weapon...

	m_pWeapons[m_nCurWeapon]->Select();

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::DeselectCurWeapon()
//
//	PURPOSE:	Deselect the current weapon
//
// ----------------------------------------------------------------------- //

void CWeapons::DeselectCurWeapon()
{
	if (IsValidWeapon(m_nCurWeapon))
	{
		m_pWeapons[m_nCurWeapon]->Deselect();
	}

	m_nCurWeapon = -1;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::GetAmmoCount()
//
//	PURPOSE:	Get the amount of ammo for a specific ammo type
//
// ----------------------------------------------------------------------- //

int CWeapons::GetAmmoCount(int nAmmoId)
{
	if (!IsValidAmmoId(nAmmoId)) return 0;

	return m_pAmmo[nAmmoId];
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CWeapons::Reset()
//
//	PURPOSE:	Reset all the weapons (i.e., we don't have any of them)
//
// ----------------------------------------------------------------------- //

void CWeapons::Reset()
{
	int nNumWeapons = g_pWeaponMgr->GetNumWeapons();

    int i;
    for (i=0; i < nNumWeapons; i++)
	{
		if (m_pWeapons && m_pWeapons[i])
		{
			m_pWeapons[i]->Drop();
		}
	}

	int nNumAmmoTypes = g_pWeaponMgr->GetNumAmmoTypes();

	for (i=0; i < nNumAmmoTypes; i++)
	{
		if (m_pAmmo)
		{
			m_pAmmo[i] = 0;
		}
	}
}
