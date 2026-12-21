#pragma once
#include "guardtarget_fixture.h"

namespace assist {
using namespace guard;
constexpr char source[]="ward={ShieldIsOn=function(self) hits=hits+1 return active end} hits=0 active=false item={ShieldIsOn=ward.ShieldIsOn}";
struct Trial {
    U own,other,child,count,caps,mode,enabled,chosen;
    bool moving,fly,building,damaged,partial,repairable,repairing,engineerBusy;
    bool active,siloBusy,blocked,needsFuel,reclaiming,focus,foreign,childMobile;
    bool childBuilding,childSilo,childDamaged,childBlocked,builder,site,exact,bypass,dead,repairFirst;
    explicit Trial(U n) {
        U seed=n*2654435761u;
        auto pick=[&](U max) { return ((seed=seed*1664525u+1013904223u)>>9)%max; };
        own=pick(3)==0?rebuilder:0;
        if (pick(2)) own|=512;
        other=pick(2)?shield:0;
        if (pick(4)==0) other|=1024;
        if (n%5==0) own|=1024;
        child=pick(4)*2048;
        count=pick(4);caps=pick(5)?64:0;mode=pick(7);
        enabled=pick(8);chosen=pick(4);
        moving=pick(4)==0;fly=pick(8)==0;building=pick(4)==0;damaged=pick(3)==0;
        partial=pick(5)==0;repairable=pick(2);repairing=pick(3)==0;engineerBusy=pick(2);
        active=pick(2);siloBusy=pick(4)==0;blocked=pick(3)==0;
        needsFuel=pick(5)==0;reclaiming=pick(3)==0;focus=pick(5)!=0;foreign=pick(4)==0;
        childMobile=pick(2);childBuilding=pick(2);childSilo=pick(2);
        childDamaged=pick(2);childBlocked=pick(2);builder=pick(5)!=0;site=pick(2);
        exact=pick(3)!=0;bypass=pick(2);dead=pick(4)==0;repairFirst=pick(2);
    }
    U Mask(const char* name) const {
        U cat=Group(name);
        if (!std::strcmp(name,"RECLAIM")) cat=512;
        if (!std::strcmp(name,"INSIGNIFICANTUNIT")) cat=1024;
        if (!std::strcmp(name,"NEEDMOBILEBUILD")) cat=2048;
        if (!std::strcmp(name,"UPGRADEMODULE")) cat=4096;
        return U(bool(own&cat))+2*bool(other&cat)+4*bool(child&cat);
    }
    U State() const { return (fly?8:0)|(repairing?1u<<17:0)|(reclaiming?1u<<29:0); }
    U High() const { return (engineerBusy?1u<<22:0)|(siloBusy?1u<<12:0); }
};
template<class Runner> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):8192;
    Runner world;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Trial t(i);
        world.Step(t);
        std::puts("");
    }
    return 0;
}
} // namespace assist