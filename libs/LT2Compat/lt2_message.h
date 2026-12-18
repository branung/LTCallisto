/*!
    lt2_message.h: LithTech 2.x message handles on top of Jupiter's ILTMessage_Read and ILTMessage_Write.

    LT2 builds a message through the engine with its destination bound at StartMessage* and sends it at EndMessage.
    Jupiter builds a message object and names the destination when sending. So HMESSAGEWRITE is a plain
    ILTMessage_Write* whose destination waits in a side table keyed by that pointer (CLT2PendingSends).
    LT1 and LT2 share this messaging API, and the mapping is kept identical to DECompat's de_message.h:

        LT2 write               Jupiter primitive     read counterpart
        ----------------------  --------------------  --------------------
        WriteToMessageByte      Writeuint8            Readuint8
        WriteToMessageWord      Writeuint16           Readuint16
        WriteToMessageDWord     Writeuint32           Readuint32
        WriteToMessageFloat     Writefloat            Readfloat
        WriteToMessageVector    WriteLTVector         ReadLTVector
        WriteToMessageRotation  WriteLTRotation       ReadLTRotation
        WriteToMessageString    WriteString           ReadString
        WriteToMessageHString   WriteHString          ReadHString
        WriteToMessageObject    WriteObject           ReadObject

    The compressed variants map to WriteCompLTVector and WriteCompPos, which encode as LT2 does inside the world box.

    Message IDs are the body's first field, because Jupiter has no header ID. Their width follows LT2's own
    declarations, which are not uniform; a wrong width desynchronizes the two halves:

        StartMessage(HCLIENT, uint8 messageID)     -> uint8   (client traffic)
        StartMessageToObject(..., uint32 id)       -> uint32  (object traffic)
        StartMessage(uint8 messageID)   [client]   -> uint8   (server traffic)

    LT2 rewinds a message's read cursor to the payload start when a read lands on the end, but only when the
    packet's status bit 0 is set. Every StartMessage* sets it, and object messages arrive as the same message the
    sender built, so the rewind is live on ObjectMessageFn; shell messages are rebuilt with the bit clear.
    Handler chains rely on it: one handler reads a MID_TRIGGER of one field and passes the message on to be read again.
    CScope carries the flag, and AfterRead ends every read shim. A handler that reads only part of a message leaves
    the next one partway through, as in LT2.
*/

#ifndef __LT2_MESSAGE_H__
#define __LT2_MESSAGE_H__

#ifndef __LT2_TYPES_H__
#include "lt2_types.h"
#endif


/*!
    The message being handed to LT2 game code, and where its payload starts.
    ResetRead needs it, because the start is 0 on the object path and 8 bits on the client shell path.
    Inline in the header so each module has its own copy.
*/
namespace LT2Msg
{
    struct SDispatch
    {
        ILTMessage_Read* m_pMsg;        //!< the message being handed to LT2 code
        uint32           m_nStart;      //!< its payload start, in bits
        bool             m_bAutoRewind; //!< LT2's packet status bit 0
    };

    inline SDispatch& Current()
    {
        static SDispatch s_Cur = { NULL, 0, false };
        return s_Cur;
    }

    //! Marks pMsg as the message being dispatched, with its payload at nStartBits.
    //! Saves and restores the previous one, because a handler can dispatch another synchronously.
    //! bAutoRewind is LT2's packet status bit 0: true on the object path, false on the shell paths.
    class CScope
    {
    public:
        CScope(ILTMessage_Read* pMsg, uint32 nStartBits, bool bAutoRewind)
        {
            m_Prev = Current();
            Current().m_pMsg        = pMsg;
            Current().m_nStart      = nStartBits;
            Current().m_bAutoRewind = bAutoRewind;
        }
        ~CScope() { Current() = m_Prev; }

    private:
        CScope(const CScope&);
        CScope& operator=(const CScope&);
        SDispatch m_Prev;
    };

    //! ILTCSBase::ResetRead: rewinds to the recorded payload start for the dispatched message, else to 0.
    //! Not gated on m_bAutoRewind, because LT2's ResetRead always rewinds.
    inline void ResetRead(ILTMessage_Read* pMsg)
    {
        if (!pMsg)
            return;
        const SDispatch& cur = Current();
        pMsg->SeekTo(cur.m_pMsg == pMsg ? cur.m_nStart : 0);
    }

    //! Called at the end of every LT2 read shim.
    //! Rewinds the dispatched message when its path auto rewinds and the read landed on the end.
    inline void AfterRead(ILTMessage_Read* pMsg)
    {
        if (!pMsg)
            return;
        const SDispatch& cur = Current();
        if (cur.m_pMsg != pMsg || !cur.m_bAutoRewind)
            return;
        if (pMsg->EOM())
            pMsg->SeekTo(cur.m_nStart);
    }
}


/*!
    The reader for LT2Compat_WritePointer (lt2_types.h). It ends with AfterRead like every read shim, because a
    MID_TRIGGER payload is this one field and handler chains read the same message again after the rewind.
*/
inline void* LT2Compat_ReadPointer(HMESSAGEREAD hRead)
{
    if (!hRead) return NULL;
    uint64 nLow  = hRead->Readuint32();
    uint64 nHigh = hRead->Readuint32();
    LT2Msg::AfterRead(hRead);
    return (void*)(uintptr_t)(nLow | (nHigh << 32));
}


/*!
    Where a message started by StartMessage* is bound, kept until EndMessage sends it.
    A small linear array, because only a handful of messages are under construction at once.
    Each module gets its own copy of the table.
*/
class CLT2PendingSends
{
public:
    enum EDest
    {
        eDest_Object,       //!< SendToObject(msg, hSender, hSendTo, flags)
        eDest_Client,       //!< SendToClient(msg, hClient, flags)
        eDest_Server,       //!< SendToServer(msg, hSender, flags)
        eDest_SFX,          //!< SetObjectSFXMessage(hObject, msg)
        eDest_InstantSFX,   //!< SendSFXMessage(msg, vPos, flags)
        eDest_Detached      //!< StartHMessageWrite: no destination at all
    };

    struct SEntry
    {
        ILTMessage_Write*   m_pMsg;
        EDest               m_eDest;
        HOBJECT             m_hSender;
        HOBJECT             m_hSendTo;
        HCLIENT             m_hClient;
        LTVector            m_vPos;
    };

    //! Remembers a destination for pMsg, taking no reference
    static void   Add(const SEntry& entry);

    //! Looks up and forgets pMsg's destination.
    //! Returns false for a message not started here, such as an engine save buffer, which isn't an error.
    static bool   Take(ILTMessage_Write* pMsg, SEntry& entryOut);

    //! Drops everything on shell shutdown, so an unsent message doesn't outlive the level
    static void   Clear();

    //! Messages awaiting EndMessage, as a leak check
    static uint32 Count();
};

#endif // __LT2_MESSAGE_H__
