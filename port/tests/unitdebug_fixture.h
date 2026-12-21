#pragma once
#include "float_fixture.h"
#include <string>

namespace unitdebug {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"unitdebug:%d\n",line);std::abort(); }
}
inline void Emit(U v) { std::printf("%x,",v); }
inline constexpr char setup[]=R"(
result=''
function import(name)
    result=result..'I'..name..';'
    local module={}
    function module.ApplyBuff(actor,buff)
        result=result..'B'..actor.id..':'..buff..';'
        module.ApplyBuff=function() result=result..'changed' end
    end
    return module
end
local function layer(self,next,prev)
    result=result..'L'..self.id..':'..next..'/'..prev..';'
end
local function hit(self,from,amount,direction,kind)
    result=result..'H'..self.id..':'..(from and from.id or '-')..'/'..amount..
           '/'..direction[1]..','..direction[2]..','..direction[3]..'/'..kind..';'
end
local function event(label)
    return function(self) result=result..label..self.id..';' end
end
for i=0,2 do
    _G['u'..i]={id=i,OnLayerChange=layer,OnDamage=hit,
        OnConsumptionActive=event('C'),OnConsumptionInActive=event('c'),
        OnProductionActive=event('P'),OnProductionInActive=event('p')}
end
)";
inline constexpr const char* statsNames[]={"Tank","UEF_Commander","Long_Experimental_Unit_Name"};
inline std::string DebugPath(U i) { return std::string("AIDebug_")+statsNames[i]; }
struct Sample {
    U n,first,layer;
    bool dead,building,cheats;
    std::string command;
    const char* debug;
    const char* economy;
    explicit Sample(U i)
        : n((i/5)%4),first((i/7)%3),layer(1u<<((i/11)%5)),
          dead(i%13==2),building(i%17==1),cheats(i%9!=3) {
        static constexpr const char* names[]={"DamageUnit","AddImpulse","ForrestsCane"};
        static constexpr const char* values[]={""," 5"," -1.25"," 5 -4.2"," 3.14 2 -1"," 0 0 0",
            " 1e2 1e-2 -50"," 7tail xx .25"," n 3 4"," -1.5 2.25 -3.125 extra"," 42 0 0"};
        static const char* toggle[]={"DebugAIStatesOn","DebugAIStatesOff",
            "DebugAIStatesOff; DebugAIStatesOn","debugaistateson extra; DebugAIStatesOff"};
        static constexpr const char* commands[]={
            "DebugSetConsumptionActive","DebugSetConsumptionInActive",
            "DebugSetProductionActive","DebugSetProductionInActive",
            "DebugSetProductionActive; DebugSetProductionActive",
            "debugsetconsumptionactive 1; DebugSetConsumptionInActive",
            "DebugSetProductionInActive; DebugSetConsumptionActive; DebugSetProductionActive"
        };
        economy=commands[i%7];
        debug=toggle[i%4];
        command=names[i%3];
        command+=values[(i/3)%(sizeof(values)/sizeof(*values))];
        if (i%19==4) command+="; ForrestsCane; AddImpulse 1 2 3; DamageUnit 8.25";
    }
};

template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) d.Run(Sample(i));
    return 0;
}
} // namespace unitdebug
