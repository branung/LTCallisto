// The lens flare record and its three functions, NOLF's SFXFuncs.h without its ServerUtilities.h.
// Same include guard as NOLF's, so the two are never both read.

#ifndef __SFX_FUNCS_H__
#define __SFX_FUNCS_H__

#include "ltbasedefs.h"
#include "iltserver.h"

// Use ADD_LENSFLARE_PROPERTIES() in your class definition to enable
// the following properties in the editor.

#define ADD_LENSFLARE_PROPERTIES(group) \
	PROP_DEFINEGROUP(LensFlareProps, group) \
        ADD_BOOLPROP_FLAG(InSkyBox, LTFALSE, group | PF_HIDDEN) \
        ADD_BOOLPROP_FLAG(SpriteOnly, LTTRUE, group | PF_HIDDEN) \
        ADD_BOOLPROP_FLAG(CreateSprite, LTFALSE, group) \
        ADD_BOOLPROP_FLAG(UseObjectAngle, LTFALSE, group) \
		ADD_REALPROP_FLAG(MinAngle, 18.0f, group) \
		ADD_REALPROP_FLAG(SpriteOffset, 0.0f, group) \
		ADD_REALPROP_FLAG(MinSpriteAlpha, 0.0f, group) \
		ADD_REALPROP_FLAG(MaxSpriteAlpha, 1.0f, group) \
		ADD_REALPROP_FLAG(MinSpriteScale, 1.0f, group) \
		ADD_REALPROP_FLAG(MaxSpriteScale, 1.0f, group) \
		ADD_STRINGPROP_FLAG(SpriteFile, "", group | PF_FILENAME) \
        ADD_BOOLPROP_FLAG(BlindingFlare, LTFALSE, group) \
		ADD_REALPROP_FLAG(BlindObjectAngle, 5.0f, group) \
		ADD_REALPROP_FLAG(BlindCameraAngle, 90.0f, group) \
		ADD_REALPROP_FLAG(MinBlindScale, 1.0f, group) \
		ADD_REALPROP_FLAG(MaxBlindScale, 10.0f, group) \
        ADD_BOOLPROP_FLAG(SpriteAdditive, LTTRUE, group)

// A struct, as NOLF's is, because MSVC mangles the class key into every name that takes one
struct LENSFLARE
{
	public :

		LENSFLARE();
		~LENSFLARE();

		void SetSpriteFile(char* szSpriteFile);

        LTBOOL   bInSkyBox;
        LTBOOL   bCreateSprite;
        LTBOOL   bSpriteOnly;
        LTBOOL   bUseObjectAngle;
        LTFLOAT  fSpriteOffset;
        LTFLOAT  fMinAngle;
        LTFLOAT  fMinSpriteAlpha;
        LTFLOAT  fMaxSpriteAlpha;
        LTFLOAT  fMinSpriteScale;
        LTFLOAT  fMaxSpriteScale;
        LTBOOL   bBlindingFlare;
        LTBOOL   bSpriteAdditive;
        LTFLOAT  fBlindObjectAngle;
        LTFLOAT  fBlindCameraAngle;
        LTFLOAT  fMinBlindScale;
        LTFLOAT  fMaxBlindScale;
		HSTRING	hstrSpriteFile;
};

inline LENSFLARE::LENSFLARE()
{
    bInSkyBox = LTFALSE;
    bCreateSprite = LTFALSE;
    bSpriteOnly = LTTRUE;
    bUseObjectAngle = LTFALSE;
    bSpriteAdditive = LTTRUE;
	fSpriteOffset = 0.0f;
	fMinAngle = 18.0f;
	fMinSpriteAlpha = 0.0f;
	fMaxSpriteAlpha = 1.0f;
	fMinSpriteScale = 1.0f;
	fMaxSpriteScale = 1.0f;
    hstrSpriteFile = LTNULL;
    bBlindingFlare = LTTRUE;
	fBlindObjectAngle = 5.0f;
	fBlindCameraAngle = 90.0f;
	fMinBlindScale = 1.0f;
	fMaxBlindScale = 10.0f;
}

inline LENSFLARE::~LENSFLARE()
{
	if (hstrSpriteFile) { g_pLTServer->FreeString(hstrSpriteFile); hstrSpriteFile = LTNULL; }	// FREE_HSTRING
}

// NOLF's, without its _ASSERT, which is empty in a release build
inline void LENSFLARE::SetSpriteFile(char* szSpriteFile)
{
	if (hstrSpriteFile) { g_pLTServer->FreeString(hstrSpriteFile); hstrSpriteFile = LTNULL; }	// FREE_HSTRING
    hstrSpriteFile = g_pLTServer->CreateString(szSpriteFile);
}

// Reads the properties above with GetPropGeneric (call it from ReadProp)
void GetLensFlareProperties(LENSFLARE & lensProps);

// The SFX_LENSFLARE_ID special effect message
void BuildLensFlareSFXMessage(LENSFLARE & lensProps, LPBASECLASS pClass);

// The lens flare's fields, written to a message
void AddLensFlareInfoToMessage(LENSFLARE & lensProps, HMESSAGEWRITE hMessage);

#endif // __SFX_FUNCS_H__
