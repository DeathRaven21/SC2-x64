#pragma once
#include "freshgame_fixture.h"

namespace freshgame {
struct ResearchPlan : Request {
    bool clear,interrupt;
    explicit ResearchPlan(U i):Request(i),clear(i%2==1),interrupt(i%8>=4) {
        count=(i/8)%2+1;
        focusArmy=(i/16)%count;
        teamOptions=R"(
definitions={alpha={COST=2,ENERGY=3,MASS=4,TIME=0.3,
    BOOSTS={{COST=3,ENERGY=4,MASS=5,TIME=0.2}}}}
function importBrain()
    local b=import('/lua/sim/aibrain.lua').AIBrain
    function b:OnResearchTechnology(name,phase)
        result=result..'/'..name..':'..phase
    end
end
importBrain()
)";
        if (i%4>=2) teamOptions+="definitions.alpha.CATS='ALLUNITS'\n";
    }
    const char* Orders() const {
        return clear ? "IssueResearchCommand(0,2) IssueResearchCommand(0,2,1,true)"
                     : "IssueResearchCommand(0,2) IssueResearchCommand(0,2,1,false)";
    }
    U BoostBeat() const { return interrupt?2:16; }
    const char* Boost() const {
        return interrupt?"IssueResearchCommand(0,3,2,true)":"IssueResearchCommand(0,3,2)";
    }
    U Expected() const { return clear || interrupt?1:2; }
    float ResearchLeft() const { return 39.f-2.f*Expected()-3.f; }
};
} // namespace freshgame
