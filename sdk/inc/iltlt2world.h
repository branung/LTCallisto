/*!
    iltlt2world.h: the world-polygon queries LT 2.5 game code makes and Jupiter's interfaces don't answer,
    read from the world the engine already holds. "Server" answers over the server's world BSP and "Client"
    over the client's; an HPOLY from one side is answered by that side's instance.
*/

#ifndef __ILTLT2WORLD_H__
#define __ILTLT2WORLD_H__

#ifndef __LTMODULE_H__
#include "ltmodule.h"
#endif

#ifndef __LTBASEDEFS_H__
#include "ltbasedefs.h"
#endif

class ILTLT2World : public IBase
{
public:
    interface_version(ILTLT2World, 0);

    /*!
        LT 2.5's GetNextWMPoly: step *pPoly through the polygons of the WorldModel hWorldModel, starting
        from INVALID_HPOLY. LT_OK with the next polygon, LT_FINISHED (and INVALID_HPOLY) after the last,
        LT_INVALIDPARAMS for a null argument or an object that is not a WorldModel.
    */
    virtual LTRESULT GetNextWMPoly(HPOLY *pPoly, HOBJECT hWorldModel) = 0;

    /*!
        LT 2.5's GetPolyInfo: the polygon's plane, by pointer into the world (valid while it is loaded), and
        up to nMaxVertices of its vertices. *pnVertices is the full vertex count, which may exceed
        nMaxVertices, as in LT 2.5. Any output may be NULL.
    */
    virtual LTRESULT GetPolyInfo(HPOLY hPoly, const LTPlane **ppPlane,
                                 LTVector *pVertices, uint32 nMaxVertices,
                                 uint32 *pnVertices) = 0;

    /*!
        LT 2.5's GetPolySurfaceFlags: the polygon's Surface flags exactly as the loaded world holds them.
        For a converted world that is what the converter wrote, so check the bit being read against it.
    */
    virtual LTRESULT GetPolySurfaceFlags(HPOLY hPoly, uint32 &nFlags) = 0;
};

#endif // __ILTLT2WORLD_H__
