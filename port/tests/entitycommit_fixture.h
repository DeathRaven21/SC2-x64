#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace entitycommit {
using U=std::uint32_t;
using Vec=gpg::Vector3;
using floats::Print;
struct Pose { float w,x,y,z; Vec position; };
struct History { Pose poses[25]{}; U index=0; };
struct Box { Vec center,axis[3],extent; };
static_assert(sizeof(Pose)==28 && sizeof(History)==704 && sizeof(Box)==60);
inline void Check(bool v) { if (!v) std::abort(); }
inline void Raw(const void* v,unsigned size) { std::fwrite(v,1,size,stdout); }
template<class T> void Raw(const T& v) { Raw(&v,sizeof(v)); }
struct Input {
    U shape,index,tick;
    bool unit,history,intel;
    Box box{{},{ {1,0,0},{0,1,0},{0,0,1} },{0.75f,1.75f,1.125f}};
    Vec offset;
    float skirt[4],size[3];
    Pose pose[3];
    float scale;
    Input(unsigned i,floats::Random& rng) {
        unit=i&1;
        shape=(i/2)%3;
        history=i&8;
        intel=i&16;
        index=i%4 ? rng.Next()%25 : 24;
        tick=i%5 ? rng.Next()%600 : 0x7ffffffb;
        auto f=[&] { return float(int(rng.Next()%65)-32)*0.125f; };
        offset={f(),f(),f()};
        for (float& v:skirt) v=f();
        for (float& v:size) v=0.25f+float(rng.Next()%120)*0.25f;
        skirt[2]+=8;
        skirt[3]+=6;
        pose[0]={1,0,0,0,{16+f(),f(),16+f()}};
        pose[1]={0.70710677f,0,0.70710677f,0,{47+f(),f(),30+f()}};
        pose[2]={f(),f(),f(),f(),{64+f(),f(),50+f()}};
        if (i&32) pose[1]=pose[0];
        if (i&64) pose[2]=pose[1];
        if (!shape && i%7==0) pose[2].w=floats::FromBits(0x7f800041);
        scale=i%3 ? f() : floats::FromBits(0x7f801234);
    }
};
template<class Engine> int Run(int argc,char** argv) {
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):2048;
    floats::Random r{0x75e9d0};
    for (unsigned i=0;i<n;++i) {
        Input v(i,r);
        Engine e(v);
        e.Apply();
        e.Trace();
        e.Pending(v.pose[1],v.scale);
        e.Pending(v.pose[1],v.scale);
        e.Trace();
        e.Apply();
        e.Trace();
        e.Unlink();
        e.Advance(10);
        e.Apply();
        e.Trace();
        e.Advance(1);
        e.Place();
        e.Trace();
        e.Advance(2);
        e.Set(v.pose[2]);
        e.Trace();
        e.Refresh();
        e.Trace();
        e.HistoryState();
        if (v.history) {
            for (int sample=-26;sample<=52;++sample) e.Past(sample);
            e.Past(0x7fffffff);
            e.Past(-0x7fffffff-1);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace entitycommit
