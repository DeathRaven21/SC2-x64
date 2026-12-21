#pragma once
#include "gpg/Rect.h"
#include <climits>
#include <stdexcept>

namespace gpg {

// Integer add, subtract and multiply use the low 32 bits, including when
// measuring a rectangle whose end points straddle the signed range.
inline Rect2i& operator+=(Rect2i& a,const Rect2i& b) {                          // 0x523e70
    a.x0=int(unsigned(a.x0)+b.x0);a.x1=int(unsigned(a.x1)+b.x1);
    a.y0=int(unsigned(a.y0)+b.y0);a.y1=int(unsigned(a.y1)+b.y1);
    return a;
}
inline Rect2i& operator-=(Rect2i& a,const Rect2i& b) {                          // 0x523e90
    a.x0=int(unsigned(a.x0)-b.x0);a.x1=int(unsigned(a.x1)-b.x1);
    a.y0=int(unsigned(a.y0)-b.y0);a.y1=int(unsigned(a.y1)-b.y1);
    return a;
}
inline Rect2i& operator*=(Rect2i& a,int scale) {                                // 0x523ee0
    a.x0=int(unsigned(a.x0)*scale);a.x1=int(unsigned(a.x1)*scale);
    a.y0=int(unsigned(a.y0)*scale);a.y1=int(unsigned(a.y1)*scale);
    return a;
}
inline Rect2i& operator/=(Rect2i& a,int divisor) {                              // 0x523eb0
    if (!divisor || (divisor==-1 &&
        (a.x0==INT_MIN || a.y0==INT_MIN || a.x1==INT_MIN || a.y1==INT_MIN)))
        throw std::domain_error("invalid rectangle division");
    a.x0/=divisor;a.x1/=divisor;
    a.y0/=divisor;a.y1/=divisor;
    return a;
}
inline Rect2f& operator+=(Rect2f& a,const Rect2f& b) {                          // 0x523bc0
    a.x0=b.x0+a.x0;a.y0=b.y0+a.y0;
    a.x1=b.x1+a.x1;a.y1=b.y1+a.y1;
    return a;
}
inline Rect2f& operator-=(Rect2f& a,const Rect2f& b) {                          // 0x523c00
    a.x0-=b.x0;a.y0-=b.y0;
    a.x1-=b.x1;a.y1-=b.y1;
    return a;
}
inline Rect2f& operator*=(Rect2f& a,float scale) {                              // 0x523c90
    a.x0*=scale;a.x1*=scale;
    a.y0*=scale;a.y1*=scale;
    return a;
}
inline Rect2f& operator/=(Rect2f& a,float divisor) {                            // 0x523c40
    const float scale=1.f/divisor;
    a.x0*=scale;a.x1=scale*a.x1;
    a.y0=scale*a.y0;a.y1=scale*a.y1;
    return a;
}

inline int Width(const Rect2i& r) { return int(unsigned(r.x1)-r.x0); }           // 0x524000
inline int Height(const Rect2i& r) { return int(unsigned(r.y1)-r.y0); }          // 0x524010
inline float Width(const Rect2f& r) { return r.x1-r.x0; }                        // 0x523e50
inline float Height(const Rect2f& r) { return r.y1-r.y0; }                       // 0x523e60
inline bool Contains(const Rect2i& r,int x,int y) {                               // 0x523f10
    return r.x0<=x && x<r.x1 && r.y0<=y && y<r.y1;
}
inline bool Contains(const Rect2f& r,float x,float y) {                           // 0x523cd0
    // The lower-bound tests reject only ordered greater values (COMISS/JA).
    return !(r.x0>x) && x<r.x1 && !(r.y0>y) && y<r.y1;
}
inline bool Overlaps(const Rect2f& a,const Rect2f& b) {                          // 0x523d10
    return b.x0<a.x1 && a.x0<b.x1 && b.y0<a.y1 && a.y0<b.y1 &&
           b.x0<b.x1 && b.y0<b.y1 && a.x0<a.x1 && a.y0<a.y1;
}
// 0x523d70, 0x523f40 also count a shared edge or corner.
template<class T> bool Intersects(const Rect2<T>& a,const Rect2<T>& b) {
    return b.x0<=a.x1 && a.x0<=b.x1 && b.y0<=a.y1 && a.y0<=b.y1 &&
           b.x0<b.x1 && b.y0<b.y1 && a.x0<a.x1 && a.y0<a.y1;
}
// 0x523dd0, 0x523f80 exclude interior overlap and reject empty rectangles.
template<class T> bool Touches(const Rect2<T>& a,const Rect2<T>& b) {
    return a.x0<a.x1 && a.y0<a.y1 && b.x0<b.x1 && b.y0<b.y1 &&
        (((a.x0==b.x1 || a.x1==b.x0) && a.y0<=b.y1 && b.y0<=a.y1) ||
         ((a.y0==b.y1 || a.y1==b.y0) && a.x0<=b.x1 && b.x0<=a.x1));
}

} // namespace gpg
