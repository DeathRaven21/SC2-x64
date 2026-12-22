#pragma once
#include "freshproduction_fixture.h"

namespace armyscore {
using namespace freshproduction;
struct Trial : Plan {
    U n;
    explicit Trial(U i):Plan(i,false,nullptr),n(i) {
        count=1+n%3;
        if (n%5) records.insert(records.rfind("'MOBILE'"),"'EXPERIMENTAL',");
        teamOptions+="\npoints="+std::to_string(int(n%53)*13-30)+R"lua(
local brain=import('/lua/sim/aibrain.lua').AIBrain
function brain:CalculateScore()
    points=points+7.25
    result=result..'/'..points
    return points
end
)lua";
    }
    U Tick(U stage) const { return n%13==0 ? ~U(stage):n*701+stage*137; }
    int Extra(U index) const {
        return (int((index*7+n)%19)-9)*16;
    }
    int Kills(U j) const { return int(n%201)*13-int(j)*27; }
    float Energy(U j) const { return (int(n)*127-int(j)*31-250)*.0625f; }
    float Built(U j,U bp) const { return (n+j+1)*.25f+bp*8.f; }
};

inline void Cell(const char* name,U bits) { std::printf("%s=%08x ",name,bits); }
} // namespace armyscore
