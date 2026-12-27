/*!
    lt2_csbase.h: the message reading and writing that LT2 put on ILTCSBase,
    shared by the server and client shims.

    LT2 and Jupiter both derive ILTServer and ILTClient from ILTCSBase, so one
    mixin on the base serves both:

        class CLTServer : public CLT2CSBase<ILTServer> { ... };
        class CLTClient : public CLT2CSBase<ILTClient> { ... };

    THE LAYOUT GUARANTEE. A shim derives from the engine interface and adds no
    data members, no virtual functions and no bases, so a pointer to the
    interface is cast to the shim type. Nothing below is virtual or a data
    member, and static_asserts in lt2_server.cpp and lt2_client.cpp hold it.
    The cast is formally undefined, and every mainstream compiler treats it as
    the identity.
*/

#ifndef __LT2_CSBASE_H__
#define __LT2_CSBASE_H__

#ifndef __LT2_MESSAGE_H__
#include "lt2_message.h"
#endif

#ifndef __ILTCOMMON_H__
#include "iltcommon.h"
#endif

// The mixin is instantiated on ILTCSBase below, so the base must be complete
// here whatever was included first
#ifndef __ILTCSBASE_H__
#include "iltcsbase.h"
#endif

#ifndef __ILTMATH_H__
#include "iltmath.h"
#endif

#ifndef __LT2_COMMON_H__
#include "lt2_common.h"
#endif

//! Jupiter's ILTMath through the module's own holder, defined in
//! lt2_server.cpp and lt2_client.cpp because a holder belongs to its module
ILTMath* LT2Compat_MathLT();

// The light animation interface, which Jupiter does not have
#ifndef __LT2_LIGHTANIM_H__
#include "lt2_lightanim.h"
#endif

#ifndef __LT2_MODEL_H__
#include "lt2_model.h"
#endif

/*!
    \param TBase  ILTServer or ILTClient, the Jupiter interface being extended.
*/
template <class TBase>
class CLT2CSBase : public TBase
{
public:

    //! Common(), narrowed to the shim type so LT 2.5's ILTCommon calls resolve.
    //! It hides the engine's virtual accessor and returns the same object.
    CLTCommon* Common() { return LT2Compat_Common(static_cast<TBase*>(this)->Common()); }

    /* -------------------------------------------------------------------- *
        Writing: renames onto ILTMessage_Write, mapped in lt2_message.h
     * -------------------------------------------------------------------- */

    LTRESULT WriteToMessageByte(HMESSAGEWRITE hMessage, uint8 val)
    {
        if (!hMessage) return LT_ERROR;
        hMessage->Writeuint8(val);
        return LT_OK;
    }

    LTRESULT WriteToMessageWord(HMESSAGEWRITE hMessage, uint16 val)
    {
        if (!hMessage) return LT_ERROR;
        hMessage->Writeuint16(val);
        return LT_OK;
    }

    LTRESULT WriteToMessageDWord(HMESSAGEWRITE hMessage, uint32 val)
    {
        if (!hMessage) return LT_ERROR;
        hMessage->Writeuint32(val);
        return LT_OK;
    }

    LTRESULT WriteToMessageFloat(HMESSAGEWRITE hMessage, float val)
    {
        if (!hMessage) return LT_ERROR;
        hMessage->Writefloat(val);
        return LT_OK;
    }

    //! const added to LT2's char*, so a string literal compiles
    LTRESULT WriteToMessageString(HMESSAGEWRITE hMessage, const char *pStr)
    {
        if (!hMessage) return LT_ERROR;
        hMessage->WriteString(pStr ? pStr : "");
        return LT_OK;
    }

    LTRESULT WriteToMessageHString(HMESSAGEWRITE hMessage, HSTRING hString)
    {
        if (!hMessage) return LT_ERROR;
        hMessage->WriteHString(hString);
        return LT_OK;
    }

    LTRESULT WriteToMessageVector(HMESSAGEWRITE hMessage, LTVector *pVal)
    {
        if (!hMessage || !pVal) return LT_ERROR;
        hMessage->WriteLTVector(*pVal);
        return LT_OK;
    }

    //! Lossy in both engines, with the same encoding, in nine bytes
    LTRESULT WriteToMessageCompVector(HMESSAGEWRITE hMessage, LTVector *pVal)
    {
        if (!hMessage || !pVal) return LT_ERROR;
        hMessage->WriteCompLTVector(*pVal);
        return LT_OK;
    }

    /*!
        Six bytes in both engines, at one part in 65536 of the world extent per
        axis. Outside the world extents LT2 wraps and Jupiter clamps to the
        world box; the port keeps the clamp.
    */
    LTRESULT WriteToMessageCompPosition(HMESSAGEWRITE hMessage, LTVector *pVal)
    {
        if (!hMessage || !pVal) return LT_ERROR;
        hMessage->WriteCompPos(*pVal);
        return LT_OK;
    }

    LTRESULT WriteToMessageRotation(HMESSAGEWRITE hMessage, LTRotation *pVal)
    {
        if (!hMessage || !pVal) return LT_ERROR;
        hMessage->WriteLTRotation(*pVal);
        return LT_OK;
    }

    LTRESULT WriteToMessageObject(HMESSAGEWRITE hMessage, HOBJECT hObj)
    {
        if (!hMessage) return LT_ERROR;
        hMessage->WriteObject(hObj);
        return LT_OK;
    }

    //! LT2's entry point for references written during MID_SAVEOBJECT.
    //! Jupiter's WriteObject handles both cases.
    LTRESULT WriteToLoadSaveMessageObject(HMESSAGEWRITE hMessage, HOBJECT hObject)
    {
        return WriteToMessageObject(hMessage, hObject);
    }

    LTRESULT WriteToMessageHMessageRead(HMESSAGEWRITE hMessage,
                                        HMESSAGEREAD hDataMessage)
    {
        if (!hMessage) return LT_ERROR;
        hMessage->WriteMessage(hDataMessage);
        return LT_OK;
    }

    //! Jupiter takes no write handle here, so the inner message is converted
    //! to a read first, as LT2 did internally.
    LTRESULT WriteToMessageHMessageWrite(HMESSAGEWRITE hMessage,
                                         HMESSAGEWRITE hDataMessage)
    {
        if (!hMessage) return LT_ERROR;
        if (!hDataMessage) return LT_OK;
        CLTMsgRef_Read cRead(hDataMessage->Read());
        hMessage->WriteMessage(cRead);
        return LT_OK;
    }

    /* -------------------------------------------------------------------- *
        Reading.
     * -------------------------------------------------------------------- */

    uint8 ReadFromMessageByte(HMESSAGEREAD hMessage)
    {
        if (!hMessage) return (uint8)0;
        uint8 val = hMessage->Readuint8();
        LT2Msg::AfterRead(hMessage);
        return val;
    }

    uint16 ReadFromMessageWord(HMESSAGEREAD hMessage)
    {
        if (!hMessage) return (uint16)0;
        uint16 val = hMessage->Readuint16();
        LT2Msg::AfterRead(hMessage);
        return val;
    }

    uint32 ReadFromMessageDWord(HMESSAGEREAD hMessage)
    {
        if (!hMessage) return (uint32)0;
        uint32 val = hMessage->Readuint32();
        LT2Msg::AfterRead(hMessage);
        return val;
    }

    float ReadFromMessageFloat(HMESSAGEREAD hMessage)
    {
        if (!hMessage) return 0.0f;
        float val = hMessage->Readfloat();
        LT2Msg::AfterRead(hMessage);
        return val;
    }

    HSTRING ReadFromMessageHString(HMESSAGEREAD hMessage)
    {
        if (!hMessage) return NULL;
        HSTRING hStr = hMessage->ReadHString();
        LT2Msg::AfterRead(hMessage);
        return hStr;
    }

    HOBJECT ReadFromMessageObject(HMESSAGEREAD hMessage)
    {
        if (!hMessage) return NULL;
        HOBJECT hObj = hMessage->ReadObject();
        LT2Msg::AfterRead(hMessage);
        return hObj;
    }

    //! LT2 returns object reads during load through an output parameter and an
    //! LTRESULT, unlike ReadFromMessageObject.  Jupiter makes no distinction.
    LTRESULT ReadFromLoadSaveMessageObject(HMESSAGEREAD hMessage, HOBJECT *hObject)
    {
        if (!hObject) return LT_ERROR;
        if (!hMessage) { *hObject = NULL; return LT_ERROR; }
        *hObject = hMessage->ReadObject();
        LT2Msg::AfterRead(hMessage);
        return LT_OK;
    }

    void ReadFromMessageVector(HMESSAGEREAD hMessage, LTVector *pVal)
    {
        if (!pVal) return;
        if (!hMessage) { pVal->Init(); return; }
        *pVal = hMessage->ReadLTVector();
        LT2Msg::AfterRead(hMessage);
    }

    void ReadFromMessageCompVector(HMESSAGEREAD hMessage, LTVector *pVal)
    {
        if (!pVal) return;
        if (!hMessage) { pVal->Init(); return; }
        *pVal = hMessage->ReadCompLTVector();
        LT2Msg::AfterRead(hMessage);
    }

    void ReadFromMessageCompPosition(HMESSAGEREAD hMessage, LTVector *pVal)
    {
        if (!pVal) return;
        if (!hMessage) { pVal->Init(); return; }
        *pVal = hMessage->ReadCompPos();
        LT2Msg::AfterRead(hMessage);
    }

    void ReadFromMessageRotation(HMESSAGEREAD hMessage, LTRotation *pVal)
    {
        if (!pVal) return;
        if (!hMessage) { pVal->Init(); return; }
        *pVal = hMessage->ReadLTRotation();
        LT2Msg::AfterRead(hMessage);
    }

    /* -------------------------------------------------------------------- *
        Nested and detached messages. Jupiter refcounts them, so the shim holds
        the reference LT2's contract implies and drops it on End*.
     * -------------------------------------------------------------------- */

    HMESSAGEREAD ReadFromMessageHMessageRead(HMESSAGEREAD hMessage)
    {
        if (!hMessage) return NULL;
        ILTMessage_Read* pSub = hMessage->ReadMessage();
        if (pSub)
            pSub->IncRef();             //!< matched by EndHMessageRead
        return pSub;
    }

    void EndHMessageRead(HMESSAGEREAD hMessage)
    {
        if (hMessage)
            hMessage->DecRef();
    }

    HMESSAGEWRITE StartHMessageWrite()
    {
        ILTMessage_Write* pMsg = NULL;
        ILTCSBase* pBase = static_cast<ILTCSBase*>(this);
        if (!pBase->Common() || pBase->Common()->CreateMessage(pMsg) != LT_OK || !pMsg)
            return NULL;

        // The caller owns the first reference. Recorded as detached, so an
        // EndMessage on it is recognized as ours and not taken for an engine
        // save buffer.
        pMsg->IncRef();

        CLT2PendingSends::SEntry entry;
        entry.m_pMsg    = pMsg;
        entry.m_eDest   = CLT2PendingSends::eDest_Detached;
        entry.m_hSender = NULL;
        entry.m_hSendTo = NULL;
        entry.m_hClient = NULL;
        entry.m_vPos.Init();
        CLT2PendingSends::Add(entry);

        return pMsg;
    }

    void EndHMessageWrite(HMESSAGEWRITE hMessage)
    {
        if (!hMessage)
            return;
        CLT2PendingSends::SEntry entry;
        if (CLT2PendingSends::Take(hMessage, entry))
            hMessage->DecRef();
    }

    /* -------------------------------------------------------------------- *
        ResetRead, LT2's explicit rewind. lt2_message.h says why the target is
        not simply zero.
     * -------------------------------------------------------------------- */

    void ResetRead(HMESSAGEREAD hRead)
    {
        LT2Msg::ResetRead(hRead);
    }

    /* -------------------------------------------------------------------- *
        GetMathLT. ILTMath is a live Jupiter interface reached through a
        holder, and only LT2's accessor on ILTCSBase is missing, so the shim
        resolves the holder itself.
     * -------------------------------------------------------------------- */

    ILTMath* GetMathLT() { return LT2Compat_MathLT(); }

    /* -------------------------------------------------------------------- *
        GetRotationVectors. The arguments are not in the same order: LT2 takes
        up, right, forward and Jupiter's ILTMath takes right, up, forward.
     * -------------------------------------------------------------------- */

    LTRESULT GetRotationVectors(LTRotation *pRotation, LTVector *pUp,
                                LTVector *pRight, LTVector *pForward)
    {
        if (!pRotation || !pUp || !pRight || !pForward) return LT_ERROR;
        ILTMath* pMath = GetMathLT();
        if (!pMath) return LT_ERROR;
        //                                       right    up     forward
        return pMath->GetRotationVectors(*pRotation, *pRight, *pUp, *pForward);
    }

    //! Same swap, same reason.
    void GetRotationVectorsFromMatrix(LTMatrix *pMat, LTVector *pUp,
                                      LTVector *pRight, LTVector *pForward)
    {
        if (!pMat || !pUp || !pRight || !pForward) return;
        ILTMath* pMath = GetMathLT();
        if (pMath)
            pMath->GetRotationVectorsFromMatrix(*pMat, *pRight, *pUp, *pForward);
    }

    void RotateAroundAxis(LTRotation *pRotation, LTVector *pAxis, float amount)
    {
        if (!pRotation || !pAxis) return;
        ILTMath* pMath = GetMathLT();
        if (pMath)
            pMath->RotateAroundAxis(*pRotation, *pAxis, amount);
    }

    //! Pointer to reference, with the argument order unchanged
    LTRESULT SetupEuler(LTRotation *pRotation, float pitch, float yaw, float roll)
    {
        if (!pRotation) return LT_ERROR;
        ILTMath* pMath = GetMathLT();
        if (!pMath) return LT_ERROR;
        return pMath->SetupEuler(*pRotation, pitch, yaw, roll);
    }

    /*!
        AlignRotation, whose up vector LT2 lets be NULL and Jupiter takes by
        reference. Jupiter's own path replaces a null up reference with
        (0,1,0) before reading it, so passing that vector reproduces it
        exactly. This and the EulerRotates keep LT2's argument order.
    */
    void AlignRotation(LTRotation *pRotation, LTVector *pVector, LTVector *pUp)
    {
        if (!pRotation || !pVector) return;
        ILTMath* pMath = GetMathLT();
        if (!pMath) return;

        LTVector vUp;
        if (pUp)
            vUp = *pUp;
        else
            vUp.Init(0.0f, 1.0f, 0.0f);

        pMath->AlignRotation(*pRotation, *pVector, vUp);
    }

    //! The three Euler rotates, void as LT2 declares them, so no caller reads
    //! a result
    void EulerRotateX(LTRotation *pRotation, float amount)
    {
        if (!pRotation) return;
        ILTMath* pMath = GetMathLT();
        if (pMath) pMath->EulerRotateX(*pRotation, amount);
    }

    void EulerRotateY(LTRotation *pRotation, float amount)
    {
        if (!pRotation) return;
        ILTMath* pMath = GetMathLT();
        if (pMath) pMath->EulerRotateY(*pRotation, amount);
    }

    void EulerRotateZ(LTRotation *pRotation, float amount)
    {
        if (!pRotation) return;
        ILTMath* pMath = GetMathLT();
        if (pMath) pMath->EulerRotateZ(*pRotation, amount);
    }

    /* -------------------------------------------------------------------- *
        Object flags and type. LT2 has these on ILTCSBase or on both
        interfaces, so both halves need them.
     * -------------------------------------------------------------------- */

    /*!
        LT2's obsolete getter with one argument, which NOLF still calls. It
        reads OFT_Flags, because callers test the result against FLAG_SOLID
        and FLAG_GRAVITY.
    */
    uint32   GetObjectFlags(HOBJECT hObj)
    {
        uint32 nFlags = 0;
        if (hObj && this->Common())
            this->Common()->GetObjectFlags(hObj, OFT_Flags, nFlags);
        return nFlags;
    }

    //! LT2's inline returns the value, and Jupiter's ILTCommon fills an
    //! output parameter.
    uint32 GetObjectType(HOBJECT hObj)
    {
        uint32 nType = 0;
        if (hObj && this->Common())
            this->Common()->GetObjectType(hObj, &nType);
        return nType;
    }

    //! Callers test the result against LT_OUTSIDE, not LT_OK
    LTRESULT GetPointStatus(LTVector *pPoint)
    {
        if (!pPoint || !this->Common()) return LT_ERROR;
        return this->Common()->GetPointStatus(pPoint);
    }
    /*!
        LT2's obsolete SetObjectFlags with two arguments, which NOLF still
        calls. It writes the whole OFT_Flags word, because LT2's form means
        "these are now the flags". void, as LT2 declares it.
    */
    void SetObjectFlags(HOBJECT hObj, uint32 nFlags)
    {
        if (hObj && this->Common())
            this->Common()->SetObjectFlags(hObj, OFT_Flags, nFlags, 0xFFFFFFFF);
    }

    //! LT2's form with three arguments writes every bit of the flag type
    LTRESULT SetObjectFlags(HOBJECT hObj, ObjFlagType eType, uint32 nFlags)
    {
        // this-> is needed because Common() comes from a dependent base, which
        // GCC and Clang do not search for an unqualified name.
        if (!hObj || !this->Common()) return LT_ERROR;
        return this->Common()->SetObjectFlags(hObj, eType, nFlags, 0xFFFFFFFF);
    }

    LTRESULT InterpolateRotation(LTRotation *pDest, LTRotation *pRot1,
                                 LTRotation *pRot2, float t)
    {
        ILTMath* pMath = GetMathLT();
        if (!pMath || !pDest || !pRot1 || !pRot2) return LT_ERROR;
        return pMath->InterpolateRotation(*pDest, *pRot1, *pRot2, t);
    }

    //! void, as LT2 returns, so a caller cannot test a result LT2 never gave
    void SetupRotationMatrix(LTMatrix *pMat, LTRotation *pRot)
    {
        ILTMath* pMath = GetMathLT();
        if (pMath && pMat && pRot)
            pMath->SetupRotationMatrix(*pMat, *pRot);
    }

    void SetupRotationFromMatrix(LTRotation *pRot, LTMatrix *pMat)
    {
        ILTMath* pMath = GetMathLT();
        if (pMath && pRot && pMat)
            pMath->SetupRotationFromMatrix(*pRot, *pMat);
    }

    //! Narrowed to the shim type so LT2's tracker overloads resolve
    //! (lt2_model.h)
    CLTModel* GetModelLT() { return LT2Compat_Model(static_cast<ILTCSBase*>(this)->GetModelLT()); }

    //! Never NULL, because NOLF calls through it without checking
    ILTLightAnim* GetLightAnimLT() { return LT2Compat_LightAnimLT(); }
};


/*!
    The mixin applied to ILTCSBase itself, because game code passes ILTCSBase*
    around and calls the message API on it. Those parameters are typed
    CLTCSBase* in the game code.
*/
typedef CLT2CSBase<ILTCSBase> CLTCSBase;


/*!
    Narrows a shimmed server or client pointer to CLTCSBase*. The two are
    sibling instantiations of the mixin, so the compiler will not convert
    them; this goes down to the real ILTCSBase first and then up to the shim
    type, which adds nothing to it.
*/
template <class TBase>
inline CLTCSBase* LT2Compat_CSBase(CLT2CSBase<TBase>* p)
{
    return static_cast<CLTCSBase*>(static_cast<ILTCSBase*>(p));
}

#endif // __LT2_CSBASE_H__
