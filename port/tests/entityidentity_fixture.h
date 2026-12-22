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
    float X() const { return float(n%17)-8.f; }
    float Z() const { return float(n%9)-4.f; }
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
-- Campaign aura and transport scripts access these tables on Lua threads.
local expected={e.GetAIBrain(builder),e.GetAIBrain(actor),e.GetAIBrain(blip)}
function checkIdentity()
    for i,x in ipairs({builder,actor,blip}) do
        local brain=e.GetAIBrain(x)
        assert(brain==expected[i])
        result=result..(brain==receiver and 'B' or '-')
    end
    local loaded=unit_methods.GetCargo(builder)
    assert(table.getn(loaded)==table.getn(cargo))
    for i,unit in ipairs(loaded) do
        assert(unit==cargo[i])
        result=result..'+'
    end
end
local co=identityThread or coroutine.create(checkIdentity)
assert(coroutine.resume(co))
assert(coroutine.status(co)=='dead')
local mixed={builder,"pArEnT",actor,false,17,{},"child",actor,"missing",blip,builder}
local keys={[builder]="B",[actor]="A",[blip]="L",pArEnT="P",child="C"}
for _,list in ipairs({{},mixed,{builder,builder,actor,"child"}}) do
    local filtered=EntityCategoryFilterDown(selection,list)
    local count=EntityCategoryCount(selection,list)
    result=result.."/"..count..":"
    for _,v in ipairs(filtered) do result=result..(keys[v] or "?") end
    for _,r in ipairs({0,1,5,5.001,-5,12,"6"}) do
        local near=EntityCategoryCountAroundPosition(selection,list,{1,800,-1},r)
        result=result..","..near
    end
end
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
