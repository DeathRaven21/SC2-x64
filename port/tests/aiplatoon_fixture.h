#pragma once
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <string>

namespace aiplatoon {
using U=std::uint32_t;
inline constexpr U size=13,count=11;
inline const char* Name(U i) {
    constexpr const char* names[]{"ArMyPOOl","Ground","air","sea","5","Air","deployment_group_LARGE",
                                  "","Aux","reserve","patrol"};
    return names[i];
}
inline const char* Pattern(U i) { return i%3 ? "line":"heavy"; }
inline const char* Behavior(U i) { return i%4 ? "march":"go"; }
inline std::string Var(U i) { return "p"+std::to_string(i); }
inline std::string UnitVar(U i) { return "u"+std::to_string(i); }
inline U Id(U i) { return 0x404000+((i+7)*5)%size; }
inline void Print(U n) { std::printf("%x,",n); }

inline constexpr const char* init=R"lua(
brain,other,expired={}, {}, {}
setmetatable(brain,{__index=moho.aibrain_methods})
local units,platoons={},{}
for j=0,12 do units[j]={id=j} _G['u'..j]=units[j] end
local added,inserts='',0
local function notify(self)
    added=added..self.id..':'
    return 41,42
end
for j=0,10 do
    local p={id=j}
    if j%5==0 then p.OnUnitsAddedToPlatoon=false elseif j~=4 then p.OnUnitsAddedToPlatoon=notify end
    platoons[j]=p
    _G['p'..j]=p
end
local insert=table.insert
table.insert=function(t,p,...) inserts=inserts+1 return insert(t,p,...) end
function sample(i)
    added,inserts='',0
    local names={'armyPool','gROUND','AIR','sea','5','Air','Deployment_Group_large','','aux','reserve','patrol'}
    local j=i%11
    local target=platoons[j]
    local list={}
    for k=1,i%19 do list[k]=units[(i*3+7*k)%13] end
    local role=({'Attack','Guard','Scout','Artillery','Support','Unassigned'})[i%6+1]
    local arg=({target,names[j+1],'missing'})[math.floor(i/3)%3+1]
    local formation=({'None','Somewhere_Over_The_Rainbow',false,15})[math.floor(i/5)%4+1]
    local v
    if i%5==1 then v=brain:AssignUnitsToPlatoon(arg,list,role,nil)
    elseif i%5==2 then v=brain:AssignUnitsToPlatoon(arg,list,role,formation,'extra')
    elseif i%5==3 then v=brain:AssignUnitsToPlatoon(arg,17,role,formation)
    else v=brain:AssignUnitsToPlatoon(arg,list,role,formation) end
    local args={names[j+1],i%11,{},false,'missing'}
    local chosen=args[math.floor(i/7)%5+1]
    local lookup=brain:GetPlatoonUniquelyNamed(chosen)
    local ai=brain:GetNumPlatoonsWithAI(({false,17,'march','GO',{},'absent'})[i%6+1])
    local templates=brain:GetNumPlatoonsTemplateNamed(({'LINE','heavy','absent',2,false})[i%5+1])
    local ids={}
    for k,p in ipairs(brain:GetPlatoonsList()) do ids[k]=p.id end
    result=table.concat({i,tostring(v),type(v),lookup and lookup.id or '-',ai,templates,
        tostring(brain:PlatoonExists(target)),tostring(brain:PlatoonExists(expired)),
        added,inserts,table.concat(ids,',')},' ')
end
)lua";

template<class T> int Run(int argc,char** argv) {
    T scene;
    auto n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) scene.Trial(i);
    return 0;
}
} // namespace aiplatoon
