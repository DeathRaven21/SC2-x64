#pragma once
#include "attack_path_fixture.h"

namespace classic {
using namespace porder;
struct Scenario {
    int n;
    unsigned kind;
    int Mode() const { return n%18; }
    int Row() const { return n/18; }
    bool Sea() const { return kind==1 || kind==5; }
    bool Air() const { return kind==4; }
    bool Merge() const { return Mode()==10; }
    bool Carrier() const { return (kind==2 || kind==6) && (Mode()==3 || Mode()==17); }
    attackPath::Case Scene() const {
        return {4*(Row()%20)+(Air()?0:Sea()?2:1)+(Carrier()?80:0)};
    }
    bool Armed() const { return Row()%9!=2; }
    bool Allowed() const { return Row()%13!=3; }
    bool Candidate() const { return (Mode()%3==1 || Mode()==8 || Mode()==14) && Row()%5!=1; }
    bool Current() const { return Mode()==8 || Mode()==14; }
    bool Killed() const { return Mode()==14; }
    int Phase() const {
        constexpr int phases[]{0,0,1,1,2,2,0,3,2,2,1,2,2,0,2,4,1,1};
        return phases[Mode()];
    }
    bool Moving() const { return Mode()==4 || Mode()==6 || Mode()==9 || Mode()==11 || Mode()==12; }
    bool Failed() const { return Mode()==13; }
    float TravelTime() const { return Mode()==9?25.f:Mode()==12?25.25f:0.f; }
    float MergeTime() const { return Merge()?7.5f:Mode()==16?7.49f:0.f; }
    float TargetTime() const { return Mode()==8?(Row()%2?5.f:5.1f):0.f; }
    Point Goal() const {
        Point p=attackPath::start;
        if (Mode()==6 && Row()%3==0) return {};
        if (Mode()==3) p.x+=201.f;
        else if (Mode()==17) p.x+=200.f;
        else if (Mode()==11 || Mode()==6) p.x+=Row()%2?24.f:25.f;
        else p=attackPath::goal;
        return p;
    }
    Point Target() const {
        if (kind==5) return {18.f+8*(Row()%8),2.f,14.f};
        return {18.f,2.f,14.f};
    }
    bool HasCarrier() const { return (kind==4 || kind==5) && Row()%5==1; }
    float Range() const { return Row()%2?60.f:10.f; }
    int Squad() const { return 1; }
    bool Match(int rank) const { return rank==Row()%5 || !rank; }
};
template<class Driver> int Cases(int n,unsigned kind) {
    for (int i=0;i<n;++i) {
        Value(i);
        Driver d(Scenario{i,kind});
        for (int j=0;j<4;++j) if (!d.Step(j)) break;
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace classic
