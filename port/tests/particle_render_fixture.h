#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <vector>

namespace rendertest {
using namespace floats;
using U=std::uint32_t;
inline void Require(bool ok) { if (!ok) std::abort(); }

inline U blocked,programCount,bindingCount,locked;
inline std::vector<U> stages[4];
inline unsigned char mapped[60000];
inline void Begin(unsigned seed) {
    blocked=(seed%4 ? 0 : seed%7);
    programCount=0;
    bindingCount=0;
    for (unsigned i=0;i<4;++i) {
        stages[i].clear();
        for (unsigned j=0;j<(seed+i)%3;++j) stages[i].push_back((3*i+j)%8);
    }
}
inline int Compile(const char* technique,const char* state,U format) {
    std::printf("C%s/%s/%u ",technique,state,format);
    bindingCount=0;
    return int(++programCount);
}
inline U Binding(int id,const char* name,const char* sampler) {
    std::printf("B%d/%s/%s ",id,name,sampler);
    Require(bindingCount<4);
    return bindingCount++;
}
inline void Program(int id) { std::printf("P%d ",id); }
inline void Sampler(U slot,U sampler) { std::printf("S%u/%u ",slot,sampler); }
inline void Bind(U id,U stage) { std::printf("T%u/%u ",id,stage); }
inline bool Ready(U id) { std::printf("R%u ",id); return !(blocked&(1u<<id)); }
inline void Format(U type) { std::printf("F%u ",type); }
inline void Created(U usage,U count) { std::printf("V%u/%u ",usage,count); }
inline void Deleted() { std::printf("D "); }
inline void Geometry(U id,bool set) { std::printf("%c%u ",set?'b':'u',id); }
inline void* Lock(U first,U count,bool append,bool discard) {
    Require(!locked && !first && count && count<=1000);
    locked=count;
    std::printf("L%u/%u/%u/%u ",first,count,append,discard);
    return mapped;
}
inline U Hash(const void* data,std::size_t bytes) {
    U hash=2166136261u;
    auto* p=static_cast<const unsigned char*>(data);
    for (std::size_t i=0;i<bytes;++i) hash=(hash^p[i])*16777619u;
    return hash;
}
inline void Unlock() {
    Require(locked!=0);
    std::printf("U%08x ",Hash(mapped,locked*60));
    locked=0;
}
inline void Draw(U topology,U minimum,U vertices,U count,U first,int base) {
    std::printf("I%u/%u/%u/%u/%u/%d ",topology,minimum,vertices,count,first,base);
}
} // namespace rendertest
