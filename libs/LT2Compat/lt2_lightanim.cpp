// ---------------------------------------------------------------------------
// lt2_lightanim.cpp: CLT2LightAnims, the table, the state and LT2's comparison.
// What a change does lives in lt2_client.cpp and lt2_server.cpp.
// ---------------------------------------------------------------------------
#include "lt2_lightanim.h"

#include "iltlt2lightanims.h"

#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

// A define_holder belongs to the module that links it; each half gets its own.
static ILTLT2LightAnims *s_pLT2LightAnimTable = NULL;
define_holder(ILTLT2LightAnims, s_pLT2LightAnimTable);

namespace
{
    // LT2's FindLMAnim ignores case; strcasecmp isn't MSVC's, so it is spelled out
    bool NameEquals(const char *a, const char *b)
    {
        for (; *a && *b; ++a, ++b)
            if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
                return false;
        return *a == *b;
    }

    LAInfo LoadState(bool bShadowMap)
    {
        LAInfo info;
        memset(&info, 0, sizeof(info));
        info.m_bShadowMap = bShadowMap ? LTTRUE : LTFALSE;
        return info;
    }

    // Quantizes both vectors by one scale and answers whether any component lands on another integer
    bool QuantizedVecDiffers(const LTVector &a, const LTVector &b, double fScale)
    {
        return (int)(a.x * fScale) != (int)(b.x * fScale) ||
               (int)(a.y * fScale) != (int)(b.y * fScale) ||
               (int)(a.z * fScale) != (int)(b.z * fScale);
    }
}


CLT2LightAnims::CLT2LightAnims()
    : m_nSerial(0),
      m_bSynced(false)
{
}


void CLT2LightAnims::Sync()
{
    if (!s_pLT2LightAnimTable)
        return;
    uint32 nSerial = s_pLT2LightAnimTable->GetSerial();
    if (m_bSynced && nSerial == m_nSerial)
        return;

    std::vector<SAnim> anims;
    uint32 nCount = s_pLT2LightAnimTable->GetCount();
    for (uint32 i = 0; i < nCount; ++i)
    {
        const char *pName = "";
        uint32 nFrames = 0;
        bool bShadow = false;
        if (!s_pLT2LightAnimTable->GetAnim(i, &pName, &nFrames, &bShadow))
            break;
        SAnim a;
        a.m_sName = pName ? pName : "";
        a.m_nFrames = nFrames;
        a.m_Info = LoadState(bShadow);
        anims.push_back(a);
    }

    // The same world published again keeps what has been set. An empty table is never the same,
    // because the server publishes its world before any client republishes.
    bool bSame = !anims.empty() && anims.size() == m_Anims.size();
    for (size_t i = 0; bSame && i < anims.size(); ++i)
        bSame = anims[i].m_sName == m_Anims[i].m_sName &&
                anims[i].m_nFrames == m_Anims[i].m_nFrames;
    if (!bSame)
        m_Anims.swap(anims);

    m_nSerial = nSerial;
    m_bSynced = true;
}


void CLT2LightAnims::ResetWorld()
{
    m_bSynced = false;
    m_Anims.clear();
    Sync();
}


uint32 CLT2LightAnims::GetCount()
{
    Sync();
    return (uint32)m_Anims.size();
}


bool CLT2LightAnims::IsShadowMap(uint32 hLightAnim)
{
    return hLightAnim < m_Anims.size() && m_Anims[hLightAnim].m_Info.m_bShadowMap;
}


uint32 CLT2LightAnims::CompareInfo(const LAInfo &a, const LAInfo &b)
{
    uint32 nFlags = 0;
    if (a.m_iFrames[0] != b.m_iFrames[0] || a.m_iFrames[1] != b.m_iFrames[1])
        nFlags |= 1;
    if ((int)(a.m_fPercentBetween * 32.0f) != (int)(b.m_fPercentBetween * 32.0f))
        nFlags |= 2;
    if ((int)(a.m_fBlendPercent * 32.0f) != (int)(b.m_fBlendPercent * 32.0f))
        nFlags |= 4;
    if (a.m_bShadowMap)
    {
        if (QuantizedVecDiffers(a.m_vLightPos, b.m_vLightPos, 10.0))
            nFlags |= 8;
        if (QuantizedVecDiffers(a.m_vLightColor, b.m_vLightColor, 255.0))
            nFlags |= 0x10;
        if ((int)a.m_fLightRadius != (int)b.m_fLightRadius)
            nFlags |= 0x20;
    }
    return nFlags;
}


// LT2 writes the handle as -1 on failure only, and fails with LT_NOTFOUND
LTRESULT CLT2LightAnims::FindLightAnim(const char *pName, HLIGHTANIM &hLightAnim)
{
    Sync();
    if (pName)
    {
        for (size_t i = 0; i < m_Anims.size(); ++i)
        {
            if (NameEquals(m_Anims[i].m_sName.c_str(), pName))
            {
                hLightAnim = (HLIGHTANIM)i;
                return LT_OK;
            }
        }
    }
    hLightAnim = INVALID_LIGHT_ANIM;
    return LT_NOTFOUND;
}


LTRESULT CLT2LightAnims::GetNumFrames(HLIGHTANIM hLightAnim, uint32 &nFrames)
{
    Sync();
    nFrames = 0;
    if (hLightAnim >= m_Anims.size())
        return LT_INVALIDPARAMS;
    nFrames = m_Anims[hLightAnim].m_nFrames;
    return LT_OK;
}


LTRESULT CLT2LightAnims::GetLightAnimInfo(HLIGHTANIM hLightAnim, LAInfo &info)
{
    Sync();
    if (hLightAnim >= m_Anims.size())
    {
        // LT2 leaves the caller's LAInfo alone here.
        // Zeroing is kept, because NOLF reads fields back without testing the result.
        info = LoadState(false);
        info.m_iFrames[0] = info.m_iFrames[1] = LIGHTANIMFRAME_NONE;
        return LT_INVALIDPARAMS;
    }
    info = m_Anims[hLightAnim].m_Info;
    return LT_OK;
}


// Compares before writing, so only a real change is acted on; the shadow map flag can't change
LTRESULT CLT2LightAnims::SetLightAnimInfo(HLIGHTANIM hLightAnim, LAInfo &info)
{
    Sync();
    if (hLightAnim >= m_Anims.size())
        return LT_INVALIDPARAMS;

    LAInfo &cur = m_Anims[hLightAnim].m_Info;
    uint32 nFlags = CompareInfo(cur, info);
    LTBOOL bShadow = cur.m_bShadowMap;
    cur = info;
    cur.m_bShadowMap = bShadow;
    if (nFlags)
    {
        OnChanged((uint32)hLightAnim, nFlags);
    }
    return LT_OK;
}
