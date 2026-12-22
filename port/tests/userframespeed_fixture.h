#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace framespeed {
using U=std::uint32_t;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"speed check at %u\n",line);
        std::abort();
    }
}
inline U Bits(float x) {
    U n;
    std::memcpy(&n,&x,4);
    return n;
}
constexpr const char* names[]{"wld_SkewRateAdjustBase","wld_SkewRateAdjustMax","wld_RunWithTheWind"};
struct Trial {
    U i;
    int Speed() const { return int(i%21)-10; }
    float Skew() const { return float(int((i*71)%131)-65)*.125f; }
    bool Session() const { return i%5!=0; }
    bool Held() const { return (i>>1)&1; }
    bool Complete() const { return (i>>2)&1; }
    float Fraction() const {
        const float values[]{0,.625f,1,-.125f,1.125f,.99999f,.001f};
        return values[i%7];
    }
};

template<class Host> int Run(int argc,char** argv) {
    Host host;
    for (auto* name:names) host.Describe(name);
    host.Settings();
    auto n=argc>1 ? U(std::atoi(argv[1])) : 2048;
    for (U i=0;i<n;++i) {
        if (i%128==32) {
            host.Set("wld_SkewRateAdjustBase 1.125");
            host.Set("wld_SkewRateAdjustMax 1.75");
            host.Set("wld_RunWithTheWind true");
        } else if (i%128==64) {
            host.Set("wld_SkewRateAdjustMax 0.75");
            host.Set("wld_RunWithTheWind false");
        } else if (i%128==96) {
            host.Set("wld_SkewRateAdjustBase 1.03");
            host.Set("wld_SkewRateAdjustMax 1.1");
        }
        if (!(i%32)) host.Settings();
        host.Sample(Trial{i});
    }
    return 0;
}
} // namespace framespeed
