#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace pump {
using U=std::uint32_t;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"frame pump check at %u\n",line);
        std::abort();
    }
}
inline U Bits(float x) { U n;std::memcpy(&n,&x,4);return n; }
constexpr const char* allocate="local t={} for i=1,8192 do t[i]={i} end";
struct Trial {
    U i;
    int Start() const { return i%37==3 ? 0x7ffffffd : int(i*98)-3; }
    float Fraction() const {
        constexpr float v[]{0,1,.75f,.25f,.01f,-.25f,.999999f};
        return v[(i/2)%7];
    }
    float Elapsed() const {
        const float v[]{0,.1f,.01f,.03125f,.5f,12.f,-.01f,-2.f,
                        std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()};
        return v[(i/4)%10];
    }
    int Speed() const { return int(i%21)-10; }
    bool Complete() const { return i&1; }
    bool Held() const { return i%5==4; }
    bool RunFree() const { return i%13==2; }
    U Size() const { return i%13==2 || i%29==7 ? 112 : i%14; }
    U Step() const { return 1+(i/13)%4; }
    int Tick(U index) const { return int(U(Start())+(index+1)/Step()); }
    bool Finished(U index) const { return (index+1)%Step()==0; }
};

struct Calls {
    Trial t{};
    U pending=0,taken=0,tasks=0,updates=0,speedChanges=0;
    void Begin(U i) {
        *this=Calls{};
        t.i=i;
    }
    bool Pending() { ++pending;return taken<t.Size(); }
    int Speed() { ++speedChanges;return t.Speed(); }
    void Stage(int tick,bool complete,float fraction,int sync) {
        ++tasks;
        std::printf("%d %u %08x %d ",tick,unsigned(complete),Bits(fraction),sync);
    }
    void Summary(bool first,bool second) {
        Check(tasks==1 && updates==1 && taken<=100);
        std::printf("%u %u %u %u %u\n",pending,taken,speedChanges,unsigned(first),unsigned(second));
    }
};
template<class Host> int Run(int argc,char** argv) {
    Host host;
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) host.Advance(i);
    return 0;
}
} // namespace pump
