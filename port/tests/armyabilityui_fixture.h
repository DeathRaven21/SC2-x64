#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace abilityui {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* names[]{"primary","SECONDARY","a slot with a long name","7","primary"};
constexpr const char* blueprints[]{"AbilityA","ability with a long name","c","numeric","duplicate"};
struct Trial {
    U index,count,focus;
    int tick;
    explicit Trial(U i):index(i),count(i%6),focus(i%17==0 ? ~0u : unsigned(i%13==0)),tick(int(i%23)+100) {}
    int Activation(U j) const { return (index+j)%7?tick-int((index+3*j)%11):-1; }
    int Cooldown(U j) const { return (index+j)%5?tick-int((index+7*j)%9):-1; }
    float Delay(U j) const { return (index+j)%3 ? .5f : 0.f; }
    float Wait(U j) const { return (index^j)&8 ? .25f : 0.f; }
    int Uses(U j) const { return int((index*3+j)%7)-1; }
    int Limit(U j) const { return (index&1)?9+int(j):-1; }
};
constexpr const char* probe=R"lua(
local fields={}
local function add(x) fields[#fields+1]=tostring(x) end
for _,key in ipairs({'primary','Primary','SECONDARY','secondary','a slot with a long name',7,'missing'}) do
    local allowed=CanUseArmyAbilityInSlot(key)
    add(select('#',CanUseArmyAbilityInSlot(key)))
    add(allowed)
    local info=GetArmyAbilityInfoForSlot(key)
    add(select('#',GetArmyAbilityInfoForSlot(key)))
    if info then
        local count=0
        for k,v in pairs(info) do count=count+1 end
        assert(count==4)
        add(info.Slot)
        add(info.Blueprint)
        add(info.Uses)
        add(info.MaxUses)
    end
end
result=table.concat(fields,':')
)lua";
template<class Driver> int Run(int argc,char** argv) {
    Driver scene;
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) scene.Test(Trial(i));
    return 0;
}
} // namespace abilityui
