#pragma once
#include "orig32.h"
#include <cstdlib>
#include <cstring>

namespace pathstamp32 {
using U=std::uint32_t;
inline void Prepare() {
    HookJump(0xf06290,reinterpret_cast<void*>(std::memcpy));
    HookJump(0xf06600,reinterpret_cast<void*>(std::memset));
}
struct Layer {
    std::uint16_t width,height;
    U unused,origin;
    std::uint8_t* data;
};
template<U N> struct Paths {
    U path[0xa0/4]{},owner=P(path);
    Layer grid[N]{};
    U pointer[N]{},holder[N]{};
    Paths() {
        if (Call(0xb4b890,{},{P(path),0})!=P(path)) std::abort();
        path[3]=P(holder);
        path[4]=P(holder+N);
        for (unsigned j=0;j<N;++j) {
            pointer[j]=P(grid+j);
            holder[j]=P(pointer+j);
        }
    }
    ~Paths() {
        path[3]=path[4]=0;
        Call(0xb4b940,{},{P(path)});
    }
    Paths(const Paths&)=delete;
    bool Add(U pos,U w,U h,U stamp,bool direct) {
        if (direct) return Call(0xb4bef0,{},{P(path),pos,w,h,stamp,0})&255;
        return Call(0xb4dc10,{0,stamp},{P(&owner),pos,w,h})&255;
    }
    bool Remove(U pos) { return Call(0xb4c4b0,{},{P(path),pos})&255; }
    U Lookup(U pos) {
        U node=Call(0xb50a20,{0,0,0,0,P(path)+0x14,P(&pos)});
        return node==path[0x1c/4] ? 0:reinterpret_cast<U*>(node)[1];
    }
    bool Restore(U pos,U i) {
        U record=Lookup(pos);
        if (!record) return false;
        Call(0xb4b860,{0,i,record},{pointer[i]});
        return true;
    }
    void Discard() { Call(0xb4be30,{},{P(path)}); }
    U Count() const { return path[0x14/4]; }
};
} // namespace pathstamp32
