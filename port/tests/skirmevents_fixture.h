#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace skirmevents {
using U=std::uint32_t;
inline constexpr char init[]=R"(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
)";
inline void Value(U value) { std::printf("%u ",value); }
inline constexpr U Limit=24;
struct Trial {
    U n;
    U Count() const { return n%17==0 ? 0 : 11+n%14; }
    U Split() const { return Count() ? n%(Count()+1) : 0; }
    U Kind(U j) const { return (j+n)%11; }
    U Repeat(U j) const { return n%23 ? (j+2*n)%3:0; }
    int Maximum(U j) const { return (n+j)%4-1; }
    int Minimum(U j) const { return (n^j)%5; }
    bool HasCategory(U j) const { return (n+j)%9!=0; }
    int Threat(U j) const { return (n+j)%9-2; }
    U Period() const { return n%6 ? 1+n%9 : 50; }
    const char* Resource(U j) const { return j%2 ? "ENERGY":"MASS"; }
    int Army(U step) const { return (n+step)%3; }
    unsigned Flags(U step) const { return (n+step)%4 ? 16:8; }
    int Ordinal(U step) const { return (n+step)%5 ? 37:38; }
    int Score(U step) const { return (n+step)%11; }
    float Funds() const { return (n%7)+0.75f; }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U count=argc>1 ? std::atoi(argv[1]):256;
    for (U i=0;i<count;++i) {
        Driver d(Trial{i});
        d.Dump();
        for (U step=0;step<24;++step) {
            d.Signal(step);
            Value(d.Tick());
            if (step%8==7) d.Dump();
        }
        std::puts("");
    }
    return 0;
}
} // namespace skirmevents
