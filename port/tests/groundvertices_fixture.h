#pragma once
#include "groundmesh_fixture.h"
#include <cstring>

namespace groundmesh {
struct RawVertex { U word[19]; };
static_assert(sizeof(RawVertex)==76);

inline U Digest(const void* data,U bytes) {
    auto p=static_cast<const unsigned char*>(data);
    U h=2166136261u;
    for (U i=0;i<bytes;++i) h=(h^p[i])*16777619u;
    return h;
}
inline void Trace(U n,U capacity,const void* p) {
    std::printf(" %u/%u/%08x",n,capacity,Digest(p,n*76));
}

// More than 65,535 distinct indices in one decal. Duplicate the last
// triangle to check the lookup path after the 16-bit counter wraps.
inline void WideSample(Sample& s,bool normals) {
    s.diffuse=true;
    s.normal=normals;
    s.position={-2,0,-2};
    s.size={4,4,4};
    s.rotation={};
    auto first=s.vertices.front();
    s.vertices.clear();
    s.indices.clear();
    for (U i=0;i<65538;++i) {
        auto v=first;
        v.p={i%3==2?1.f:-1.f,float(i%13)/64.f,i%3==1?1.f:-1.f};
        s.indices.push_back(i);
        s.vertices.push_back(v);
    }
    s.indices.insert(s.indices.end(),{65535,65536,65537});
}
inline void WideTrace(const std::uint16_t* indices,U ni,const void* vertices,U nv,U stride) {
    Check(ni==65541 && nv==65538);
    std::printf(" %u/%u/%08x/%08x",ni,nv,Digest(indices,ni*2),Digest(vertices,nv*stride));
    for (U i=65533;i<ni;++i) std::printf(" %04x",unsigned(indices[i]));
}

template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        Driver d;
        floats::Random rng{0x9d1990u+trial*61};
        d.Reserve(trial%13);
        for (U i=0;i<13;++i) {
            RawVertex row{};
            for (auto& word:row.word) word=rng.Next();
            row.word[trial%19]=0x7f800001u+(rng.Next()&0x3ffffe);
            d.Append(row);
            d.Trace();
        }
        d.Reserve(13+trial%6);
        d.Trace();
        for (U i=0;i<7;++i) {
            U at=i? rng.Next()%(14+i):13;
            d.Insert(at,rng.Next()%(13+i));
            d.Trace();
        }
        d.Reserve(36+trial%5);
        d.Trace();
        if (trial<2) {
            Sample s;
            WideSample(s,trial!=0);
            d.Wide(s);
        }
        std::puts("");
    }
    Driver::Limits();
    return 0;
}
} // namespace groundmesh
