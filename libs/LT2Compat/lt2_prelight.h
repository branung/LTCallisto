/*!
    lt2_prelight.h: LT2's preprocessor lighting interface, declarations only, so NOLF's preprocessor callbacks compile.
    Unlike ILTLightAnim it needs no null object, because only the level preprocessor ever held one:
    the callbacks sit in the module unreachable. Jupiter's ILTPreInterface dropped this light animation half.
    The callbacks are kept as the description of how NOLF's levels were lit.
    Field order and types are LT2's, because NOLF fills these structs field by field.
*/

#ifndef __LT2_PRELIGHT_H__
#define __LT2_PRELIGHT_H__

#ifndef __LTBASEDEFS_H__
#include "ltbasedefs.h"
#endif

#ifndef __ILTMATH_H__
#include "iltmath.h"
#endif

#include <string>
#include <vector>


#define MAX_PREWORLDMODELINFONAME_LEN   64

//! LT2's opaque preprocessor object handle. Jupiter's ILTPreInterface uses name strings instead.
typedef uint32 HPREOBJECT;


class PreLightInfo
{
public:
    PreLightInfo()
    {
        m_vPos.Init();
        m_vInnerColor.Init();
        m_vOuterColor.Init();
        m_Radius = 1.0f;
        m_bDirectional = LTFALSE;
        m_vDirection.Init();
        m_FOV = 0.0f;
        m_BrightScale = 1.0f;
    }

public:
    LTVector    m_vPos;
    LTVector    m_vInnerColor;      //!< RGB 0-255
    LTVector    m_vOuterColor;
    float       m_Radius;
    LTBOOL      m_bDirectional;
    LTVector    m_vDirection;       //!< used if it is directional
    float       m_FOV;              //!< in radians
    float       m_BrightScale;
};


class PreWorldModelInfo
{
public:
    PreWorldModelInfo()
    {
        m_WorldModelName[0] = 0;
        m_Pos.Init();
        m_Rot.Init();
        m_bInvisible = LTFALSE;
    }

    char        m_WorldModelName[MAX_PREWORLDMODELINFONAME_LEN];
    LTVector    m_Pos;
    LTRotation  m_Rot;
    LTBOOL      m_bInvisible;
};


class PreLightAnimFrameInfo
{
public:
    PreLightAnimFrameInfo()
    {
        m_vSunLightDir.Init();
        m_vSunLightInnerColor.Init();
        m_vSunLightOuterColor.Init();
        m_bSunLight = LTFALSE;
        m_vAmbientColor.Init();
        m_Lights = LTNULL;
        m_nLights = 0;
        m_WorldModels = LTNULL;
        m_nWorldModels = 0;
    }

public:
    LTVector    m_vSunLightDir;
    LTVector    m_vSunLightInnerColor;      //!< RGB 0-255
    LTVector    m_vSunLightOuterColor;      //!< RGB 0-255
    LTBOOL      m_bSunLight;

    LTVector    m_vAmbientColor;            //!< RGB 0-255

    PreLightInfo*               m_Lights;
    uint32                      m_nLights;
    std::vector<std::string>    m_LightList;

    PreWorldModelInfo*          m_WorldModels;
    uint32                      m_nWorldModels;
};


//! Never implemented or instantiated, so using one is a link error, not a silent success
class ILTPreLight
{
public:
    inline ILTMath* GetMathLT() { return m_pMathLT; }

    virtual LTRESULT CreateLightAnim(const char *pName,
                                     PreLightAnimFrameInfo *pFrames,
                                     uint32 nFrames,
                                     LTBOOL bShadowMap) = 0;

    virtual LTRESULT FindObject(const char *pName, HPREOBJECT &hObject) = 0;
    virtual LTRESULT GetClassName(HPREOBJECT hObject, char *pClassName,
                                  uint32 maxCount) = 0;
    virtual LTRESULT GetPropGeneric(HPREOBJECT hObject, const char *pName,
                                    GenericProp *pProp) = 0;
    virtual LTRESULT Parse(ConParse *pParse) = 0;
    virtual LTRESULT CPrint(const char *pMsg, ...) = 0;

    //! WorldModel positions are moved to the center at runtime, so the Pos property doesn't give this
    virtual LTRESULT GetWorldModelRuntimePos(HPREOBJECT hObj, LTVector &vPos) = 0;

protected:
    ILTMath *m_pMathLT;
};

#endif // __LT2_PRELIGHT_H__
