// Die Hard's copy of NOLF's HHWeaponModel.cpp, with Die Hard's edits marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : CHHWeaponModel.cpp
//
// PURPOSE : CHHWeaponModel implementation
//
// CREATED : 10/31/97
//
// (c) 1997-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhweapon.h"	// DIEHARD: Die Hard's GameBase.h and weapon layouts ahead of NOLF's
#include "stdafx.h"
#include "HHWeaponModel.h"
#include "iltserver.h"
#include "ServerUtilities.h"
// What NOLF's stdafx.h declares on Windows, because on Linux "stdafx.h" is MFCStub's
#include "ServerSoundMgr.h"
#include "Weapon.h"
#include "SoundMgr.h"
#include <stdio.h>

extern char g_tokenSpace[];
extern char *g_pTokens[];
extern char *g_pCommandPos;

#define HHW_SOUND_KEY_RADIUS	1000.0f

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CHHWeaponModel::CHHWeaponModel()
//
//	PURPOSE:	Initialize object
//
// ----------------------------------------------------------------------- //

// DIEHARD: inline, and ahead of the class macros, which expand it into the class's default constructor
inline CHHWeaponModel::CHHWeaponModel() : GameBase(OT_MODEL)
{
    m_pParent           = LTNULL;
    m_hParentObject     = LTNULL;
}

BEGIN_CLASS(CHHWeaponModel)
END_CLASS_DEFAULT_FLAGS(CHHWeaponModel, GameBase, NULL, NULL, CF_HIDDEN)	// DIEHARD: GameBase

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CHHWeaponModel::~CHHWeaponModel()
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CHHWeaponModel::~CHHWeaponModel()
{
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CHHWeaponModel::EngineMessageFn
//
//	PURPOSE:	Handle engine messages
//
// ----------------------------------------------------------------------- //

uint32 CHHWeaponModel::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_PRECREATE:
		{
			ObjectCreateStruct* pStruct = (ObjectCreateStruct*)pData;
			if (pStruct)
			{
				pStruct->m_Flags = FLAG_FORCEOPTIMIZEOBJECT | FLAG_SHADOW | FLAG_MODELKEYS;
			}
			break;
		}

		case MID_MODELSTRINGKEY:
		{
			StringKey((ArgList*)pData);
			break;
		}

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				InitialUpdate();
			}
			break;
		}

		case MID_LINKBROKEN :
		{
			HOBJECT hLink = (HOBJECT)pData;
			if (hLink)
			{
				if (hLink == m_hParentObject)
				{
                    m_hParentObject = LTNULL;
				}
			}
		}
		break;

		default : break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);	// DIEHARD
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CHHWeaponModel::InitialUpdate()
//
//	PURPOSE:	First update
//
// ----------------------------------------------------------------------- //

void CHHWeaponModel::InitialUpdate()
{
	// DIEHARD: sizes the model to its "Fire" animation's user dims and stops it looping
    g_pLTServer->SetNextUpdate(m_hObject, 0.0f);

	LTVector vDims;
	g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, g_pLTServer->GetAnimIndex(m_hObject, "Fire"));
	g_pLTServer->SetObjectDims(m_hObject, &vDims);
	g_pLTServer->SetModelLooping(m_hObject, LTFALSE);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CHHWeaponModel::SetParent()
//
//	PURPOSE:	Set our parent data member
//
// ----------------------------------------------------------------------- //

void CHHWeaponModel::SetParent(CWeapon* pParent)
{
	// DIEHARD: reads the model's command string first and makes only the link.
	// No dims, animation or looping here.
	m_pParent = pParent;

	ReadModelCommand();

	if (m_pParent)
	{
		m_hParentObject = m_pParent->GetObject();
		if (m_hParentObject)
		{
            g_pLTServer->CreateInterObjectLink(m_hObject, m_hParentObject);
		}
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CHHWeaponModel::SetParent()
//
//	PURPOSE:	Set our parent data member
//
// ----------------------------------------------------------------------- //

void CHHWeaponModel::Setup(CWeapon* pParent, WEAPON* pWeaponData)
{
    uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
	if (pWeaponData->szHHModel[0])
	{
		g_pLTServer->SetModelFilenames(m_hObject, pWeaponData->szHHModel, pWeaponData->szHHSkin);
		dwFlags |= FLAG_VISIBLE;
	}
	else
	{
		dwFlags &= ~FLAG_VISIBLE;
	}
	
	g_pLTServer->SetObjectFlags(m_hObject, dwFlags);

	SetParent(pParent);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CHHWeaponModel::StringKey()
//
//	PURPOSE:	Handle animation command
//
// ----------------------------------------------------------------------- //

void CHHWeaponModel::StringKey(ArgList* pArgList)
{
	if (!m_pParent || !pArgList || !pArgList->argv || pArgList->argc == 0) return;

	char* pKey = (char*)pArgList->argv[0];
	if (!pKey) return;

	if (stricmp(pKey, WEAPON_KEY_FIRE) == 0)
	{
		// DIEHARD: the fire key queues a shot
		if (m_pParent) m_pParent->QueueFire();
	}
	else if (stricmp(pKey, WEAPON_KEY_SOUND) == 0)
	{
		if (pArgList->argc > 1 && pArgList->argv[1])
		{
            uint8 nWeaponId = m_pParent->GetId();
			WEAPON* pWeapon = g_pWeaponMgr->GetWeapon(nWeaponId);
			if (!pWeapon) return;

            char* pFilename = LTNULL;

			PlayerSoundId nId = (PlayerSoundId)atoi(pArgList->argv[1]);
			switch (nId)
			{
				case PSI_RELOAD:
				case PSI_RELOAD2:
				case PSI_RELOAD3:
					pFilename = pWeapon->szReloadSounds[nId - PSI_RELOAD];
				break;
				case PSI_SELECT:
					pFilename = pWeapon->szSelectSound;
				break;
				case PSI_DESELECT:
					pFilename = pWeapon->szDeselectSound;
				break;

				case PSI_INVALID:
				default : break;
			}

			if (pFilename && pFilename[0])
			{
                LTVector vPos;
                g_pLTServer->GetObjectPos(m_hObject, &vPos);
                g_pServerSoundMgr->PlaySoundFromPos(vPos, pFilename, HHW_SOUND_KEY_RADIUS, SOUNDPRIORITY_AI_HIGH);
            }
		}
	}
}

// ----------------------------------------------------------------------- //
//
//	DIEHARD: called by SetParent. The model's command string, if it parses to four or more tokens,
//	gives four floats that are stored in the parent weapon. Not NOLF's, and the name is a guess.
//
// ----------------------------------------------------------------------- //

void CHHWeaponModel::ReadModelCommand()
{
	if (!m_pParent || !m_hObject) return;

	char szCommand[100];
	if (g_pLTServer->GetModelCommandString(m_hObject, szCommand, sizeof(szCommand)) != LT_OK) return;

	int nArgs;
	g_pLTServer->Parse(szCommand, &g_pCommandPos, g_tokenSpace, g_pTokens, &nArgs);
	if (nArgs < 4) return;

	LTFLOAT f0 = (LTFLOAT)atof(g_pTokens[0]);
	LTFLOAT f1 = (LTFLOAT)atof(g_pTokens[1]);
	LTFLOAT f2 = (LTFLOAT)atof(g_pTokens[2]);
	LTFLOAT f3 = (LTFLOAT)atof(g_pTokens[3]);

	// CWeapon's m_fDH40 to m_fDH4c (Weapon_dh.h)
	m_pParent->DHPort_SetModelTimings(f0, f1, f2, f3);
}
