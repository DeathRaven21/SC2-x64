#pragma once
#include "DrawMath.h"
#include "gpg/fastvector.h"
#include "../gpg/FloatMath.h"

namespace Moho::draw {
using DrawPoints=gpg::fastvector<Point2>;

inline Point2 CopyPoint(Point2 p) {
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y)};
}

inline Point2* CopyPoints(const Point2* first,const Point2* last,Point2* dst) { // 0x9ad350
    while (first!=last) *dst++=CopyPoint(*first++);
    return dst;
}

inline Point2* CopyPointsBackward(const Point2* first,const Point2* last,Point2* end) {
    while (first!=last) *--end=CopyPoint(*--last);                            // 0x9ad4f0,0x9ad520,0x9ad5d0
    return end;
}

// The original moves the old suffix in two stages. Preserve the read order
// for a source range in the same buffer. A zero-length insert also runs the
// backward copy over that suffix, quieting signaling NaNs.
inline void InsertPoints(DrawPoints& v,Point2* pos,const Point2* first,const Point2* last) { // 0x9ad120
    const auto n=last-first;
    if (n>v.mCapacity-v.mEnd) {
        v.InsertRange(pos,first,last);                                         // 0x9ad290
        for (auto& p:v) p=CopyPoint(p);
        return;
    }
    auto* end=v.mEnd;
    auto tail=end-pos;
    if (n>tail) {
        const auto* middle=first+tail;
        auto* dst=CopyPoints(middle,last,end);
        v.mEnd=CopyPoints(pos,end,dst);
        CopyPointsBackward(first,middle,end);
    } else {
        auto* middle=end-n;
        v.mEnd=CopyPoints(middle,end,end);
        CopyPointsBackward(pos,middle,end);
        CopyPointsBackward(first,last,pos+n);
    }
}

inline void AppendPoint(DrawPoints& v,const Point2& point) {                   // 0x9ad0b0
    if (v.mEnd==v.mCapacity) InsertPoints(v,v.mEnd,&point,&point+1);
    else *v.mEnd++=CopyPoint(point);
}
} // namespace Moho::draw
