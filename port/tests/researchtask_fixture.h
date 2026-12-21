#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace researchtask {
using U=std::uint32_t;
inline void Verify(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf("%x ",n); }
inline U Bits(float x) { U b;std::memcpy(&b,&x,4);return b; }
inline constexpr const char* learned="Economy_Research_Learned_Count";
inline constexpr const char* unlocked="Economy_Research_Units_Unlocked";
inline constexpr const char* spentMass="Economy_TotalConsumed_Mass";
inline constexpr const char* spentEnergy="Economy_TotalConsumed_Energy";
inline constexpr const char* init=R"(
brain={} other={}
local defs={
    alpha={CATS='A',TIME=0.36,MASS=14.25,ENERGY=5.25,COST=2.75,
        BOOSTS={{TIME=0.8,MASS=19.5,ENERGY=-2,COST=3},{TIME=0.19,MASS=7,ENERGY=4.5,COST=8}}},
    beta={CATS='B',TIME=0,MASS=0,ENERGY=0,COST=1,BuildRestrictionRemoval=false},
    gamma={TIME=0.5,MASS=-1,ENERGY=5.75,COST=3.75},
    delta={CATS='D',WIP=true,TIME=9,MASS=88,ENERGY=55,COST=33},
}
function import(path)
    assert(path=='/lua/sim/Research.lua')
    return {ResearchDefinitions=loadedDefs or defs}
end
function brain:OnResearchTechnology(name,state)
    result=result..name..'.'..state..'/'
end
function reset() result='' end
)";
inline float Balance(U trial,U i) { return (trial%11)*(i+1)+0.125f; }
constexpr U ticks=14;
template<class Driver> int Cases(int n) {
    Driver d;
    for (int i=0;i<n;++i) {
        Show(i);
        d.Begin(i);
        for (U j=0;j<ticks;++j) {
            if (j==1) {
                switch (i%7) {
                case 0:d.Cancel();break;
                case 1:d.Remove();break;
                case 2:d.Clear();break;
                case 3:d.Signal();break;
                case 4:d.Replace();break;
                default:break;
                }
            }
            if (j==4 && i%7==3) d.Remove();
            if (j==12 && !(i%4)) d.Replace();
            d.Tick();
        }
        d.End();
        std::puts("");
    }
    return 0;
}
} // namespace researchtask
