#pragma once
#include "skirmres_fixture.h"

namespace skirmidle {
using skirmres::U;
using skirmres::Value;
constexpr U N=4;
constexpr auto Script=R"lua(
brain,other={},{}
local proto={}
proto.__index=proto
function proto:OnCreate(plan) assert(plan=='') end
function proto:OnDestroy() end
function proto:OnUnitsAddedToPlatoon() end
function import(path)
    assert(path=='/lua/ai/platoon.lua')
    return {Platoon=proto}
end
)lua";
struct Trial {
    U i;
    U Seed() const { return 0x987231u+i*0x6517821u; }
    U Tick() const { return 5000u+i*7u; }
    bool Full() const { return i%11==0; }
    bool Eligible(U index) const { Value(40+index);return ((i>>(index+1))&1)!=0; }
    U Stale() const { return (i/3)%4; }
    U CheckMode() const { return (i/2)%5; }
};
template<class Pair>
int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):192;
    for (U i=0;i<n;++i) {
        Trial t{i};
        Pair f(t);
        for (U j=0;j<N;++j) {
            f.Idle(j);
            f.Dump();
        }
        f.Idle(2);
        f.Stale(t.Stale());
        f.Drain(0,true);
        f.Drain(1,false);
        for (U k=1;k<=5;++k) {
            f.Drain(k,true);
            f.Dump();
        }
        f.CheckFactories(t.CheckMode());
        f.Dump();
        f.Drain(8,true);
        f.Dump();
        f.Protect();
        f.Idle(2);
        f.Dump();
        for (U j=0;j<7;++j) f.Queue((j+i)%N);
        f.Dump();
        f.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace skirmidle
