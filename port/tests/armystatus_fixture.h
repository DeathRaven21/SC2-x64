#pragma once
#include "freshproduction_fixture.h"

namespace armystatus {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe;
    U flags;
    std::string Selection() const {
        const char* values[]={"-1","0","1","5.75","'-3.25'","nil","false","","2147483648","1000000"};
        return "assert(select('#',SetArmyStatsSyncArmy("+std::string(values[flags%10])+"))==0)";
    }
    std::string Requests() const {
        std::string out="local function empty(...) assert(select('#',...)==0) end ";
        const char* forms[]{"SubmitVictoryArmyStats()","SubmitEliminatedArmyStats()",
                            "SubmitXMLArmyStats()","EndGame()","RequestAllArmyStatsSyncArmy()"};
        for (U j=0;j<5;++j) if (flags&(32u<<j))
            out+="empty("+std::string(forms[(flags+j)%5])+") ";
        return out;
    }
    explicit Trial(U i) : Plan(i,false,nullptr) {
        flags=(i+7)*0x9e3779b9u;
        count=1+i%4;
        probe="local n="+std::to_string(i)+" local count="+std::to_string(count)+R"lua(
local function check()
    for j=1,count do
        local flag=ArmyIsOutOfGame(j)
        assert(type(flag)=='boolean' and ArmyIsOutOfGame('ARMY_'..j)==flag)
        result=result..(flag and 'D' or 'A')
    end
end
check()
for j=1,math.mod(n,7)+1 do
    local side=math.mod(n*7+j*3,count)+1
    if math.mod(n+j,2)==1 then side='ARMY_'..side end
    assert(SetArmyOutOfGame(side)==nil)
    check()
end
if math.mod(n,3)~=0 then assert(RequestAllArmyStatsSyncArmy()==nil) end
)lua";
    }
};
} // namespace armystatus
