#pragma once
#include "cmdr_fixture.h"

namespace scout {
using namespace porder;
constexpr char actorScript[]="actor={clears=0,OnAttackerSetDesiredTarget=function(self,target) "
                            "if target==nil then self.clears=self.clears+1 end end}";
struct Sample {
    U radar,sonar,los;
    Point pos;
};
struct TrialData {
    U n;
    bool Air() const { return n%2==0; }
    U Kind() const { return n/2%32; }
    U Movement() const { return Air()?2:(Kind()&2?6:1); }
    U Path() const { return Air()?5:1; }
    Point Origin() const { return {28,5,28}; }
    Point Enemy() const { return {Kind()==14?73.f:45.f,3,28}; }
    bool Armed() const { return !Air() && Kind()!=13; }
    bool Present() const { return !Air() && Kind()>=9 && Kind()<=16; }
    bool Tracking() const { return !Air() && (Kind()==8 || Kind()==25); }
    bool Lost() const { return !Air() && Kind()==25; }
    int Threat() const { return Kind()==10 || Kind()==15?40:0; }
    const char* Graph() const {
        if (Kind()%6==0) return "Other";
        if (Air()) return "AirGraph";
        return Movement()==6 && Kind()%7?"AmphibiousGraph":"LandGraph";
    }
    bool Broken() const { return Kind()%6==1; }
    bool Busy() const { return Kind()==19; }
    Point Start() const {
        if (Busy() || Kind()==18) return {195,0,28};
        return Kind()==17?Point{29,6,28}:Point{};
    }
    U Count() const {
        constexpr U counts[]={0,1,1,1,1,2,3,4,6,9,21,32,33,41,49,82};
        return counts[Kind()%16];
    }
    Sample At(U i) const {
        U a=(n*12343u+i*189319u)^(n*7777u+i*i*481u);
        if (Kind()%16==1) return {3069,0,3054,{116,6,28}};
        if (Kind()%16==2) return {3069,1,3053,{116,6,28}};
        if (Kind()%16==3) return {0,90,1000,{37,11,28}};
        if (Kind()%16==4) return {0,0,0,{38,22,28}};
        if (Kind()==5 || Kind()==6)
            return {1000+i*(Kind()==5?300u:301u),i,1000,{160-70.f*i,1,28}};
        if (Kind()==7) return {1111,i,1000+i*301u,{160-20.f*i,1,28}};
        U radar=n%3==0?a%3074:(n%3==1?2000+a%650:1000);
        U los=n%5?a%3074:2000;
        return {radar,i,los,{8.f+float((a>>3)%22)*10,float(i),8.f+float((a>>11)%5)*10}};
    }
    bool Second() const { return Kind()==9 || Kind()==10; }
};
inline void Show(Point p) { Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z)); }
template<class Driver> int Cases(int n) {
    for (int i=0;i<n;++i) {
        TrialData t{U(i)};
        Driver d(t);
        std::printf("case %d\n",i);
        d.Begin();
        d.Tick();
        if (t.Second() && !t.Air()) d.Tick();
        d.Close();
        d.Report();
        std::puts("");
    }
    return 0;
}
} // namespace scout
