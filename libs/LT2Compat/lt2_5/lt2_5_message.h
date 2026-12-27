// lt2_5_message.h: LT 2.5's ILTMessage << and >> as free functions on Jupiter's split message types, at LT 2.5's
// widths. LTBOOL is now uint32, so it streams 32 bits where LT 2.5 wrote a byte.

#ifndef __LT2_5_MESSAGE_H__
#define __LT2_5_MESSAGE_H__

#include "iltmessage.h"

inline ILTMessage_Write &operator<<(ILTMessage_Write &out, uint8 val)              { out.Writeuint8(val);  return out; }
inline ILTMessage_Write &operator<<(ILTMessage_Write &out, uint16 val)             { out.Writeuint16(val); return out; }
inline ILTMessage_Write &operator<<(ILTMessage_Write &out, uint32 val)             { out.Writeuint32(val); return out; }
inline ILTMessage_Write &operator<<(ILTMessage_Write &out, float val)              { out.Writefloat(val);  return out; }
inline ILTMessage_Write &operator<<(ILTMessage_Write &out, const LTVector &val)    { out.WriteLTVector(val);   return out; }
inline ILTMessage_Write &operator<<(ILTMessage_Write &out, const LTRotation &val)  { out.WriteLTRotation(val); return out; }
inline ILTMessage_Write &operator<<(ILTMessage_Write &out, HOBJECT val)            { out.WriteObject(val); return out; }
inline ILTMessage_Write &operator<<(ILTMessage_Write &out, bool val)               { out.Writeuint8(val ? 1 : 0); return out; }

inline ILTMessage_Write &operator<<(ILTMessage_Write &out, const HPOLY &val)        { out.Writeuint32(val.m_nWorldIndex); out.Writeuint32(val.m_nPolyIndex); return out; }

inline ILTMessage_Read &operator>>(ILTMessage_Read &in, uint8 &val)       { val = in.Readuint8();  return in; }
inline ILTMessage_Read &operator>>(ILTMessage_Read &in, uint16 &val)      { val = in.Readuint16(); return in; }
inline ILTMessage_Read &operator>>(ILTMessage_Read &in, uint32 &val)      { val = in.Readuint32(); return in; }
inline ILTMessage_Read &operator>>(ILTMessage_Read &in, float &val)       { val = in.Readfloat();  return in; }
inline ILTMessage_Read &operator>>(ILTMessage_Read &in, LTVector &val)    { val = in.ReadLTVector();   return in; }
inline ILTMessage_Read &operator>>(ILTMessage_Read &in, LTRotation &val)  { val = in.ReadLTRotation(); return in; }
inline ILTMessage_Read &operator>>(ILTMessage_Read &in, HOBJECT &val)     { val = in.ReadObject(); return in; }
inline ILTMessage_Read &operator>>(ILTMessage_Read &in, bool &val)        { val = (in.Readuint8() != 0); return in; }
inline ILTMessage_Read &operator>>(ILTMessage_Read &in, HPOLY &val)       { uint32 w = in.Readuint32(); uint32 p = in.Readuint32(); val = HPOLY(w, p); return in; }

#endif // __LT2_5_MESSAGE_H__
