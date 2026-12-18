/*!
    lt2_common.h: CLTCommon, the ILTCommon calls LithTech 2.5 had and Jupiter
    does not.

    CLT2CSBase::Common() narrows to this type as g_pLTServer narrows to
    CLTServer: it derives from the engine interface and adds no data and no
    virtuals, so a pointer to one is a pointer to the other (lt2_csbase.h).
    The calls are answered by the engine's ILTLT2World through
    LT2Compat_World(), which each half defines against its own instance.
*/

#ifndef __LT2_COMMON_H__
#define __LT2_COMMON_H__

#ifndef __ILTCOMMON_H__
#include "iltcommon.h"
#endif

#include "iltlt2world.h"

//! This half's ILTLT2World, or NULL in an engine without one.
ILTLT2World* LT2Compat_World();

class CLTCommon : public ILTCommon
{
public:
    /*!
        LT2.5's GetPolyInfo: the plane by pointer into the world, and the
        vertices. The plane is the world's and must not be written, although
        LT2.5's signature is not const.
    */
    LTRESULT GetPolyInfo(HPOLY hPoly, LTPlane **ppPlane, LTVector *pVertexList = 0,
                         uint32 nVertexListMaxSize = 0, uint32 *pnNumVertices = 0)
    {
        if (ppPlane) *ppPlane = NULL;
        if (pnNumVertices) *pnNumVertices = 0;
        ILTLT2World *pWorld = LT2Compat_World();
        if (!pWorld) return LT_UNSUPPORTED;
        const LTPlane *pPlane = NULL;
        LTRESULT nResult = pWorld->GetPolyInfo(hPoly, ppPlane ? &pPlane : NULL,
                                               pVertexList, nVertexListMaxSize, pnNumVertices);
        if (ppPlane) *ppPlane = const_cast<LTPlane*>(pPlane);
        return nResult;
    }

    //! LT2.5's GetPolySurfaceFlags; the numbering caveat is ILTLT2World's.
    LTRESULT GetPolySurfaceFlags(HPOLY hPoly, uint32 &dwSurfFlags)
    {
        dwSurfFlags = 0;
        ILTLT2World *pWorld = LT2Compat_World();
        if (!pWorld) return LT_UNSUPPORTED;
        return pWorld->GetPolySurfaceFlags(hPoly, dwSurfFlags);
    }

    /*!
        LT2's SetObjectFlags with three arguments, which writes every bit.
        The using declaration keeps Jupiter's form with a mask visible, which
        this one would otherwise hide.
    */
    using ILTCommon::SetObjectFlags;
    LTRESULT SetObjectFlags(HOBJECT hObj, const ObjFlagType flagType, uint32 dwFlags)
    {
        return SetObjectFlags(hObj, flagType, dwFlags, FLAGMASK_ALL);
    }
};

inline CLTCommon* LT2Compat_Common(ILTCommon* pCommon)
{
    return static_cast<CLTCommon*>(pCommon);
}

#endif // __LT2_COMMON_H__
