#pragma once
#include "float_fixture.h"
#include <string>

namespace unitqueuelua {
using U=std::uint32_t;
constexpr U capacity=8;
constexpr auto init=R"(
brain,other,actor={},{},{}
for i=1,8 do _G['cmd'..i]={id=i} end
local insert=table.insert
local inserts=0
table.insert=function(...)
    assert(select('#',...)==2)
    inserts=inserts+1
    return insert(...)
end
function sample()
    local u,m=actor,unit_methods
    local function noReturn(...) return select('#',...)==0 end
    local function point(v) return v[1]..','..v[2]..','..v[3] end
    inserts=0
    local q=m.GetCommandQueue(u)
    local details=m.GetDetailedCommandQueue(u)
    if q then assert(m.PrintCommandQueue(u)==u) else assert(noReturn(m.PrintCommandQueue(u))) end
    result=inserts..';'
    if q then
        assert(#q==#details)
        for i,c in ipairs(q) do
            assert(c==_G['cmd'..c.id])
            local d=details[i]
            local n=0
            for k,v in pairs(d) do n=n+1 end
            result=result..c.id..':'..n..':'..d.type..':'..tostring(d.entityid)..':'..point(d.position)..'/'
        end
        q[1]=nil
        assert(m.GetCommandQueue(u)[1]~=nil or #details==0)
    else
        assert(noReturn(m.GetCommandQueue(u)) and noReturn(m.GetDetailedCommandQueue(u)))
        result=result..'missing'
    end
    local function order(...)
        assert(select('#',...)==1)
        local entry=...
        if entry then assert(_G['cmd'..entry.id]==entry) end
        result=result..(entry and entry.id or '-')..','
    end
    order(m.GetBuildOrder(u))
    for _,i in ipairs({-1,0,1,2,3.75,'4',8,9,999,false}) do order(m.GetBuildOrder(u,i)) end
    order(m.GetBuildOrder(u,3,2))
    result=result..m.GetNumBuildOrders(u,allowed)..':'..m.GetNumBuildOrders(u,otherMask)..';'
    local v=m.GetCurrentMoveLocation(u)
    assert(select('#',m.GetCurrentMoveLocation(u))==1)
    result=result..(v and point(v) or tostring(v))
end
)";
struct Trial {
    bool present,builder;
    U ordinal,remaining[capacity];
    U size,offset;
    U types[capacity];
    float positions[capacity][6];
    const char* unitName;
    const char* buildName;
    explicit Trial(U i) : present(i%19!=3),size((i/7)%9),offset((i/3)%capacity) {
        builder=i%5!=0;
        ordinal=i%3==0 ? 0:i%3==1 ? 71:145;
        floats::Random r{0x7d14d0+i};
        for (U j=0;j<capacity;++j) {
            types[j]=i%4 ? (i+13*j)%46:9+(j%2);
            remaining[j]=(i*11+j*13)%81;
            if ((i+j)%7==1) remaining[j]=~U(0);
            for (auto& f:positions[j]) f=r.Value();
        }
        unitName=i&1 ? "uef_mobile_artillery":"unit";
        buildName=i&2 ? "long_blueprint_identifier_01":"target";
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) d.Play(Trial(i));
    return 0;
}
} // namespace unitqueuelua
