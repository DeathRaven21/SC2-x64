#pragma once
#include "dispatchmap_fixture.h"
#include <cstring>

namespace cmdcost {
using dispatchmap::Check;
using dispatchmap::U;
inline U Bits(float f) { U n;std::memcpy(&n,&f,sizeof n);return n; }
inline void Show(U n) { std::printf("%x ",n); }
inline constexpr const char* keys[]={
    "Economy_TotalConsumed_Mass","Economy_TotalConsumed_Energy",
    "Units_MassValue_Built","Units_EnergyValue_Built"
};
inline constexpr unsigned kinds[]={5,6,7,8,9,10,16,40,1,12,20,41,0,99,~0u};
struct Sample {
    U type;
    int count,total,remaining;
    float energy,mass,move,energyScale,massScale,storedEnergy,storedMass;
    bool blocked,excluded,callback,charged;
    U silo,target;
    explicit Sample(U n)
        : type(kinds[n%15]),count(int((n/3)%6)-1),
          total(int(n/5%4)),remaining(int(n/7%5)-1),
          energy(float(n%19)*0.75f),mass(float(n%17)*1.25f),move(n%4?float(n%43)*0.5f:0),
          energyScale(float(n%11)*0.25f),massScale(float(n%13)*0.125f),
          storedEnergy(float(n%29)*0.75f),storedMass(float(n%23)*1.25f),
          blocked(n%7==0),excluded(n%2==0),callback(n%11>4),charged(n%3!=0),
          silo((n/4)%4),target(n%13==4?0:n%13==7?1:2) {}
};

inline constexpr char pauseScript[]="pauses=0; actor={OnPaused=function(self) "
    "assert(self==actor); pauses=pauses+1 end}";
struct Batch {
    static constexpr U slots=5;
    U count,caps,toggles,targets[slots];
    bool paused;
    int amounts[slots];
    float energy[slots]{},mass[slots]{};
    explicit Batch(U i) : count(i%(slots+1)),caps(i&1 ? 0x100000u:0),
        toggles(i&2 ? 0x40u:0),paused((i&4)!=0) {
        for (U j=0;j<count;++j) {
            targets[j]=j==1 ? 1:j==2 ? 0:2;
            amounts[j]=int((i+j)%5)+1;
            if (j && (i+j)%3==0) mass[j]=11.75f;
            if (j && (i+j)%4==0) energy[j]=-1.f;
            if (j==3 && (i&8)) amounts[j]=0;
        }
    }
};

template<class T> int Cases(U n) {
    T d;
    d.Nulls();
    for (U i=0;i<n;++i) {
        Sample s(i);
        d.Prepare(s);
        Show(d.Admit(s.count));
        // Exercise the payment routine directly even when the requested
        // amount exceeds current funds. The spending hook sees the request.
        if (i%7!=3) d.Pay(s.count);
        d.Trace();
        d.Refund();
        d.Trace();

        s.energy=float(i%23+1)/3.f;s.mass=float(i%17+1)/7.f;
        s.energyScale=float(i%11+1)/5.f;s.massScale=float(i%13+1)/9.f;
        s.storedEnergy=i%5==1 || i%5==3 ? 0.125f:512.f;
        s.storedMass=i%5==2 || i%5==3 ? 0.25f:512.f;
        d.Prepare(s);
        d.BatchCost(Batch(i));
        d.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace cmdcost
