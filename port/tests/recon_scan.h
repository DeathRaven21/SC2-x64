#pragma once
#include "recon_events.h"

namespace scans {
using namespace reconevents;
struct Step {
    U i,phase;
    U elapsed=1+(i+phase)%3;
    U Extra() const { return i%11==2 ? 7:0; }
    bool Debug() const { return i%17==0; }
    bool Omit() const { return i%19==0; }
    bool Destroyed() const { return phase>=5 && i%4!=0; }
    bool Own() const { return i%23==0; }
    bool Clear() const { return (phase==3 && i%6==0) || (phase==6 && i%7==0); }
    bool Jammer() const { return i%3!=0; }
    bool Enabled() const { return phase!=3; }
    U Count() const { return 1+((i+3*phase)%4); }
    bool Allied() const { return phase==6 && (i&1); }
    int Cell(U layer,U k) const {
        bool vision=layer<2;
        if (phase==0 || phase==7) return vision;
        if (phase==1) return layer==2 || layer==3 || ((i&8) && vision);
        if (phase==2) return (k+i+layer)%3==0;
        if (phase==3) return layer==4 || vision;
        if (phase==4 || phase==5) return 0;
        return layer==6;
    }
};
inline const char* Flush(bool partial) {
    return partial ? "assert(select('#',FlushIntelInRect('12.9',19.75,12.1,19))==0)":
                     "FlushIntelInRect(-50,-50,50,50)";
}
template<class Driver> int Run(int n) {
    for (U i=0;i<U(n);++i) {
        Case c{i};
        c.lightCount=0;
        std::printf("%u",i);
        Driver d(c);
        for (U j=0;j<8;++j) {
            Step s{i,j};
            d.Advance(s);
            d.ShowList();
            if (s.Clear()) {
                d.Erase(j==3);
                d.ShowList();
            }
        }
        if (i%2) { d.ClearAll(); d.ShowList(); }
        d.Results();
    }
    return 0;
}
} // namespace scans
