/*!
    lt2_model.h: CLTModel, LT2's animation tracker API on top of Jupiter's.

    LT2 names a tracker by pointer, Jupiter by its object and a small ID. Each method recovers the object from the
    tracker, because the call site's m_hObject isn't always the object the tracker animates.

    The tracker's ModelInstance* is cast to HOBJECT. This relies on ModelInstance deriving from LTObject as its single
    first base, which the SDK doesn't promise and no assert can see. If it breaks, animations land on the wrong object;
    add an accessor to LTAnimTracker then.
*/

#ifndef __LT2_MODEL_H__
#define __LT2_MODEL_H__

#ifndef __ILTMODEL_H__
#include "iltmodel.h"
#endif

#ifndef __LTANIMTRACKER_H__
#include "ltanimtracker.h"
#endif

#ifndef __LT2_TYPES_H__
#include "lt2_types.h"
#endif

#include <map>
#include <utility>


class CLTModel : public ILTModel
{
public:

    /*!
        The tracker's own object, resting on the layout in the header comment.
        NULL for a tracker with no instance, which every method below turns into LT_ERROR.
    */
    static HOBJECT TrackerObject(LTAnimTracker *pTracker)
    {
        if (!pTracker)
            return NULL;
        return reinterpret_cast<HOBJECT>(pTracker->GetModelInstance());
    }

    static ANIMTRACKERID TrackerID(LTAnimTracker *pTracker)
    {
        return pTracker ? pTracker->m_ID : MAIN_TRACKER;
    }

    // Each recovers the object and forwards to Jupiter's (HOBJECT, ANIMTRACKERID, ...) form.
    // Written out, so a signature can be corrected one at a time.

#define LT2_TRACKER_GUARD(pTracker)                     \
    HOBJECT hObj__ = TrackerObject(pTracker);           \
    if (!hObj__) return LT_ERROR

    LTRESULT GetCurAnim(LTAnimTracker *pTracker, HMODELANIM &hAnim)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->GetCurAnim(hObj__, TrackerID(pTracker), hAnim);
    }

    LTRESULT SetCurAnim(LTAnimTracker *pTracker, HMODELANIM hAnim)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->SetCurAnim(hObj__, TrackerID(pTracker), hAnim);
    }

    LTRESULT GetWeightSet(LTAnimTracker *pTracker, HMODELWEIGHTSET &hSet)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->GetWeightSet(hObj__, TrackerID(pTracker), hSet);
    }

    LTRESULT SetWeightSet(LTAnimTracker *pTracker, HMODELWEIGHTSET hSet)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->SetWeightSet(hObj__, TrackerID(pTracker), hSet);
    }

    //! GetLooping and GetPlaying return the answer, with no out parameter, in both eras.
    //! LTBOOL arguments convert to Jupiter's bool.
    LTRESULT GetLooping(LTAnimTracker *pTracker)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->GetLooping(hObj__, TrackerID(pTracker));
    }

    LTRESULT SetLooping(LTAnimTracker *pTracker, LTBOOL bLooping)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->SetLooping(hObj__, TrackerID(pTracker), bLooping != LTFALSE);
    }

    LTRESULT GetPlaying(LTAnimTracker *pTracker)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->GetPlaying(hObj__, TrackerID(pTracker));
    }

    LTRESULT SetPlaying(LTAnimTracker *pTracker, LTBOOL bPlaying)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->SetPlaying(hObj__, TrackerID(pTracker), bPlaying != LTFALSE);
    }

    LTRESULT ResetAnim(LTAnimTracker *pTracker)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->ResetAnim(hObj__, TrackerID(pTracker));
    }

    LTRESULT GetCurAnimLength(LTAnimTracker *pTracker, uint32 &length)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->GetCurAnimLength(hObj__, TrackerID(pTracker), length);
    }

    LTRESULT GetCurAnimTime(LTAnimTracker *pTracker, uint32 &curTime)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->GetCurAnimTime(hObj__, TrackerID(pTracker), curTime);
    }

    LTRESULT SetCurAnimTime(LTAnimTracker *pTracker, uint32 curTime)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->SetCurAnimTime(hObj__, TrackerID(pTracker), curTime);
    }

    /*!
        SetTimeScale: LT2.5 only. The scale is a ratio of two integers quantized against 100000,
        as in AVP2's engine, and that ratio goes to Jupiter's SetAnimRate.
    */
    LTRESULT SetTimeScale(LTAnimTracker *pTracker, float fTimeScale)
    {
        LT2_TRACKER_GUARD(pTracker);
        uint32 nNum, nDenom;
        if (fTimeScale < 1.0f)      { nNum = (uint32)(fTimeScale * 100000.0f); nDenom = 100000; }
        else if (fTimeScale > 1.0f) { nNum = 100000; nDenom = (uint32)(100000.0f / fTimeScale); }
        else                        { nNum = 1; nDenom = 1; }
        if (!nDenom) return LT_INVALIDPARAMS;   // LT2.5 would divide by zero on read
        return static_cast<ILTModel*>(this)->SetAnimRate(hObj__, TrackerID(pTracker),
                                                         (float)nNum / (float)nDenom);
    }

    /*!
        SetAllowTransition: LT2.5 only, not bridged, because Jupiter's tracker can't stop one transition.
        Answers LT_UNSUPPORTED so the call isn't silently ignored; AVP2's cut moves still blend.
    */
    LTRESULT SetAllowTransition(LTAnimTracker *pTracker, LTBOOL)
    {
        LT2_TRACKER_GUARD(pTracker);
        (void)hObj__;
        return LT_UNSUPPORTED;
    }

    /*!
        SetNormalize: LT2.5 only, not bridged, because Jupiter's AnimTimeRef has no normalize flag.
        Answers LT_UNSUPPORTED.
    */
    LTRESULT SetNormalize(LTAnimTracker *pTracker, LTBOOL)
    {
        LT2_TRACKER_GUARD(pTracker);
        (void)hObj__;
        return LT_UNSUPPORTED;
    }

    /*!
        WriteTracker and ReadTracker: LT2.5's save of one tracker, field for field at LT2.5's widths:
        anim (16), time (32), weight set (32), time scale ratio (32, 32), allow transition (8), flags (16).
        Allow transition is written as 1 and the ratio is quantized as in SetTimeScale.
        The flags are AT_PLAYING (1<<0) and AT_LOOPING (1<<1), the same in both engines.
    */
    LTRESULT WriteTracker(LTAnimTracker *pTracker, HMESSAGEWRITE hWrite)
    {
        LT2_TRACKER_GUARD(pTracker);
        if (!hWrite) return LT_ERROR;
        ILTModel *pModel = static_cast<ILTModel*>(this);
        const ANIMTRACKERID id = TrackerID(pTracker);
        HMODELANIM hAnim = 0;      pModel->GetCurAnim(hObj__, id, hAnim);
        uint32 nTime = 0;          pModel->GetCurAnimTime(hObj__, id, nTime);
        HMODELWEIGHTSET hSet = 0;  pModel->GetWeightSet(hObj__, id, hSet);
        float fRate = 1.0f;        pModel->GetAnimRate(hObj__, id, fRate);
        uint32 nNum = 1, nDenom = 1;
        if (fRate < 1.0f)      { nNum = (uint32)(fRate * 100000.0f); nDenom = 100000; }
        else if (fRate > 1.0f) { nNum = 100000; nDenom = (uint32)(100000.0f / fRate); }
        uint16 nFlags = 0;
        if (pModel->GetPlaying(hObj__, id) == LT_YES) nFlags |= (1 << 0);
        if (pModel->GetLooping(hObj__, id) == LT_YES) nFlags |= (1 << 1);
        hWrite->Writeuint16((uint16)hAnim);
        hWrite->Writeuint32(nTime);
        hWrite->Writeuint32((uint32)hSet);
        hWrite->Writeuint32(nNum);
        hWrite->Writeuint32(nDenom);
        hWrite->Writeuint8(1);
        hWrite->Writeuint16(nFlags);
        return LT_OK;
    }

    LTRESULT ReadTracker(LTAnimTracker *pTracker, HMESSAGEREAD hRead)
    {
        LT2_TRACKER_GUARD(pTracker);
        if (!hRead) return LT_ERROR;
        ILTModel *pModel = static_cast<ILTModel*>(this);
        const ANIMTRACKERID id = TrackerID(pTracker);
        uint16 nAnim   = hRead->Readuint16();
        uint32 nTime   = hRead->Readuint32();
        uint32 nSet    = hRead->Readuint32();
        uint32 nNum    = hRead->Readuint32();
        uint32 nDenom  = hRead->Readuint32();
        hRead->Readuint8();                     // allow transition, not Jupiter state
        uint16 nFlags  = hRead->Readuint16();
        // LT2.5's order: weight set, anim, time, ratio (zeroes read as 1), flags
        pModel->SetWeightSet(hObj__, id, (HMODELWEIGHTSET)nSet);
        pModel->SetCurAnim(hObj__, id, (HMODELANIM)nAnim);
        pModel->SetCurAnimTime(hObj__, id, nTime);
        if (!nNum) nNum = 1;
        if (!nDenom) nDenom = 1;
        pModel->SetAnimRate(hObj__, id, (float)nNum / (float)nDenom);
        pModel->SetPlaying(hObj__, id, (nFlags & (1 << 0)) != 0);
        pModel->SetLooping(hObj__, id, (nFlags & (1 << 1)) != 0);
        return LT_OK;
    }

    //! LT2 passed an LTBOOL&, Jupiter a bool&
    LTRESULT GetPieceHideStatus(HOBJECT hObj, HMODELPIECE hPiece, LTBOOL &bHidden)
    {
        bool b = false;
        LTRESULT nResult = static_cast<ILTModel*>(this)->GetPieceHideStatus(hObj, hPiece, b);
        bHidden = b ? LTTRUE : LTFALSE;
        return nResult;
    }
    using ILTModel::GetPieceHideStatus;

    LTRESULT GetPlaybackState(LTAnimTracker *pTracker, uint32 &flags)
    {
        LT2_TRACKER_GUARD(pTracker);
        return static_cast<ILTModel*>(this)->GetPlaybackState(hObj__, TrackerID(pTracker), flags);
    }

    /*!
        AddTracker: LT2 hands the engine a tracker the caller owns; Jupiter allocates its own and names it by ID.
        The ID is minted here by probing for LT_ALREADYEXISTS, because the caller's m_ID is uninitialized.
        The object and the ID are written back into the caller's tracker, so later calls resolve to the engine's.
    */
    LTRESULT AddTracker(HOBJECT hObj, LTAnimTracker *pTracker)
    {
        if (!hObj || !pTracker) return LT_ERROR;

        // LT2 answers LT_ALREADYEXISTS for a tracker the model already has, and leaves it as it is.
        // The engine is asked too, because a model change drops its trackers and an object's address can be used again.
        HOBJECT hBound;
        ANIMTRACKERID nBound;
        HMODELWEIGHTSET hSetBound;
        if (BoundTracker(pTracker, hBound, nBound) && hBound == hObj && nBound != MAIN_TRACKER &&
            static_cast<ILTModel*>(this)->GetWeightSet(hObj, nBound, hSetBound) == LT_OK)
            return LT_ALREADYEXISTS;

        for (uint32 nId = 0; nId < MAX_TRACKERS_PER_MODEL; ++nId)
        {
            const ANIMTRACKERID id = (ANIMTRACKERID)nId;
            if (id == MAIN_TRACKER) continue;

            LTRESULT nResult = static_cast<ILTModel*>(this)->AddTracker(hObj, id);
            if (nResult == LT_ALREADYEXISTS) continue;
            if (nResult != LT_OK) return nResult;

            pTracker->m_ID = id;
            // TrackerObject() casts this back to an HOBJECT
            pTracker->SetModelInstance(reinterpret_cast<ModelInstance *>(hObj));
            // LT2 starts a tracker on no weight set; Jupiter's comes from a bank that keeps the previous one's
            static_cast<ILTModel*>(this)->SetWeightSet(hObj, id, INVALID_MODEL_WEIGHTSET);
            AddedTrackers()[std::make_pair(hObj, id)] = pTracker;
            return LT_OK;
        }

        return LT_OVERFLOW;
    }

    LTRESULT RemoveTracker(HOBJECT hObj, LTAnimTracker *pTracker)
    {
        if (!hObj || !pTracker) return LT_ERROR;

        // LT2 answers LT_NOTFOUND for a tracker the model doesn't have. One not yet added holds whatever its memory
        // held, so removing by its ID could take another tracker away. NOLF removes the player's recoil tracker
        // before adding it, and losing the upper body tracker that way kept the player from crouching.
        HOBJECT hBound;
        ANIMTRACKERID nBound;
        if (!BoundTracker(pTracker, hBound, nBound) || hBound != hObj)
            return LT_NOTFOUND;

        AddedTrackers().erase(std::make_pair(hObj, nBound));
        return static_cast<ILTModel*>(this)->RemoveTracker(hObj, nBound);
    }

    /*!
        Whether a game tracker names an engine tracker: true, with its object and id, for a GetMainTracker
        token or a tracker AddTracker bound. A tracker not yet added holds whatever its memory held,
        so its fields are compared, never followed.
    */
    static bool BoundTracker(LTAnimTracker *pTracker, HOBJECT &hObj, ANIMTRACKERID &nID)
    {
        if (!pTracker)
            return false;
        hObj = TrackerObject(pTracker);
        nID = TrackerID(pTracker);
        const std::pair<HOBJECT, ANIMTRACKERID> key(hObj, nID);
        std::map<std::pair<HOBJECT, ANIMTRACKERID>, LTAnimTracker *>::iterator itA = AddedTrackers().find(key);
        if (itA != AddedTrackers().end() && itA->second == pTracker)
            return true;
        std::map<std::pair<HOBJECT, ANIMTRACKERID>, LTAnimTracker>::iterator itT = Tokens().find(key);
        return itT != Tokens().end() && &itT->second == pTracker;
    }

    //! The caller's tracker that AddTracker bound to the engine's tracker (hObj, id), or NULL.
    //! MM9's client maps a fired model key's tracker back to the pointer the game holds.
    static LTAnimTracker *FindAddedTracker(HOBJECT hObj, ANIMTRACKERID nID)
    {
        std::map<std::pair<HOBJECT, ANIMTRACKERID>, LTAnimTracker *> &m = AddedTrackers();
        std::map<std::pair<HOBJECT, ANIMTRACKERID>, LTAnimTracker *>::iterator it =
            m.find(std::make_pair(hObj, nID));
        return it == m.end() ? NULL : it->second;
    }

    /*!
        GetMainTracker: LT2 hands back a pointer, Jupiter an ID. Game code only passes the pointer back into
        another ILTModel call, so this returns a token: a tracker this class owns, carrying the object and the id.
        There is one stable token per (object, id), because AVP2 keeps a character's main tracker for its whole life.
    */
    LTRESULT GetMainTracker(HOBJECT hModel, LTAnimTracker* &pTracker)
    {
        pTracker = NULL;
        if (!hModel)
            return LT_ERROR;

        ANIMTRACKERID nID = MAIN_TRACKER;
        LTRESULT nResult = static_cast<ILTModel*>(this)->GetMainTracker(hModel, nID);
        if (nResult != LT_OK)
            return nResult;

        pTracker = MakeToken(hModel, nID);
        return LT_OK;
    }

private:

    static std::map<std::pair<HOBJECT, ANIMTRACKERID>, LTAnimTracker *> &AddedTrackers()
    {
        static std::map<std::pair<HOBJECT, ANIMTRACKERID>, LTAnimTracker *> s_Added;
        return s_Added;
    }

    static std::map<std::pair<HOBJECT, ANIMTRACKERID>, LTAnimTracker> &Tokens()
    {
        static std::map<std::pair<HOBJECT, ANIMTRACKERID>, LTAnimTracker> s_Tokens;
        return s_Tokens;
    }

    static LTAnimTracker* MakeToken(HOBJECT hModel, ANIMTRACKERID nID)
    {
        // std::map nodes never move, so a token's address is stable while the module is loaded
        LTAnimTracker* p = &Tokens()[std::make_pair(hModel, nID)];

        // The inverse of TrackerObject's cast, resting on the same layout
        p->SetModelInstance(reinterpret_cast<ModelInstance*>(hModel));
        p->m_ID = nID;
        return p;
    }

public:

    /* ====================================================================== *
        Two LT2.5 queries Jupiter has no data for
     * ====================================================================== */

    /*!
        GetModelLighting: LT2.5 answered the mean vertex light from the model's last draw, which Jupiter
        doesn't keep. The vector is left untouched, so AVP2's callers keep (-1,-1,-1) and the AI estimates
        the light at the point instead.
    */
    LTRESULT GetModelLighting(HOBJECT, LTVector &)
    {
        return LT_UNSUPPORTED;
    }

    //! LT2.5's ray against model query, declared so AVP2's code that fills and reads it compiles
    struct LTRayResult {
        // Input
        LTVector m_vOrigin, m_vDir;
        LTFLOAT m_fMinDist, m_fMaxDist;
        // Output
        LTBOOL m_bIntersect;
        LTVector m_vNormal;
        LTFLOAT m_fDistance;
        HMODELPIECE m_nPiece;
    };

    /*!
        IntersectRays: LT2.5 tested rays against a model's skinned triangles, which Jupiter never had.
        Every ray answers no hit, so AVP2's Predator laser sight passes through characters to what lies behind.
    */
    LTRESULT IntersectRays(HOBJECT, const LTVector &, int32, HMODELPIECE *, uint32,
                           LTRayResult *aRays, uint32 nRayCount)
    {
        for (uint32 i = 0; aRays && i < nRayCount; ++i)
            aRays[i].m_bIntersect = LTFALSE;
        return LT_UNSUPPORTED;
    }

#undef LT2_TRACKER_GUARD
};


//! The accessor game code reaches CLTModel through, with one deliberate cast
inline CLTModel* LT2Compat_Model(ILTModel* pModel)
{
    return static_cast<CLTModel*>(pModel);
}

#endif // __LT2_MODEL_H__
