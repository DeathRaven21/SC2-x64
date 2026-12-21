#pragma once
#include "freshproduction_fixture.h"

namespace armycommands {
using namespace freshproduction;
struct Trial : Plan {
    U n;
    explicit Trial(U i):Plan(i,false,nullptr),n(i) {
        count=2;
        teamOptions+=R"lua(
definitions={laser={COST=2,TIME=4},tank={COST=1,TIME=1,BuildRestrictionRemoval='MOBILE'}}
local brain=import('/lua/sim/aibrain.lua').AIBrain
function brain:OnResearchTechnology(name,phase)
    result=result..'/'..name..':'..phase
end
)lua";
    }
    std::string Color() const {
        static const char* options[]={"0","1","-1","2","5","abc","01","-0"};
        return std::string("SetArmyColor ")+options[n%8]+" "+(n%3==0?"a321FF98":"10482716")+" "
              +(n%5==0?"0xffaaffaa":"9021f")+((n&8)?" extra":"");
    }
    bool Enabled() const { return !(n&16); }
    U Side() const { return n%2; }
};
template<class D> void RunCommands(const Trial& t,D& d) {
    d.Execute("SetArmyColor");
    d.Execute(t.Color().c_str());
    d.Execute("CompleteAllResearch");
    d.Trace();
    d.Execute("CompleteAllResearch");
    d.Probe("UnlockAllUnitsNoResearch(2) UnlockAllResearch('ARMY_1')");
    d.Trace();
}
} // namespace armycommands
