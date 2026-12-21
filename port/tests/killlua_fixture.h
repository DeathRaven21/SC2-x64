#pragma once
#include "float_fixture.h"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace killlua {
using U=unsigned;
constexpr char init[]=R"lua(
result=""
local mt={__index=moho.entity_methods}
victim,source,plain=setmetatable({},mt),{},setmetatable({},mt)
source.OnAttachedKilled=function(self,e)
    assert(e==plain)
    result=result.."parent;"
end
victim.OnParentKilled=function(self,e)
    assert(e==plain)
    result=result.."child;"
end
function invoke(who,...)
    local function record(...) result=result..select('#',...)..";" end
    record(who:Kill(...))
    record(who:Kill(source,"second",0))
end
)lua";

struct Trial {
    bool generic,dead,building,benign,same,owner,trackTarget,trackBy,noArmy,attached;
    std::string call;
    explicit Trial(U i) {
        U n=i*0x9e3779b9u+0x672df7u;
        generic=i%7==3;dead=i%13==6;building=n&4;benign=n&16;
        same=n&64;owner=n&256;trackTarget=n&1024;trackBy=n&4096;
        noArmy=i%17==12;attached=n&32768;
        call=generic ? "invoke(plain":"invoke(victim";
        switch (i%11) {
        case 0:break;
        case 1:call+=",nil";break;
        case 2:call+=",nil,'Reclaimed'";break;
        case 3:call+=",plain,'Script',0.5";break;
        case 4:call+=",source";break;
        case 5:call+=",source,42,'-0.125'";break;
        case 6:call+=",source,'An unusually long damage type',5.25";break;
        default:call+=",source,'Normal',"+std::to_string(int(n%1025)-512)+"/16";break;
        }
        call+=")";
    }
    std::string Lost() const {
        return "RealTimeStats_Victim_KilledBy_Army"+std::to_string(owner?(same?2:5):-1)+"_source";
    }
    std::string Won() const {
        return "RealTimeStats_Attacker_Kills_Army"+std::to_string(noArmy?-1:2)+"_victim";
    }
};
inline void Received(bool by,const char* reason,float ratio) {
    std::printf("callback %u [%s] %08x ",unsigned(by),reason,floats::Bits(ratio));
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):1024;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Trial t(i);
        Driver driver(t);
        driver.Play(t);
    }
    return 0;
}
} // namespace killlua
