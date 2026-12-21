#pragma once
#include "buildprogress_fixture.h"

namespace capture {
using namespace buildprogress;
inline constexpr char callbacks[]=R"(
blip={label="R"}
function log(self,other,key)
 result=result..key..(other and other.label or "_")
end
builder.OnStartCapture=function(self,other) log(self,other,"S") end
builder.OnStopCapture=function(self,other) log(self,other,"E") end
builder.OnFailedCapture=function(self,other) log(self,other,"X") end
actor.OnStartBeingCaptured=function(self,other) log(self,other,"s") end
actor.OnStopBeingCaptured=function(self,other) log(self,other,"e") end
actor.OnFailedBeingCaptured=function(self,other) log(self,other,"x") end
actor.OnCaptured=function(self,other) log(self,other,"C") end
)";
struct Trial : Sample {
    explicit Trial(U i) : Sample(i) {
        building=related=false;repair=true;
        time=float(i%7)*.25f;
    }
    bool UseBlip() const { return n%5==2 || n%5==3; }
    bool Linked() const { return n%5==4; }
    bool Visible() const { return n%11!=3; }
    bool Mobile() const { return (n/7)%3!=1; }
    bool Capturable() const { return n%23!=1; }
    bool Missing() const { return n%37==4; }
    bool Allied() const { return n%29==7; }
    bool Ownerless() const { return n%31==9; }
    bool Air() const { return n%17==4; }
    bool Ignore() const { return n%3==2; }
    float Cap() const { return n%6<2 ? 2.f:6.f; }
    float Cost() const { return float(1+n%5); }
    float Range() const { return float(2+n%4); }
    float Rate() const { return n%12==0?.75f:float(1+n%4)+.25f; }
    float Multiplier() const { return .25f+float(n%8)*.125f; }
    int Width() const { return int(1+n%5); }
    int Depth() const { return int(1+n%6); }
    float X(unsigned tick=0) const { return tick && n%9!=2 ? 17.f:float(16+n%14); }
    float OtherRate() const { return n%17==3?1.75f:0; }
    bool Busy() const { return n%13==8; }
    bool Leave() const { return n%23==16; }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):2048;
    for (U n=0;n<count;++n) {
        anires::sequence=n;
        Trial q(n);
        std::printf("%u ",n);
        Driver d(q);
        if (!d.New(q)) { d.Trace();continue; }
        d.Inspect();
        for (U tick=0;tick<26;++tick) {
            if (tick==4 && n%13==7) d.Retarget(n%3);
            int result=d.Execute(q,tick);
            Show(U(result));d.Inspect();
            if (result<0 || (tick==4 && n%11==5)) break;
        }
        d.Drop();
        d.Inspect();d.Trace();
    }
    return 0;
}
} // namespace capture
