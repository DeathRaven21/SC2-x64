#pragma once
#include "armycreate_fixture.h"
namespace simarmies {
using namespace armycreate;
struct Batch : Sample {
    U count,focusArmy,initial;
    explicit Batch(U i):Sample(i),count(i%5),focusArmy((i/5)%5),initial(i%3 ? 0:4) {}
    std::string Source() const {
        std::string code="result='' brains={}\n";
        for (U j=0;j<count;++j) {
            code+=Fields(j);
            if ((id+j)%3==1) code+="setup.Civilian=true\n";
            code+="setup.PlayerName='Army player name "+std::to_string(j)+" on map "+
                  std::to_string(id)+"'\nsetup"+std::to_string(j)+"=setup\n";
        }
        code+=R"(
function OnCreateArmyBrain(index,brain,army,player)
    brains[index]=brain
    result=result .. index .. '_' .. army .. '_' .. player .. '_' .. creates .. '/'
    brain.who=army
    if index==fail then badCall() end
end
function InitializePrebuiltUnits(army)
    result=result .. '[' .. army .. ']'
    if fail==1 then badCall() end
end
)";
        const char* settings[]{"'On'","'Off'","nil","'on'","'On'"};
        code+="options.PrebuiltUnits="+std::string(settings[(id/5)%5])+"\n";
        code+="fail="+std::to_string((id/3)%4)+"\n";
        return code;
    }
    const char* Player(U i) const { return i ? "in-game sender number two" : "host"; }
};
} // namespace simarmies
