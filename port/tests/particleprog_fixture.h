#pragma once
#include "float_fixture.h"
#include <string>

namespace particleprog {
using namespace floats;
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Key {
    float order;
    bool drag,distortion;
    unsigned texture[3],owner[3];
    int features,blend,depth;
};

inline bool fail;
inline int slot;
inline U blocked;
inline bool Ready(unsigned id) {
    std::printf("R%u ",id);
    return !(blocked&(1u<<id));
}
inline void Define(const char* name,const char* value) { std::printf("{%s=%s}",name,value); }
inline int Compile(const char* path,const char* name,const char* state,unsigned format,bool a,bool b) {
    std::printf("%s %s %s %u %d %d ",path,name,state,format,a,b);
    slot=0;
    return fail ? -1 : 100+int(format);
}
inline int Bind(int program,const char* name,const char* sampler) {
    std::printf("B%d/%s/%s ",program,name,sampler);
    Check(slot<4);
    return slot++;
}
void Setup();
void Test(const Key&,const Key&);
void Finish();

inline int Run(int argc,char** argv) {
    Setup();
    Random r{0x4bd940};
    const int count=argc>1 ? std::atoi(argv[1]) : 256;
    for (int i=0;i<count;++i) {
        Key a{};
        a.order=r.Value();
        a.drag=r.Next()&1;
        a.distortion=r.Next()&1;
        a.blend=i%9-2;
        a.depth=int(r.Next());
        a.features=int(r.Next());
        for (unsigned j=0;j<3;++j)
            a.texture[j]=a.owner[j]=(i%8)&(1<<j) ? 1+r.Next()%4 : 0;
        Key b=a;
        const unsigned j=r.Next()%3;
        switch (i%14) {
        case 0: b.order=r.Value(); break;
        case 1: b.drag=!a.drag; break;
        case 2: b.distortion=!a.distortion; break;
        case 3: b.blend=int(r.Next()); break;
        case 4: b.depth=int(r.Next()); break;
        case 5: b.features=int(r.Next()); break;
        case 6: b.texture[j]=b.owner[j]=r.Next()%5; break;
        case 7: b.texture[j]=1+r.Next()%4; break; // same owner
        case 8: b.owner[j]=1+r.Next()%4; break;   // same object
        case 9: b.order=FromBits(0x7fc00001); break;
        case 10: a.order=0; b.order=-0.f; break;
        case 11: a.order=b.order=FromBits(0xff800000); break;
        case 13: b.order=FromBits(0x7f800025); break;
        case 12:
            for (int k=0;k<3;++k) b.texture[k]=b.owner[k]=r.Next()%5;
            break;
        }
        blocked=r.Next();
        fail=i%11==0;
        Test(a,b);
        std::puts("");
    }
    Finish();
    return 0;
}
} // namespace particleprog
