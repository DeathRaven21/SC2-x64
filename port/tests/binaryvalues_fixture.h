#pragma once
#include "float_fixture.h"
#include <vector>

namespace binary {
using U=uint32_t;
static inline void Check(bool b) { if (!b) std::abort(); }

struct Record {
    bool vBool;
    char vChar;
    unsigned char vUChar;
    short vShort;
    unsigned short vUShort;
    int vInt;
    unsigned vUInt;
    long vLong;
    unsigned long vULong;
    long long vInt64;
    unsigned long long vUInt64;
    float vFloat;
    char data[33];
    U used;
    void Fill(floats::Random& rng,U i) {
        vBool=(i&1)!=0;
        vChar=char(i);
        vUChar=static_cast<unsigned char>(~i);
        vShort=short(rng.Next()); vUShort=static_cast<unsigned short>(rng.Next());
        vInt=int(rng.Next()); vUInt=rng.Next();
        vLong=long(rng.Next()); vULong=rng.Next();
        auto wide=[&] {
            uint64_t high=rng.Next();
            return (high<<32)|rng.Next();
        };
        vInt64=static_cast<long long>(wide());
        vUInt64=wide();
        U bits=rng.Next();
        if (i%32<6) {
            constexpr U special[]{0,0x80000000u,0x7f800000,0xff800000,0x7fc01234,0x7f800123};
            bits=special[i%32];
        }
        std::memcpy(&vFloat,&bits,4);
        used=i%34;
        for (char& c:data) c=char(rng.Next());
    }
    void Pack(std::vector<unsigned char>& dest) const {
        auto append=[&](const void* p,size_t size) {
            auto* src=static_cast<const unsigned char*>(p);
            dest.insert(dest.end(),src,src+size);
        };
        static_assert(sizeof(vBool)==1); append(&vBool,1);
        static_assert(sizeof(vChar)==1); append(&vChar,1);
        static_assert(sizeof(vUChar)==1); append(&vUChar,1);
        static_assert(sizeof(vShort)==2); append(&vShort,2);
        static_assert(sizeof(vUShort)==2); append(&vUShort,2);
        static_assert(sizeof(vInt)==4); append(&vInt,4);
        static_assert(sizeof(vUInt)==4); append(&vUInt,4);
        static_assert(sizeof(vLong)==4); append(&vLong,4);
        static_assert(sizeof(vULong)==4); append(&vULong,4);
        static_assert(sizeof(vInt64)==8); append(&vInt64,8);
        static_assert(sizeof(vUInt64)==8); append(&vUInt64,8);
        static_assert(sizeof(vFloat)==4); append(&vFloat,4);
        append(data,used);
    }
};
static unsigned objects[3]{};
static inline void Trace(void* p,void* t,void* shared,int state,bool load,unsigned first,unsigned second) {
    auto id=[](void* x) { return x ? unsigned(static_cast<unsigned*>(x)-objects)+1 : 0; };
    std::printf("%u%u%u%d%d%u%u ",id(p),id(t),id(shared),state,int(load),first,second);
}
} // namespace binary
