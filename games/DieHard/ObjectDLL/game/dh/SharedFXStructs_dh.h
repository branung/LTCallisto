// The three structs of NOLF's SharedFXStructs.h that Die Hard keeps, as its server has them.
// It takes NOLF's include guard, so NOLF's header is not read after it.

#ifndef __SHARED_FX_STRUCTS_H__
#define __SHARED_FX_STRUCTS_H__

#include "Globals.h"

// DIEHARD: Die Hard's base struct, which takes NOLF's guard. Its server ReadProps takes the create struct.
#ifdef __SHARED_BASE_FX_STRUCTS_H__
#error SharedBaseFXStructs.h was read before SharedFXStructs_dh.h
#endif
#define __SHARED_BASE_FX_STRUCTS_H__

// Die Hard's SFXCREATESTRUCT and CHARCREATESTRUCT, one definition for every unit
#include "character_dh.h"

#include "ModelButeMgr.h"
#include "SFXMsgIds.h"	// spelled as the file is, for case sensitive file systems
#include "SharedMovement.h"
#include "CharacterAlignment.h"


/////////////////////////////////////////////////////////////////////////////
//
// STEAMCREATESTRUCT class Definition
//
// (used by client-side CSteamFX and server-side Steam classes)
//
/////////////////////////////////////////////////////////////////////////////

struct STEAMCREATESTRUCT : public SFXCREATESTRUCT
{
	STEAMCREATESTRUCT();
	~STEAMCREATESTRUCT();

    virtual void Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite);
    virtual void Read(ILTCSBase *pInterface, HMESSAGEREAD hRead);

	// Server-side only...

	// DIEHARD: the properties come through Die Hard's property reader, from the create struct's user data
	virtual	void ReadProps(ObjectCreateStruct* pStruct);

    LTFLOAT  fRange;
    LTFLOAT  fVel;
    LTFLOAT  fSoundRadius;
    LTFLOAT  fParticleRadius;
    LTFLOAT  fStartAlpha;
    LTFLOAT  fEndAlpha;
    LTFLOAT  fStartScale;
    LTFLOAT  fEndScale;
    LTFLOAT  fCreateDelta;
    LTFLOAT  fVolumeRadius;
    uint8   nNumParticles;
	HSTRING	hstrSoundName;
	HSTRING	hstrParticle;
    LTVector vColor1;
    LTVector vColor2;
    LTVector vMinDriftVel;
    LTVector vMaxDriftVel;
	LTBOOL	 bExtinguisher;	// DIEHARD: "bExtinguisherEffect", sent as a byte
};

// DIEHARD: the constructor is out of line


/////////////////////////////////////////////////////////////////////////////
//
// EXPLOSIONCREATESTRUCT class Definition
//
// (used by client-side CExplosionFX and server-side Explosion classes)
//
/////////////////////////////////////////////////////////////////////////////

struct EXPLOSIONCREATESTRUCT : public SFXCREATESTRUCT
{
	EXPLOSIONCREATESTRUCT();

    virtual void Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite);
    virtual void Read(ILTCSBase *pInterface, HMESSAGEREAD hRead);

    uint8       nImpactFX;
    LTFLOAT      fDamageRadius;
    LTVector     vPos;
    LTRotation   rRot;
};

// DIEHARD: the constructor is out of line

#endif  // __SHARED_FX_STRUCTS_H__
