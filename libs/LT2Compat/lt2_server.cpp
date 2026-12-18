#include "lt2_server.h"

#include <string.h>


/* ========================================================================== *
    The layout guarantee CLTServer rests on.

    LT2Compat_Server casts an ILTServer* to a CLTServer*, which holds only while CLTServer adds
    no data members, bases or virtual functions. The assert catches the first two, not an added virtual.
 * ========================================================================== */

static_assert(sizeof(CLTServer) == sizeof(ILTServer),
              "CLTServer must not add data members or bases to ILTServer -- "
              "see lt2_csbase.h");


namespace
{
    /*!
        Rotating scratch buffers for shims that return a string by pointer.
        Sized on their own, because MAX_CS_FILENAME_LEN differs between the eras.
    */
    const uint32 kStringSlots = 16;
    const uint32 kStringLen   = 128;

    char* NextStringBuffer()
    {
        static char   s_Buffers[kStringSlots][kStringLen];
        static uint32 s_nNext = 0;

        char* pResult = s_Buffers[s_nNext];
        s_nNext = (s_nNext + 1) % kStringSlots;
        return pResult;
    }

    //! Every StartMessage* does the same three things, and only the destination and ID width differ
    ILTMessage_Write* NewMessage(ILTServer* pServer)
    {
        ILTMessage_Write* pMsg = NULL;
        if (!pServer || !pServer->Common())
            return NULL;

        if (pServer->Common()->CreateMessage(pMsg) != LT_OK)
            return NULL;

        // LT_OK should imply pMsg was written, and every caller handles NULL
        if (!pMsg)
            return NULL;

        // CreateMessage returns refcount zero and the caller owns the first reference. EndMessage2 releases it.
        pMsg->IncRef();
        return pMsg;
    }

    void Record(ILTMessage_Write* pMsg, CLT2PendingSends::EDest eDest,
                HOBJECT hSender, HOBJECT hSendTo, HCLIENT hClient,
                const LTVector* pPos)
    {
        CLT2PendingSends::SEntry entry;
        entry.m_pMsg    = pMsg;
        entry.m_eDest   = eDest;
        entry.m_hSender = hSender;
        entry.m_hSendTo = hSendTo;
        entry.m_hClient = hClient;
        if (pPos)
            entry.m_vPos = *pPos;
        else
            entry.m_vPos.Init();
        CLT2PendingSends::Add(entry);
    }
}


/* ========================================================================== *
    Starting messages
 * ========================================================================== */

HMESSAGEWRITE CLTServer::StartMessageToObject(LPBASECLASS pSender,
                                              HOBJECT hSendTo, uint32 messageID)
{
    ILTMessage_Write* pMsg = NewMessage(this);
    if (!pMsg)
        return NULL;

    // uint32, per LT2's parameter. It only has to agree with the read side in lt2_engineobjects.h.
    pMsg->Writeuint32(messageID);

    Record(pMsg, CLT2PendingSends::eDest_Object,
           pSender ? pSender->GetHOBJECT() : NULL, hSendTo, NULL, NULL);
    return pMsg;
}


HMESSAGEWRITE CLTServer::StartMessage(HCLIENT hSendTo, uint8 messageID)
{
    ILTMessage_Write* pMsg = NewMessage(this);
    if (!pMsg)
        return NULL;

    // uint8, per LT2's parameter. CLTClient's read side must agree with it.
    pMsg->Writeuint8(messageID);

    Record(pMsg, CLT2PendingSends::eDest_Client, NULL, NULL, hSendTo, NULL);
    return pMsg;
}


LTRESULT CLTServer::StartMessageToServer(LPBASECLASS pSender, uint32 messageID,
                                         HMESSAGEWRITE *hWrite)
{
    if (!hWrite)
        return LT_ERROR;

    ILTMessage_Write* pMsg = NewMessage(this);
    *hWrite = pMsg;
    if (!pMsg)
        return LT_ERROR;

    pMsg->Writeuint32(messageID);
    Record(pMsg, CLT2PendingSends::eDest_Server,
           pSender ? pSender->GetHOBJECT() : NULL, NULL, NULL, NULL);
    return LT_OK;
}


HMESSAGEWRITE CLTServer::StartSpecialEffectMessage(LPBASECLASS pObject)
{
    ILTMessage_Write* pMsg = NewMessage(this);
    if (!pMsg)
        return NULL;

    // No ID field, because the client's special effect handler reads the payload from the first byte
    Record(pMsg, CLT2PendingSends::eDest_SFX, NULL,
           pObject ? pObject->GetHOBJECT() : NULL, NULL, NULL);
    return pMsg;
}


HMESSAGEWRITE CLTServer::StartInstantSpecialEffectMessage(LTVector *pPos)
{
    ILTMessage_Write* pMsg = NewMessage(this);
    if (!pMsg)
        return NULL;

    Record(pMsg, CLT2PendingSends::eDest_InstantSFX, NULL, NULL, NULL, pPos);
    return pMsg;
}


/* ========================================================================== *
    Ending messages
 * ========================================================================== */

LTRESULT CLTServer::EndMessage(HMESSAGEWRITE hMessage)
{
    return EndMessage2(hMessage, MESSAGE_GUARANTEED);
}


LTRESULT CLTServer::EndMessage2(HMESSAGEWRITE hMessage, uint32 flags)
{
    if (!hMessage)
        return LT_ERROR;

    CLT2PendingSends::SEntry entry;
    if (!CLT2PendingSends::Take(hMessage, entry))
    {
        // The engine's MID_SAVEOBJECT buffer, which LT2 code never ends and the engine owns
        return LT_OK;
    }

    CLTMsgRef_Read cRead(hMessage->Read());
    LTRESULT nResult = LT_ERROR;

    switch (entry.m_eDest)
    {
        case CLT2PendingSends::eDest_Object:
            nResult = SendToObject(cRead, entry.m_hSender, entry.m_hSendTo, flags);
            break;
        case CLT2PendingSends::eDest_Client:
            nResult = SendToClient(cRead, entry.m_hClient, flags);
            break;
        case CLT2PendingSends::eDest_Server:
            nResult = SendToServer(cRead, entry.m_hSender, flags);
            break;
        case CLT2PendingSends::eDest_SFX:
            nResult = SetObjectSFXMessage(entry.m_hSendTo, cRead);
            break;
        case CLT2PendingSends::eDest_InstantSFX:
            nResult = SendSFXMessage(cRead, entry.m_vPos, flags);
            break;
        case CLT2PendingSends::eDest_Detached:
            // StartHMessageWrite made this one with no destination, so ending it only frees it
            nResult = LT_OK;
            break;
    }

    hMessage->DecRef();
    return nResult;
}


/* ========================================================================== *
    Odds and ends
 * ========================================================================== */

char* CLTServer::GetObjectName(HOBJECT hObject)
{
    char* pBuf = NextStringBuffer();
    pBuf[0] = 0;
    if (hObject)
    {
        // The buffer is emptied first, because Jupiter's form need not terminate it on failure.
        // Through a base pointer, because a qualified call to a pure virtual binds to no body under MSVC.
        static_cast<ILTServer*>(this)->GetObjectName(hObject, pBuf, kStringLen);
        pBuf[kStringLen - 1] = 0;
    }
    return pBuf;
}


/* ========================================================================== *
    ILTMath, for CLT2CSBase::GetMathLT.
    Each shim half declares its own holder, because a define_holder belongs to the module that links it.
 * ========================================================================== */

static ILTMath* s_pLT2MathLT = NULL;
define_holder(ILTMath, s_pLT2MathLT);

ILTMath* LT2Compat_MathLT()
{
    return s_pLT2MathLT;
}


/* ========================================================================== *
    ILTLT2_5Server: LithTech 2.5's auto deactivation.
    The engine acts only under LT2AutoDeactivate, so otherwise these do nothing.
 * ========================================================================== */

static ILTLT2_5Server* s_pLT2_5Server = NULL;
define_holder(ILTLT2_5Server, s_pLT2_5Server);

void LT2Compat_SetDeactivationTime(HOBJECT hObj, LTFLOAT fDeactivationTime)
{
    if (s_pLT2_5Server)
        s_pLT2_5Server->SetDeactivationTime(hObj, fDeactivationTime);
}

void LT2Compat_PingObjects(HOBJECT hObj)
{
    if (s_pLT2_5Server)
        s_pLT2_5Server->PingObjects(hObj);
}

// Without the engine interface, the flags read 0 and setting them does nothing
LTRESULT LT2Compat_GetPortalFlags(const char *pPortalName, uint32 *pFlags)
{
    if (s_pLT2_5Server)
        return s_pLT2_5Server->GetPortalFlags(pPortalName, pFlags);
    if (pFlags) *pFlags = 0;
    return LT_OK;
}

LTRESULT LT2Compat_SetPortalFlags(const char *pPortalName, uint32 flags)
{
    if (s_pLT2_5Server)
        return s_pLT2_5Server->SetPortalFlags(pPortalName, flags);
    return LT_OK;
}

// The tracker send word. Without the engine interface, nothing is stored and the word reads 0.
LTRESULT LT2Compat_SetTrackerSendWord(HOBJECT hObj, uint32 nTrackerID, uint32 dwWord)
{
    if (s_pLT2_5Server)
        return s_pLT2_5Server->SetTrackerSendWord(hObj, nTrackerID, dwWord);
    return LT_UNSUPPORTED;
}

uint32 LT2Compat_GetTrackerSendWord(HOBJECT hObj, uint32 nTrackerID)
{
    uint32 dwWord = 0;
    if (s_pLT2_5Server)
        s_pLT2_5Server->GetTrackerSendWord(hObj, nTrackerID, &dwWord);
    return dwWord;
}

LTRESULT LT2Compat_KillSoundFade(HLTSOUND hSound, LTFLOAT fFadeOutTime)
{
    if (s_pLT2_5Server)
        return s_pLT2_5Server->KillSoundFade(hSound, fFadeOutTime);
    return LT_UNSUPPORTED;
}


/* ========================================================================== *
    ILTLT2World, this half's instance: LithTech 2.5's polygon queries.
 * ========================================================================== */

static ILTLT2World* s_pLT2World = NULL;
define_holder_to_instance(ILTLT2World, s_pLT2World, Server);

ILTLT2World* LT2Compat_World()
{
    return s_pLT2World;
}


/* ========================================================================== *
    The light animations, server half.

    Changes go to every client, and a client entering the world gets every animation's state.
    Both use LT2COMPAT_MID_LIGHTANIM in LT2's record shape, which LT2Compat_ClientMessage reads.
 * ========================================================================== */

static ILTServer *s_pLT2LightAnimServer = NULL;
define_holder(ILTServer, s_pLT2LightAnimServer);

namespace
{
    uint8 Percent8(float f)
    {
        if (!(f > 0.0f)) return 0;
        if (f >= 1.0f) return 255;
        return (uint8)(f * 255.0f);
    }

    uint8 Colour8(float f)
    {
        if (!(f > 0.0f)) return 0;
        if (f >= 255.0f) return 255;
        return (uint8)f;
    }

    class CLT2ServerLightAnims : public CLT2LightAnims
    {
    public:
        //! Every animation's whole state to one client entering the world, so none can be stale
        void SendAll(HCLIENT hClient)
        {
            Sync();
            if (m_Anims.empty())
                return;
            ILTMessage_Write *pMsg = NewMessage(s_pLT2LightAnimServer);
            if (!pMsg)
                return;
            pMsg->Writeuint8(LT2COMPAT_MID_LIGHTANIM);
            for (uint32 a = 0; a < (uint32)m_Anims.size(); ++a)
                WriteRecord(pMsg, a, m_Anims[a].m_Info.m_bShadowMap ? 0x3F : 0x07);
            Send(pMsg, hClient);
        }

    protected:
        void OnChanged(uint32 hLightAnim, uint32 nFlags) override
        {
            ILTMessage_Write *pMsg = NewMessage(s_pLT2LightAnimServer);
            if (!pMsg)
                return;
            pMsg->Writeuint8(LT2COMPAT_MID_LIGHTANIM);
            WriteRecord(pMsg, hLightAnim, nFlags);
            Send(pMsg, NULL);                   // NULL: every client
        }

    private:
        void WriteRecord(ILTMessage_Write *pMsg, uint32 a, uint32 nFlags)
        {
            const LAInfo &info = m_Anims[a].m_Info;
            pMsg->Writeuint16((uint16)a);
            pMsg->Writeuint8((uint8)nFlags);
            if (nFlags & 1)
            {
                pMsg->Writeuint16((uint16)info.m_iFrames[0]);
                pMsg->Writeuint16((uint16)info.m_iFrames[1]);
            }
            if (nFlags & 2)
                pMsg->Writeuint8(Percent8(info.m_fPercentBetween));
            if (nFlags & 4)
                pMsg->Writeuint8(Percent8(info.m_fBlendPercent));
            if (nFlags & 8)
            {
                pMsg->Writefloat(info.m_vLightPos.x);
                pMsg->Writefloat(info.m_vLightPos.y);
                pMsg->Writefloat(info.m_vLightPos.z);
            }
            if (nFlags & 0x10)
            {
                pMsg->Writeuint8(Colour8(info.m_vLightColor.x));
                pMsg->Writeuint8(Colour8(info.m_vLightColor.y));
                pMsg->Writeuint8(Colour8(info.m_vLightColor.z));
            }
            if (nFlags & 0x20)
                pMsg->Writefloat(info.m_fLightRadius);
        }

        void Send(ILTMessage_Write *pMsg, HCLIENT hClient)
        {
            if (s_pLT2LightAnimServer)
                s_pLT2LightAnimServer->SendToClient(pMsg->Read(), hClient, MESSAGE_GUARANTEED);
            pMsg->DecRef();
        }
    };

    CLT2ServerLightAnims &ServerLightAnims()
    {
        static CLT2ServerLightAnims s_LightAnims;
        return s_LightAnims;
    }
}

ILTLightAnim* LT2Compat_LightAnimLT()
{
    return &ServerLightAnims();
}

void LT2Compat_ServerStartWorld()
{
    ServerLightAnims().ResetWorld();
}

void LT2Compat_ServerClientEnterWorld(HCLIENT hClient)
{
    ServerLightAnims().SendAll(hClient);
}
