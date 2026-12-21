#pragma once
#include "aniresource_fixture.h"
#include <cstring>

namespace motorlua {
using anires::U;
using anires::Check;

inline void Trace(float heading,float angle,float speed,bool uproot) {
    U a,b,c;
    std::memcpy(&a,&heading,4);
    std::memcpy(&b,&angle,4);
    std::memcpy(&c,&speed,4);
    std::printf("%08x%08x%08x%d\n",a,b,c,int(uproot));
}

constexpr const char* init=R"(
entity={}
local F=moho.entity_methods
local M=moho.MotorFallDown
function start(i)
    first=F.FallDown(entity,i+4,66,-i,11)
    assert(type(first)=='table' and first._c_object~=nil)
end
function whack(i)
    local flag=({false,true,0,{},''})[1+i%6]
    local x=i%43-21
    local z=17-i%35
    local amount=i%55-20
    local result
    if i%13==0 then
        result=M.Whack(first)
    elseif i%7==0 then
        result=M.Whack(first,'3',nil,'12','0.5',flag)
    else
        result=M.Whack(first,x,-i,z,amount,flag)
    end
    assert(result==first)
end
function replace(i)
    local speed=({false,0,-2.5,'4.25',i,{},'x'})[1+i%8]
    second=F.SinkAway(entity,speed,i)
    assert(type(second)=='table' and second._c_object~=nil and first~=second)
end
)";
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    Driver::Setup();
    {
        Driver d;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            auto arg=std::to_string(i)+")";
            d.Run("start("+arg);
            d.Fall();
            d.Run("whack("+arg);
            d.Fall();
            d.Run("whack("+std::to_string(777-i%777)+")");
            d.Fall();
            d.Run("replace("+arg);
            d.Sink();
            d.Expired();
        }
    }
    Driver::Finish();
    return 0;
}
} // namespace motorlua
