#pragma once
#include "MathReflect.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <vector>

namespace Moho::point_vector {
using Points=std::vector<Vector2f>;
inline Vector2f Copy(Vector2f point) {
    return {gpg::LoadX87(point.x),gpg::LoadX87(point.y)};
}

// 0x8dc9d0. Copy the argument before moving any elements. Only coordinates
// written by the original x87 loops should have signaling NaNs quieted.
inline void Insert(Points& v,std::size_t index,std::size_t count,const Vector2f& value) {
    if (index>v.size()) throw std::out_of_range("point insertion index");
    if (!count) return;
    const auto total=SimVectorCount<8>(v.size()+SimVectorCount<8>(count));    // 0x8dcc20
    const auto point=Copy(value);
    std::size_t start=index;
    if (total>v.capacity()) {
        const auto grow=v.capacity()+v.capacity()/2;
        v.reserve(grow<=0x1fffffffu ? std::max(grow,total):total);
        start=0;
    }
    v.insert(v.begin()+index,count,point);
    for (auto i=start;i<index;++i) v[i]=Copy(v[i]);
    for (auto i=index+count;i<v.size();++i) v[i]=Copy(v[i]);                  // 0x8dcfe0, 0x8dd030
}

inline void Assign(Points& dst,const Points& src) {                           // 0xa0f310
    if (&src==&dst) return;
    auto size=SimVectorCount<8>(src.size());
    if (size>dst.capacity()) {
        Points replacement(size);
        std::transform(src.begin(),src.end(),replacement.begin(),Copy);
        dst.swap(replacement);
    } else {
        dst.resize(size);
        std::transform(src.begin(),src.end(),dst.begin(),Copy);
    }
}
inline void Erase(Points& dst,std::size_t first,std::size_t last) {           // 0xa0fd00
    if (first>last || last>dst.size()) throw std::out_of_range("point erase range");
    if (first==last) return;
    dst.erase(dst.begin()+first,dst.begin()+last);
    for (auto i=first;i<dst.size();++i) dst[i]=Copy(dst[i]);
}
inline void Resize(Points& dst,std::size_t n,Vector2f fill={}) {              // 0xa0f400, 0xa0f7a0
    if (n<dst.size()) dst.resize(n);
    else if (n>dst.size()) Insert(dst,dst.size(),n-dst.size(),fill);
}
} // namespace Moho::point_vector
