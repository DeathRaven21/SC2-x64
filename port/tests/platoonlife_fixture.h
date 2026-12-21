#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <string>

namespace platoonlife {
using U=std::uint32_t;
constexpr U count=12;
inline U Id(U k) { return ((k*7)%count)+0x100002; }
inline U Kind(U k) { return (k*2)%3; }
inline U State(U k,U trial) { return (k+trial*3)%11; }
constexpr const char* ids[]{"Armored","Bomber","Other"};
constexpr const char* patterns[]{"tiny","mobile forces","beachhead","Main Fire Support Column"};
constexpr const char* changed[]{"changed","a","A",nullptr,"Ground","New Name"};
constexpr const char* init=R"lua(
brain,other={},{}
setmetatable(brain,{__index=moho.aibrain_methods})
local log=''
local function record(x) log=log..x..';' end
local proto={}
proto.__index=proto
function proto:OnCreate(plan)
    record('new='..plan)
    self.plan=plan
end
function proto:OnDestroy()
    record('end='..self.plan)
end
function proto:OnUnitsAddedToPlatoon() record('add') end
function import(path)
    assert(path=='/lua/ai/platoon.lua')
    record('import')
    return {Platoon=proto}
end
function create(i)
    log=''
    local formation=({'Vee','Line','None','Stacked formation with supports'})[(i%4)+1]
    local pattern=({'tiny','mobile forces','beachhead','Main Fire Support Column'})[(i%4)+1]
    local plan=({'a','A','Ground','Plan with twenty letters'})[(i%4)+1]
    if i%4==1 then group=brain:MakePlatoon(pattern,plan)
    else
        group=brain:MakePlatoon({pattern,plan,
            {'ARMORED',5,(i%6)-1,'Attack',formation},
            {'Bomber',0,(i%5)+1,'Support','Wide'},
            false,{'armored',0,8,'Attack','ignored'},
            {'absent',0,30,'Scout','Scout Formation'}})
    end
    assert(group and brain:PlatoonExists(group))
    result=log..group.plan
end
function finish(i)
    local x
    if i%3==0 then
        x=brain:DisbandPlatoon(group)
        assert(x==group)
    else
        x=brain:DisbandPlatoonUniquelyNamed('teSt Group')
        assert(x=='teSt Group')
    end
    assert(not brain:PlatoonExists(group))
    result=log..tostring(brain:GetPlatoonUniquelyNamed('test group'))
end
function fallback()
    import=function(path) return {} end
    local p=brain:MakePlatoon("fallback","none")
    assert(p and brain:PlatoonExists(p))
    brain:DisbandPlatoon(p)
    assert(not brain:PlatoonExists(p))
end
function invalid()
    assert(not brain:MakePlatoon(nil,'not a template'))
    assert(not brain:MakePlatoon('missingAI'))
    assert(not brain:MakePlatoon('notAI',12))
    assert(brain:DisbandPlatoonUniquelyNamed('unknown')=='unknown')
    assert(brain:DisbandPlatoonUniquelyNamed(false)==false)
    assert(brain:DisbandPlatoon(pool)==pool)
    assert(brain:PlatoonExists(pool))
end
)lua";
template<class Driver> int Run(int argc,char** argv) {
    Driver scene;
    auto n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        scene.Create(i);
        scene.Examine();
        scene.Change(changed[i%6]);
        scene.Examine();
        scene.Finish(i);
        std::puts("");
    }
    scene.DestroyPool();
    return 0;
}
} // namespace platoonlife
