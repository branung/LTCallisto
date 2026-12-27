/*!
    lt2_types.h: the few LithTech 2.x spellings Jupiter dropped.
    LT2 already uses Jupiter's types (LTBOOL, uint32, LTVector, LTRESULT). What is left is the message handles,
    which Jupiter split in two, the naggle flags it removed, and a few values that changed width.
*/

#ifndef __LT2_TYPES_H__
#define __LT2_TYPES_H__

#ifndef __LTBASEDEFS_H__
#include "ltbasedefs.h"
#endif

#ifndef __ILTMESSAGE_H__
#include "iltmessage.h"
#endif


/* ========================================================================== *
    Message handles. LT2 typedefs both to one ILTMessage*; Jupiter splits it into ILTMessage_Read and
    ILTMessage_Write. The handles are the engine's own types, so the buffers handed to MID_SAVEOBJECT and
    MID_LOADOBJECT cast without adaptation and every Save(HMESSAGEWRITE) and Load(HMESSAGEREAD) compiles.
    Code that relied on the two being one type won't compile.
 * ========================================================================== */

typedef ILTMessage_Write*   HMESSAGEWRITE;
typedef ILTMessage_Read*    HMESSAGEREAD;


/* ========================================================================== *
    Message flags

    LT2 ltcodes.h                 Jupiter ltcodes.h
    ---------------------------   ----------------------------
    MESSAGE_NAGGLE      (1<<0)    MESSAGE_GUARANTEED  (1<<0)
    MESSAGE_NAGGLEFAST  (1<<1)
    MESSAGE_NOTHROTTLE  (1<<6)
    MESSAGE_GUARANTEED  (1<<7)

    MESSAGE_GUARANTEED isn't redefined, so game code gets Jupiter's bit; LT2's value would make every send unguaranteed.
    The naggle flags are 0, because LT2's (1<<0) is Jupiter's MESSAGE_GUARANTEED. Jupiter doesn't batch messages,
    so dropping them costs bandwidth, not correctness.
 * ========================================================================== */

#ifndef MESSAGE_NAGGLE
#define MESSAGE_NAGGLE      0
#endif

#ifndef MESSAGE_NAGGLEFAST
#define MESSAGE_NAGGLEFAST  0
#endif

#ifndef MESSAGE_NOTHROTTLE
#define MESSAGE_NOTHROTTLE  0
#endif


/* ========================================================================== *
    ForceUpdate: Jupiter has no such struct or message, so NOLF's handler compiles and never runs.
    Both fields are kept, because game code reads them.
 * ========================================================================== */

#ifndef MAX_FORCEUPDATE_OBJECTS
#define MAX_FORCEUPDATE_OBJECTS 64
#endif

struct ForceUpdate
{
    HOBJECT* m_Objects;     //!< MAX_FORCEUPDATE_OBJECTS large
    uint32   m_nObjects;
};


/* ========================================================================== *
    LTVector::Equals(v, variance), which Jupiter's TVector3 lacks.
    An absolute difference per component against the tolerance, as in LT2, not a distance test.
 * ========================================================================== */

inline LTBOOL LT2Compat_VecEquals(const LTVector& a, const LTVector& b,
                                  float variance = 0.0f)
{
    return (((a.x - b.x) < 0 ? b.x - a.x : a.x - b.x) <= variance &&
            ((a.y - b.y) < 0 ? b.y - a.y : a.y - b.y) <= variance &&
            ((a.z - b.z) < 0 ? b.z - a.z : a.z - b.z) <= variance)
           ? LTTRUE : LTFALSE;
}


/* ========================================================================== *
    Jupiter's HPOLY is a struct of world index and polygon index, 64 bits where LT2's was 32.
    A round trip through a DWORD loses half the handle. NOLF sends one in its own client update,
    so both halves read and write it through this pair, world index first.
 * ========================================================================== */

inline void LT2Compat_WriteHPoly(HMESSAGEWRITE hWrite, HPOLY hPoly)
{
    if (!hWrite) return;
    hWrite->Writeuint32(hPoly.m_nWorldIndex);
    hWrite->Writeuint32(hPoly.m_nPolyIndex);
}

inline HPOLY LT2Compat_ReadHPoly(HMESSAGEREAD hRead)
{
    if (!hRead) return INVALID_HPOLY;
    uint32 nWorld = hRead->Readuint32();
    uint32 nPoly  = hRead->Readuint32();
    return HPOLY(nWorld, nPoly);
}

/* ==========================================================================
    A pointer sent through a message. NOLF's MID_TRIGGER carries the trigger string's address, written as a DWORD.
    That works inside one process, but a 64-bit pointer loses its top half in a DWORD, so both ends send 64 bits.
    The writers and readers have to change together, which is why the pair lives here.
 * ========================================================================== */

inline void LT2Compat_WritePointer(HMESSAGEWRITE hWrite, const void* pValue)
{
    if (!hWrite) return;
    uint64 nValue = (uint64)(uintptr_t)pValue;
    hWrite->Writeuint32((uint32)(nValue & 0xFFFFFFFFu));
    hWrite->Writeuint32((uint32)(nValue >> 32));
}

// LT2Compat_ReadPointer is in lt2_message.h, because it ends with the rewind at the end of a message


/* ==========================================================================
    Taking the address of a temporary, as in SetVelocity(m_hObject, &LTVector(0,0,0)).
    MSVC accepts it and GCC and Clang reject it. LT2_TEMP spells it portably: the temporary lives
    to the end of the full expression, as it did under MSVC. Don't use it on a value that already has a name.
 * ========================================================================== */

template <class T>
inline T* LT2_TEMP(T&& cValue) { return &cValue; }

#endif // __LT2_TYPES_H__
