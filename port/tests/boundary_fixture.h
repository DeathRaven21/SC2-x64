#pragma once
#include "float_fixture.h"

namespace boundary {
using U=unsigned;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Trial {
    U flags,serial;
    int area[4];
    float vp[16],bounds[6];
    U created=0;
    bool fail=false;
    float vertices[80],quad[32],instance[4];
    uint16_t indices[72];

    int Compile(const char* path,const char* name,const char* state,U fmt,U opt,U global) {
        std::printf("Program %s %s %s %u %u %u\n",path,name,state,fmt,opt,global);
        if (flags&(!std::strcmp(name,"Range")?1u:2u)) return -1;
        return int(serial++);
    }
    U Create(U type,U usage,U count,U stride,U flag) {
        std::printf("Buffer %u %u %u %u %u\n",type,usage,count,stride,flag&255);
        return created++;
    }
    void* Lock(U i,U offset,U length,U mode) {
        std::printf("Lock %u %u %u %u\n",i,offset,length,mode);
        if (!i) return vertices;
        if (i==1) return fail?nullptr:instance;
        if (i==2) return indices;
        return quad;
    }
    void Unlock(U i) {
        if (!i) Print(vertices);
        if (i==1) Print(instance);
        if (i==2) Print(indices);
        if (i==3) Print(quad);
        std::puts("Unlock");
    }
};
inline Trial data;
inline void Drop(U id) { std::printf("Drop %u\n",id); }
inline void Select(U id) { std::printf("Select %u\n",id); }
inline void State(U id) { std::printf("State %u\n",id); }
inline void Stream(U id,U source,U freq,U first) {
    std::printf("Stream %u %u %u %u\n",id,source,freq,first);
}
inline void Submit(U base,U first,U last,U primitive) {
    std::printf("Quad %u %u %u %u\n",base,first,last,primitive);
}
inline void Indexed(U type,U vertices,U indices) {
    std::printf("Indexed %u %u %u\n",type,vertices,indices);
}
inline void Result(U next,int program,int frame,bool back) {
    std::printf("Result %u %d %d %d\n",next,program,frame,back);
}
template<class Render>
int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    floats::Random rng{0x3e73c4c5};
    for (U i=0;i<n;++i) {
        data={};
        data.flags=i;
        data.serial=rng.Next()%0x10000;
        Render scene;
        scene.Initialize();
        if (i&16) scene.Initialize();
        for (U j=0;j<15;++j) {
            for (auto& v:data.vp) v=rng.Value();
            for (auto& v:data.bounds) v=j?rng.Value():0.f;
            for (auto& x:data.area) x=j?int(rng.Next()%32769)-8192:0;
            data.fail=((i&32) && j==9) || ((i&64) && j==11);
            if ((i+j)%3) scene.Boundary();
            else scene.Box();
            scene.Probe();
        }
        if (i&128) scene.Reset();
    }
    return 0;
}
} // namespace boundary
