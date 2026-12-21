#pragma once
#include "cmdr_fixture.h"

namespace carrier {
using namespace porder;
constexpr char init[]=R"lua(
local proto={}
proto.__index=proto
function proto:OnCreate(ai) assert(ai=="") end
function import(path)
    assert(path=='/lua/ai/platoon.lua')
    return { Platoon=proto }
end
)lua";

struct Case {
    int i;
    int Mode() const { return (i/10)%16; }
    int Count() const { return i%10; }
    float Cost() const { return Mode()==1?95.f:Mode()==2?96.f:Mode()==3?100.f:28.f; }
    float Hp() const { return Mode()==4?51.f:Mode()==5?50.f:Mode()==6?0.f:Mode()>12?20.f:80.f; }
    bool Busy() const { return Mode()==7; }
    bool Building() const { return Mode()==8; }
    bool Eligible() const { return Mode()!=9; }
    bool Dead() const { return Mode()==10; }
    bool Base() const { return Mode()!=11; }
    bool Allowed() const { return Mode()!=13; }
    bool Kill() const { return Mode()==14; }
    bool Expire() const { return Mode()==15; }
    int Stored(int step) const { return step?(i/160==1?0:(i+3)%10):Count(); }
    Point At(int step) const { return {float(4+i%11),float(5*step-1),float(5+i%7)}; }
};

template<class Driver> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):480;
    for (int i=0;i<count;++i) {
        std::printf("%d ",i);
        Driver sample(Case{i});
        for (int tick=0;tick<3;++tick) if (!sample.Step(tick)) break;
        sample.Report();
        sample.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace carrier
