#pragma once
#include "float_fixture.h"
#include <string>

namespace unitlinks {
using U=std::uint32_t;
constexpr U count=7;
struct Trial {
    U n,first,size,mode,linked,escort,ferry,flags;
    bool transport,dead,destroyed;
    float point[3]{};
    explicit Trial(U i) : n(i) {
        floats::Random r{0x7d0110+i};
        first=r.Next()%count;
        size=i%(count+1);
        mode=(i/3)%5;
        linked=r.Next()%(count+1);
        escort=r.Next()%(count+1);
        ferry=r.Next()%(count+1);
        flags=r.Next()|4;
        transport=i%7!=2;
        dead=i%13==1;
        destroyed=i%11==3;
        if (i%5==1) point[0]=-0.f;
        if (i%5>=2) for (auto& v:point) v=r.Value();
    }
};
inline const char* init=R"(
brain,other,actor={},{},{}
for i=0,6 do _G["peer"..i]={index=i} end
function sample()
    local m,u=unit_methods,actor
    result=''
    local function record(...)
        assert(select('#',...)==1)
        local v=...
        if v then assert(v==_G['peer'..v.index]) end
        result=result..(v and v.index or '-')..','
    end
    record(m.GetGuardedUnit(u))
    local guards=m.GetGuards(u)
    assert(type(guards)=='table' and select('#',m.GetGuards(u))==1)
    result=result..#guards..':'
    for _,v in ipairs(guards) do record(v) end
    local before=guards[1]
    guards[1]=false
    assert(m.GetGuards(u)[1]==before)
    record(m.GetEscortedUnit(u))
    local a=m.GetEscorts(u)
    assert(type(a)=='table' and select('#',m.GetEscorts(u))==1)
    result=result..#a..':'
    for _,v in ipairs(a) do record(v) end
    local first=a[1]
    a[1]=false
    assert(m.GetEscorts(u)[1]==first)
    record(m.GetTransportFerryBeacon(u))
    record(m.GetTeleportBeacon(u))
    assert(select('#',m.HasValidTeleportDest(u))==1)
    result=result..tostring(m.HasValidTeleportDest(u))..','
    record(m.GetTeleportBeacon(u))
end
)";
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) d.Play(Trial(i));
    return 0;
}
} // namespace unitlinks
