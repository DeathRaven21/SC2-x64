#pragma once
#include "attack_path_fixture.h"

namespace airTask {
using namespace porder;
struct Plan {
    int i;
    bool surface=false;
    bool Naval() const { return surface && i%2; }
    bool Land() const { return surface && !Naval(); }
    int Shift() const { return Land()?4:0; }
    bool Grouped() const { return surface && (i/2)%3==0; }
    bool Transit() const { return surface && i<480 && Mode()==6; }
    bool Gate() const { return Transit() && Land() && Path()%2; }
    bool HasTech() const { return Naval() && (Transit()?Path()%5:(i/2)%3); }
    bool TechReady() const { return HasTech() && (Transit()?Path()%5>1:(i/2)%3==2); }
    bool ActiveTeleport() const { return Land() && ((i/20)%2 || Mode()==18); }
    unsigned Caps(int j) const { return Capable(j)?(ActiveTeleport()?~0x1000000u:~0u):0; }
    int Mode() const { return i<480?(i/2)%12:i<640?12+(i/2)%10:0; }
    int Type() const { return surface?(Naval()?24:21):22+i%2; }
    int Path() const { return (i/24)%20; }
    attackPath::Case Scene() const {
        if (Transit()) return {81};
        if (Control() && surface) return {4*4+(Naval()?3:1)};
        int task=i<480?Path()*4:(4+(i/20)%8)*4;
        return {task+(Naval()?2:Land()?1:0)};
    }
    int Steps() const { return Mode()<4?4:Mode()==5?3:1; }
    bool Join() const { return Mode()==12; }
    bool Carrier() const { return Mode()==13; }
    bool Blink() const { return Mode()>=14; }
    bool Control() const { return i>=480 && i<640; }
    bool WithoutStrategy() const { return i>=640; }
    int Size() const { return Mode()==16?4:Mode()==20?3:(Mode()==15 || Mode()==21 || Join())?2:1; }
    bool Capable(int j) const { return !j || Mode()==21 || (Mode()==20 && j==1); }
    float Duration(int j) const { return j?5.875f:2.5f; }
    float Distance(int j) const { return (Mode()==20 && !j)?30.f:225.f; }
    float Cooldown() const { return Mode()==19?14.f:13.f; }
    float Energy() const { return Mode()==17?110.f:25.f; }
    int Phase() const { return Transit()?1:Control()?(Join()?1:4): Mode()==4 || Mode()==10?2:Mode()==5?3:Mode()==6?4:0; }
    bool Moving() const { return Blink() || Mode()==4 || Mode()==7 || Mode()==10; }
    bool Merge() const { return Join() || Mode()==8; }
    bool Teleporting() const { return Mode()==9; }
    bool ChildDone() const { return Mode()==11; }
    Point Goal() const {
        if (Transit()) return attackPath::goal;
        if (Blink()) return Mode()==18?Point{112,0,11}:attackPath::goal;
        return Path()%3?attackPath::goal:Point{}; }
    float Elapsed() const { return Mode()==4?(Path()%2?25.f:25.1f):0.f; }
    Point At(int step,Point destination) const {
        if (step<2) return attackPath::start;
        if (Mode()==1) return destination;
        if (Mode()==2) return {destination.x+25.f,destination.y,destination.z};
        if (Mode()==3) return {destination.x-24.75f,destination.y,destination.z};
        return attackPath::start;
    }
};
constexpr auto script=R"lua(
actor={}
local proto={}
proto.__index=proto
function import(name)
    assert(name=='/lua/ai/platoon.lua')
    return {Platoon=proto}
end
)lua";
template<class Driver> int Cases(int count,bool surface=false) {
    for (int i=0;i<count;++i) {
        Value(i);
        Plan plan{i,surface};
        Driver d(plan);
        d.Begin();
        for (int tick=0;tick<plan.Steps();++tick) {
            d.Step(tick);
            if (!d.Phase()) break;
        }
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace airTask
