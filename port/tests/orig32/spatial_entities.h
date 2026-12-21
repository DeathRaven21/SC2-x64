#pragma once
#include "orig32.h"
#include <cstdlib>
#include <cstring>

namespace spatial32 {
using U=std::uint32_t;
inline int __cdecl Move(void* to,U n,const void* src,U size) {
    if (n<size) std::abort();
    std::memmove(to,src,size);
    return 0;
}
inline void Prepare() {
    HookJump(0xf06600,reinterpret_cast<void*>(std::memset));
    HookJump(0xefde0a,reinterpret_cast<void*>(Move));
}

struct Hit { U type,entity; float value; };
template<class T,U N> struct List {
    T *first=local,*last=local,*capacity=local+N,*original=local;
    T local[N]{};
    T* begin() { return first; }
    T* end() { return last; }
    void Clear() { Call(0x83ed90,{0,0,0,0,P(this)}); }
    ~List() { Clear(); }
    List()=default;
    List(const List&)=delete;
};

// 0x83e190 expects a grid at +4 and a SpatialEntry embedded in the
// entity at +0x4c. Call Remove before destroying a registered entity.
struct Space {
    U vft=0,grid[0x34/4]{};
    Space(U width,U height) {
        if (Call(0x52e390,{height,width,0,0,P(grid)})!=P(grid)) std::abort();
    }
    Space(const Space&)=delete;
    ~Space() { Call(0x52e480,{0,0,0,0,P(grid)}); }
    void Add(U entity,U flags) {
        Call(0x52eb00,{entity+0x4c},{P(grid),flags});
    }
    void Update(U entity,const void* position,const void* box) {
        std::memcpy(reinterpret_cast<void*>(entity+0xa8),position,12);
        Call(0x52ecb0,{entity+0x4c},{P(box)});
    }
    void Remove(U entity) { Call(0x52ebb0,{entity+0x4c}); }
    void Radius(const void* position,U radiusBits,U flags,void* result) {
        Call(0x83e190,{0,0,0,0,P(result),0,radiusBits},{P(this),flags,P(position)});
    }
};
static_assert(sizeof(Space)==0x38 && sizeof(Hit)==12);
} // namespace spatial32
