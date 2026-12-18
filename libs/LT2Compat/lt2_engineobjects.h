/*!
    lt2_engineobjects.h: LT2BaseClass and LT2Aggregate, the LithTech 2.x shapes of a server object.

    LT2's ObjectMessageFn takes (hSender, messageID, hRead); Jupiter's takes (hSender, pMsg)
    with the ID as the first uint32 of the body. LT2BaseClass reads the ID back and calls the
    LT2 handler, so every game handler keeps its signature.

    An LT2 handler derived straight from Jupiter's BaseClass overrides nothing and is never
    called, with no diagnostic. Game code must derive from LT2BaseClass and LT2Aggregate
    instead of BaseClass and IAggregate.

    EngineMessageFn, the data members (m_pFirstAggregate, m_hObject, m_nType), GetType/SetType
    and the aggregate list already match Jupiter and need no bridge.
*/

#ifndef __LT2_ENGINEOBJECTS_H__
#define __LT2_ENGINEOBJECTS_H__

#ifndef __LTENGINEOBJECTS_H__
#include "ltengineobjects.h"
#endif

// BEGIN_CLASS / END_CLASS_DEFAULT / ADD_*PROP and the PT_* property types.
#ifndef __LTSERVEROBJ_H__
#include "ltserverobj.h"
#endif

#ifndef __IAGGREGATE_H__
#include "iaggregate.h"
#endif

#ifndef __LTOBJECTCREATE_H__
#include "ltobjectcreate.h"
#endif

#ifndef __LT2_SERVER_H__
#include "lt2_server.h"
#endif

#include <map>
#include "ltobjectcreate.h"


class LT2Aggregate;
class LT2BaseClass;

//! The LT2.5 create struct user flags a game writes, keyed by the create struct the engine passed
inline std::map<const ObjectCreateStruct*, uint32>& LT2Compat_PreCreateFlagTable()
{
    static std::map<const ObjectCreateStruct*, uint32> s_Table;
    return s_Table;
}

//! The create struct each object was handed, between its PRECREATE and its INITIALUPDATE
inline std::map<const LT2BaseClass*, const ObjectCreateStruct*>& LT2Compat_PreCreateOwner()
{
    static std::map<const LT2BaseClass*, const ObjectCreateStruct*> s_Owner;
    return s_Owner;
}

//! LT2.5's `pStruct->m_UserFlags': write through this in MID_PRECREATE.
inline uint32& LT2Compat_PreCreateUserFlags(ObjectCreateStruct *pStruct)
{
    return LT2Compat_PreCreateFlagTable()[pStruct];
}

inline void LT2Compat_ApplyPreCreateUserFlags(const LT2BaseClass *pObj, HOBJECT hObj)
{
    std::map<const LT2BaseClass*, const ObjectCreateStruct*>::iterator itOwner =
        LT2Compat_PreCreateOwner().find(pObj);
    if (itOwner == LT2Compat_PreCreateOwner().end())
        return;
    const ObjectCreateStruct *pStruct = itOwner->second;
    LT2Compat_PreCreateOwner().erase(itOwner);

    std::map<const ObjectCreateStruct*, uint32>::iterator itFlags =
        LT2Compat_PreCreateFlagTable().find(pStruct);
    if (itFlags == LT2Compat_PreCreateFlagTable().end())
        return;
    uint32 nFlags = itFlags->second;
    LT2Compat_PreCreateFlagTable().erase(itFlags);

    if (nFlags && hObj && g_pLTServer && g_pLTServer->Common())
    {
        uint32 nCur = 0;
        g_pLTServer->Common()->GetObjectFlags(hObj, OFT_User, nCur);
        g_pLTServer->Common()->SetObjectFlags(hObj, OFT_User, nCur | nFlags, FLAGMASK_ALL);
    }
}


class LT2BaseClass : public BaseClass
{
public:

    LT2BaseClass(uint8 nType = OT_NORMAL) : BaseClass(nType) {}

    //! LT2's static accessor, narrowed to the shim type so GetServerDE()->WriteToMessageByte(...) resolves.
    //! It shadows Jupiter's BaseClass::GetServerDE.
    static CLTServer* GetServerDE() { return LT2Compat_Server(g_pLTServer); }

    //! LT2 spells the same accessor both ways.
    static CLTServer* GetLTServer()  { return LT2Compat_Server(g_pLTServer); }

    /*!
        Jupiter's entry point. Recovers the message ID and hands off to the LT2 handler below.

        The handler gets a submessage that starts at the payload, because LT2 handlers that call
        ResetRead expect position 0 to be the first payload field.
        Final, because an override of this form would skip the ID and misalign the payload.
    */
    virtual uint32 ObjectMessageFn(HOBJECT hSender, ILTMessage_Read *pMsg) override final
    {
        if (!pMsg)
            return ObjectMessageFn(hSender, (uint32)0, (HMESSAGEREAD)0);

        uint32 messageID = pMsg->Readuint32();
        CLTMsgRef_Read cPayload(pMsg->SubMsg(pMsg->Tell()));

        // The payload submessage starts at 0. Object messages keep the auto reset bit, so the end of message rewind is live.
        LT2Msg::CScope cScope((ILTMessage_Read*)cPayload, 0, true);

        return ObjectMessageFn(hSender, messageID, (ILTMessage_Read*)cPayload);
    }

    /*!
        LT2's entry point. Objects override this one and chain back up to it.
        It dispatches the message to the object's aggregates, as LT2's engine BaseClass did.
        Defined below, because it calls through LT2Aggregate.
    */
    virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID,
                                   HMESSAGEREAD hRead);

    /*!
        Applies ObjectCreateStruct::m_UserFlags, which LithTech 2.5 had and Jupiter does not.
        A game writes LT2Compat_PreCreateUserFlags(pStruct) in MID_PRECREATE, and the flags are ORed in at
        MID_INITIALUPDATE, the first point the object exists.
    */
    virtual uint32 EngineMessageFn(uint32 messageID, void *pData, float fData) override
    {
        if (messageID == MID_PRECREATE && pData)
            LT2Compat_PreCreateOwner()[this] = static_cast<ObjectCreateStruct*>(pData);
        uint32 nResult = BaseClass::EngineMessageFn(messageID, pData, fData);
        if (messageID == MID_INITIALUPDATE)
            LT2Compat_ApplyPreCreateUserFlags(this, m_hObject);
        return nResult;
    }
};


/*!
    LT2's aggregate base, with the same ObjectMessageFn bridge as LT2BaseClass.
    Not final, because LT2BaseClass has already stripped the ID and passes it as a parameter.
*/
class LT2Aggregate : public IAggregate
{
public:

    virtual uint32 ObjectMessageFn(LPBASECLASS pObject, HOBJECT hSender,
                                   ILTMessage_Read *pMsg) override
    {
        // Reached only if the engine dispatches to an aggregate directly, so recover the ID the same way
        if (!pMsg)
            return ObjectMessageFn(pObject, hSender, (uint32)0, (HMESSAGEREAD)0);

        uint32 messageID = pMsg->Readuint32();
        CLTMsgRef_Read cPayload(pMsg->SubMsg(pMsg->Tell()));
        LT2Msg::CScope cScope((ILTMessage_Read*)cPayload, 0, true);

        return ObjectMessageFn(pObject, hSender, messageID,
                               (ILTMessage_Read*)cPayload);
    }

    //! LT2's entry point.  Aggregates override this one.
    virtual uint32 ObjectMessageFn(LPBASECLASS pObject, HOBJECT hSender,
                                   uint32 messageID, HMESSAGEREAD hRead)
    {
        return 1;
    }
};


/*!
    Sends an LT2 object message to a pointer the engine handed back.
    Engine classes lack the LT2 handler, so the cast is checked. They get the message repacked with
    the ID ahead of the payload, through Jupiter's two argument form.
*/
inline uint32 LT2Compat_ObjectMessageFn(LPBASECLASS pObject, HOBJECT hSender,
                                        uint32 messageID, HMESSAGEREAD hRead)
{
    if (!pObject)
        return 0;

    LT2BaseClass* pLT2 = dynamic_cast<LT2BaseClass*>(pObject);
    if (pLT2)
        return pLT2->ObjectMessageFn(hSender, messageID, hRead);

    ILTCommon* pCommon = LT2Compat_CSBase(g_pLTServer)
                       ? LT2Compat_CSBase(g_pLTServer)->Common() : NULL;
    if (!pCommon)
        return 0;

    ILTMessage_Write* pWrite = NULL;
    if (pCommon->CreateMessage(pWrite) != LT_OK || !pWrite)
        return 0;
    pWrite->IncRef();
    pWrite->Writeuint32(messageID);
    if (hRead)
    {
        hRead->SeekTo(0);
        pWrite->WriteMessageRaw(hRead);
    }

    CLTMsgRef_Read cRead(pWrite->Read());
    uint32 nResult = pObject->ObjectMessageFn(hSender, (ILTMessage_Read*)cRead);
    pWrite->DecRef();
    return nResult;
}


inline uint32 LT2BaseClass::ObjectMessageFn(HOBJECT hSender, uint32 messageID,
                                            HMESSAGEREAD hRead)
{
    LPAGGREGATE pAggregate = m_pFirstAggregate;
    while (pAggregate)
    {
        // Each aggregate reads the payload from the start, as LT2's engine handed each the same message
        if (hRead)
            hRead->SeekTo(0);
        static_cast<LT2Aggregate*>(pAggregate)->ObjectMessageFn(this, hSender,
                                                                messageID, hRead);
        pAggregate = pAggregate->m_pNextAggregate;
    }

    if (hRead)
        hRead->SeekTo(0);
    return 1;
}


//! The free function, for call sites that say GetServerDE() unqualified.
inline CLTServer* GetServerDE() { return LT2Compat_Server(g_pLTServer); }

#endif // __LT2_ENGINEOBJECTS_H__
