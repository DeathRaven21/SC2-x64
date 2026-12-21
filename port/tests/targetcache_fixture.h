#pragma once
#include "float_fixture.h"

namespace targetcache {
using U=std::uint32_t;
using floats::Bits;
constexpr U count=9,copies=6,num=(count-1)*copies;
#define Check(ok) do { if (!(ok)) {std::fprintf(stderr,"targetcache %s:%d: %s\n",__FILE__,__LINE__,#ok);std::abort();} } while (false)
struct Point {float x,y,z;};
struct Target {
    Point p;
    bool dead,destroyed,ally,available,jammer;
};
struct Sample {
    Target members[count];
    U flags[num],tick,interval;
    float radius,shoot,tracking,protect;
    bool weapon,building,rush;
    explicit Sample(U i) {
        floats::Random r{0x44fd109+i*101};
        bool full=i%16==0;
        tick=i%31==0 ? ~0u:i;
        interval=full?0:r.Next()%7;
        radius=full?64:float(r.Next()%32);
        shoot=float(r.Next()%30);tracking=float(r.Next()%13)/4;
        protect=float(r.Next()%20);
        weapon=i%7;building=i%9==0;rush=!full && (i&1);
        for (auto& t:members) {
            t.p={float(8+r.Next()%48),0,float(8+r.Next()%48)};
            U mask=r.Next();
            t.dead=!full && mask%7==0;t.destroyed=!full && mask%11==0;
            t.ally=!full && mask%5==0;t.available=full || (mask&1);t.jammer=full || (mask&2);
        }
        for (auto& v:flags) v=full?0:r.Next()&32;
    }
};
inline U Id(U i) { return i+1; }
inline U BlipId(U j) { return 0xb0000000u+(num-j); }
template<class T> int Cases(int argc,char** argv) {
    T test;
    test.Resize();
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        Sample s(i);
        test.Prepare(s);
        test.Refresh(s.interval);
        test.Refresh(1);
        std::puts("");
    }
    return 0;
}
} // namespace targetcache
