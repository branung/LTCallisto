// ltsmartlink.h: LT 2.5's LTSmartLink, an HOBJECT that goes null when its object is removed, on Jupiter's LTObjRef

#ifndef __LTSMARTLINK_H__
#define __LTSMARTLINK_H__

#include "iltserver.h"
#include "ltobjref.h"

class LTSmartLink
{
public:
    LTSmartLink(HOBJECT hObject = LTNULL, ILTServer * = LTNULL)
        : m_Ref(hObject), m_bBody(hObject != LTNULL) {}

    LTSmartLink(const LTSmartLink &other)
        : m_Ref(other.m_Ref), m_bBody(other.m_bBody) {}

    HOBJECT GetHOBJECT() const { return (HOBJECT)m_Ref; }

    // As in LT 2.5, true only for a link never set to a live object, not one whose object died.
    LTBOOL IsValid() const { return m_bBody ? LTFALSE : LTTRUE; }

    operator HOBJECT() const { return GetHOBJECT(); }

    LTSmartLink &operator=(const LTSmartLink &other)
    {
        if (this != &other)
        {
            m_Ref = other.m_Ref;
            m_bBody = other.m_bBody;
        }
        return *this;
    }

    LTSmartLink &operator=(HOBJECT hObject)
    {
        m_Ref = hObject;
        m_bBody = (hObject != LTNULL);
        return *this;
    }

    friend inline bool operator==(const LTSmartLink &lhs, const LTSmartLink &rhs)
        { return lhs.GetHOBJECT() == rhs.GetHOBJECT(); }
    friend inline bool operator==(const LTSmartLink &lhs, const HOBJECT rhs)
        { return lhs.GetHOBJECT() == rhs; }
    friend inline bool operator==(const HOBJECT lhs, const LTSmartLink &rhs)
        { return lhs == rhs.GetHOBJECT(); }

    friend inline bool operator<(const LTSmartLink &lhs, const LTSmartLink &rhs)
        { return lhs.GetHOBJECT() < rhs.GetHOBJECT(); }
    friend inline bool operator<(const LTSmartLink &lhs, const HOBJECT rhs)
        { return lhs.GetHOBJECT() < rhs; }
    friend inline bool operator<(const HOBJECT lhs, const LTSmartLink &rhs)
        { return lhs < rhs.GetHOBJECT(); }

private:
    LTObjRef m_Ref;
    bool     m_bBody;
};

inline ILTMessage_Write &operator<<(ILTMessage_Write &out, const LTSmartLink &val)
{
    out.WriteObject(val);
    return out;
}

inline ILTMessage_Read &operator>>(ILTMessage_Read &in, LTSmartLink &val)
{
    val = in.ReadObject();
    return in;
}

#endif // __LTSMARTLINK_H__
