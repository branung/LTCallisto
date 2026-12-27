#include "lt2_client.h"
#include <stdlib.h>
#include <stdio.h>


// The layout guarantee CLTServer rests on, for data members and bases
// (lt2_csbase.h)
static_assert(sizeof(CLTClient) == sizeof(ILTClient),
              "CLTClient must not add data members or bases to ILTClient -- "
              "see lt2_csbase.h");


HMESSAGEWRITE CLTClient::StartMessage(uint8 messageID)
{
    ILTMessage_Write* pMsg = NULL;
    if (!Common() || Common()->CreateMessage(pMsg) != LT_OK || !pMsg)
        return NULL;

    // CreateMessage gives a refcount of zero; the caller owns the first
    // reference and EndMessage2 drops it.
    pMsg->IncRef();

    // uint8, as LT2's messageID is, and as the server reads it
    pMsg->Writeuint8(messageID);

    CLT2PendingSends::SEntry entry;
    entry.m_pMsg    = pMsg;
    entry.m_eDest   = CLT2PendingSends::eDest_Server;
    entry.m_hSender = NULL;
    entry.m_hSendTo = NULL;
    entry.m_hClient = NULL;
    entry.m_vPos.Init();
    CLT2PendingSends::Add(entry);

    return pMsg;
}


LTRESULT CLTClient::EndMessage(HMESSAGEWRITE hMessage)
{
    return EndMessage2(hMessage, MESSAGE_GUARANTEED);
}


LTRESULT CLTClient::EndMessage2(HMESSAGEWRITE hMessage, uint32 flags)
{
    if (!hMessage)
        return LT_ERROR;

    CLT2PendingSends::SEntry entry;
    if (!CLT2PendingSends::Take(hMessage, entry))
    {
        // An engine owned buffer, not ours; not an error, as on the server
        return LT_OK;
    }

    LTRESULT nResult = LT_OK;
    if (entry.m_eDest == CLT2PendingSends::eDest_Server)
    {
        CLTMsgRef_Read cRead(hMessage->Read());
        nResult = SendToServer(cRead, flags);
    }
    // eDest_Detached came from StartHMessageWrite and has no destination, so
    // ending it frees it.

    hMessage->DecRef();
    return nResult;
}


/* ========================================================================== *
    ILTMath, for CLT2CSBase::GetMathLT.

    A define_holder belongs to the module that links it, so each shim half
    declares its own; the two are never linked into one module.
 * ========================================================================== */

static ILTMath* s_pLT2MathLT = NULL;
define_holder(ILTMath, s_pLT2MathLT);

ILTMath* LT2Compat_MathLT()
{
    return s_pLT2MathLT;
}


/* ========================================================================== *
    ILTLT2World, this half's instance: LithTech 2.5's polygon queries
 * ========================================================================== */

static ILTLT2World* s_pLT2World = NULL;
define_holder_to_instance(ILTLT2World, s_pLT2World, Client);

ILTLT2World* LT2Compat_World()
{
    return s_pLT2World;
}


/* ========================================================================== *
    The light animations, client half.

    A change recolors the light groups the world loader made from the
    animation, one per channel of every frame ("LT2LA_<a>_<f>_<R|G|B>"), with
    LT2's blend:
      * below m_fBlendPercent 0.02, or with a frame index past the last, the
        animation contributes nothing;
      * m_iFrames[0] alone below m_fPercentBetween 1/32, m_iFrames[1] alone
        above 31/32, otherwise both, weighted (64 - q) / 64 and q / 64 with
        q = (int)(64 * percent);
      * the result is scaled by (int)(64 * blend) / 64 and added with a clamp,
        which Jupiter's light groups do.
    The math is in RGB888 where LT2's was RGB555, so a result can differ by
    under one 5 bit step. A function local static, because game code can ask
    before the engine has handed anything over.
 * ========================================================================== */

namespace
{
    class CLT2ClientLightAnims : public CLT2LightAnims
    {
    public:
        //! Colors every animation's groups from its state, when a world
        //! starts or the colors' world has changed
        void ApplyAll()
        {
            Sync();
            for (uint32 a = 0; a < (uint32)m_Anims.size(); ++a)
                Apply(a);
        }

    protected:
        void OnChanged(uint32 hLightAnim, uint32 /*nFlags*/) override
        {
            Apply(hLightAnim);
        }

    private:
        void Apply(uint32 a)
        {
            if (a == 0 || a >= m_Anims.size() || m_Anims[a].m_Info.m_bShadowMap || !g_pLTClient)
                return;
            const SAnim &an = m_Anims[a];
            const LAInfo &info = an.m_Info;

            std::vector<float> weight(an.m_nFrames, 0.0f);
            if (info.m_fBlendPercent >= 0.02f &&
                info.m_iFrames[0] < an.m_nFrames && info.m_iFrames[1] < an.m_nFrames)
            {
                const float fBlend = (float)(int)(64.0f * info.m_fBlendPercent) / 64.0f;
                const float p = info.m_fPercentBetween;
                if (p < 0.03125f)
                    weight[info.m_iFrames[0]] += fBlend;
                else if (p > 0.96875f)
                    weight[info.m_iFrames[1]] += fBlend;
                else
                {
                    const int q = (int)(64.0f * p);
                    weight[info.m_iFrames[0]] += fBlend * (float)(64 - q) / 64.0f;
                    weight[info.m_iFrames[1]] += fBlend * (float)q / 64.0f;
                }
            }

            for (uint32 f = 0; f < an.m_nFrames; ++f)
            {
                for (uint32 ch = 0; ch < 3; ++ch)
                {
                    char szName[64];
                    snprintf(szName, sizeof(szName), "LT2LA_%u_%u_%c",
                             (unsigned)a, (unsigned)f, "RGB"[ch]);
                    uint32 nID = 0;
                    if (g_pLTClient->GetLightGroupID(szName, &nID) != LT_OK)
                        continue;
                    LTVector vColor(0.0f, 0.0f, 0.0f);
                    if (ch == 0) vColor.x = weight[f];
                    else if (ch == 1) vColor.y = weight[f];
                    else vColor.z = weight[f];
                    // LT_NOTINWORLD before the world is up, which ApplyAll at
                    // the world's start covers
                    g_pLTClient->SetLightGroupColor(nID, vColor);
                }
            }
        }
    };

    CLT2ClientLightAnims &ClientLightAnims()
    {
        static CLT2ClientLightAnims s_LightAnims;
        return s_LightAnims;
    }
}

ILTLightAnim* LT2Compat_LightAnimLT()
{
    return &ClientLightAnims();
}

void LT2Compat_ClientEnterWorld()
{
    // Reapply, not reset: the server's records can arrive before the client
    // has loaded, and the light groups they color exist only from here on.
    ClientLightAnims().ApplyAll();
}

bool LT2Compat_ClientMessage(uint8 nMessageID, ILTMessage_Read *pMessage)
{
    if (nMessageID != LT2COMPAT_MID_LIGHTANIM || !pMessage)
        return false;

    // Records while three bytes remain, as LT2 reads them
    CLT2ClientLightAnims &anims = ClientLightAnims();
    while (pMessage->TellEnd() >= 24)
    {
        uint32 hAnim  = pMessage->Readuint16();
        uint32 nFlags = pMessage->Readuint8();
        LAInfo info;
        anims.GetLightAnimInfo(hAnim, info);
        if (nFlags & 1)
        {
            info.m_iFrames[0] = pMessage->Readuint16();
            info.m_iFrames[1] = pMessage->Readuint16();
            if (info.m_iFrames[0] == 0xFFFF) info.m_iFrames[0] = LIGHTANIMFRAME_NONE;
            if (info.m_iFrames[1] == 0xFFFF) info.m_iFrames[1] = LIGHTANIMFRAME_NONE;
        }
        if (nFlags & 2)
            info.m_fPercentBetween = (float)pMessage->Readuint8() * (1.0f / 255.0f);
        if (nFlags & 4)
            info.m_fBlendPercent = (float)pMessage->Readuint8() * (1.0f / 255.0f);
        if (nFlags & 8)
        {
            info.m_vLightPos.x = pMessage->Readfloat();
            info.m_vLightPos.y = pMessage->Readfloat();
            info.m_vLightPos.z = pMessage->Readfloat();
        }
        if (nFlags & 0x10)
        {
            info.m_vLightColor.x = (float)pMessage->Readuint8();
            info.m_vLightColor.y = (float)pMessage->Readuint8();
            info.m_vLightColor.z = (float)pMessage->Readuint8();
        }
        if (nFlags & 0x20)
            info.m_fLightRadius = pMessage->Readfloat();
        anims.SetLightAnimInfo(hAnim, info);
    }
    return true;
}


/* ========================================================================== *
    GetServerConVarValueString's storage.

    LT2 returns a char* and Jupiter fills a caller's buffer, so the shim owns
    the memory, module static because CLTClient has no room for a member. The
    slots rotate, because game code uses two results in one expression:

        CPrint("%s / %s", GetServerConVarValueString("A"),
                          GetServerConVarValueString("B"));
 * ========================================================================== */

static const uint32 kLT2StringSlots = 4;
static const uint32 kLT2StringLen   = 256;

static char* LT2NextStringSlot()
{
    static char   s_Buffers[kLT2StringSlots][kLT2StringLen];
    static uint32 s_nNext = 0;

    char* pResult = s_Buffers[s_nNext];
    s_nNext = (s_nNext + 1) % kLT2StringSlots;
    return pResult;
}


char* CLTClient::GetServerConVarValueString(const char *pName)
{
    char* pBuffer = LT2NextStringSlot();
    pBuffer[0] = '\0';

    if (pName && GetSConValueString(pName, pBuffer, kLT2StringLen) == LT_OK)
        return pBuffer;

    // NULL, not the empty string, because NOLF tests for null and then uses
    // the result unguarded
    return NULL;
}


/* ========================================================================== *
    ModelNodeControl's memory.

    LT2 installs and clears a node control callback through one call, and its
    clearing form passes nulls. Jupiter's RemoveNodeControlFn needs the
    function and user data that were installed, so they are kept here per
    object. A fixed table of PODs, because a game DLL can construct objects
    during static initialization. A full table fails the install and says so.
 * ========================================================================== */

static const uint32 kLT2MaxNodeControls = 32;

struct SLT2NodeControl
{
    HOBJECT       m_hObj;
    NodeControlFn m_pFn;
    void*         m_pUserData;
};

static SLT2NodeControl s_NodeControls[kLT2MaxNodeControls];


LTRESULT CLTClient::ModelNodeControl(HOBJECT hObj, NodeControlFn fn, void *pUserData)
{
    if (!hObj || !GetModelLT())
        return LT_ERROR;

    uint32 i;

    if (fn)
    {
        // Install, reusing the object's slot, because LT2's call replaces the
        // callback and does not stack it
        uint32 nFree = kLT2MaxNodeControls;

        for (i = 0; i < kLT2MaxNodeControls; ++i)
        {
            if (s_NodeControls[i].m_hObj == hObj)
            {
                GetModelLT()->RemoveNodeControlFn(hObj, s_NodeControls[i].m_pFn,
                                                  s_NodeControls[i].m_pUserData);
                nFree = i;
                break;
            }
            if (!s_NodeControls[i].m_hObj && nFree == kLT2MaxNodeControls)
                nFree = i;
        }

        if (nFree >= kLT2MaxNodeControls)
            return LT_ERROR;

        LTRESULT nResult = GetModelLT()->AddNodeControlFn(hObj, fn, pUserData);
        if (nResult != LT_OK)
            return nResult;

        s_NodeControls[nFree].m_hObj      = hObj;
        s_NodeControls[nFree].m_pFn       = fn;
        s_NodeControls[nFree].m_pUserData = pUserData;
        return LT_OK;
    }

    // Clear. Nothing installed is not an error, because NOLF clears
    // unconditionally on shutdown.
    for (i = 0; i < kLT2MaxNodeControls; ++i)
    {
        if (s_NodeControls[i].m_hObj != hObj)
            continue;

        LTRESULT nResult = GetModelLT()->RemoveNodeControlFn(hObj, s_NodeControls[i].m_pFn,
                                                            s_NodeControls[i].m_pUserData);
        s_NodeControls[i].m_hObj      = NULL;
        s_NodeControls[i].m_pFn       = NULL;
        s_NodeControls[i].m_pUserData = NULL;
        return nResult;
    }

    return LT_OK;
}
