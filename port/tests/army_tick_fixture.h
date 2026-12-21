#pragma once
#include "float_fixture.h"

namespace armytick {
using U=std::uint32_t;
using floats::Bits;
inline void Number(U n) { floats::Print(n); }
constexpr const char* setup=R"lua(
result=''
brain,other={},{}
function brain:OnStatsTrigger(label) result=result..label..';' end
)lua";
constexpr const char* labels[]{"UnitCap_Current","UnitCap_MaxCap","Economy_TotalProduced_Mass","Economy_Stored_Energy"};
inline U Target(U v) { return v%3==0 ? 0 : v%3==1 ? 39 : 203; }
inline U Alliance(U v) { return (v/3)%4; }
inline U Focus(U v) { return v%5<3 ? Target(v) : ~0u; }
inline U PriorFocus(U v) { return v%5==4 ? Target(v) : ~0u; }
inline U Tick(U v) { return v%16==15 ? 0xffffffffu : v%92; }
inline float Cap(U v) { return float(v%27)/.85f; }
inline float Cost(U v,U id) { return float((v*23+id*29)%13)*.9f; }
inline float Income(U v) { return float(v%73)/13.f; }
inline bool Visible(U n) { return n%21==0; }
inline int Enemy(U n) { return n%4==0 ? 0 : n%2 ? -1 : 9; }
inline bool Vectors(U n) { return n%9==0; }
inline bool Graphs(U n) { return n%19==0; }
template<class Host> int Run(int argc,char** argv) {
    Host h;
    for (int i=0,n=argc>1 ? std::atoi(argv[1]):512;i<n;++i) {
        std::printf("%d ",i);
        h.Step(i);
        std::puts("");
    }
    return 0;
}
} // namespace armytick
