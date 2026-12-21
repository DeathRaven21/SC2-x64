#pragma once
#include "transferlua_fixture.h"
#include <fstream>
#include <iterator>

namespace completion {
using namespace transferlua;
struct Session : Case {
    explicit Session(U i):Case(i) { masks[6]=n%13==2?1:0; }
    bool Campaign() const { return n&1; }
    bool Full() const { return n&2; }
    bool WasIgnoring() const { return n&4; }
    bool Protected() const { return n%11==7; }
    float Rate() const { return 1.25f+float(n%4); }
    float Time() const { return float(1+n%9)*.25f; }
    std::string Program(const std::string& members) const {
        char values[252];
        std::snprintf(values,sizeof values,
            "local campaign,full,unlimited,protect=%d,%d,%d,%d\n",
            int(Campaign()),int(Full()),int(WasIgnoring()),int(Protected()));
        return std::string(values)+"local methods={\n"+members+R"(
}
captor={label="C"}
categories={TRANSPORTATION=transportation}
ScenarioInfo={CampaignMode=campaign==1}
receiver.IgnoreArmyCaps=unlimited==1
SetArmyUnitCap(2,10)
SetIgnoreArmyUnitCap(2,receiver.IgnoreArmyCaps)
for _,u in ipairs({builder,captor,actor}) do
    u.GetAIBrain=entity_methods.GetAIBrain
    u.GetArmy=entity_methods.GetArmy
    u.GetEntityId=entity_methods.GetEntityId
    u.SetCapturable=unit_methods.SetCapturable
    u.IsCapturable=unit_methods.IsCapturable
    u.IsDead=methods.IsDead
    u.Dead=false
end
builder:SetCapturable(true)
builder.OnStartBeingCaptured=function(self,c) assert(c==captor) result=result.."s" end
captor.OnStartCapture=function(self,u) assert(u==builder) result=result.."S" end
captor.OnStopCapture=function(self,u) assert(u==builder) result=result.."T" end
builder.OnStopBeingCaptured=function(self,c)
    assert(c==captor) result=result.."t"
    if protect==1 then self:SetCapturable(false) end
end
builder.Kill=function(self) self.Dead=true result=result.."K" end
builder.Callbacks={
    OnCaptured={Call=function(_,u)
        assert(u==builder)
        result=result.."C"
        if full==1 then SetArmyUnitCap(2,0) end
    end},
    OnCapturedNewUnit={Call=function(_,u,c)
        assert(c==captor)
        assert(u==nil or (u==actor and u:GetArmy()==c:GetArmy()))
        result=result..(u and "N" or "R")
    end},
}
builder.OnCaptured=methods.OnCaptured
builder.OnFailedBeingCaptured=function() result=result.."x" end
captor.OnFailedCapture=function() result=result.."X" end
)";
    }
};

// Normal runs exercise the native bindings with a compact test callback.
// The corpus runner passes both methods extracted from the supplied unit script.
inline constexpr char commands[]=R"(
IsDead=function(self) return self.Dead end,
OnCaptured=function(self,other)
    if not self:IsCapturable() then self:Kill() return end
    self.Callbacks.OnCaptured:Call(self)
    local changed=ChangeUnitArmy(self,other:GetArmy())
    self.Callbacks.OnCapturedNewUnit:Call(changed,other)
end,
)";
template<class D> int Cases(int argc,char** argv) {
    std::string script=commands;
    if (argc>3) {
        std::ifstream input(argv[3],std::ios::binary);
        if (!input) return 2;
        script.assign(std::istreambuf_iterator<char>(input),{});
        if (script.empty()) return 2;
    }
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U n=0;n<count;++n) {
        anires::sequence=n;
        std::printf("%u ",n);
        Session q(n);
        D driver(q,script);
        driver.Run();
        driver.Trace();
    }
    return 0;
}
} // namespace completion
