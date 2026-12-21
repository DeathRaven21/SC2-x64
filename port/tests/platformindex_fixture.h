#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace platformindex {
using U=std::uint32_t;
constexpr unsigned Count=5;
inline U Bits(float x) { U v;std::memcpy(&v,&x,4);return v; }
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Emit(U v) { std::printf("%x ",v); }
struct Shape {
    U army;
    float x,y,z;
    float v[12];
};
template<class Fixture> int Cases(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]):256;
    Fixture f;
    for (int k=0;k<n;++k) {
        float x=2+float((197*k)%127)*.25f,z=2+float((31*k)%167)*.125f;
        float r=float(k%7)*.25f;
        for (U i=0;i<Count;++i) {
            constexpr U armies[Count]={0,1,31,33,2};
            float w=float((k+5*i)%11+1)*.5f,h=float((k+9*i)%13+1)*.25f;
            Shape b{armies[i],x,float(i*12)-4,z,
                {-w,-h,0, w,-h,1, -w,h,3, w,h,-1}};
            if (i==1) b.x+=w+r;
            if (i==2) b.z+=h+r+.0625f;
            if (i==3) b.z-=h+r;
            if (i==4) b.x+=float(k%9);
            f.Add(i,b,k%5!=0 || i!=1);
        }
        for (U mask:{1u,2u,4u,0x80000000u,~0u,0u}) {
            f.Query(false,x,z,r,mask,true);
            f.Query(true,x,z,r,mask,true);
        }
        f.Query(false,x,z,r,~0u,true);
        f.Query(false,x,z,r,~0u,false);
        f.Query(true,x,z,r,~0u,false);
        for (U i=0;i<Count;++i) {
            f.Remove(i);
            f.Query(false,x,z,r,~0u,true);
        }
        std::puts("");
    }
    return 0;
}
} // namespace platformindex
