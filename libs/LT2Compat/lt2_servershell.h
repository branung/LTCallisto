/*!
    lt2_servershell.h: LT2ServerShell, LithTech 2.x's server shell base, on top of Jupiter's IServerShellStub.
    Read it with libs/DECompat/de_servershell.h, which does the same for LithTech 1.0.

    Bridged: ServerAppMessageFn, OnClientEnterWorld, PreStartWorld, OnMessage, OnObjectMessage and
    ProcessPacket. OnCommandOn/Off, VerifyClient, GetAuthContext and OnPeerToPeerAuthPacket are
    declared so old shells compile, and Jupiter never calls them. The rest match Jupiter.

    The shell is a static object built at module load, before the engine hands over g_pLTServer.
    So the body of LT2's CreateServerShell belongs in OnServerInitialized, not the constructor,
    and DeleteServerShell's in OnServerTerm, not the destructor.
*/

#ifndef __LT2_SERVERSHELL_H__
#define __LT2_SERVERSHELL_H__

#ifndef __ISERVERSHELL_H__
#include "iservershell.h"
#endif

#include "lt2_rand.h"     // LT2ServerShell::SRand

#ifndef __LT2_SERVER_H__
#include "lt2_server.h"
#endif

#ifndef __LT2_ENGINEOBJECTS_H__
#include "lt2_engineobjects.h"
#endif

#ifndef __LT2_MESSAGE_H__
#include "lt2_message.h"
#endif


class LT2ServerShell : public IServerShellStub
{
public:

    virtual ~LT2ServerShell() {}

    /*!
        Seeds this module's rand() stream, as retail seeds the game server's own stream.
        Done explicitly, because the SDK's inline srand could bind to either stream.
    */
    virtual void SRand(unsigned int uiRand) { lt2_srand(uiRand); }

    /*!
        LT2's accessors, narrowed to the shim type. They shadow Jupiter's nonvirtual ones.
        Spelled LT2Compat_Server(g_pLTServer), because naming LT2COMPAT_SERVER_PTR directly
        leaves the inner g_pLTServer to expand into an undefined name.
    */
    CLTServer* GetServerDE() const { return LT2Compat_Server(g_pLTServer); }
    CLTServer* GetLTServer() const { return LT2Compat_Server(g_pLTServer); }


    /* -------------------------------------------------------------------- *
        Jupiter's entry points.
        Final, because a direct override would skip the ID and misalign the payload.
        Shells override the LT2 forms below.
     * -------------------------------------------------------------------- */

    virtual void OnMessage(HCLIENT hSender, ILTMessage_Read *pMessage) override final
    {
        if (!pMessage)
        {
            OnMessage(hSender, (uint8)0, (HMESSAGEREAD)0);
            return;
        }

        // uint8, the width CLTClient::StartMessage writes for client to server messages
        uint8 messageID = pMessage->Readuint8();

        // The shell gets the original message with the ID consumed, so the reset target is the current position.
        // Messages from the connection have no auto reset bit, so the end of message rewind is off here.
        LT2Msg::CScope cScope(pMessage, pMessage->Tell(), false);

        OnMessage(hSender, messageID, pMessage);
    }

    virtual void OnObjectMessage(LPBASECLASS pSender, ILTMessage_Read *pMessage) override final
    {
        if (!pMessage)
        {
            OnObjectMessage(pSender, (uint32)0, (HMESSAGEREAD)0);
            return;
        }

        // uint32 here and uint8 above, because LT2's own two declarations differed
        uint32 messageID = pMessage->Readuint32();
        LT2Msg::CScope cScope(pMessage, pMessage->Tell(), false);

        OnObjectMessage(pSender, messageID, pMessage);
    }

    virtual LTRESULT ServerAppMessageFn(ILTMessage_Read& msg) override final
    {
        // Not ReadString, because the protocol is binary and a NUL in the payload is data
        char   aBuf[512];
        uint32 nBits = 0;

        // Size() and Tell() are both in bits, and ReadData reads from the cursor
        if (msg.Size() > msg.Tell())
            nBits = msg.Size() - msg.Tell();

        uint32 nBytes = (nBits + 7) / 8;
        if (nBytes > sizeof(aBuf))
            nBytes = sizeof(aBuf);

        if (nBytes > 0)
            msg.ReadData(aBuf, nBytes * 8);

        return ServerAppMessageFn(aBuf, (int)nBytes);
    }

    virtual LTRESULT ProcessPacket(ILTMessage_Read *pMsg, uint8 senderAddr[4],
                                   uint16 senderPort) override final
    {
        // Packets the engine could not parse, flattened back into bytes for the game's query parser
        char   aBuf[2048];
        uint32 nBytes = 0;

        if (pMsg && pMsg->Size() > pMsg->Tell())
        {
            nBytes = ((pMsg->Size() - pMsg->Tell()) + 7) / 8;
            if (nBytes > sizeof(aBuf))
                nBytes = sizeof(aBuf);
            if (nBytes > 0)
                pMsg->ReadData(aBuf, nBytes * 8);
        }

        return ProcessPacket(aBuf, nBytes, senderAddr, senderPort);
    }

    virtual LPBASECLASS OnClientEnterWorld(HCLIENT hClient) override final
    {
        // Jupiter dropped LT2's per client connect payload, so NULL/0 goes through.
        // NOLF's shell then gives every joining player the default name and team.
        LPBASECLASS pResult = OnClientEnterWorld(hClient, NULL, 0);
        // The light animations' state, as LT2 sent it with the world
        LT2Compat_ServerClientEnterWorld(hClient);
        return pResult;
    }

    virtual void PreStartWorld(bool bSwitchingWorlds) override final
    {
        // Reset the light animations. The cast picks the LTBOOL overload, because LTTRUE is an int.
        LT2Compat_ServerStartWorld();
        PreStartWorld((LTBOOL)(bSwitchingWorlds ? LTTRUE : LTFALSE));
    }


    /* -------------------------------------------------------------------- *
        LT2's entry points.  Shells override these, with their 1998 signatures
        unchanged.
     * -------------------------------------------------------------------- */

protected:

    virtual LTRESULT ServerAppMessageFn(char * /*pMsg*/, int /*nLen*/)
    { return LT_OK; }

    virtual LPBASECLASS OnClientEnterWorld(HCLIENT hClient, void *pClientData,
                                           uint32 clientDataLen) = 0;

    virtual void OnMessage(HCLIENT /*hSender*/, uint8 /*messageID*/,
                           HMESSAGEREAD /*hMessage*/) {}

    virtual void OnObjectMessage(LPBASECLASS /*pSender*/, uint32 /*messageID*/,
                                 HMESSAGEREAD /*hMessage*/) {}

    virtual void PreStartWorld(LTBOOL /*bSwitchingWorlds*/) {}

    virtual LTRESULT ProcessPacket(char * /*pData*/, uint32 /*dataLen*/,
                                   uint8 /*senderAddr*/[4], uint16 /*senderPort*/)
    { return LT_OK; }


    /* -------------------------------------------------------------------- *
        Declared so 1998 shells still compile. Jupiter calls none of these.
     * -------------------------------------------------------------------- */

    /*!
        Jupiter has no command callbacks. A game has to raise them from its own client update.
    */
    virtual void OnCommandOn(HCLIENT /*hClient*/, int /*command*/) {}
    virtual void OnCommandOff(HCLIENT /*hClient*/, int /*command*/) {}

    //! AVP2's authentication hooks, which Jupiter has no counterpart for
    virtual void  VerifyClient(HCLIENT /*hClient*/, void * /*pClientData*/,
                               uint32 & /*nVerifyCode*/) {}
    virtual void* GetAuthContext() { return NULL; }
    virtual void  OnPeerToPeerAuthPacket(HCLIENT /*hSender*/,
                                         HMESSAGEREAD /*hMessage*/) {}
};

#endif // __LT2_SERVERSHELL_H__
