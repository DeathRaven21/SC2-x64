#pragma once
#include "float_fixture.h"
#include <vector>

namespace rangedraw {
using U=unsigned;
using floats::Print;
struct Ring { float x,z,low,high; };
struct Color { float x,y,z,w; };

inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Event(const char* label,U a=0,U b=0,U c=0,U d=0) {
    std::printf("%s %u %u %u %u\n",label,a,b,c,d);
}

struct Trial {
    std::vector<Ring> rings;
    Color color;
    bool cutout=false;
    U pass=0,stream=0,vertices=75,indices=333;
    int featherOut=501,featherIn=502,blend=503;
    std::vector<U> stages;
    unsigned failure=0,attempt=0,locks=0;
    Ring upload[100]{};
    unsigned first=0,bytes=0;
    void* Lock(U id,U offset,U size,U flags) {
        Check(!offset && flags==1 && size && size<=sizeof upload && !(size%16));
        bool failed=failure && attempt%failure==0;
        first=(attempt++%((rings.size()+99)/100))*100;
        bytes=size;
        Check(first+size/16<=rings.size());
        Event("lock",id,first,size,failed);
        if (failed) return nullptr;
        ++locks;
        return upload;
    }
    void Unlock(U id) {
        Check(!std::memcmp(upload,rings.data()+first,bytes));
        Event("unlock",id);
    }
    void Finish(U finalPass,U nextInstance) {
        Check(finalPass==pass+!rings.empty());
        Check(nextInstance==(stream+locks)%32);
        Check(attempt==((rings.size()+99)/100)*(1+cutout));
        Event("end",finalPass,nextInstance);
    }
};
inline Trial* current=nullptr;

template<class T>
int Run(int argc,char** argv) {
    floats::Random random{0x9f25c0};
    U n=argc>1?std::atoi(argv[1]):512;
    T device;
    for (U i=0;i<n;++i) {
        Trial t;
        current=&t;
        t.pass=i%5;
        t.stream=random.Next()%32;
        t.color={random.Value(),random.Value(),random.Value(),random.Value()};
        t.cutout=(i&8)!=0;
        if (i&16) t.featherOut=-1;
        if (i&32) t.featherIn=-1;
        if (i&64) t.blend=-1;
        if (i&128) { t.vertices=random.Next()%500+1;t.indices=random.Next()%1500+1; }
        t.failure=(i/3)%7;
        for (U j=0;j<i%4;++j) t.stages.push_back(random.Next()%16);
        constexpr U sizes[]{0,1,99,100,101,199,200,250,3199,3200,3201,4708};
        t.rings.resize(sizes[i%12]);
        for (auto& ring:t.rings)
            ring={random.Value(),random.Value(),random.Value(),floats::FromBits(random.Next())};
        device.Draw(t);
        current=nullptr;
    }
    return 0;
}
} // namespace rangedraw