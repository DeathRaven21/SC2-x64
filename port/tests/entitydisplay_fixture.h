#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace entitydisplay {
using U=std::uint32_t;
inline constexpr const char* names[]={"BaSE","Emissive Shield Hull","BASE","","B\x8e"};
inline constexpr const char* requests[]={"Base","bASE","EMISSIVE shield HULL","unknown","", "b\x8e"};
inline constexpr U modes[]={1,2,4,1};
inline void Check(bool b) { if (!b) std::abort(); }
struct Sample {
    U focus,previous,alliance,mask;
    bool Flag(unsigned bit) const { return (mask>>bit)&1; }
    U Mode(unsigned i) const { return modes[(mask>>(9+2*i))&3]; }
    U Blips() const { return (mask>>6)&3; }
    U Lods() const { return (mask>>17)%3; }
    U Sets() const { return (mask>>21)%6; }
};
inline void Show(U mode,U flag,bool dirty) { std::printf(" %u%u%d",mode,flag,dirty); }
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::strtoul(argv[1],nullptr,0)):2048;
    U seed=0x75e4e0;
    for (U i=0;i<n;++i) {
        seed=seed*1664525u+1013904223u;
        Sample q{i%3-1,(i/3)%3-1,i/9%3,seed};
        Driver d(q);
        std::printf("%u",i);
        for (U k=0;k<4;++k) {
            d.Set(k,0,q.Mode(0));d.Set(k,1,q.Mode(1));
            d.Set(k,2,q.Mode(2));d.Set(k,3,q.Mode(3));
        }
        for (auto* key:requests) d.Texture(key);
        std::putchar('\n');
    }
    return 0;
}
} // namespace entitydisplay
