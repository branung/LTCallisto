/*!
    lt2_lightanim.h: ILTLightAnim, which Jupiter lacks, with a null object and an implementation.

    LT2 animates a light from a named animation baked into the level, driving its position, color and radius.
    NOLF calls GetLightAnimLT()->FindLightAnim without checking for NULL, so the accessor always returns an object.
    FindLightAnim writes its handle before failing, because NOLF doesn't check the result either.
*/

#ifndef __LT2_LIGHTANIM_H__
#define __LT2_LIGHTANIM_H__

#include <string>
#include <vector>

#ifndef __LTBASEDEFS_H__
#include "ltbasedefs.h"
#endif


//! LT2's sentinels at LT2's values, because game code compares against them
#ifndef INVALID_LIGHT_ANIM
#define INVALID_LIGHT_ANIM  0xFFFFFFFF
#endif
#ifndef LIGHTANIMFRAME_NONE
#define LIGHTANIMFRAME_NONE 0xFFFFFFFF
#endif

typedef unsigned long HLIGHTANIM;


//! LT2's layout, because game code declares these on the stack and reads every member
class LAInfo
{
public:
    LTBOOL      m_bShadowMap;
    uint32      m_iFrames[2];
    float       m_fPercentBetween;      //!< how far between the two frames
    float       m_fBlendPercent;
    LTVector    m_vLightPos;
    LTVector    m_vLightColor;          //!< RGB 0-255
    float       m_fLightRadius;
};


class ILTLightAnim
{
public:
    virtual ~ILTLightAnim() {}
    virtual LTRESULT FindLightAnim(const char *pName, HLIGHTANIM &hLightAnim) = 0;
    virtual LTRESULT GetNumFrames(HLIGHTANIM hLightAnim, uint32 &nFrames) = 0;
    virtual LTRESULT GetLightAnimInfo(HLIGHTANIM hLightAnim, LAInfo &info) = 0;
    virtual LTRESULT SetLightAnimInfo(HLIGHTANIM hLightAnim, LAInfo &info) = 0;
};


/*!
    The null object: LT2's own failure contract. Every method fails, and every method fills its outputs first,
    because NOLF ignores the result and stores the handle.
*/
class CLT2NullLightAnim : public ILTLightAnim
{
public:
    LTRESULT FindLightAnim(const char * /*pName*/, HLIGHTANIM &hLightAnim) override
    {
        hLightAnim = INVALID_LIGHT_ANIM;    //!< before returning, always
        return LT_NOTFOUND;
    }

    LTRESULT GetNumFrames(HLIGHTANIM /*hLightAnim*/, uint32 &nFrames) override
    {
        nFrames = 0;
        return LT_NOTFOUND;
    }

    LTRESULT GetLightAnimInfo(HLIGHTANIM /*hLightAnim*/, LAInfo &info) override
    {
        // Zeroed, because callers read every field back out
        info.m_bShadowMap      = LTFALSE;
        info.m_iFrames[0]      = LIGHTANIMFRAME_NONE;
        info.m_iFrames[1]      = LIGHTANIMFRAME_NONE;
        info.m_fPercentBetween = 0.0f;
        info.m_fBlendPercent   = 0.0f;
        info.m_vLightPos.Init();
        info.m_vLightColor.Init();
        info.m_fLightRadius    = 0.0f;
        return LT_NOTFOUND;
    }

    LTRESULT SetLightAnimInfo(HLIGHTANIM /*hLightAnim*/, LAInfo & /*info*/) override
    {
        return LT_NOTFOUND;
    }
};


/*!
    LT2's ILTLightAnim over the animations the world loader publishes through ILTLT2LightAnims, each converted
    into Jupiter light groups. FindLightAnim is a name scan that ignores case. SetLightAnimInfo compares with LT2's
    quantized la_CompareInfo and calls OnChanged when it differs. Each animation starts at a zeroed LAInfo.
    The client recolors the light groups on a change, and the server tells every client.
*/
class CLT2LightAnims : public ILTLightAnim
{
public:
    CLT2LightAnims();
    virtual ~CLT2LightAnims() {}

    LTRESULT FindLightAnim(const char *pName, HLIGHTANIM &hLightAnim) override;
    LTRESULT GetNumFrames(HLIGHTANIM hLightAnim, uint32 &nFrames) override;
    LTRESULT GetLightAnimInfo(HLIGHTANIM hLightAnim, LAInfo &info) override;
    LTRESULT SetLightAnimInfo(HLIGHTANIM hLightAnim, LAInfo &info) override;

//! A world has started: every animation goes back to its load state
    void ResetWorld();

    uint32 GetCount();
    bool IsShadowMap(uint32 hLightAnim);

//! la_CompareInfo's mask: 1 frames, 2 percent between, 4 blend, and for a shadow map
//! animation 8 position, 0x10 color, 0x20 radius.
    static uint32 CompareInfo(const LAInfo &a, const LAInfo &b);

protected:
    virtual void OnChanged(uint32 hLightAnim, uint32 nFlags) = 0;

//! Picks up the engine's table when it changes, keeping each animation's state when the names match
    void Sync();

    struct SAnim
    {
        std::string m_sName;
        uint32      m_nFrames;
        LAInfo      m_Info;
    };
    std::vector<SAnim> m_Anims;
    uint32             m_nSerial;
    bool               m_bSynced;
};

//! The message the server half sends a client when an animation changes, in LT2's record shape:
//! uint16 index, uint8 mask, then the fields the mask names. 254 is above every id NOLF uses.
#define LT2COMPAT_MID_LIGHTANIM 254

//! One per module, returned by CLT2CSBase::GetLightAnimLT.
ILTLightAnim* LT2Compat_LightAnimLT();

class ILTMessage_Read;

//! Client half (lt2_client.cpp). Call LT2Compat_ClientEnterWorld from OnEnterWorld, and offer every server
//! message to LT2Compat_ClientMessage before the shell's own switch; true means it was consumed.
void LT2Compat_ClientEnterWorld();
bool LT2Compat_ClientMessage(uint8 nMessageID, ILTMessage_Read *pMessage);

//! Server half (lt2_server.cpp), called from LT2ServerShell's PreStartWorld and OnClientEnterWorld bridges
void LT2Compat_ServerStartWorld();
void LT2Compat_ServerClientEnterWorld(HCLIENT hClient);

#endif // __LT2_LIGHTANIM_H__
