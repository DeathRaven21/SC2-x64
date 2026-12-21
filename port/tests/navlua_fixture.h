#pragma once
#include "navcontrol_fixture.h"
#include <string>

namespace navlua {
using namespace navcontrol;
inline constexpr char program[]=R"(
local m=moho.navigator_methods
current=setmetatable({},{__index=m})
target={}
result=''
local function emit(v)
    result=result..' '..tostring(v)
end
function bad(f,x)
    local ok,msg=pcall(f,x)
    assert(not ok)
    for _,part in ipairs({'Expected a game object','Incorrect type','has been destroyed'}) do
        emit(string.find(msg,part,1,true)~=nil)
    end
end
function status()
    local a=current:GetCurrentTargetPos()
    local b=current:GetGoalPos()
    assert(a~=b and a[1]==b.x and a[2]==b.y and a[3]==b.z)
    emit(a.x) emit(a.y) emit(a.z)
    emit(current:GetStatus()) emit(current:HasGoodPath())
    emit(current:IsIgnorningFormation()) emit(current:AtGoal())
end
function goal(i)
    local v=({false,true,0,{},'yes'})[i%6+1]
    emit(select('#',current:SetSpeedThroughGoal(v)))
    emit(select('#',current:IgnoreFormation(v)))
    status()
    local r={i%11+.5,25,i%7+.5}
    if i%13==4 then r={false,nil,'5'} end
    if i%11==5 then r={-1,1,-3} end
    emit(select('#',current:SetGoal(r)))
    status()
end
function track()
    emit(select('#',current:SetDestUnit(target)))
    status()
    emit(select('#',current:BroadcastResumeTaskEvent()))
end
function stop()
    emit(select('#',current:AbortMove()))
    status()
end
)";

template<class Engine,class Driver> int Cases(int argc,char** argv) {
    const U rounds=argc>1 ? U(std::atoi(argv[1])):256;
    Driver::Init();
    {
        Engine engine;
        for (U i=0;i<rounds;++i) {
            Frame d(i);
            d.group=false;d.queued=false;d.air=(i&1)!=0;
            std::printf("%u ",i);
            Driver test(engine,d);
            test.Run("status()");
            test.Run("goal("+std::to_string(i)+")");
            test.Snapshot();
            test.Run("track()");
            test.Snapshot();
            test.Run("stop()");
            test.Snapshot();
            test.Close();
            std::putchar('\n');
        }
    }
    Driver::Finish();
    return 0;
}
} // namespace navlua
