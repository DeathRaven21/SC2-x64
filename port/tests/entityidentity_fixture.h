#pragma once
#include "transferlua_fixture.h"

namespace identity {
using namespace transferlua;
struct Trial : Case {
    explicit Trial(U i):Case(i) {}
    U Id(U i) const {
        if (i>0) return 7+(i+n)%4;
        U ids[]{0,17,0x7fffffff,0x80000000u,~0u,0xf0000000u,n*91236753u};
        return ids[n%7];
    }
    bool Ownerless() const { return n%5==2; }
    bool Missing() const { return n%7==0; }
    U Mask() const { return (n*53+3)&31; }
    bool Cargo(U i) const { return n&(4u<<i); }
};
inline constexpr char script[]=R"(
local e=entity_methods
local function probe(x)
    local entity=IsEntity(x)
    assert(type(entity)=="boolean")
    result=result..(entity and "E" or "-")
    if not entity then return end
    for _,fn in ipairs({IsUnit,IsProp,IsBlip,IsProjectile}) do
        local ok,y=pcall(fn,x)
        result=result..(not ok and "!" or y==nil and "-" or y==x and "+" or "?")
    end
end
for _,x in ipairs({builder,actor,blip,prop,projectile,receiver,{},17,false,"x"}) do probe(x) end
probe(nil)
result=result.." "
local function record(x)
    result=result..e.GetEntityId(x).."/"..e.GetArmy(x).."/"
        ..(e.GetAIBrain(x)==receiver and "B" or "-")
        ..(EntityCategoryContains(selection,x) and "+" or "-").." "
end
record(builder)
record(actor)
record(blip)
for _,k in ipairs({"PaReNt","child","missing",17,{},false}) do
    result=result..(EntityCategoryContains(selection,k) and "Y" or "N")
end
result=result.." "
local cargo=unit_methods.GetCargo(builder)
for _,unit in ipairs(cargo) do record(unit) end
)";
inline constexpr char tables[]="blip={} a={} b={} c={} prop={} projectile={}";
inline const char* names[]={"a","b","c"};

template<class D> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        Trial q(i);
        std::printf("%u ",i);
        D d(q);
        d.Run(q);
        d.Trace();
    }
    return 0;
}
} // namespace identity
