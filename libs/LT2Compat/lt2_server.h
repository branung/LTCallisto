/*!
    lt2_server.h: CLTServer, LithTech 2.x's server interface, backed by Jupiter's ILTServer.

    A derived class, not a wrapper. Most methods LT2 games call already exist on Jupiter's
    interfaces with matching signatures, so only the ones that drifted are declared here,
    and each shadows its base version. See lt2_csbase.h for the layout rule.

    IsCommandOn(HCLIENT, int) gets no shim, because Jupiter reports commands in the player
    update instead. A shim answering false would silently fail every test, so the call sites
    need hand conversion.
*/

#ifndef __LT2_SERVER_H__
#define __LT2_SERVER_H__

#ifndef __ILTSERVER_H__
#include "iltserver.h"
#endif

#ifndef __LT2_CSBASE_H__
#include "lt2_csbase.h"
#endif

// The Physics() forwards below name ILTPhysics members, and SETDIMS_PUSHOBJECTS is there too
#ifndef __ILTPHYSICS_H__
#include "iltphysics.h"
#endif

// The SoundMgr() forwards below name ILTSoundMgr members, and iltcsbase.h only declares it
#ifndef __ILTSOUNDMGR_H__
#include "iltsoundmgr.h"
#endif

// ObjectCreateStruct, built by SetObjectFilenames below.
#ifndef __LTOBJECTCREATE_H__
#include "ltobjectcreate.h"
#endif

#include <string.h>

// LithTech 2.5's auto deactivation and its other additions, through the engine's ILTLT2_5Server
#include "iltlt2_5server.h"
void LT2Compat_SetDeactivationTime(HOBJECT hObj, LTFLOAT fDeactivationTime);
void LT2Compat_PingObjects(HOBJECT hObj);
LTRESULT LT2Compat_GetPortalFlags(const char *pPortalName, uint32 *pFlags);
LTRESULT LT2Compat_SetPortalFlags(const char *pPortalName, uint32 flags);
// Die Hard's per tracker send word
LTRESULT LT2Compat_SetTrackerSendWord(HOBJECT hObj, uint32 nTrackerID, uint32 dwWord);
uint32 LT2Compat_GetTrackerSendWord(HOBJECT hObj, uint32 nTrackerID);
// LithTech 2.5's ILTSoundMgr::KillSoundFade
LTRESULT LT2Compat_KillSoundFade(HLTSOUND hSound, LTFLOAT fFadeOutTime);


class CLTServer : public CLT2CSBase<ILTServer>
{
public:

    /* -------------------------------------------------------------------- *
        Starting messages.

        Each creates a message, writes its ID as the first field, and records the destination for EndMessage.
        The ID widths follow LT2's own declarations and differ. See lt2_message.h.
     * -------------------------------------------------------------------- */

    HMESSAGEWRITE   StartMessageToObject(LPBASECLASS pSender, HOBJECT hSendTo,
                                         uint32 messageID);
    HMESSAGEWRITE   StartMessage(HCLIENT hSendTo, uint8 messageID);
    HMESSAGEWRITE   StartSpecialEffectMessage(LPBASECLASS pObject);
    HMESSAGEWRITE   StartInstantSpecialEffectMessage(LTVector *pPos);

    //! LT2's odd one out, with an out parameter and an LTRESULT. Neither game calls it.
    LTRESULT        StartMessageToServer(LPBASECLASS pSender, uint32 messageID,
                                         HMESSAGEWRITE *hWrite);

    /* -------------------------------------------------------------------- *
        Ending messages.

        EndMessage is EndMessage2 with MESSAGE_GUARANTEED, as in LT2.
        A message this layer did not start returns LT_OK, because the engine's MID_SAVEOBJECT buffers are never ended.
     * -------------------------------------------------------------------- */

    LTRESULT        EndMessage(HMESSAGEWRITE hMessage);
    LTRESULT        EndMessage2(HMESSAGEWRITE hMessage, uint32 flags);

    /* -------------------------------------------------------------------- *
        User and client flags.

        Jupiter folded LT2's user and client flag methods into ObjFlagType as OFT_User and OFT_Client,
        so these are renames onto ILTCommon::Get/SetObjectFlags.
        LT2's SetObjectFlags has no mask argument and sets every bit, so the mask is 0xFFFFFFFF.
     * -------------------------------------------------------------------- */

    uint32   GetObjectUserFlags(HOBJECT hObj)
    {
        uint32 nFlags = 0;
        if (hObj && Common())
            Common()->GetObjectFlags(hObj, OFT_User, nFlags);
        return nFlags;
    }

    LTRESULT SetObjectUserFlags(HOBJECT hObj, uint32 flags)
    {
        if (!hObj || !Common()) return LT_ERROR;
        return Common()->SetObjectFlags(hObj, OFT_User, flags, 0xFFFFFFFF);
    }

    // Get/SetObjectClientFlags live in lt2_client.h, because LT2 declares them on ILTClient
    // and OFT_Client is not available on server objects.

    /* -------------------------------------------------------------------- *
        Auto deactivation.

        LithTech 2.5's auto deactivation, implemented in the engine under LT2AutoDeactivate.
        It decides the order the server updates its objects in. With the var off these do nothing.
     * -------------------------------------------------------------------- */
    void     SetDeactivationTime(HOBJECT hObj, LTFLOAT fDeactivationTime)
    {
        LT2Compat_SetDeactivationTime(hObj, fDeactivationTime);
    }

    void     PingObjects(HOBJECT hObj)
    {
        LT2Compat_PingObjects(hObj);
    }

    //! CLTServer's own SetObjectFlags(HOBJECT, uint32) below hides the mixin's three argument form, and NOLF uses both
    using CLT2CSBase<ILTServer>::SetObjectFlags;

    //! GetObjectFlags(HOBJECT) is in lt2_csbase.h, because the client half needs it too

    /*!
        LT2's one argument object name getter. Returns char*, as LT2 did, which is legal because it shadows Jupiter's form.
        The answer goes in a rotating pool of static buffers, so two calls in one expression do not collide.
    */
    char* GetObjectName(HOBJECT hObject);

    //! LT2's GetStringData returned char*, and a differing return type cannot shadow a virtual.
    //! NOLF and AVP2 never call this. MM9's prefix renames its matched source's calls to it.
    char* GetStringData_LT2(HSTRING hString)
    {
        return const_cast<char*>(GetStringData(hString));
    }

    //! The one argument form above hides Jupiter's three argument one, and NOLF calls both
    using ILTServer::GetObjectName;

    //! LT2's GetClientPing answered in seconds and Jupiter's in milliseconds, and LT2 games send ping * 1000.
    //! const, so it hides the engine's virtual. An override would never be called, since the object is the engine's own.
    LTRESULT GetClientPing(HCLIENT hClient, float &ping) const
    {
        ILTServer *pBase = static_cast<ILTServer*>(const_cast<CLTServer*>(this));
        LTRESULT dr = pBase->GetClientPing(hClient, ping);
        if (dr == LT_OK)
            ping *= 0.001f;
        return dr;
    }

    //! LT2's HandleToObject and CreateObject answered the game's BaseClass*, which old code assigns without a cast.
    //! This converts to whatever object pointer it is assigned to. MM9's prefix renames its calls to these.
    struct LT2ObjectPtr
    {
        ILTBaseClass *m_p;
        template <class T> operator T*() const { return static_cast<T*>(m_p); }
    };
    LT2ObjectPtr HandleToObject_LT2(HOBJECT hObject)
    {
        LT2ObjectPtr r = { HandleToObject(hObject) };
        return r;
    }
    //! CreateObject answered BaseClass* too
    LT2ObjectPtr CreateObject_LT2(HCLASS hClass, ObjectCreateStruct *pStruct)
    {
        LT2ObjectPtr r = { CreateObject(hClass, pStruct) };
        return r;
    }

    //! LT2's Parse took char** where Jupiter's takes const char**. MM9's matched source calls it with LT2's types.
    //! A member function hides the pointer member for calls through CLTServer, so both spellings are here.
    int Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs)
    {
        return ILTServer::Parse(pCommand, const_cast<const char**>(pNewCommandPos), argBuffer,
                                const_cast<const char**>(argPointers), nArgs);
    }
    int Parse(const char *pCommand, const char **pNewCommandPos, char *argBuffer, const char **argPointers, int *nArgs)
    {
        return ILTServer::Parse(pCommand, pNewCommandPos, argBuffer, argPointers, nArgs);
    }

    //! -> Physics()->GetMass / SetMass, two of LT2's obsolete ILTServer forwarders
    float GetObjectMass(HOBJECT hObj)
    {
        float fMass = 0.0f;
        if (hObj && Physics())
            Physics()->GetMass(hObj, &fMass);
        return fMass;
    }

    void SetObjectMass(HOBJECT hObj, float mass)
    {
        if (hObj && Physics())
            Physics()->SetMass(hObj, mass);
    }

    //! -> SoundMgr()->IsSoundDone. LT2 returned the answer, and Jupiter fills an out parameter.
    LTBOOL IsSoundDone(HLTSOUND hSound)
    {
        bool bDone = true;
        if (SoundMgr())
            SoundMgr()->IsSoundDone(hSound, bDone);
        return bDone ? LTTRUE : LTFALSE;
    }

    //! Jupiter's out parameter form, which NOLF also calls and the one above hides
    LTRESULT IsSoundDone(HLTSOUND hSound, bool &bDone)
    {
        if (!SoundMgr()) return LT_ERROR;
        return SoundMgr()->IsSoundDone(hSound, bDone);
    }

    //! LT2's own out parameter shape, LTBOOL*, which all three NOLF call sites use
    LTRESULT IsSoundDone(HLTSOUND hSound, LTBOOL *pDone)
    {
        if (!pDone || !SoundMgr()) return LT_ERROR;
        bool bDone = true;
        LTRESULT nResult = SoundMgr()->IsSoundDone(hSound, bDone);
        *pDone = bDone ? LTTRUE : LTFALSE;
        return nResult;
    }

    //! -> Physics()->SetForceIgnoreLimit, another obsolete ILTServer forwarder
    LTRESULT SetForceIgnoreLimit(HOBJECT hObj, float limit)
    {
        if (!hObj || !Physics()) return LT_ERROR;
        return Physics()->SetForceIgnoreLimit(hObj, limit);
    }

    //! -> Physics()->GetForceIgnoreLimit, the setter's twin, which Legends reads
    LTRESULT GetForceIgnoreLimit(HOBJECT hObj, float &limit)
    {
        if (!hObj || !Physics()) return LT_ERROR;
        return Physics()->GetForceIgnoreLimit(hObj, limit);
    }

    /*!
        GetPropBool goes through a temporary, because LT2 passes an LTBOOL* and Jupiter writes a bool.
        A cast pointer would leave three bytes of stack in the answer.
    */
    LTRESULT GetPropBool(const char *pPropName, LTBOOL *pRet)
    {
        if (!pRet) return LT_ERROR;
        bool bTemp = false;
        LTRESULT nResult = static_cast<ILTServer*>(this)->GetPropBool(pPropName, &bTemp);
        *pRet = bTemp ? LTTRUE : LTFALSE;
        return nResult;
    }

    //! -> SoundMgr()->KillSound / KillSoundLoop, more of LT2's obsolete ILTServer forwarders
    LTRESULT KillSound(HLTSOUND hSound)
    {
        return SoundMgr() ? SoundMgr()->KillSound(hSound) : LT_ERROR;
    }

    LTRESULT KillSoundLoop(HLTSOUND hSound)
    {
        return SoundMgr() ? SoundMgr()->KillSoundLoop(hSound) : LT_ERROR;
    }

    /*!
        SetObjectFilenames. LT2 took a filename and skin name, and Jupiter's ILTCommon form takes an ObjectCreateStruct.
        The struct is built here, against Jupiter's headers only, so no game header's MAX_CS_FILENAME_LEN can resize it.
    */
    LTRESULT SetObjectFilenames(HOBJECT hObj, const char *pFilename,
                                const char *pSkinName)
    {
        if (!hObj || !Common()) return LT_ERROR;

        ObjectCreateStruct ocs;
        ocs.Clear();
        if (pFilename)
        {
            strncpy(ocs.m_Filename, pFilename, MAX_CS_FILENAME_LEN);
            ocs.m_Filename[MAX_CS_FILENAME_LEN] = 0;
        }
        if (pSkinName)
        {
            strncpy(ocs.m_SkinName, pSkinName, MAX_CS_FILENAME_LEN);
            ocs.m_SkinName[MAX_CS_FILENAME_LEN] = 0;
        }
        return Common()->SetObjectFilenames(hObj, &ocs);
    }

    //! The struct form, for callers that already have one
    LTRESULT SetObjectFilenames(HOBJECT hObj, ObjectCreateStruct *pStruct)
    {
        if (!hObj || !pStruct || !Common()) return LT_ERROR;
        return Common()->SetObjectFilenames(hObj, pStruct);
    }

    //! SetModelFilenames is LT2's older spelling of the same call. NOLF uses this one, AVP2 the other.
    LTRESULT SetModelFilenames(HOBJECT hObj, const char *pFilename,
                               const char *pSkinName)
    {
        return SetObjectFilenames(hObj, pFilename, pSkinName);
    }

    //! -> Physics()->GetAcceleration
    LTRESULT GetAcceleration(HOBJECT hObj, LTVector *pAccel)
    {
        if (!hObj || !pAccel || !Physics()) return LT_ERROR;
        return Physics()->GetAcceleration(hObj, pAccel);
    }

    //! -> Physics()->GetGlobalForce. LT2 passed a pointer, Jupiter a reference.
    LTRESULT GetGlobalForce(LTVector *pVec)
    {
        if (!pVec || !Physics()) return LT_ERROR;
        return Physics()->GetGlobalForce(*pVec);
    }

    /*!
        -> SoundMgr()->PlaySound. Jupiter returns the handle in an out parameter, and LT2 games read it from the struct.
        The shim writes m_hSound itself, so LT2's contract does not depend on Jupiter also writing it.
    */
    LTRESULT PlaySound(PlaySoundInfo *pInfo)
    {
        if (!pInfo || !SoundMgr()) return LT_ERROR;

        HLTSOUND hResult = NULL;
        LTRESULT nResult = SoundMgr()->PlaySound(pInfo, hResult);
        if (nResult == LT_OK)
            pInfo->m_hSound = hResult;
        return nResult;
    }

    //! -> SoundMgr()->GetSoundDuration, pointer to reference
    LTRESULT GetSoundDuration(HLTSOUND hSound, LTFLOAT *pDuration)
    {
        if (!pDuration || !SoundMgr()) return LT_ERROR;
        return SoundMgr()->GetSoundDuration(hSound, *pDuration);
    }

    //! -> Common()->GetPolyTextureFlags. Jupiter kept only the ILTCommon declaration.
    LTRESULT GetPolyTextureFlags(HPOLY hPoly, uint32 *pFlags)
    {
        if (!pFlags || !Common()) return LT_ERROR;
        return Common()->GetPolyTextureFlags(hPoly, pFlags);
    }

    /* ------------------------------------------------------------------ *
        GetPortalFlags / SetPortalFlags open and close a named world portal. The LT2AutoDeactivate walk
        reads the leaf lists an open portal gates, and the renderer does not cull by portal.
     * ------------------------------------------------------------------ */
    LTRESULT GetPortalFlags(const char *pPortalName, uint32 *pFlags)
    {
        return LT2Compat_GetPortalFlags(pPortalName, pFlags);
    }

    LTRESULT SetPortalFlags(const char *pPortalName, uint32 flags)
    {
        return LT2Compat_SetPortalFlags(pPortalName, flags);
    }

    //! -> Physics()->SetFrictionCoefficient, another obsolete ILTServer forwarder
    LTRESULT SetFrictionCoefficient(HOBJECT hObj, float coeff)
    {
        if (!hObj || !Physics()) return LT_ERROR;
        return Physics()->SetFrictionCoefficient(hObj, coeff);
    }

    /*!
        SendToServerApp. LT2 passed raw bytes and a length, and Jupiter passes a message.
        The bytes are wrapped in a message unchanged.
    */
    LTRESULT SendToServerApp(char *pMsg, uint32 nLen)
    {
        if (!pMsg || !Common()) return LT_ERROR;

        ILTMessage_Write* pWrite = NULL;
        if (Common()->CreateMessage(pWrite) != LT_OK || !pWrite)
            return LT_ERROR;
        pWrite->IncRef();
        pWrite->WriteData(pMsg, nLen * 8);          //!< WriteData counts bits

        CLTMsgRef_Read cRead(pWrite->Read());
        LTRESULT nResult = static_cast<ILTServer*>(this)->SendToServerApp(*cRead);
        pWrite->DecRef();
        return nResult;
    }

    /*!
        SendTo, wrapped the same way. Jupiter sends a message and narrowed the port to uint16.
    */
    LTRESULT SendTo(const void *pData, uint32 nLen, const char *pAddr,
                    uint32 nPort)
    {
        if (!pData || !pAddr || !Common()) return LT_ERROR;

        ILTMessage_Write* pWrite = NULL;
        if (Common()->CreateMessage(pWrite) != LT_OK || !pWrite)
            return LT_ERROR;
        pWrite->IncRef();
        pWrite->WriteData(pData, nLen * 8);         //!< WriteData counts bits

        CLTMsgRef_Read cRead(pWrite->Read());
        LTRESULT nResult = static_cast<ILTCSBase*>(this)->SendTo((ILTMessage_Read*)cRead, pAddr,
                                             (uint16)nPort);
        pWrite->DecRef();
        return nResult;
    }

    /*!
        SetObjectSFXMessage. LT2 took either half of a message, and Jupiter takes the read half.
        Callers hold the write half, so the conversion goes here. The read view is borrowed.
    */
    LTRESULT SetObjectSFXMessage(HOBJECT hObject, ILTMessage_Write &msg)
    {
        if (!hObject) return LT_ERROR;
        CLTMsgRef_Read cRead(msg.Read());
        return static_cast<ILTServer*>(this)->SetObjectSFXMessage(hObject, (ILTMessage_Read*)cRead);
    }

    //! Keep Jupiter's own read half form reachable past the shadow above
    using ILTServer::SetObjectSFXMessage;

    /*!
        SendToObject / SendToClient in LithTech 2.5's form, with the message ID passed beside the message.
        It is rebuilt with the ID first, uint32 for objects and uint8 for clients, then the caller's bits.
    */
    LTRESULT SendToObject(ILTMessage_Write &msg, uint32 msgID, HOBJECT hSender,
                          HOBJECT hSendTo, uint32 flags)
    {
        if (!hSendTo || !Common()) return LT_ERROR;
        ILTMessage_Write* pWrite = NULL;
        if (Common()->CreateMessage(pWrite) != LT_OK || !pWrite)
            return LT_ERROR;
        pWrite->IncRef();
        pWrite->Writeuint32(msgID);
        {
            CLTMsgRef_Read cBody(msg.Read());
            pWrite->WriteMessageRaw(cBody);
        }
        CLTMsgRef_Read cRead(pWrite->Read());
        LTRESULT nResult = static_cast<ILTServer*>(this)->SendToObject(cRead, hSender, hSendTo, flags);
        pWrite->DecRef();
        return nResult;
    }

    LTRESULT SendToClient(ILTMessage_Write &msg, uint8 msgID, HCLIENT hSendTo, uint32 flags)
    {
        if (!Common()) return LT_ERROR;
        ILTMessage_Write* pWrite = NULL;
        if (Common()->CreateMessage(pWrite) != LT_OK || !pWrite)
            return LT_ERROR;
        pWrite->IncRef();
        pWrite->Writeuint8(msgID);
        {
            CLTMsgRef_Read cBody(msg.Read());
            pWrite->WriteMessageRaw(cBody);
        }
        CLTMsgRef_Read cRead(pWrite->Read());
        LTRESULT nResult = static_cast<ILTServer*>(this)->SendToClient(cRead, hSendTo, flags);
        pWrite->DecRef();
        return nResult;
    }

    using ILTServer::SendToObject;
    using ILTServer::SendToClient;

    /*!
        GetClientData. LithTech 2.5 handed back the engine's pointer and length, and Jupiter copies into a buffer.
        The copy lands in a small ring this layer owns, and an oversized payload answers LT_ERROR, not a truncated copy.
    */
    LTRESULT GetClientData(HCLIENT hClient, void *&pData, uint32 &nLength)
    {
        // Jupiter cannot be asked for the length alone, so one spare byte tells a complete copy from a truncated one
        enum { kSlots = 4, kSize = 4096 };
        static uint8  s_Buf[kSlots][kSize + 1];
        static uint32 s_nNext = 0;
        pData = NULL; nLength = 0;
        if (!hClient) return LT_ERROR;
        uint8 *pBuf = s_Buf[s_nNext]; s_nNext = (s_nNext + 1) % kSlots;
        int nCopy = kSize + 1;
        if (!static_cast<ILTServer*>(this)->GetClientData(hClient, pBuf, nCopy))
            return LT_ERROR;
        if (nCopy < 0 || nCopy > kSize) return LT_ERROR;
        pData = pBuf; nLength = (uint32)nCopy;
        return LT_OK;
    }
    using ILTServer::GetClientData;

    /*!
        GetNextWMPoly, LithTech 2.5's step through one WorldModel's polygons.
        Answered by the engine's ILTLT2World, and LT_UNSUPPORTED without one.
    */
    LTRESULT GetNextWMPoly(HPOLY *pPoly, HOBJECT hWorldModel)
    {
        ILTLT2World *pWorld = LT2Compat_World();
        if (!pWorld) return LT_UNSUPPORTED;
        return pWorld->GetNextWMPoly(pPoly, hWorldModel);
    }

    /*!
        FindPoliesTouchingBox, LithTech 2.5, not bridged. It reports no polygons.
        AVP2's one caller then keeps the node's own normal.
    */
    void FindPoliesTouchingBox(const LTVector &, const LTVector &, HPOLY *,
                               uint32, uint32 *pnNumPoliesFound, ObjectFilterFn = 0,
                               void * = 0)
    {
        if (pnNumPoliesFound) *pnNumPoliesFound = 0;
    }

    /*!
        SetCRCString / CreateStringCRC / CreateWorldCRC, LithTech 2.5's multiplayer file check.
        Jupiter has none, so a client with altered files is not refused. AVP2 ignores the result.
    */
    LTRESULT SetCRCString(const char *) { return LT_OK; }
    LTRESULT CreateStringCRC()          { return LT_OK; }
    LTRESULT CreateWorldCRC()           { return LT_OK; }

    /*!
        FreeUnusedModels. Jupiter's models are reference counted, so there is nothing to request.
    */
    LTRESULT FreeUnusedModels() { return LT_OK; }

    /*!
        GetObjectContainers. LT2 also filled a parallel flags array, which Jupiter does not have.
        NOLF's one caller never reads it, so it is zeroed.
    */
    uint32 GetObjectContainers(HOBJECT hObj, HOBJECT *pContainerList,
                               uint32 *pFlagList, uint32 nMaxListSize)
    {
        uint32 nFound = static_cast<ILTCSBase*>(this)->GetObjectContainers(hObj, pContainerList,
                                                       nMaxListSize);
        if (pFlagList)
        {
            for (uint32 i = 0; i < nMaxListSize; ++i)
                pFlagList[i] = 0;
        }
        return nFound;
    }

    //! Keep Jupiter's three argument form reachable past the shadow above
    using ILTCSBase::GetObjectContainers;

    //! -> Physics()->SetAcceleration
    LTRESULT SetAcceleration(HOBJECT hObj, LTVector *pAccel)
    {
        if (!hObj || !pAccel || !Physics()) return LT_ERROR;
        return Physics()->SetAcceleration(hObj, pAccel);
    }

    //! GetObjectType(HOBJECT) is in lt2_csbase.h, because LT2 declared it on ILTCSBase

    //! -> Common()->GetModelAnimUserDims
    LTRESULT GetModelAnimUserDims(HOBJECT hObj, LTVector *pDims, HMODELANIM hAnim)
    {
        if (!hObj || !pDims || !Common()) return LT_ERROR;
        return Common()->GetModelAnimUserDims(hObj, pDims, hAnim);
    }

    /*!
        GetPropLongInt goes through a temporary, because LT2 passes a long* and Jupiter writes an int32.
        long is 64 bits on Linux, so a cast pointer would leave half the answer as stack.
    */
    LTRESULT GetPropLongInt(const char *pPropName, long *pRet)
    {
        if (!pRet) return LT_ERROR;
        int32 nTemp = 0;
        LTRESULT nResult = static_cast<ILTServer*>(this)->GetPropLongInt(pPropName, &nTemp);
        *pRet = (long)nTemp;
        return nResult;
    }

    /*!
        Jupiter's own shape, declared again because a using declaration cannot reach it.
        ILTServer::GetPropLongInt is a function pointer member, not a virtual, so it does not overload.
        Only a virtual can be reexposed with using. A pointer member has to be forwarded.
    */
    LTRESULT GetPropLongInt(const char *pPropName, int32 *pRet)
    {
        return static_cast<ILTServer*>(this)->GetPropLongInt(pPropName, pRet);
    }

    /* -------------------------------------------------------------------- *
        The obsolete ILTServer forwarders.
        LT2's iltserver.h names a sub interface for each, and Jupiter kept every one, so each goes there.
     * -------------------------------------------------------------------- */

    void     SetObjectFlags(HOBJECT hObj, uint32 flags)
    {
        if (hObj && Common())
            Common()->SetObjectFlags(hObj, OFT_Flags, flags, 0xFFFFFFFF);
    }

    void     GetObjectDims(HOBJECT hObj, LTVector *pDims)
    {
        if (hObj && pDims && Physics())
            Physics()->GetObjectDims(hObj, pDims);
    }

    /*!
        LT2 answers the origin and no rotation for a NULL object, where Jupiter leaves the caller's variable unwritten.
        The unused argument keeps these from overriding the engine's virtuals, because no engine object is a CLTServer.
    */
    LTRESULT GetObjectPos(HOBJECT hObj, LTVector *pPos, int /*not an override*/ = 0)
    {
        if (!hObj && pPos)
            pPos->Init(0.0f, 0.0f, 0.0f);
        return static_cast<ILTServer *>(this)->GetObjectPos(hObj, pPos);
    }

    LTRESULT GetObjectRotation(HOBJECT hObj, LTRotation *pRotation, int /*not an override*/ = 0)
    {
        if (!hObj && pRotation)
            pRotation->Init(0.0f, 0.0f, 0.0f, 1.0f);
        return static_cast<ILTServer *>(this)->GetObjectRotation(hObj, pRotation);
    }

    /*!
        SetObjectDims / SetObjectDims2. SetObjectDims2 pushes objects, as LT1's does.
        That reading is from LT1 and has not been checked in an LT2 binary.
        If it is backwards, objects sink into or stand above the floor after a dims change.
    */
    LTRESULT SetObjectDims(HOBJECT hObj, LTVector *pDims)
    {
        if (!hObj || !pDims || !Physics()) return LT_ERROR;
        return Physics()->SetObjectDims(hObj, pDims, 0);
    }

    LTRESULT SetObjectDims2(HOBJECT hObj, LTVector *pDims)
    {
        if (!hObj || !pDims || !Physics()) return LT_ERROR;
        return Physics()->SetObjectDims(hObj, pDims, SETDIMS_PUSHOBJECTS);
    }

    LTRESULT GetVelocity(HOBJECT hObj, LTVector *pVel)
    {
        if (!hObj || !pVel || !Physics()) return LT_ERROR;
        return Physics()->GetVelocity(hObj, pVel);
    }

    LTRESULT SetVelocity(HOBJECT hObj, LTVector *pVel)
    {
        if (!hObj || !pVel || !Physics()) return LT_ERROR;
        return Physics()->SetVelocity(hObj, pVel);
    }

    //! The ILTCSBase spelling with pointers, which NOLF calls. Jupiter kept only ILTMath's.
    //! pUp may be NULL, and LT2 then takes (0,1,0).
    void     AlignRotation(LTRotation *pRotation, LTVector *pVector,
                           LTVector *pUp)
    {
        if (!pRotation || !pVector) return;
        ILTMath* pMath = GetMathLT();
        LTVector vUp(0.0f, 1.0f, 0.0f);
        if (pMath)
            pMath->AlignRotation(*pRotation, *pVector, pUp ? *pUp : vUp);
    }
};


/*!
    LT2's fourth object state. The engine knows it, and puts the object to sleep under LT2AutoDeactivate.
    Otherwise it acts as OBJSTATE_ACTIVE.
*/
#ifndef OBJSTATE_AUTODEACTIVATE_NOW
#define OBJSTATE_AUTODEACTIVATE_NOW  3
#endif


//! The accessor game code reaches CLTServer through. See the layout note in lt2_csbase.h.
inline CLTServer* LT2Compat_Server(ILTServer* pServer)
{
    return static_cast<CLTServer*>(pServer);
}

/* ========================================================================== *
    Reaching CLTServer from g_pLTServer

    LT2 game code calls the shim's methods through g_pLTServer, which Jupiter declares as an ILTServer*.
    Both eras spell the global the same, so a macro narrows it to CLTServer*.

    Macro expansion does not recurse, so it expands once. Every misuse is a compile error:
    an assignment to it, a declaration of it, or taking its address.
    Call LT2Compat_SetServer to assign it.

    iservershell.h is included above, so the real declaration is seen first.
    Do not move the macro above that include.
 * ========================================================================== */

#ifndef __ISERVERSHELL_H__
#include "iservershell.h"
#endif

//! Assigns the engine's server pointer, where LT2 code wrote `g_pLTServer = pServerDE;`
inline void LT2Compat_SetServer(ILTServer* pServer)
{
    g_pLTServer = pServer;
}

/*!
    Spelled in two steps, so a unit that must see the real variable can #undef the macro and restore it:

        #undef g_pLTServer
        SETUP_SERVERSHELL()
        #define g_pLTServer LT2COMPAT_SERVER_PTR

    SETUP_SERVERSHELL() declares the variable and DEFINE_CLASSES() assigns it.
*/
#define LT2COMPAT_SERVER_PTR (static_cast<CLTServer*>(g_pLTServer))
#define g_pLTServer LT2COMPAT_SERVER_PTR

#endif // __LT2_SERVER_H__
