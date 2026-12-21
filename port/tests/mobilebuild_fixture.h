#pragma once
#include "buildprogress_fixture.h"

namespace mobilebuild {
using namespace buildprogress;
inline bool Seed(U n) { return n%4==1; }
inline bool Crowd(U n) { return n%17==5 || n%19==6; }
inline bool SameSite(U n) { return n%19==6; }
inline float Reach(U n) { return n%11==4?2.f:8.f; }
inline float X(U n) { return n%7==4?16.f:(n%7==2 ? 26.f:20.f); }
inline float Z(U n) { return n%7==4?16.f:18.f; }
inline float Size(U n) { return 1.5f+float(n%5)*.375f; }
inline constexpr char seedTrace[]="actor.OnSeedUnitBuilt=function(self,what) result=result..'seed'..what end";
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U n=0;n<count;++n) {
        anires::sequence=n;
        Sample q(n);
        q.repair=false;q.building=true;
        q.masks[0]=0;
        q.delay=0;
        Driver d(q);
        d.New();
        d.Inspect();
        for (U tick=0;tick<18;++tick) {
            if ((n%13==5 && tick==1) || (n%17==0 && tick==5)) d.Retarget();
            int delay=d.Execute(tick);
            Show(U(delay));
            d.Inspect();
            if (delay<0 || (n%23==2 && tick==0) || (n%31==2 && tick==4)) break;
        }
        d.Drop();
        d.Inspect();
        d.Trace();
    }
    return 0;
}
} // namespace mobilebuild
