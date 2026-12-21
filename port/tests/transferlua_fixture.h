#pragma once
#include "unittransfer_fixture.h"
#include <string>

namespace transferlua {
using namespace transfer;

struct Case : Trial {
    explicit Case(U i):Trial(i) {
        masks[6]=(n%13==2?1:0) | (n%7==0?4:0);
    }
    bool Building() const { return n%17==8; }
    bool Attached() const { return n&8; }
    std::string Program() const {
        char text[256];
        const char* args[]={"true","false","0","nil","''","{}"};
        const char* caps[]={"0","0.75","1.5","'3.25'","-2","false","nil","100"};
        std::snprintf(text,sizeof text,
            "local dst,cap,reclaim,capture,repair,ignore=%s,%s,%s,%s,%s,%s\n",
            n&1?"'SECOND'":"2",caps[(n/2)%8],args[(n/3)%6],args[(n/5)%6],
            args[(n/7)%6],args[(n/11)%6]);
        return std::string(text)+R"(
local m=unit_methods
m.SetReclaimable(builder,reclaim)
m.SetCapturable(builder,capture)
m.SetRepairable(builder,repair)
assert(m.IsCapturable(builder)==(not not capture))
SetArmyUnitCap(1,17.5)
assert(GetArmyUnitCap('FIRST')==17.5)
result=result..GetArmyUnitCap(dst).."/"..GetArmyUnitCostTotal(dst)
SetArmyUnitCap(dst,cap)
SetIgnoreArmyUnitCap(dst,ignore)
result=result.."/"..GetArmyUnitCap(2).."/"..GetArmyUnitCap("SECOND").." "
local next=ChangeUnitArmy(builder,dst)
assert(next==actor or next==nil)
result=result..(next and "new" or "nil")
)";
    }
};
template<class D> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        Case q(i);
        std::printf("%u ",i);
        D d(q);
        d.Transfer(q);
        d.Trace();
    }
    return 0;
}
} // namespace transferlua
