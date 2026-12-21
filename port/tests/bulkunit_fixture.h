#pragma once
#include "freshproduction_fixture.h"

namespace bulkunit {
using namespace freshproduction;
struct Trial : Plan {
    std::string command;
    bool enabled;
    U num;
    explicit Trial(U i):Plan(i,false,nullptr),enabled(i%5!=3),num(i%9) {
        count=2;mask=3;
        teamOptions+="setup1.Civilian=nil setup1.AIPersonality=nil setup1.Human=true\n";
        callbacks+=R"(
local serial=0
function unit:OnCreate()
    serial=serial+1
    self.id=serial
end
function unit:CheckCanBeKilled(target)
    assert(target==self)
    result=result..'C'..self.id
    return math.mod(self.id,4)~=0
end
function unit:SetDead() result=result..'D'..self.id end
function unit:OnKilled(by,why,ratio)
    assert(by==nil and why=='' and ratio==0)
    result=result..'K'..self.id
end
)";
        const char* targets[]{""," 0"," 1"," 1 0 1"," -1 0 -2"," 2 4"," invalid",
                              " 1 1"," 0 0 1"," 01x 17"," 0x1"," +1"};
        command=(i%2?"KillAll":"DestroyAll")+std::string(targets[(i/2)%12]);
    }
};
} // namespace bulkunit
