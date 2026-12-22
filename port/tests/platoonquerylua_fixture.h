#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace platoonqueries {
using U=std::uint32_t;
inline constexpr const char* init=R"lua(
base={}
function p0:OnDestroy() callbacks=callbacks.."d" end
function p0:OnCreate(name) callbacks=callbacks.."c"..name end
local names={"alpha","alpha","BetaPlan_FarBeyondTheSmallStringThreshold",26,false,{},"","ab\000notpart"}
function sample(i)
    callbacks=""
    local run=p0:IsOpponentAIRunning()
    local who=p0:GetPersonality()
    local home=p0:GetSkirmishBase()
    assert(p0:GetBrain()==brain and (who==nil or who==u1) and (home==nil or home==base))
    local name=names[1+math.mod(i,9)]
    assert(p0:UniquelyNamePlatoon(name)==name)
    assert(p0:SwitchAIPlan(name)==name)
    assert(p0:UniquelyNamePlatoon(name,brain)==brain and p0:SwitchAIPlan(name,base)==base)
    result=tostring(run).." "..tostring(who==u1).." "..tostring(home==base).." "..
        p0:GetFactionIndex().." ["..p0:GetPlatoonUniqueName().."] ["..p0:GetSkirmishItemName()..
        "] ["..p0:GetSkirmishBaseName().."] ["..p0:GetAIPlan().."] ["..callbacks.."]"
end
)lua";
inline const char* Name(U i) {
    const char* names[]={"","outpost","a_name_longer_than_sixteen_chars","123456789012345","1234567890123456"};
    return names[i%5];
}
inline int Faction(U i) {
    int values[]={0,1,2,3,-1,0x7fffffff,-0x7fffffff,0x01000004};
    return values[i%8];
}
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    const U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) d.Trial(i);
    return 0;
}
} // namespace platoonqueries
