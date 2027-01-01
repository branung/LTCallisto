// ILTTalon's body, shared by the server's and the client's instance. Each side supplies only its own
// world and world tree, so the two can't drift.

#ifndef __TALON_IMPL_H__
#define __TALON_IMPL_H__

#include "ilttalon.h"
#include "de_objects.h"
#include "de_world.h"
#include "world_tree.h"
#include "impl_common.h"
#include <string.h>

class CLTTalonImpl : public ILTTalon
{
protected:
    // The side's world tree, or NULL
    virtual WorldTree *Tree() = 0;
    // The side's loaded world models, in the world file's order
    virtual uint32 NumModels() = 0;
    virtual const WorldData *Model(uint32 i) = 0;

    struct BoxQuery
    {
        HOBJECT *m_pList;
        uint32  m_nMax;
        uint32  m_nFound;
    };

    static void BoxContainersCB(WorldTreeObj *pObj, void *pUser)
    {
        if (pObj->GetObjType() != WTObj_DObject)
            return;
        LTObject *pObject = (LTObject *)pObj;
        if (pObject->m_ObjectType != OT_CONTAINER)
            return;
        BoxQuery *pQuery = (BoxQuery *)pUser;
        if (pQuery->m_nFound >= pQuery->m_nMax)
            return;
        pQuery->m_pList[pQuery->m_nFound++] = pObject;
    }

    // The user portals of a world model's BSP, or NULL
    SUserPortal *Portals(uint32 iModel, uint32 &nPortals)
    {
        nPortals = 0;
        const WorldData *pData = Model(iModel);
        const WorldBsp *pBsp = pData ? pData->OriginalBSP() : LTNULL;
        if (!pBsp || !pBsp->m_pUserPortals)
            return LTNULL;
        nPortals = pBsp->m_nUserPortals;
        return pBsp->m_pUserPortals;
    }

    SUserPortal *FindPortal(const char *pName, uint32 &iModel, uint32 &iPortal)
    {
        if (!pName)
            return LTNULL;
        const uint32 nModels = NumModels();
        for (iModel = 0; iModel < nModels; ++iModel)
        {
            uint32 nPortals;
            SUserPortal *pPortals = Portals(iModel, nPortals);
            for (iPortal = 0; iPortal < nPortals; ++iPortal)
            {
                if (strcmp(pPortals[iPortal].m_Name, pName) == 0)
                    return &pPortals[iPortal];
            }
        }
        return LTNULL;
    }

public:
    virtual uint32 GetBoxContainers(const LTVector *pMin, const LTVector *pMax,
                                    HOBJECT *pList, uint32 nMax)
    {
        WorldTree *pTree = Tree();
        if (!pTree || !pMin || !pMax || !pList || nMax == 0)
            return 0;
        BoxQuery query;
        query.m_pList = pList;
        query.m_nMax = nMax;
        query.m_nFound = 0;
        pTree->FindObjectsInBox(pMin, pMax, &BoxContainersCB, &query, NOA_Objects);
        return query.m_nFound;
    }

    virtual LTRESULT GetPortalInfo(const char *pName, uint32 *pWorldModel, uint32 *pPortal)
    {
        uint32 iModel, iPortal;
        if (!FindPortal(pName, iModel, iPortal))
            return LT_NOTFOUND;
        if (pWorldModel) *pWorldModel = iModel;
        if (pPortal) *pPortal = iPortal;
        return LT_OK;
    }

    virtual uint32 SetPortalFlagsByIndex(uint32 iWorldModel, uint32 iPortal, uint8 nFlags)
    {
        if (iWorldModel >= NumModels())
            return 1;
        uint32 nPortals;
        SUserPortal *pPortals = Portals(iWorldModel, nPortals);
        if (!pPortals || iPortal >= nPortals)
            return 1;
        pPortals[iPortal].m_Flags = nFlags;
        return 0;
    }

    virtual LTRESULT GetPortalFlags(const char *pName, uint32 *pFlags)
    {
        uint32 iModel, iPortal;
        const SUserPortal *pPortal = FindPortal(pName, iModel, iPortal);
        if (!pPortal)
            return LT_NOTFOUND;
        if (pFlags)
            *pFlags = pPortal->m_Flags;
        return LT_OK;
    }

    virtual LTRESULT SetPortalFlags(const char *pName, uint32 dwFlags)
    {
        uint32 iModel, iPortal;
        SUserPortal *pPortal = FindPortal(pName, iModel, iPortal);
        if (!pPortal)
            return LT_NOTFOUND;
        pPortal->m_Flags = (uint16)(dwFlags & PORTAL_OPEN);
        return LT_OK;
    }

    virtual const char *GetAnimName(HOBJECT hObj, uint32 nAnim)
    {
        return ic_GetAnimName(hObj, (HMODELANIM)nAnim);
    }

    // Only the client has a player
    virtual void MP3Init() {}
    virtual void MP3Play(const char *) {}
    virtual void MP3Pause() {}
    virtual void MP3Resume() {}
    virtual void MP3Stop() {}
    virtual bool MP3IsPlaying() { return false; }
    virtual uint16 MP3GetVolume() { return 0; }
    virtual void MP3SetVolume(uint16) {}
    virtual uint32 MP3GetPosition() { return 0; }
    virtual void MP3SetPosition(int32) {}
};

#endif // __TALON_IMPL_H__
