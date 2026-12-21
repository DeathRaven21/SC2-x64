#pragma once
#include "float_fixture.h"
#include <algorithm>

namespace attackselection {
using U=std::uint32_t;
using floats::Bits;
#define Check(ok) do { if (!(ok)) {std::fprintf(stderr,"attackselection %s:%d: %s\n",__FILE__,__LINE__,#ok);std::abort();} } while (false)
constexpr unsigned count=5;
struct Target {
    float x=0,y=0,z=0;
    U army=1,flags=16,layer=1;
    bool dead=false,destroyed=false,parent=false,building=false,excluded=false;
    bool blip=false,missing=false;
};
struct Sample {
    Target targets[count];
    U masks[4]{31},levels=1,blocked=count,benign=0,curr=count,secondary=count,third=count,offset=0;
    float radius=20,max=16,min=0,arc=180;
    bool manualArc=false,initiate=false,motion=false,unpack=false,relocate=false,check=false;
    bool latch=false,prefer=false,unique=false,attacking=false,validate=false;
    U length=count;
    explicit Sample(U i) {
        floats::Random r{0xc08074u+i*53};
        for (U j=0;j<count;++j) {
            auto& t=targets[j];
            t.x=float(4+j);t.y=1;t.z=float(12-j);
        }
        if (i<64) {
            secondary=i%5;third=(i+3)%5;
            curr=(i&1)?3:count;latch=i&2;prefer=i&4;unique=i&8;
            targets[2].flags=i&16?0:16;targets[4].blip=i&32;
            return;
        }
        for (auto& t:targets) {
            t.x=float(r.Next()%19)-1;t.y=float(r.Next()%5)-1;t.z=float(r.Next()%18);
            U f=r.Next();
            t.blip=f&1;t.missing=f%13==0;
            t.flags=(f&4)?0:16;t.layer=(f&8)?16:1;
            t.dead=f%31==0;t.destroyed=f%19==0;t.excluded=f%29==0;
            t.army=f%11==0 ? 2:f%23==0 ? ~0u:1;
            t.parent=f%7==0;t.building=f%9==0;
        }
        U flags=r.Next();
        curr=r.Next()%7;secondary=r.Next()%7;third=r.Next()%7;
        blocked=r.Next()%8;benign=(flags&1)?0:1u<<(r.Next()%count);
        max=float(2+r.Next()%18);min=float(r.Next()%6);
        radius=float(5+r.Next()%15);arc=(flags&2)?180:90;
        manualArc=flags&4;initiate=flags&8;motion=flags&16;unpack=flags&32;
        relocate=flags&64;check=flags&128;latch=flags&256;prefer=flags&512;
        unique=flags&1024;attacking=flags&2048;validate=flags&4096;
        if (i%11==0) length=r.Next()%6;
        levels=i%17==0 ? 0:1+r.Next()%4;
        offset=r.Next()%3;
        for (U j=0;j<levels;++j) masks[j]=r.Next()&31;
        if (i%3==0 && levels) masks[levels-1]=31;
    }
};
template<class T> int Cases(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):8192;
    T test;
    test.CheckVector();
    for (U i=0;i<n;++i) {
        Sample s(i);test.Prepare(s);
        test.Choose(s,false);test.Choose(s,true);
        std::putchar('\n');
    }
    return 0;
}
} // namespace attackselection
