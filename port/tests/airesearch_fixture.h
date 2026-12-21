#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace airesearch {
using U=std::uint32_t;
inline void Show(U n) { std::printf("%x ",n); }
inline constexpr char learned[]="Economy_Research_Learned_Count";
inline constexpr char init[]=R"(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
local defs={
    alpha={CATS='A',BuildRestrictionRemoval=false},
    beta={CATS='AB', Modifiers={{CATS='B'},{CATS='AB'},[4]={CATS='C'}}},
    gamma={CATS='ALL',BuildRestrictionRemoval=1},
    delta={CATS='C'},
    ['long-technology-name']={},
}
function import(path)
    assert(path=='/lua/sim/Research.lua')
    return {ResearchDefinitions=defs}
end
local log={}
local function record(x) log[#log+1]=tostring(x) end
local function note(self,name,level,key) record(self.id..name..'='..level..'.'..key) end
local function done(self,name,status) record(name..'='..status) end
for i=0,5 do _G['u'..i]={id=i,OnResearchedTechnologyAdded=note} end
function exercise(i)
    log={}
    u4.OnResearchedTechnologyAdded=note
    if i%6==0 then u4.OnResearchedTechnologyAdded=false end
    brain.OnResearchTechnology=done
    if i%11==1 then brain.OnResearchTechnology=false end
    record(brain:HasResearched("   "))
    record(brain:HasResearched("alpha"))
    record(brain:HasResearched("alpha,beta"))
    record(brain:HasResearched("beta, alpha"))
    record(brain:HasResearched("missing"))
    local a={'alpha','beta','beta','missing','long-technology-name'}
    if i%4==0 then a={} elseif i%4==1 then a={'beta','alpha'}
    elseif i%4==2 then a={'delta','gamma','beta','alpha'} end
    local b={'alpha','gamma','missing'}
    local enabled=i%2==1
    record(brain:ResearchRestrict(b,enabled)==enabled)
    record(brain:CompleteResearch(a)==a)
    record(brain:CompleteResearch(a)==a)
    record(brain:HasResearched("\talpha,beta \n"))
    record(brain:HasResearched("alpha"))
    local u=_G['u'..i%6]
    record(brain:ApplyAllResearchToUnit(u)==u)
    record(brain:StartResearch('alpha')==nil)
    brain:StartResearch('missing',nil)
    local amount=i%7+0.9
    if i%4==1 then amount='-5' elseif i%4==2 then amount=0 end
    brain:StartResearch('beta',amount,i%3==0)
    brain:StartResearch('gamma',2,i%5==2)
end
function finish()
    record(brain:HasResearched("alpha,beta,gamma,delta,long-technology-name"))
    result=table.concat(log,'|')
end
)";
inline U Categories(const std::string& name) {
    if (name=="A") return 1;
    if (name=="B") return 2;
    if (name=="C") return 4;
    return name=="AB" ? 3:7;
}
inline U Flags(U i,U j) {
    if (!j || j==4) return 0;
    return (i*31+j*73)%7;
}
inline U Level(U i,U key) { return (i+key)%3; }
inline U Status(U i,U key) { return ((i*7+key)%6==0?2:0)|(key%3==0?4:0); }

template<class Driver> int Cases(int n) {
    Driver d;
    for (int i=0;i<n;++i) {
        Show(i);
        d.Step(U(i));
        std::puts("");
    }
    return 0;
}
} // namespace airesearch
