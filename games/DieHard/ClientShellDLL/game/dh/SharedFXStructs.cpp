// Die Hard's copy of NOLF's SharedFXStructs.cpp, with its changes marked DIEHARD
// ----------------------------------------------------------------------- //
//
// MODULE  : SharedFXStructs.cpp
//
// PURPOSE : Shared Special FX structs - Implementation
//
// CREATED : 10/21/99
//
// (c) 1999 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhfx.h"	// DIEHARD: this directory's effect headers and Die Hard's USRFLG_VISIBLE
#include "stdafx.h"
#include "SharedFXStructs.h"
// DIEHARD: LT2 had the message calls on ILTCSBase, and LT2Compat's CLTCSBase has them, with no data added
#define DH_CSB(p) ((CLTCSBase *)(ILTCSBase *)(p))

/////////////////////////////////////////////////////////////////////////////
//
// CHARCREATESTRUCT class Implementation
//
// (used by client-side CBodyFX and server-side Character classes)
//
/////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CHARCREATESTRUCT::Write()
//
//	PURPOSE:	Write the data to the message
//
// ----------------------------------------------------------------------- //

void CHARCREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(DH_CSB(pInterface), hWrite);

    DH_CSB(pInterface)->WriteToMessageByte(hWrite, bIsPlayer);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, byFXFlags);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, eModelId);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, eModelStyle);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, nTrackers);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, nDimsTracker);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fStealthPercent);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, nClientID);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, eCrosshairCharacterClass);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CHARCREATESTRUCT::Read()
//
//	PURPOSE:	Read the data from the message
//
// ----------------------------------------------------------------------- //

void CHARCREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(DH_CSB(pInterface), hRead);

    bIsPlayer       = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    byFXFlags       = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    eModelId        = (ModelId)     DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    eModelStyle     = (ModelStyle)  DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    nTrackers       = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    nDimsTracker    = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    fStealthPercent = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    nClientID       = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    eCrosshairCharacterClass = (CharacterClass) DH_CSB(pInterface)->ReadFromMessageByte(hRead);

	// Set these based on the model id...

	// DIEHARD: no model bute lookups. A valid model gets skeleton and type 0, as in the server's copy.
	if (eModelIdInvalid != eModelId)
	{
		eModelSkeleton	= (ModelSkeleton)0;
		eModelType		= (ModelType)0;
	}
	else
	{
		eModelSkeleton	= eModelSkeletonInvalid;
		eModelType		= eModelTypeInvalid;
	}
}


/////////////////////////////////////////////////////////////////////////////
//
// BODYCREATESTRUCT class Implementation
//
// (used by client-side CBodyFX and server-side Character classes)
//
/////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	BODYCREATESTRUCT::Write()
//
//	PURPOSE:	Write the data to the message
//
// ----------------------------------------------------------------------- //

void BODYCREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(DH_CSB(pInterface), hWrite);

    DH_CSB(pInterface)->WriteToMessageByte(hWrite, eBodyState);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, nClientId);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	BODYCREATESTRUCT::Read()
//
//	PURPOSE:	Read the data from the message
//
// ----------------------------------------------------------------------- //

void BODYCREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(DH_CSB(pInterface), hRead);

    eBodyState = (BodyState)DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    nClientId = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
}

/////////////////////////////////////////////////////////////////////////////
//
// STEAMCREATESTRUCT class Implementation
//
// (used by client-side CSteamFX and server-side Steam classes)
//
/////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	STEAMCREATESTRUCT::ReadProps()
//
//	PURPOSE:	Read in the properties
//
// ----------------------------------------------------------------------- //

void STEAMCREATESTRUCT::ReadProps(ObjectCreateStruct* pStruct)
{
#ifndef _CLIENTBUILD
	GenericProp genProp;

    if (g_pLTServer->GetPropGeneric("Range", &genProp) == LT_OK)
	{
		fRange = genProp.m_Float;
	}

    if (g_pLTServer->GetPropGeneric("VolumeRadius", &genProp) == LT_OK)
	{
		fVolumeRadius = genProp.m_Float;
	}

    if (g_pLTServer->GetPropGeneric("ParticleVelocity", &genProp) == LT_OK)
	{
		fVel = genProp.m_Float;
	}

    if (g_pLTServer->GetPropGeneric("SoundRadius", &genProp) == LT_OK)
	{
		fSoundRadius = genProp.m_Float;
	}

    if (g_pLTServer->GetPropGeneric("ParticleRadius", &genProp) == LT_OK)
	{
		fParticleRadius = genProp.m_Float;
	}

    if (g_pLTServer->GetPropGeneric("NumParticles", &genProp) == LT_OK)
	{
        nNumParticles = (uint8) genProp.m_Long;
	}

    if (g_pLTServer->GetPropGeneric("CreateDelta", &genProp) == LT_OK)
	{
		fCreateDelta = genProp.m_Float;
	}

    if (g_pLTServer->GetPropGeneric("StartAlpha", &genProp) == LT_OK)
	{
		fStartAlpha = genProp.m_Float;
	}

    if (g_pLTServer->GetPropGeneric("EndAlpha", &genProp) == LT_OK)
	{
		fEndAlpha = genProp.m_Float;
	}

    if (g_pLTServer->GetPropGeneric("StartScale", &genProp) == LT_OK)
	{
		fStartScale= genProp.m_Float;
	}

    if (g_pLTServer->GetPropGeneric("EndScale", &genProp) == LT_OK)
	{
		fEndScale = genProp.m_Float;
	}

    if (g_pLTServer->GetPropGeneric("SoundName", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
            hstrSoundName = g_pLTServer->CreateString(genProp.m_String);
		}
	}

    if (g_pLTServer->GetPropGeneric("Particle", &genProp) == LT_OK)
	{
		if (genProp.m_String[0])
		{
            hstrParticle = g_pLTServer->CreateString(genProp.m_String);
		}
	}

    if (g_pLTServer->GetPropGeneric("MinDriftVel", &genProp) == LT_OK)
	{
		vMinDriftVel = genProp.m_Vec;
	}

    if (g_pLTServer->GetPropGeneric("MaxDriftVel", &genProp) == LT_OK)
	{
		vMaxDriftVel = genProp.m_Vec;
	}

    if (g_pLTServer->GetPropGeneric("Color1", &genProp) == LT_OK)
	{
		vColor1 = genProp.m_Color;
	}

    if (g_pLTServer->GetPropGeneric("Color2", &genProp) == LT_OK)
	{
		vColor2 = genProp.m_Color;
	}
#endif
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	STEAMCREATESTRUCT::~STEAMCREATESTRUCT()
//
//	PURPOSE:	Deallocate the object
//
// ----------------------------------------------------------------------- //

STEAMCREATESTRUCT::~STEAMCREATESTRUCT()
{
// Deallocate the strings on the server (the client must do this manually)
#ifndef _CLIENTBUILD

	if (hstrSoundName)
	{
        g_pLTServer->FreeString(hstrSoundName);
	}

	if (hstrParticle)
	{
        g_pLTServer->FreeString(hstrParticle);
	}

#endif
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	STEAMCREATESTRUCT::Write()
//
//	PURPOSE:	Write the data to the message
//
// ----------------------------------------------------------------------- //

void STEAMCREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(DH_CSB(pInterface), hWrite);

    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fRange);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fVel);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fSoundRadius);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fParticleRadius);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fStartAlpha);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fEndAlpha);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fStartScale);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fEndScale);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fCreateDelta);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fVolumeRadius);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, nNumParticles);
    DH_CSB(pInterface)->WriteToMessageHString(hWrite, hstrSoundName);
    DH_CSB(pInterface)->WriteToMessageHString(hWrite, hstrParticle);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, (uint8)nDieHard6c);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vMinDriftVel);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vMaxDriftVel);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vColor1);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vColor2);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	STEAMCREATESTRUCT::Read()
//
//	PURPOSE:	Read the data from the message
//
// ----------------------------------------------------------------------- //

void STEAMCREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(DH_CSB(pInterface), hRead);

    fRange          = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fVel            = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fSoundRadius    = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fParticleRadius = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fStartAlpha     = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fEndAlpha       = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fStartScale     = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fEndScale       = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fCreateDelta    = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fVolumeRadius   = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    nNumParticles   = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    hstrSoundName   = DH_CSB(pInterface)->ReadFromMessageHString(hRead);
    hstrParticle    = DH_CSB(pInterface)->ReadFromMessageHString(hRead);
    nDieHard6c      = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &vMinDriftVel);
    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &vMaxDriftVel);
    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &vColor1);
    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &vColor2);
}



/////////////////////////////////////////////////////////////////////////////
//
// EXPLOSIONCREATESTRUCT class Implementation
//
// (used by client-side CExplosionFX and server-side Explosion classes)
//
/////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	EXPLOSIONCREATESTRUCT::Write()
//
//	PURPOSE:	Write the data to the message
//
// ----------------------------------------------------------------------- //

void EXPLOSIONCREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(DH_CSB(pInterface), hWrite);

    DH_CSB(pInterface)->WriteToMessageByte(hWrite, nImpactFX);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fDamageRadius);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vPos);
    DH_CSB(pInterface)->WriteToMessageRotation(hWrite, &rRot);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	EXPLOSIONCREATESTRUCT::Read()
//
//	PURPOSE:	Read the data from the message
//
// ----------------------------------------------------------------------- //

void EXPLOSIONCREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(DH_CSB(pInterface), hRead);

    nImpactFX       = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    fDamageRadius   = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &vPos);
    DH_CSB(pInterface)->ReadFromMessageRotation(hRead, &rRot);
}


/////////////////////////////////////////////////////////////////////////////
//
// SPRINKLETYPECREATESTRUCT class Implementation
//
// (used by client-side SprinklesFX and server-side Sprinkles classes)
//
/////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	SPRINKLETYPECREATESTRUCT::~SPRINKLETYPECREATESTRUCT()
//
//	PURPOSE:	Deallocate the object
//
// ----------------------------------------------------------------------- //

SPRINKLETYPECREATESTRUCT::~SPRINKLETYPECREATESTRUCT()
{
}



// ----------------------------------------------------------------------- //
//
//	ROUTINE:	SPRINKLETYPECREATESTRUCT::Write()
//
//	PURPOSE:	Write the data to the message
//
// ----------------------------------------------------------------------- //

void SPRINKLETYPECREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    DH_CSB(pInterface)->WriteToMessageHString(hWrite, m_hFilename);
    DH_CSB(pInterface)->WriteToMessageHString(hWrite, m_hSkinName);
    DH_CSB(pInterface)->WriteToMessageDWord(hWrite, m_Count);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, m_Speed);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, m_Size);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, m_SpawnRadius);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &m_AnglesVel);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &m_ColorMin);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &m_ColorMax);

}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	SPRINKLETYPECREATESTRUCT::Read()
//
//	PURPOSE:	Read the data from the message
//
// ----------------------------------------------------------------------- //

void SPRINKLETYPECREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    m_hFilename     = DH_CSB(pInterface)->ReadFromMessageHString(hRead);
    m_hSkinName     = DH_CSB(pInterface)->ReadFromMessageHString(hRead);
    m_Count         = DH_CSB(pInterface)->ReadFromMessageDWord(hRead);
    m_Speed         = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    m_Size          = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    m_SpawnRadius   = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &m_AnglesVel);
    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &m_ColorMin);
    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &m_ColorMax);

}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	SPRINKLESCREATESTRUCT::Write()
//
//	PURPOSE:	Write the data to the message
//
// ----------------------------------------------------------------------- //

void SPRINKLESCREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(DH_CSB(pInterface), hWrite);

    DH_CSB(pInterface)->WriteToMessageDWord(hWrite, m_nTypes);

    for (uint32 i = 0; i < m_nTypes && m_nTypes < MAX_SPRINKLE_TYPES; i++)
	{
        m_Types[i].Write(pInterface, hWrite);
	}

}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	SPRINKLESCREATESTRUCT::Read()
//
//	PURPOSE:	Read the data from the message
//
// ----------------------------------------------------------------------- //

void SPRINKLESCREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(DH_CSB(pInterface), hRead);

    m_nTypes = DH_CSB(pInterface)->ReadFromMessageDWord(hRead);

    for (uint32 i = 0; i < m_nTypes && m_nTypes < MAX_SPRINKLE_TYPES; i++)
	{
        m_Types[i].Read(pInterface, hRead);
	}
}


/////////////////////////////////////////////////////////////////////////////
//
// LTCREATESTRUCT class Implementation
//
// (used by client-side CLaserTriggerFX and server-side LaserTrigger classes)
//
/////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	LTCREATESTRUCT::Write()
//
//	PURPOSE:	Write the data to the message
//
// ----------------------------------------------------------------------- //

void LTCREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(DH_CSB(pInterface), hWrite);

    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vColor);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vDims);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fAlpha);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fSpriteScale);
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, bCreateSprite);
    DH_CSB(pInterface)->WriteToMessageHString(hWrite, hstrSpriteFilename);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	LTCREATESTRUCT::Read()
//
//	PURPOSE:	Read the data from the message
//
// ----------------------------------------------------------------------- //

void LTCREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(DH_CSB(pInterface), hRead);

    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &vColor);
    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &vDims);
    fAlpha              = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fSpriteScale        = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    bCreateSprite       = (LTBOOL) DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    hstrSpriteFilename  = DH_CSB(pInterface)->ReadFromMessageHString(hRead);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	LTCREATESTRUCT::~LTCREATESTRUCT()
//
//	PURPOSE:	Deallocate the struct
//
// ----------------------------------------------------------------------- //

LTCREATESTRUCT::~LTCREATESTRUCT()
{
}




/////////////////////////////////////////////////////////////////////////////
//
// MINECREATESTRUCT class Definition
//
// (used by client-side CMineFX and server-side Mine classes)
//
/////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	MINECREATESTRUCT::Write()
//
//	PURPOSE:	Write the data to the message
//
// ----------------------------------------------------------------------- //

void MINECREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(DH_CSB(pInterface), hWrite);

    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fMinRadius);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fMaxRadius);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	MINECREATESTRUCT::Read()
//
//	PURPOSE:	Read the data from the message
//
// ----------------------------------------------------------------------- //

void MINECREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(DH_CSB(pInterface), hRead);

    fMinRadius = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    fMaxRadius = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
}



/////////////////////////////////////////////////////////////////////////////
//
// PVCREATESTRUCT class Definition
//
// (used by client-side CPlayerVehicleFX and server-side PlayerVehicle
// classes)
//
/////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PVCREATESTRUCT::Write()
//
//	PURPOSE:	Write the data to the message
//
// ----------------------------------------------------------------------- //

void PVCREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(DH_CSB(pInterface), hWrite);

    DH_CSB(pInterface)->WriteToMessageByte(hWrite, ePhysicsModel);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	PVCREATESTRUCT::Read()
//
//	PURPOSE:	Read the data from the message
//
// ----------------------------------------------------------------------- //

void PVCREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(DH_CSB(pInterface), hRead);

    ePhysicsModel = (PlayerPhysicsModel) DH_CSB(pInterface)->ReadFromMessageByte(hRead);
}




/////////////////////////////////////////////////////////////////////////////
//
// OBJSPRITECREATESTRUCT class Implementation
//
// (used by client-side CObjSpriteFX and server-side ObjSprite classes)
//
/////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	OBJSPRITECREATESTRUCT::ReadProps()
//
//	PURPOSE:	Read in the properties
//
// ----------------------------------------------------------------------- //

void OBJSPRITECREATESTRUCT::ReadProps(ObjectCreateStruct* pStruct)
{
#ifndef _CLIENTBUILD
	GenericProp genProp;

	long nLongVal;
    g_pLTServer->GetPropLongInt("PlayerTeamFilter", &nLongVal);
	m_nPlayerTeamFilter = nLongVal;


#endif
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	OBJSPRITECREATESTRUCT::~OBJSPRITECREATESTRUCT()
//
//	PURPOSE:	Deallocate the object
//
// ----------------------------------------------------------------------- //

OBJSPRITECREATESTRUCT::~OBJSPRITECREATESTRUCT()
{
// Deallocate the strings on the server (the client must do this manually)
#ifndef _CLIENTBUILD

#endif
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	OBJSPRITECREATESTRUCT::Write()
//
//	PURPOSE:	Write the data to the message
//
// ----------------------------------------------------------------------- //

void OBJSPRITECREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(DH_CSB(pInterface), hWrite);

    DH_CSB(pInterface)->WriteToMessageDWord(hWrite, m_nPlayerTeamFilter);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	OBJSPRITECREATESTRUCT::Read()
//
//	PURPOSE:	Read the data from the message
//
// ----------------------------------------------------------------------- //

void OBJSPRITECREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(DH_CSB(pInterface), hRead);

    m_nPlayerTeamFilter = DH_CSB(pInterface)->ReadFromMessageDWord(hRead);
}
