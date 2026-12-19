// The server's copy of NOLF's SharedFXStructs.cpp, cut to the three structs Die Hard keeps

// DIEHARD: Die Hard's three structs come before stdafx.h, which reaches NOLF's header, and take its include guard
#include "dhstdafx.h"	// DIEHARD: Die Hard's GameBase.h etc. ahead of NOLF's
#include "SharedFXStructs_dh.h"
#include "stdafx.h"
// DIEHARD: LT2 had the message calls on ILTCSBase, and LT2Compat has them on CLTCSBase
#define DH_CSB(p) DH_CSBASE(p)

// Die Hard's property reader
void SetPropSource(uint32 dwSource);
LTBOOL DH_GetPropHString(const char* pName, HSTRING* phStr);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
LTBOOL DH_GetPropVector(const char* pName, LTVector* pVal);
LTBOOL DH_GetPropBool(const char* pName, LTBOOL* pVal);
LTBOOL DH_PropIsSet(const char* pName);

/////////////////////////////////////////////////////////////////////////////
//
// CHARCREATESTRUCT class Implementation
//
// (used by client-side CBodyFX and server-side Character classes)
//
/////////////////////////////////////////////////////////////////////////////

void CHARCREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(pInterface, hWrite);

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

void CHARCREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(pInterface, hRead);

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

	// DIEHARD: no model bute lookups, and a valid model gets skeleton and type 0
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
// STEAMCREATESTRUCT class Implementation
//
// (used by client-side CSteamFX and server-side Steam classes)
//
/////////////////////////////////////////////////////////////////////////////

// DIEHARD: the two constructors are out of line here
STEAMCREATESTRUCT::STEAMCREATESTRUCT()
{
	fRange			= 0.0f;
	fVel			= 0.0f;
	fSoundRadius	= 0.0f;
	fParticleRadius	= 0.0f;
	fStartAlpha		= 0.0f;
	fEndAlpha		= 0.0f;
	fStartScale		= 0.0f;
	fEndScale		= 0.0f;
	fCreateDelta	= 0.0f;
	fVolumeRadius	= 0.0f;
	nNumParticles	= 0;
    hstrSoundName   = LTNULL;
    hstrParticle    = LTNULL;
	vColor1.Init();
	vColor2.Init();
	vMinDriftVel.Init();
	vMaxDriftVel.Init();
}

EXPLOSIONCREATESTRUCT::EXPLOSIONCREATESTRUCT()
{
	nImpactFX		= 0;
	fDamageRadius	= 0.0f;
	vPos.Init();
	rRot.Init();
}

// DIEHARD: through Die Hard's property reader, with one more property, bExtinguisherEffect
void STEAMCREATESTRUCT::ReadProps(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData) SetPropSource(pStruct->m_UserData);

	DH_GetPropReal("Range", &fRange);
	DH_GetPropReal("VolumeRadius", &fVolumeRadius);
	DH_GetPropReal("ParticleVelocity", &fVel);
	DH_GetPropReal("SoundRadius", &fSoundRadius);
	DH_GetPropReal("ParticleRadius", &fParticleRadius);

	LTBOOL nNum;
	if (DH_GetPropBool("NumParticles", &nNum))
	{
		nNumParticles = (uint8)nNum;
	}

	DH_GetPropReal("CreateDelta", &fCreateDelta);
	DH_GetPropReal("StartAlpha", &fStartAlpha);
	DH_GetPropReal("EndAlpha", &fEndAlpha);
	DH_GetPropReal("StartScale", &fStartScale);
	DH_GetPropReal("EndScale", &fEndScale);
	DH_GetPropHString("SoundName", &hstrSoundName);
	DH_GetPropHString("Particle", &hstrParticle);
	DH_GetPropVector("MinDriftVel", &vMinDriftVel);
	DH_GetPropVector("MaxDriftVel", &vMaxDriftVel);
	DH_GetPropVector("Color1", &vColor1);
	DH_GetPropVector("Color2", &vColor2);
	bExtinguisher = DH_PropIsSet("bExtinguisherEffect");

	if (pStruct->m_UserData) SetPropSource(0);
}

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

void STEAMCREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(pInterface, hWrite);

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
    DH_CSB(pInterface)->WriteToMessageByte(hWrite, (uint8)bExtinguisher);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vMinDriftVel);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vMaxDriftVel);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vColor1);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vColor2);
}

void STEAMCREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(pInterface, hRead);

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
    bExtinguisher   = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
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

void EXPLOSIONCREATESTRUCT::Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite)
{
	if (!hWrite) return;

    SFXCREATESTRUCT::Write(pInterface, hWrite);

    DH_CSB(pInterface)->WriteToMessageByte(hWrite, nImpactFX);
    DH_CSB(pInterface)->WriteToMessageFloat(hWrite, fDamageRadius);
    DH_CSB(pInterface)->WriteToMessageVector(hWrite, &vPos);
    DH_CSB(pInterface)->WriteToMessageRotation(hWrite, &rRot);
}

void EXPLOSIONCREATESTRUCT::Read(ILTCSBase *pInterface, HMESSAGEREAD hRead)
{
	if (!hRead) return;

    SFXCREATESTRUCT::Read(pInterface, hRead);

    nImpactFX       = DH_CSB(pInterface)->ReadFromMessageByte(hRead);
    fDamageRadius   = DH_CSB(pInterface)->ReadFromMessageFloat(hRead);
    DH_CSB(pInterface)->ReadFromMessageVector(hRead, &vPos);
    DH_CSB(pInterface)->ReadFromMessageRotation(hRead, &rRot);
}
