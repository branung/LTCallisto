// lt2_5_util.h: LT2_5_Lvalue, for AVP2's MSVC 6 habit of taking a temporary's address, as in
// &LT2_5_Lvalue(LTVector(0,0,0)). The temporary dies at the end of the expression, so never store it.

#ifndef __LT2_5_UTIL_H__
#define __LT2_5_UTIL_H__

#include <type_traits>
#include "ltvector.h"

// Jupiter's vector operators return const values, so the temporary may be const; it is only read.
template <class T>
inline typename std::remove_const<typename std::remove_reference<T>::type>::type &
LT2_5_Lvalue(T &&t)
{
    return const_cast<typename std::remove_const<typename std::remove_reference<T>::type>::type &>(t);
}

// LT 2.5's scalar + and - and componentwise *= and /= on vectors, which AVP2 uses and Jupiter's
// LTVector lacks.
inline LTVector operator+(const LTVector &v, float s) { return LTVector(v.x + s, v.y + s, v.z + s); }
inline LTVector operator-(const LTVector &v, float s) { return LTVector(v.x - s, v.y - s, v.z - s); }
inline LTVector &operator*=(LTVector &a, const LTVector &b) { a.x *= b.x; a.y *= b.y; a.z *= b.z; return a; }
inline LTVector &operator/=(LTVector &a, const LTVector &b) { a.x /= b.x; a.y /= b.y; a.z /= b.z; return a; }

#endif // __LT2_5_UTIL_H__
