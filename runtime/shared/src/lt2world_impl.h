// ILTLT2World's body, shared by the server's and the client's instance. Each side supplies only the polygon
// lookup over its own world BSP, so the two can't drift.

#ifndef __LT2WORLD_IMPL_H__
#define __LT2WORLD_IMPL_H__

#include "iltlt2world.h"
#include "de_objects.h"
#include "de_world.h"

class CLTLT2WorldImpl : public ILTLT2World
{
protected:
    // The side's own lookup: world_bsp_server or world_bsp_client->GetPolyFromHPoly
    virtual WorldPoly *PolyFromHPoly(HPOLY hPoly) = 0;

public:
    // The WorldModel's own BSP, its index in the handle's world half, and its polygons in order.
    // The polygon answered is the one GetPolyPlane answers for the same handle
    virtual LTRESULT GetNextWMPoly(HPOLY *pPoly, HOBJECT hWorldModel)
    {
        if (!pPoly || !hWorldModel || !hWorldModel->HasWorldModel())
            return LT_INVALIDPARAMS;

        const WorldBsp *pBsp = hWorldModel->ToWorldModel()->GetValidBsp();
        if (!pBsp)
            return LT_INVALIDDATA;

        uint32 nNext;
        if (pPoly->m_nWorldIndex == 0xFFFFFFFF && pPoly->m_nPolyIndex == 0xFFFFFFFF)
            nNext = 0;
        else
            nNext = pPoly->m_nPolyIndex + 1;

        if (nNext < pBsp->m_nPolies)
        {
            *pPoly = HPOLY(pBsp->m_Index, nNext);
            return LT_OK;
        }

        *pPoly = INVALID_HPOLY;
        return LT_FINISHED;
    }

    virtual LTRESULT GetPolyInfo(HPOLY hPoly, const LTPlane **ppPlane,
                                 LTVector *pVertices, uint32 nMaxVertices,
                                 uint32 *pnVertices)
    {
        WorldPoly *pWorldPoly = PolyFromHPoly(hPoly);
        if (!pWorldPoly)
            return LT_ERROR;

        if (ppPlane)
            *ppPlane = pWorldPoly->GetPlane();

        uint32 nVertices = pWorldPoly->GetNumVertices();
        if (pVertices)
        {
            for (uint32 i = 0; i < nVertices && i < nMaxVertices; ++i)
                pVertices[i] = pWorldPoly->GetVertex(i);
        }

        if (pnVertices)
            *pnVertices = nVertices;

        return LT_OK;
    }

    virtual LTRESULT GetPolySurfaceFlags(HPOLY hPoly, uint32 &nFlags)
    {
        WorldPoly *pWorldPoly = PolyFromHPoly(hPoly);
        if (!pWorldPoly || !pWorldPoly->GetSurface())
            return LT_ERROR;

        nFlags = pWorldPoly->GetSurface()->GetFlags();
        return LT_OK;
    }
};

#endif // __LT2WORLD_IMPL_H__
