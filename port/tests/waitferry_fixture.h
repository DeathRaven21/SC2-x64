#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"

namespace waitferry {
using anires::U;
using anires::Check;
using floats::Bits;
inline void Show(U n) { std::printf(" %x",n); }
constexpr char script[]="events='' passenger={OnAssignedFocusEntity=function() events=events..'f' end}";
struct Trial {
    U id;
    U Mode() const { return id%16; }
    bool NoBeacon() const { return Mode()==0; }
    bool DeadBeacon() const { return Mode()==1; }
    bool Category() const { return Mode()!=6; }
    bool Interface() const { return Mode()!=7; }
    bool DeadCarrier() const { return Mode()==8; }
    U Initial() const { return (id&64?0x200000u:0u)|(id&128?0x20u:0u); }
    float X() const { return float(int(id%91)-42)*.25f; }
    float Z() const { return float(int(id%133)-101)*.125f; }
    int Cell(U i) const { return i==8?int(1u<<(id%4)):int(id*13+i*29)%1229-435; }
};

template<class Driver> int Cases(int argc,char** argv) {
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):2048;
    Driver d;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        Trial t{i};
        std::printf("%x",i);
        d.Begin(t);
        if (t.Mode()==15) d.Skip();
        int delay=d.Step();
        if (delay==1) {
            if (t.Mode()==2) d.LoseBeacon();
            delay=d.Step();
            if (delay==1) {
                d.Step();
                if (t.Mode()==3) d.LoseBeacon();
                if (t.Mode()!=4) d.Assign(t.Mode()==5);
                if (t.Mode()==5) {
                    Check(d.Step()==10);
                    d.Assign(false);
                }
                if (d.Step()==1) {
                    if (i&1) {
                        d.Attach(true);
                        Check(d.Step()==10);
                        if (t.Mode()==9) d.LoseBeacon();
                        d.Attach(false);
                    }
                    d.Step();
                }
            }
        }
        d.Finish();
    }
    return 0;
}
} // namespace waitferry
