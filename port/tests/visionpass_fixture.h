#pragma once
#include "vision_fixture.h"
#include <algorithm>
#include <array>
#include <vector>

namespace visionpass {
using visiontest::U;
using visiontest::Check;
using visiontest::Print;

enum { Format=0, Disk=1, Slot=2, Index=18 };
inline unsigned slot,cursor,attempt,miss;
inline std::array<U,19> owned;
inline std::array<U,300> mapping;
inline unsigned written;
inline bool locked;

inline void Record(std::initializer_list<U> args) {
    for (auto n:args) Print(n);
}
inline void Create(U id,U type,U usage,U count,U stride) {
    Check(id<owned.size() && !owned[id]);
    ++owned[id];
    Record({100,id,type,usage,count,stride});
}
inline void Release(U id) {
    Check(id<owned.size() && owned[id]==1);
    --owned[id];
    Record({101,id});
}
inline int Program(const char* path,const char* name,const char* state,U format,U option,U globals) {
    Check(std::strcmp(path,"/effects/stencil.hlsl")==0 && std::strcmp(name,"Vision")==0 &&
          std::strcmp(state,"VisionState")==0);
    Record({102,format,option,globals});
    return 77;
}
inline void* Lock(U id,U offset,U bytes,U flags) {
    Check(!locked && !offset && bytes<=sizeof(mapping));
    Record({103,id,offset,bytes,flags});
    if (id>=Slot && id<Index) {
        Check(id==Slot+cursor && flags==1 && bytes && bytes%12==0);
        if (++attempt==miss) return nullptr;
    } else Check(!flags && !bytes);
    written=id==Disk ? 51*16 : id==Index ? 225*2 : bytes;
    mapping.fill(0xcccccccc);
    locked=true;
    return mapping.data();
}
inline void Unlock(U id) {
    Check(locked);
    locked=false;
    Record({104,id});
    for (U i=0;i<(written+3)/4;++i) Print(mapping[i]);
}
inline void Draw(U topology,U start,U vertices,U indices,U first,U base) {
    Record({114,topology,start,vertices,indices,first,base});
    cursor=(cursor+1)%16;
}
template<class Pass>
void Run(int argc,char** argv) {
    const U n=argc>1 ? std::atoi(argv[1]) : 512;
    constexpr U sizes[]{0,1,2,99,100,101,200,250,251,300,500,519};
    for (U i=0;i<n;++i) {
        {
            Pass pass(512.f,(i&1)?768.f:512.f,i);
            const U count=sizes[i%std::size(sizes)];
            for (U j=0;j<count;++j) {
                float x=float(j%26)*19+8,y=float(j/26)*22+11;
                typename Pass::Point a{x,y}, b{x+float(j%11)*.5f,y-float(j%9)*.75f};
                pass.Add(j,a,b,(i%5==3 && !(j%8))?1.f:9.f,(i%7!=2 || j%3));
            }
            for (U turn=0;turn<(i%11==0 ? 9u : 3u);++turn) {
                if (turn==0 || (turn==1 && i%19==0)) {
                    slot=cursor=attempt=0;
                    miss=(i%13==0) ? 2 : 0;
                    pass.Initialize();
                    Check(slot==16);
                }
                const float t=float((i+turn)%9)*.125f;
                pass.Draw(t,turn&1 ? .5f : float(i%6)*.25f,turn%3 ? 6.f : float(i%13));
            }
            if (i&1) pass.Reset();
        }
        for (auto value:owned) Check(!value);
        std::putchar('\n');
    }
}
} // namespace visionpass
