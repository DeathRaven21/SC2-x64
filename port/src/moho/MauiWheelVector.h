#pragma once
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include <cstdint>
#include <type_traits>
#include <vector>

namespace Moho::wheel {
struct Layer {
    int number;
    float u0,v0,u1,v1,alpha,rotation;
};
struct Vertex {
    float x,y,z;
    std::uint32_t color;
    float u,v,centerX,centerY;
};
static_assert(sizeof(Layer)==28 && sizeof(Vertex)==32);

// 9b2f40 / 9b3020, 9b3400 / 9b3780. Both vectors support an aliased
// value. A layer moves as seven words, whereas all seven floating-point
// members of a vertex pass through x87 on construction and assignment.
template<class T>
inline T& Insert(std::vector<T>& rows,std::size_t at,const T& value) {
    const T saved=value;
    bool grow=rows.size()==rows.capacity();
    if (grow) rows.reserve(SimVectorAppendCapacity<sizeof(T)>(rows.size()));
    rows.insert(rows.begin()+at,saved);
    if constexpr (std::is_same_v<T,Vertex>) {
        for (std::size_t i=grow?0:at;i<rows.size();++i) {
            auto& v=rows[i];
            v={gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z),v.color,
               gpg::LoadX87(v.u),gpg::LoadX87(v.v),gpg::LoadX87(v.centerX),gpg::LoadX87(v.centerY)};
        }
    }
    return rows[at];
}
} // namespace Moho::wheel
