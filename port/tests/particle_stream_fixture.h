#pragma once
#include "particle_render_fixture.h"

namespace streamtest {
using namespace rendertest;

constexpr U IndexCount=6*16384;
alignas(16) inline unsigned char bytes[2*IndexCount];
inline U size,active;
inline bool failParticle,failTrail;

inline void* Map(U kind,U first,U count,U flags) {
    Require(!active);
    std::printf("M%u/%u/%u/%u ",kind,first,count,flags);
    switch (kind) {
    case 1: size=32; break;
    case 2:
        if (failParticle) return nullptr;
        Require(first%116==0 && count%116==0);
        size=count;
        break;
    case 3: size=12; break;
    case 4:
        if (failTrail) return nullptr;
        Require(first%4==0 && count%4==0 && first+count<=400);
        size=52*count;
        break;
    case 5: Require(!first && count==IndexCount); size=count*2; break;
    default: std::abort();
    }
    Require(size && size<=sizeof(bytes));
    std::memset(bytes,0xcd,size);
    active=kind;
    return bytes;
}
inline void Unmap(U kind) {
    Require(active==kind);
    std::printf("U%u/%08x ",kind,Hash(bytes,size));
    active=0;
}
inline void Stream(U index,U frequency,U offset) {
    std::printf("v%u/%u/%u ",index,frequency,offset);
}
inline void Buffer(U kind,U count,U stride,U usage) {
    std::printf("W%u/%u/%u/%u ",kind,count,stride,usage);
}
inline U Flags(bool append,bool discard) { return U(append)+2*U(discard); }
inline void TrailDeleted(U id) { std::printf("d%u ",id); }
} // namespace streamtest
