#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"
#include <cstring>

namespace pod {
using anires::Check;
using anires::U;
using floats::Bits;
inline void Show(U v) { std::printf(" %x",v); }
struct Point { float x,y,z; };
struct Data {
    U n,k;
    explicit Data(U n):n(n),k(n%32) {}
    bool Dock() const { return k<8 || k==31; }
    bool Missing() const { return k==2 || k==10; }
    bool Wrong() const { return k==3 || k==11; }
    bool Station() const { return k>=22 && k<=29; }
    bool Fixed() const { return k==22 || k==23 || k==26 || k==29; }
    bool Dead() const { return k==4 || k==12 || k==30; }
    bool Destroyed() const { return k==5 || k==13 || k==30; }
    bool PlatformDead() const { return k==6 || k==14; }
    bool NoTransport() const { return k==7 || k==15; }
    bool Next() const { return k==16 || k==31; }
    bool Reserve() const { return k!=1 && k!=9; }
    bool Attached() const { return !NoTransport() && ((n/32)&1); }
    bool Land() const { return (n/64)&1; }
    bool Automatic() const { return k!=22 && k!=8; }
    bool Disabled() const { return k==23; }
    bool NonUnit() const { return k==20; }
    bool Focus() const { return k>=17 && k<=21; }
    U Action() const {
        return k==17?1u<<16:k==18||k==20?1u<<5:k==19?1u<<29:0;
    }
    U Mask(const char* key) const {
        if (!std::strcmp(key,"PODSTAGINGPLATFORM")) return Wrong()?0:2;
        if (!std::strcmp(key,"MOBILE") || !std::strcmp(key,"UPGRADEMODULE")) return 0;
        Check(!std::strcmp(key,"STATIONASSISTPOD"));
        return Station()?1:0;
    }
    U Flags() const { return n*0x1040201u&0x23f03030; }
    Point Goal() const {
        float dx[]={0,1.5f,1.499f,2.5f,4.25f};
        return {8+dx[n/32%5],2,10};
    }
    Point Velocity() const { return {float(int(n%11)-5)*.25f,-.125f,.0625f}; }
    Point Direction() const { return n&2?Point{1,0,0}:Point{0,0,-1}; }
    U Near() const { return (n/32)%12; }
    Point Candidate(U i) const {
        if (i==0) return {Near()==10?.5f:9.f,2,10};
        if (i==1) return {Near()==11?7.f:11.f,2,10};
        return {8,2,10.5f};
    }
    U Damage(U i) const { return i==1?(k==25 || k==29):(i==0 && Near()!=1 && Near()!=7 && Near()!=8 && Near()!=9); }
    U Low(U i) const {
        if (i==0) return Near()==4?1u<<17:Near()==5?1u<<15:0;
        return i==2 && Near()==7?1u<<15:0;
    }
    bool FocusChild() const { return Near()==7 || Near()==9; }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    Driver::Init();
    for (U n=0;n<count;++n) {
        anires::sequence=n;
        Data d(n);
        Show(n);
        {
            Driver trial(d);
            trial.State();
            for (U i=0;i<7;++i) {
                if (!trial.Step()) break;
                trial.State();
            }
            trial.Close();
        }
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace pod
