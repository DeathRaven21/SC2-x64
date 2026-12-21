#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"

namespace buildprogress {
using anires::Check;
using anires::U;
using floats::Bits;
inline void Show(U v) { std::printf("%x ",v); }
inline constexpr char script[]=R"(
result=""
function event(self,other,text,after)
    result=result..self.label..(other and other.label or "_")..(text or "_")..":"..(after or "_").." "
end
actor={label="A",
 OnStopBeingBuilt=function(self,other,text) result=result.."C" event(self,other,text) end,
 OnFailedToBeBuilt=function(self) result=result.."X" end,
 OnStartBuildWithBonus=function(self) result=result.."+" end,
 OnBeingBuiltPreRelease=function(self,other) result=result.."R" event(self,other) end,
 OnBeingBuiltProgress=event,
}
builder={label="B",
 OnAssignedFocusEntity=function(self) result=result.."F" end,
 OnStopBuild=function(self,other,text) result=result.."S" event(self,other,text) end,
 OnFailedToBuild=function(self) result=result.."x" end,
 OnRemoveUnitUpgrade=function(self,other) result=result.."D" event(self,other) end,
 OnStartBuild=function(self,other,text) result=result.."T" event(self,other,text) end,
 OnBuildPreRelease=function(self,other) result=result.."r" event(self,other) end,
 OnBuildProgress=event,
}
)";
inline const char* categories[]={"UPGRADEMODULE","INSIGNIFICANTUNIT","FACTORY","ENGINEER",
                                 "FIELDENGINEER","REBUILDER","COMMAND","AIR","NAVAL",
                                 "TRANSPORTATION","MOBILE","SHIELD","RECLAIMABLE"};
inline constexpr U categoryCount=sizeof(categories)/sizeof(*categories);
inline U Category(const char* key) {
    for (U i=0;i<categoryCount;++i) if (!std::strcmp(key,categories[i])) return i;
    std::abort();
}
inline const char* modes[]={"FactoryBuild","MobileBuild","Upgrade","A long build mode string"};
struct Sample {
    U n;
    U masks[categoryCount]{};
    const char* mode;
    bool repair,building,related,excluded;
    float delay,time,rate,rateBonus,scale,decay,bonus,fraction,progress;
    explicit Sample(U i):n(i) {
        mode=modes[(i/2)%4];repair=i&1;building=!repair || i%3;
        related=i%7!=4;excluded=i%5==2;
        masks[0]=i%5==3?2:0;masks[1]=(i%11==3?1:0)|(i&32?8:0);
        masks[2]=i%3==1?1:0;masks[3]=4;masks[4]=8;masks[5]=16;
        delay=i%4==0?.17f:(i%4==1?.6f:0.f);
        time=.15f+.07f*float(i%17);rate=.5f+float(i%7)*.18f;
        rateBonus=1.1f+float(i%9)*.1f;
        scale=i%13==4?0.f:1.3f;decay=i%3 ? .77f:1.f;
        bonus=i%7==1||i%7==4?.15f:0.f;
        fraction=i%19==0?0.f:(i%5?1.f:.5f);progress=.125f*float(i%8);
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        Sample s(i);
        Driver d(s);
        d.Power(i%2 ? -.875f:1.125f,int(i%33)-16);
        d.Power(-1.f,-2147483647-1);
        d.Assign(true);d.State();d.Assign(false);
        d.Open(s);
        d.State();
        d.Start(false);
        d.Start(true);
        d.Start(true);
        d.State();
        for (U tick=0;tick<10;++tick) {
            bool done=d.Step(tick);
            Show(done);d.State();
            if (done) break;
        }
        if (i%13!=2) {
            d.Stop(i%5!=3);d.State();
        }
        d.Close();
        d.State();
        d.Trace();
    }
    return 0;
}
} // namespace buildprogress
