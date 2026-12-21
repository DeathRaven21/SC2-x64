#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

namespace shieldlife {
using U=std::uint32_t;
inline U Bits(float x) { U u;std::memcpy(&u,&x,4);return u; }
inline void Check(bool condition) { if (!condition) std::abort(); }
inline void Show(U n) { std::printf(" %x",n); }
inline constexpr char setup[]=R"(
result=''
item={}
function item:OnShieldActivate() result=result..'/active' end
function item:OnHealthChanged(next,prev) result=result..'/'..next..':'..prev end
)";
struct Sample {
    U shape,team,tick;
    const char* material;
    float x,y,z,hp,regen,absorb,reflect;
    bool restore,owner,expire;
    explicit Sample(U n) : shape(n%3),team(n%2),tick(60+n*9),
        material(n%4==0?"":n%4==1?"missing":n%4==2?"field":"LONG OWNER TEXTURE"),
        x(1+(n%11)*.25f),y(1+(n%7)*.5f),z(1+(n%6)*.75f),hp(5.f+float(n%91)),
        regen(float(int(n%40)-7)*.5f),absorb(float(n%17)*.0625f),reflect(float(n%9)*.125f),
        restore((n/7)&1),owner((n/5)&1),expire((n/11)&1) {}
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::strtoul(argv[1],nullptr,0)):1024;
    Driver d;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        d.Run(Sample(i),i);
    }
    return 0;
}
} // namespace shieldlife
