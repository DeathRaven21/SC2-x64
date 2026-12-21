#pragma once
#include "MathReflect.h"
#include "../gpg/FloatMath.h"
#include <cmath>

namespace Moho::path_math {

inline Vector2f Negate(const Vector2f& a) { return {-a.x,-a.y}; }              // 0x671190
inline Vector2f Add(const Vector2f& a,const Vector2f& b) {                     // 0x6726a0
    return {gpg::AddOrdered(b.x,a.x),gpg::AddOrdered(b.y,a.y)};
}
inline Vector2f& AddTo(Vector2f& a,const Vector2f& b) { return a=Add(a,b); }   // 0x6711c0
inline Vector2f Scale(const Vector2f& v,float s) { return {v.x*s,v.y*s}; }     // 0x672600
inline Vector2f& ScaleBy(Vector2f& v,float s) { return v=Scale(v,s); }          // 0x6725d0
inline float Dot(const Vector2f& a,const Vector2f& b) {                        // 0x672540
    return gpg::AddOrdered(a.y*b.y,a.x*b.x);
}

// The square is computed in float. Only the square root, division and
// final products run on the x87 stack, rounding on each component store.
inline void SetLength(Vector2f& a,float length,float square) {
    long double factor=length/std::sqrt(static_cast<long double>(square));
    a={float(a.x*factor),float(a.y*factor)};
}
inline bool Normalize(Vector2f& a,float length) {                              // 0x672370
    float square=gpg::AddOrdered(a.x*a.x,a.y*a.y);
    if (square==0.f) return false;
    SetLength(a,length,square);
    return true;
}
inline bool Limit(Vector2f& a,float length) {                                  // 0x672560
    float square=gpg::AddOrdered(a.x*a.x,a.y*a.y);
    if (!(square>length*length)) return false;
    SetLength(a,length,square);
    return true;
}
inline Vector2f Project(const Vector2f& axis,const Vector2f& v) {               // 0x6723d0
    float square=axis.x*axis.x+axis.y*axis.y;
    if (!(square>0.f)) return {};
    return Scale(axis,Dot(v,axis)/square);
}
inline Vector2f Perpendicular(const Vector2f& v,const Vector2f& axis) {         // 0x672460
    return v-Project(axis,v);
}
} // namespace Moho::path_math
