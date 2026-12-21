#pragma once
#include "float_fixture.h"
#include <string>
#include <cstddef>

namespace worldser {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Case {
    U beam[44],particle[28],parameters[2],skip;
    unsigned textures[5];
    std::string name;
    int first,second,beamBlend,particleBlend,z;
    bool flags[3];

    Case(floats::Random& r,int i) {
        for (auto& x:beam) x=r.Next();
        for (auto& x:particle) x=r.Next();
        for (auto& x:parameters) x=r.Next();
        skip=r.Next();
        for (auto& x:textures) x=i%13==0 ? 0 : i%13==1 ? 1 : r.Next()%3;
        for (int j=0;j<i%36;++j) name+=char('!'+r.Next()%94);
        first=int(r.Next());
        second=int(r.Next());
        beamBlend=int(r.Next());
        particleBlend=int(r.Next());
        z=int(r.Next());
        for (unsigned j=0;j<3;++j) flags[j]=(i>>j)&1;
    }

    template<class B,class P> void Fill(B& b,P& p) const {
        static_assert(offsetof(B,textures)==sizeof(beam) && offsetof(P,textures)==sizeof(particle));
        std::memcpy(static_cast<void*>(&b),beam,sizeof(beam));
        std::memcpy(static_cast<void*>(&p),particle,sizeof(particle));
        std::memcpy(b.textureParameters,parameters,sizeof(parameters));
        std::memcpy(&b.textureRepeat,&skip,sizeof(skip));
        b.blend=static_cast<decltype(b.blend)>(beamBlend);
        b.separateEnd=flags[0];
        p.first=first;
        p.second=second;
        p.blend=static_cast<decltype(p.blend)>(particleBlend);
        p.z=static_cast<decltype(p.z)>(z);
        p.flags[0]=flags[1];
        p.flags[1]=flags[2];
    }
    template<class B,class P> void Dump(const B& b,const P& p) const {
        U out[44],outp[28];
        std::memcpy(out,&b,sizeof(out));
        std::memcpy(outp,&p,sizeof(outp));
        floats::Print(out);
        floats::Print(outp);
        floats::Print(b.textureParameters);
        Check(b.textureRepeat==-13.5f);
        std::printf("%d %d %d %d %d %d %d %d ",int(b.blend),b.separateEnd,p.first,p.second,
                    int(p.blend),int(p.z),p.flags[0],p.flags[1]);
    }
    template<class T> void Aliases(T* const (&slots)[5]) const {
        for (unsigned i=0;i<5;++i) {
            Check((slots[i]!=nullptr)==(textures[i]!=0));
            for (unsigned j=0;j<5;++j)
                Check((slots[i]==slots[j])==(textures[i]==textures[j]));
        }
    }
};

inline void TraceFile(FILE* f) {
    auto size=std::ftell(f);
    Check(size>=0);
    std::rewind(f);
    for (long i=0;i<size;++i) std::printf("%02x",std::fgetc(f));
    std::putchar(' ');
    std::rewind(f);
}

void Setup();
void Test(FILE*,const Case&,unsigned);
void Finish();

inline int Run(int argc,char** argv,const char* path) {
    Setup();
    const int count=argc>1 ? std::atoi(argv[1]) : 256;
    auto* f=std::fopen(path,"w+b");
    if (!f) return 2;
    floats::Random r{0x4bc530};
    for (int i=0;i<count;++i) {
        std::rewind(f);
        Test(f,Case(r,i),i%4);
        std::puts("");
    }
    std::fclose(f);
    std::remove(path);
    Finish();
    return 0;
}
} // namespace worldser
