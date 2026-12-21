#pragma once
#include "buildprogress_fixture.h"

namespace reclaim {
using namespace buildprogress;
inline constexpr char script[]=R"(
wreck={label="P",
 BeingReclaimed=function(self) result=result.."B" end,
 OnReclaimed=function(self,unit) result=result..(unit and "X" or "R") end}
blip={label="L"}
salvage={label="U"}
builder.OnStartReclaim=function(self,t) result=result.."S"..(t and t.label or "-") end
builder.OnStopReclaim=function(self,t) result=result.."T"..(t and t.label or "-") end
actor.OnReclaimed=function(self,unit) result=result.."Q"..unit.label end
actor.OnHealthChanged=function(self,x,y) result=result.."D" end
actor.CreateWreckageProp=function(self,overkill)
    assert(overkill==0) result=result.."W" return replacement
end
salvage.OnHealthChanged=function() result=result.."H" end
salvage.OnReclaimed=function() result=result.."Z" end
)";
struct Trial : Sample {
    explicit Trial(U i):Sample(i) {
        building=n%7==1 || n%7==5;related=false;repair=true;
        masks[12]=n%19==11?0:31;
        time=float(n%6)*.1875f;
    }
    bool UseProp() const { return n%9>=5 && n%9<=7; }
    bool Contact() const { return n%9==8; }
    bool Absent() const { return n%41==13; }
    bool Self() const { return n%47==20; }
    bool LostSource() const { return n%17==1; }
    bool Allow() const { return n%29!=7; }
    bool NoReclaim() const { return n%23==5; }
    bool Air() const { return n%37==14; }
    bool Destroyed() const { return n%31==16; }
    bool Close() const { return n%17==10; }
    bool Far() const { return n%5==3; }
    bool Patrol() const { return n%23==9; }
    bool Guard() const { return n%37==22; }
    bool Assist() const { return n%41==10; }
    bool Retarget() const { return n%17==3; }
    bool PositionOnly() const { return n%29==5; }
    bool Ready(U tick) const { return tick!=2 || n%3==1; }
    U Width() const { return 1+(n%2); }
    U Depth() const { return 1+(n/2%2); }
    float X(U tick=0) const {
        if (n%13==9 && tick>=3) return 31;
        if (tick==1 && n%11==3) return 28;
        if (!tick && Far()) return 27;
        return !tick && Close()?17.f:20.25f;
    }
    float Range() const { return 3.f+float(n%4); }
    float HP() const { return 5.f+float(n%12)*4.25f; }
    float Regen() const { return float(int(n%5)-2)*3.25f; }
    float Rate() const { return .625f+float(n%4)*.25f; }
    float ReclaimTime() const { return n%3==0 ? 0.f:float(1+n%5)*.125f; }
    float Energy() const { return n%29==6?-1:7.25f+float(n%7); }
    float Mass() const { return n%17==4?-2:19.5f+float(n%4); }
    float Available(U tick) const {
        return n%5==2 && tick<8 ? (tick%2 ? .75f:0.f):1.f;
    }
    const char* Replacement() const {
        return n%9==1?"replacement=nil":n%9==2?"replacement=salvage":"replacement=wreck";
    }
};

template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):1024;
    for (U n=0;n<count;++n) {
        anires::sequence=n;
        std::printf("%u ",n);
        Trial q(n);
        Driver d(q);
        if (!d.New(q)) { d.Trace();continue; }
        d.State();
        for (U tick=0;tick<24;++tick) {
            if (tick==3 && (q.Retarget() || q.PositionOnly())) d.Retarget(q);
            int result=d.Execute(q,tick);
            Show(U(result));d.State();
            if (result<0 || (tick==5 && n%19==17)) break;
        }
        d.Drop();d.State();d.Trace();
    }
    return 0;
}
} // namespace reclaim
