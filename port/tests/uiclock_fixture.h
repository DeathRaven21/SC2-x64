#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

namespace uiclock {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
inline float Number(U u) { float f;std::memcpy(&f,&u,4);return f; }
inline double now;
inline double Elapsed() { return now; }
struct Trial {
    U i;
    int Tick() const {
        constexpr int values[]={0,9,10,19,599,600,35999,36000,863999,864000,864001,-19,-609,-36001,
                                16777219,-16777219,2147483647,-2147483647-1};
        return i%7?values[(i/7)%18]:int(2654435761u*i);
    }
    float Fraction() const {
        constexpr float values[]={0,.5f,.99999994f,1.f,-.5f,-.99999994f,1.125f};
        return values[i%7];
    }
    double Time() const { return double(Tick())/10.+Fraction(); }
    float Input() const {
        constexpr U words[]={0,0x80000000,0x3fe00000,0x42f0ffff,0xc1780000,0x7fc12345,0x7f800000,0xff800000,
                             0x4f000000,0xcf000000,0x4effffff,0xceffffff};
        return i%4?float(Time()):Number(words[i/4%12]);
    }
};
constexpr const char script[]=R"(
game=GetGameTimeSeconds()
system=GetSystemTimeSeconds()
result=GetGameTime()..' '..GetSystemTime()..' '..FormatTime(arg)
       ..' '..FormatTime('120')..' '..FormatTime(false)..' '..FormatTime()
)";
template<class Runner> int Cases(int argc,char** argv) {
    Runner h;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        now=t.Time();
        std::printf("%u %016llx ",i,(unsigned long long)h.Span(t.Tick(),int(i),-int(i),int(i*113)));
        h.Run(t);
    }
    return 0;
}
} // namespace uiclock
