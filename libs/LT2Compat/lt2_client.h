/*!
    lt2_client.h: CLTClient, LithTech 2.x's client interface, backed by
    Jupiter's ILTClient. It shares the message reading and writing with the
    server half through CLT2CSBase (lt2_csbase.h).

    LT2's client starts one kind of message, bound for the server, so
    StartMessage takes only an id. The 2D surface API is still on Jupiter's
    ILTClient as function pointer members, so it is inherited unchanged.

    LIB_LT2CompatClient and LIB_LT2Compat never link into the same module: the
    server would carry a holder for ILTClient, and the client the server's
    class registration.
*/

#ifndef __LT2_CLIENT_H__
#define __LT2_CLIENT_H__

#ifndef __ILTCLIENT_H__
#include "iltclient.h"
#endif

#ifndef __LT2_CSBASE_H__
#include "lt2_csbase.h"
#endif

#ifndef __LT2_FLAGS_H__
#include "lt2_flags.h"
#endif

// The SoundMgr() forwards need ILTSoundMgr, which iltcsbase.h only declares
#ifndef __ILTSOUNDMGR_H__
#include "iltsoundmgr.h"
#endif

// FitPolyGrid needs ILTPhysics, which iltcsbase.h only declares
#ifndef __ILTPHYSICS_H__
#include "iltphysics.h"
#endif


class CLTClient : public CLT2CSBase<ILTClient>
{
public:

    //! The server is the client's only destination, so LT2 takes just an id.
    //! It is written as a uint8 first field, as CLTServer reads it.
    HMESSAGEWRITE   StartMessage(uint8 messageID);

    LTRESULT        EndMessage(HMESSAGEWRITE hMessage);
    LTRESULT        EndMessage2(HMESSAGEWRITE hMessage, uint32 flags);

    /* -------------------------------------------------------------------- *
        Client flags. LT2 gave them their own methods, and Jupiter reads them
        through ObjFlagType's OFT_Client.
     * -------------------------------------------------------------------- */

    uint32   GetObjectClientFlags(HLOCALOBJ hObj)
    {
        uint32 nFlags = 0;
        if (hObj && Common())
            Common()->GetObjectFlags(hObj, OFT_Client, nFlags);
        return nFlags;
    }

    void     SetObjectClientFlags(HLOCALOBJ hObj, uint32 flags)
    {
        if (hObj && Common())
            Common()->SetObjectFlags(hObj, OFT_Client, flags, 0xFFFFFFFF);
    }

    //! LT2's own body is RemoveObject(hObj)
    LTRESULT DeleteObject(HLOCALOBJ hObj)
    {
        return RemoveObject(hObj);
    }

    /*!
        SendToServer in LT2.5's form, with the id beside the body. Jupiter's
        message carries its id as its first byte, so this builds that message.
    */
    LTRESULT SendToServer(ILTMessage_Write &msg, uint8 msgID, uint32 flags)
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
        // Through the vtable, because ILTClient::SendToServer is pure virtual
        LTRESULT nResult = static_cast<ILTClient*>(this)->SendToServer(cRead, flags);
        pWrite->DecRef();
        return nResult;
    }

    using ILTClient::SendToServer;

    //! LT2 had it on ILTClient, and Jupiter has it on ILTSoundMgr
    LTRESULT KillSoundLoop(HLTSOUND hSound)
    {
        return SoundMgr() ? SoundMgr()->KillSoundLoop(hSound) : LT_ERROR;
    }

    /*!
        LT2's user flag read, which Jupiter reads through OFT_User. OFT_User
        and OFT_Client are different flag words.
    */
    LTRESULT GetObjectUserFlags(HLOCALOBJ hObj, uint32 *pFlags)
    {
        if (!pFlags) return LT_ERROR;
        *pFlags = 0;
        if (!hObj || !Common()) return LT_ERROR;

        uint32 nFlags = 0;
        LTRESULT nResult = Common()->GetObjectFlags(hObj, OFT_User, nFlags);
        *pFlags = nFlags;
        return nResult;
    }

    //! LT2.5's SetObjectUserFlags replaces the whole OFT_User word
    LTRESULT SetObjectUserFlags(HLOCALOBJ hObj, uint32 flags)
    {
        if (!hObj || !Common()) return LT_ERROR;
        return Common()->SetObjectFlags(hObj, OFT_User, flags, 0xFFFFFFFF);
    }

    /*!
        LT2.5's global vertex tint, stored but not drawn: LT2.5's renderer
        multiplied model lighting by it, and Jupiter's has no such factor. It
        keeps LT2.5's default (1,1,1) and clamp to [0,1], so every Get answers
        the last Set and the game's save and restore pairs balance.
    */
    static LTVector &LT2_GlobalVertexTint()
    {
        static LTVector s_vTint(1.0f, 1.0f, 1.0f);
        return s_vTint;
    }

    void GetGlobalVertexTint(LTVector *pScale)
    {
        if (pScale) *pScale = LT2_GlobalVertexTint();
    }

    void SetGlobalVertexTint(LTVector *pScale)
    {
        if (!pScale) return;
        LTVector &v = LT2_GlobalVertexTint();
        v = *pScale;
        v.x = LTCLAMP(v.x, 0.0f, 1.0f);
        v.y = LTCLAMP(v.y, 0.0f, 1.0f);
        v.z = LTCLAMP(v.z, 0.0f, 1.0f);
    }

    /*!
        Jupiter takes the game info block only in StartGameRequest. AVP2 calls
        this only on a server already running, which keeps the copy StartGame
        gave it. LT_UNSUPPORTED, so the gap is visible to a caller.
    */
    LTRESULT SetGameInfo(void *, uint32)
    {
        return LT_UNSUPPORTED;
    }

    /* ====================================================================== *
        SOUND

        LT2 flattened the sound API onto ILTClient; Jupiter keeps it on
        ILTSoundMgr, reached through SoundMgr().
     * ====================================================================== */

    /*!
        SoundMgr() returns the base ILTSoundMgr even on the client, where the
        object is always an ILTClientSoundMgr. NOLF2's client shell makes the
        same cast.
    */
    ILTClientSoundMgr* ClientSoundMgr()
    {
        return static_cast<ILTClientSoundMgr*>(SoundMgr());
    }

    LTRESULT KillSound(HLTSOUND hSound)
    {
        return SoundMgr() ? SoundMgr()->KillSound(hSound) : LT_ERROR;
    }

    LTRESULT SetSoundPosition(HLTSOUND hSound, LTVector *pPos)
    {
        if (!pPos || !SoundMgr()) return LT_ERROR;
        return ClientSoundMgr()->SetSoundPosition(hSound, pPos);
    }

    LTRESULT PauseSounds()
    {
        return SoundMgr() ? ClientSoundMgr()->PauseSounds() : LT_ERROR;
    }

    LTRESULT ResumeSounds()
    {
        return SoundMgr() ? ClientSoundMgr()->ResumeSounds() : LT_ERROR;
    }

    LTRESULT SetReverbProperties(ReverbProperties *pReverbProperties)
    {
        if (!pReverbProperties || !SoundMgr()) return LT_ERROR;
        return ClientSoundMgr()->SetReverbProperties(pReverbProperties);
    }

    LTRESULT InitSound(InitSoundInfo *pSoundInfo)
    {
        if (!pSoundInfo || !SoundMgr()) return LT_ERROR;
        return ClientSoundMgr()->InitSound(pSoundInfo);
    }

    LTRESULT ReleaseSound3DProviderList(Sound3DProvider *pList)
    {
        return SoundMgr() ? ClientSoundMgr()->ReleaseSound3DProviderList(pList) : LT_ERROR;
    }

    //! Pointer to reference.
    LTRESULT GetSoundDuration(HLTSOUND hSound, LTFLOAT *pDuration)
    {
        if (!pDuration || !SoundMgr()) return LT_ERROR;
        return SoundMgr()->GetSoundDuration(hSound, *pDuration);
    }

    /*!
        LT2's client form takes only the PlaySoundInfo. The handle Jupiter
        returns is written to its m_hSound, where LT2's callers read it.
    */
    LTRESULT PlaySound(PlaySoundInfo *pPlaySoundInfo)
    {
        if (!pPlaySoundInfo || !SoundMgr()) return LT_ERROR;

        HLTSOUND hResult = NULL;
        LTRESULT nResult = SoundMgr()->PlaySound(pPlaySoundInfo, hResult);

        pPlaySoundInfo->m_hSound = hResult;
        return nResult;
    }

    /*!
        False for Jupiter's bTeleport, because LT2's listener moves were always
        continuous.
    */
    LTRESULT SetListener(LTBOOL bListenerInClient, LTVector *pPos, LTRotation *pRot)
    {
        if (!SoundMgr()) return LT_ERROR;
        return ClientSoundMgr()->SetListener(bListenerInClient != LTFALSE, pPos, pRot, false);
    }

    /*!
        Zero for Jupiter's uiMax3DVoices, a minimum that filters providers,
        because LT2's enumeration had no minimum.
    */
    LTRESULT GetSound3DProviderLists(Sound3DProvider *&pList, LTBOOL bVerify)
    {
        if (!SoundMgr()) return LT_ERROR;
        return ClientSoundMgr()->GetSound3DProviderLists(pList, bVerify != LTFALSE, 0);
    }

    //! Jupiter's name for it is SetVolume
    void SetSoundVolume(uint16 nVolume)
    {
        if (SoundMgr())
            ClientSoundMgr()->SetVolume(nVolume);
    }

    /* ====================================================================== *
        SERVER CONSOLE VARIABLES

        Jupiter spells them GetSConValue*. The string form needs a rotating
        buffer, because LT2 returns a char* and Jupiter fills a caller's.
     * ====================================================================== */

    //! const char* where LT2 has char*, because NOLF passes string literals
    float GetServerConVarValueFloat(const char *pName)
    {
        float fVal = 0.0f;
        if (pName && GetSConValueFloat(pName, fVal) == LT_OK)
            return fVal;
        return 0.0f;
    }

    //! Defined in lt2_client.cpp, beside the rotating buffer
    char* GetServerConVarValueString(const char *pName);

    /* ====================================================================== *
        MODEL NODES

        Jupiter has these on ILTModel as GetNextNode and GetNodeName.
     * ====================================================================== */

    LTRESULT GetNextModelNode(HOBJECT hObj, HMODELNODE hNode, HMODELNODE *pNext)
    {
        if (!pNext || !GetModelLT()) return LT_ERROR;
        return GetModelLT()->GetNextNode(hObj, hNode, *pNext);
    }

    LTRESULT GetModelNodeName(HOBJECT hObj, HMODELNODE hNode, char *pName, uint32 nMaxLen)
    {
        if (!pName || !GetModelLT()) return LT_ERROR;
        return GetModelLT()->GetNodeName(hObj, hNode, pName, nMaxLen);
    }

    /*!
        One LT2 call that is two Jupiter calls. LT2 clears by passing nulls,
        and Jupiter's RemoveNodeControlFn needs what was installed, so
        lt2_client.cpp remembers it per object. Without that a cleared
        controller would go on being called.
    */
    LTRESULT ModelNodeControl(HOBJECT hObj, NodeControlFn fn, void *pUserData);

    /* ====================================================================== *
        PARTICLES

        LT2 had accessors; Jupiter exposes LTParticle's fields directly.
     * ====================================================================== */

    void GetParticlePos(HLOCALOBJ, LTParticle *pParticle, LTVector *pPos)
    {
        if (!pPos) return;
        if (!pParticle) { pPos->Init(); return; }
        *pPos = pParticle->m_Pos;
    }

    void SetParticlePos(HLOCALOBJ, LTParticle *pParticle, LTVector *pPos)
    {
        if (!pParticle || !pPos) return;
        pParticle->m_Pos = *pPos;
    }

    void GetParticleLifetime(HLOCALOBJ, LTParticle *pParticle, float &fLifetime)
    {
        fLifetime = pParticle ? pParticle->m_Lifetime : 0.0f;
    }

    void GetParticleTotalLifetime(HLOCALOBJ, LTParticle *pParticle, float &fTotal)
    {
        fTotal = pParticle ? pParticle->m_TotalLifetime : 0.0f;
    }

    /* ====================================================================== *
        SCREEN AND RENDER MODE

        Three function pointer members whose arity changed. Each is declared
        here as a member function, which hides the inherited data member, so
        the base's version is reached by qualifying it.
     * ====================================================================== */

    /*!
        LT2 declared ClearScreen's color with a default argument on a function
        pointer, which only MSVC 6 accepted, so NOLF's two argument calls land
        here. Jupiter's null color means the flags decide, as LT2's did.
    */
    LTRESULT ClearScreen(LTRect *pClearRect, uint32 flags)
    {
        return ILTClient::ClearScreen(pClearRect, flags, NULL);
    }

    /*!
        ClearScreen with LT2's color, which AVP2 passes. LT2.5 read it as 0 to
        255 per channel, so it maps onto LTRGB, clamped.
    */
    LTRESULT ClearScreen(LTRect *pClearRect, uint32 flags, LTVector *vColor)
    {
        if (!vColor)
            return ILTClient::ClearScreen(pClearRect, flags, NULL);

        LTRGB rgb;
        rgb.r = (uint8)LTCLAMP(vColor->x, 0.0f, 255.0f);
        rgb.g = (uint8)LTCLAMP(vColor->y, 0.0f, 255.0f);
        rgb.b = (uint8)LTCLAMP(vColor->z, 0.0f, 255.0f);
        rgb.a = 0xFF;
        return ILTClient::ClearScreen(pClearRect, flags, &rgb);
    }

    /*!
        END3D_CANDRAWCONSOLE, because Jupiter draws the console from End3D
        where LT2 asked for it on FlipScreen. NOLF2 passes it at every End3D.
    */
    LTRESULT End3D()
    {
        return ILTClient::End3D(END3D_CANDRAWCONSOLE);
    }

    /*!
        Jupiter's window name comes from LT2_WINDOW_TITLE, which a game defines
        before including this header: a macro, because the window is created
        during the first SetRenderMode. Not GAME_NAME, which in NOLF and AVP2
        names the save game INI section. Undefined is NULL, the engine default.
    */
#ifndef LT2_WINDOW_TITLE
#define LT2_WINDOW_TITLE NULL
#endif
    LTRESULT SetRenderMode(RMode *pMode)
    {
        return ILTClient::SetRenderMode(pMode, LT2_WINDOW_TITLE);
    }

    /* ====================================================================== *
        THE REST
     * ====================================================================== */

    //! Pointers to references; Jupiter keeps this on ILTCommon.
    LTRESULT GetAttachments(HLOCALOBJ hObj, HLOCALOBJ *inList, uint32 inListSize,
                            uint32 *outListSize, uint32 *outNumAttachments)
    {
        if (!outListSize || !outNumAttachments || !Common()) return LT_ERROR;
        return Common()->GetAttachments(hObj, inList, inListSize,
                                        *outListSize, *outNumAttachments);
    }

    /*!
        Fits a polygrid to a box, whose half extents are Jupiter's object dims.
        Both out parameters are written, because PolyGridFX passes them to
        SetObjectPos and SetObjectScale: the center as LT2 gives it, and a
        scale of 1, because Jupiter sizes a polygrid from its dims.
    */
    LTRESULT FitPolyGrid(HLOCALOBJ hObj, LTVector *pMin, LTVector *pMax,
                         LTVector *pPos, LTVector *pScale)
    {
        if (!hObj || !pMin || !pMax) return LT_ERROR;

        LTVector vDims;
        vDims.x = (pMax->x - pMin->x) * 0.5f;
        vDims.y = (pMax->y - pMin->y) * 0.5f;
        vDims.z = (pMax->z - pMin->z) * 0.5f;

        if (vDims.x <= 0.0f || vDims.z <= 0.0f)
            return LT_ERROR;

        if (pPos)
        {
            pPos->x = (pMin->x + pMax->x) * 0.5f;
            pPos->y = (pMin->y + pMax->y) * 0.5f;
            pPos->z = (pMin->z + pMax->z) * 0.5f;
        }
        if (pScale)
            pScale->x = pScale->y = pScale->z = 1.0f;

        if (!Physics()) return LT_ERROR;
        return Physics()->SetObjectDims(hObj, &vDims, 0);
    }

    /* ---------------------------------------------------------------------- *
        Calls Jupiter dropped. The ones with nothing to forward to do nothing,
        and each is defined because each is called.
     * ---------------------------------------------------------------------- */

    /*!
        The sky pan, forwarded unchanged: LT 2.5 stores the four values as
        given and computes u = (worldX + xOffset) / (xScale * texWidth), as the
        engine does for LT1.
    */
    LTRESULT SetGlobalPanTexture(uint32 index, const char *pFilename)
    {
        return ILTClient::SetGlobalPanTexture(index, pFilename);
    }

    LTRESULT SetGlobalPanInfo(uint32 index, float xOffset, float zOffset,
                              float xScale, float zScale)
    {
        return ILTClient::SetGlobalPanInfo(index, xOffset, zOffset, xScale, zScale);
    }

    /*!
        LT2's global ambient floor, which Jupiter has no equivalent for.
        SetGlobalLightConvertToAmbient is a different quantity: it moves
        directional light to ambient, and LT2's value would flatten model
        lighting.
    */
    LTRESULT SetAmbientLight(float /*light*/)
    {
        return LT_OK;
    }

    /*!
        Reads a world file's info string without loading the world, which
        Jupiter cannot do. LT_NOTFOUND, which NOLF's GetWorldName handles.
    */
    LTRESULT GetWorldInfoString(char * /*pFilename*/, char *pInfoString,
                                uint32 /*maxLen*/, uint32 *pActualLen)
    {
        if (pInfoString)  pInfoString[0] = '\0';
        if (pActualLen)  *pActualLen = 0;
        return LT_NOTFOUND;
    }

    /*!
        LT2's console tokenizer, which Jupiter dropped from ILTClient. ConParse
        keeps its position private where LT2 hands it back for the caller to
        loop, so it cannot be rebuilt and this answers no tokens.
    */
    int Parse(char * /*pCommand*/, char ** /*pNewCommandPos*/, char * /*argBuffer*/,
              const char ** /*argPointers*/, int *nArgs)
    {
        if (nArgs) *nArgs = 0;
        return 0;
    }

    //! LT2's model cache purge. Jupiter manages the cache itself, and the call
    //! was a hint.
    LTRESULT FreeUnusedModels()
    {
        return LT_OK;
    }
};


//! The accessor game code reaches CLTClient through, one cast (lt2_csbase.h)
inline CLTClient* LT2Compat_Client(ILTClient* pClient)
{
    return static_cast<CLTClient*>(pClient);
}

/* ========================================================================== *
    REACHING CLTClient FROM g_pLTClient

    The client twin of the macro in lt2_server.h, which says why it is a
    macro. Game code must not name a parameter or an extern after
    g_pLTClient, and assigns it through LT2Compat_SetClient().
 * ========================================================================== */

#ifndef __ICLIENTSHELL_H__
#include "iclientshell.h"
#endif

//! Assigns the engine's client pointer, as LT2Compat_SetServer does
inline void LT2Compat_SetClient(ILTClient* pClient)
{
    g_pLTClient = pClient;
}

/*!
    A named form, so the macro can be put back after an #undef.
    SETUP_CLIENTSHELL() defines g_pLTClient, and the macro would turn that
    definition into a cast, so its one site does

        #undef g_pLTClient
        SETUP_CLIENTSHELL();
        #define g_pLTClient LT2COMPAT_CLIENT_PTR

    The expansion does not recurse, because a macro is not expanded again
    inside its own replacement.
*/
#define LT2COMPAT_CLIENT_PTR (static_cast<CLTClient*>(g_pLTClient))
#define g_pLTClient LT2COMPAT_CLIENT_PTR

#endif // __LT2_CLIENT_H__
