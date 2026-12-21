#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace damagearea {
using U=std::uint32_t;
using floats::Bits;
using Vec=gpg::Vector3;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"damagearea:%d\n",line);std::abort(); }
}
constexpr U n=26;
constexpr char setup[]=R"(
function absorb(self,from,amount,kind)
    result=result..'A'..self.id..'/'..amount..';'
    return self.id==22 and 1.25 or self.id==23 and 3 or self.id==24 and 0 or 6
end
function hit(self,from,amount,v,kind)
    result=result..'H'..self.id..'/'..(from and from.id or '-')..'/'..amount..
        '/'..v[1]..','..v[2]..','..v[3]..'/'..kind..';'
end
for i=0,25 do
    _G['e'..i]={id=i,OnGetDamageAbsorption=absorb,OnDamage=hit}
end
)";
inline U Flags(U j) { return j%11 ? 0x100u<<(j%4) : 0x10u; }
struct Scene {
    Vec origin{12,4,12};
    gpg::Sphere shapes[n];
    float amount,inner,outer;
    bool friendly,self,neutral;
    U source,mask,method;
    explicit Scene(U i) {
        floats::Random r{i*0x831563u+139};
        mask=r.Next();
        method=i%13==0?0:1+(i&1);
        source=r.Next()%4;
        amount=float(int(r.Next()%28)-3)*.5f;
        inner=float(r.Next()%12)*.5f;
        outer=inner+float(r.Next()%14)*.5f;
        friendly=mask&1; self=mask&2; neutral=mask&4;
        for (auto& s:shapes) {
            auto offset=[&] { return float(int(r.Next()%65)-32)*.25f; };
            s={{12+offset(),4+offset()*.25f,12+offset()},.25f+float(r.Next()%16)*.25f};
        }
        shapes[22]={{14,4,12},2.f};
        shapes[23]={{16,4,12},3.f};
        shapes[24]={{12,4,12},1.f};
        shapes[25]={{12,4,13.5f},mask&8 ? 1.6f:1.5f};
        shapes[2]={{14,4,12},.25f};
    }
};
template<class D> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::strtoul(argv[1],nullptr,10)):1024;
    D d;
    for (U i=0;i<count;++i) d.Step(Scene(i));
    return 0;
}
} // namespace damagearea
