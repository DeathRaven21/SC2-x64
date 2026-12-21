#pragma once
#include "worldselect_fixture.h"

namespace worldselect {
constexpr U aircraft=10,platforms=52,unitCount=aircraft+platforms;

// Exercise the original sort routines with their normal budget and also
// request the heap fallback directly, without a pathological game map.
struct Candidate { U index;float distanceSquared;U slots; };
static_assert(sizeof(Candidate)==12);
template<class Sort> void CheckSort(U n,Sort sort) {
    if (n%8) return;
    n/=8;
    Candidate choices[104];
    U length=33+n%72;
    for (U i=0;i<length;++i) {
        U value=n*463+i*13;
        choices[i]={i,float(value%(3+(n%32))),1+value%7};
    }
    U budget=n%3==0 ? 0 : n%3==1 ? 1 : length;
    for (bool capacity:{false,true}) {
        sort(choices,choices+length,budget,capacity);
        for (U i=0;i<length;++i) Show(choices[i].index);
    }
}

struct DockCase {
    struct Unit {
        U id,ordinal,layer,attached,caps;
        bool selected,dead,building,queued,busy,foreign;
        float position[3];
    } units[unitCount]{};
    Plan queues{0};
    U capacity;
    bool observer,noOwner;
    const char* script;
    explicit DockCase(U i) {
        constexpr const char* calls[]{"assert(select('#',IssueDockCommand(false))==0)",
            "IssueDockCommand(true)","IssueDockCommand(0)","IssueDockCommand(nil)",
            "IssueDockCommand()","IssueDockCommand(1)"};
        for (auto& u:queues.units) u={};
        for (U j=0;j<4;++j) {
            queues.types[j]=2;
            queues.target[j][0]=195.f;
            queues.target[j][2]=55.f;
        }
        script=calls[(i/19)%6];
        capacity=i%71 ? 8:0;
        observer=i%43==4;
        noOwner=i%47==6;
        U mode=i%19;
        U state=i^0x821799u;
        auto next=[&](U n) { state=1664525*state+1013904223;return (state>>8)%n; };
        U count=mode==0 ? 0 : mode<=12 || mode==18 ? aircraft : next(aircraft)+1;
        for (U j=0;j<aircraft;++j) {
            auto& u=units[j];
            u.id=12+j;
            u.ordinal=0;
            u.layer=16;
            u.selected=j<count;
            u.dead=next(31)==2;
            u.caps=(mode==1 || (mode==5 && !j) || (mode>12 && mode<18 && next(4)==0)) ? 1:0x800001;
            u.queued=mode==11 || (mode>12 && mode<18 && next(4)==0);
            u.position[0]=45.f;
            u.position[1]=float(next(20));
            u.position[2]=55.f;
            if (mode>12) {
                u.position[0]+=float(next(31))-15.f;
                u.position[2]+=float(next(31))-15.f;
            }
        }
        for (U j=0;j<platforms;++j) {
            auto& u=units[aircraft+j];
            // Exercise both the short insertion path and the partition
            // paths on either side of the median-of-nine cutoff.
            constexpr U counts[]{32,33,40,41,42,51};
            U active=mode==18 ? counts[(i/19)%6] : 6;
            u.foreign=j>=active;
            u.id=12+aircraft+j+(u.foreign?0x100000u:0);
            u.ordinal=5;
            u.position[0]=float(55+j*20);
            u.position[1]=float(1000-j*128);
            u.position[2]=55.f;
            u.layer=8;
            switch (mode) {
            case 2:u.ordinal=1;break;
            case 3:u.dead=j%2;u.building=!u.dead;break;
            case 4:u.layer=j%2?2:4;break;
            case 5:u.queued=j%2;u.busy=!u.queued;break;
            case 6:u.attached=8+j;break;
            case 7:u.attached=j==0 ? 6:j==1?2:7;break;
            case 8:u.attached=7;break;
            case 9:u.attached=j==5?0:7;break; // exactly 100 past the nearest
            case 10:u.position[0]=50;u.attached=j%2?7:6;break;
            case 11:u.attached=j%2;break;
            case 12:u.attached=j==0?7:0;break;
            case 18:
                u.position[0]=45.f+float(next(5));
                u.position[2]=55.f+float(next(5));
                u.attached=5+next(3);
                break;
            default:
                u.attached=next(11);
                u.queued=next(9)==1;
                u.busy=next(10)==1;
                u.building=next(8)==1;
                u.dead=next(19)==2;
                u.layer=1u<<next(5);
                u.position[0]=float(15+next(218));
                u.position[2]=float(2+next(223));
                break;
            }
        }
    }
};
} // namespace worldselect
