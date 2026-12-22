#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace userframesync {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline void Mark(char c) { std::putchar(c); }
inline void Request(char c,int state,U from,U rounds,U target) {
    std::printf("%c%d/%u/%u/%u ",c,state,from,rounds,target);
}
constexpr auto init=R"(
Sync={v=41}
seen=0
function OnSync()
    assert(type(PreviousSync)=="table")
    seen=PreviousSync.v*10000+Sync.v
    if Sync.fail then error("expected error") end
    Sync.v=Sync.v+7
end
)";
struct Case {
    U index,step;
    U Code() const { return index*5+step; }
    U Beat() const { return Code()*9+1; }
    U Focus() const { return Code()%4==0 ? ~0u:(Code()%3); }
    int Tick() const { return int(Code())-40; }
    bool Complete() const { return Code()&1; }
    bool Fog() const { return bool(Code()&2); }
    bool Bets() const { return bool(Code()&4); }
    bool Stopped() const { return step==1 || step==3; }
    bool Paused() const { return Code()%7<2; }
    bool Particles() const { return Code()%3==0; }
    bool HasManager() const { return index%9!=3; }
    bool CanFinish() const { return index%5!=2; }
    bool HasController() const { return index%7!=1; }
    bool Exit() const { return index&1; }
    bool Restart() const { return index&2; }
    bool CanRestart() const { return index%11!=4; }
    bool Elimination() const { return (Code()%5)==2; }
    bool Victory() const { return (Code()%7)==2; }
    bool Message() const { return Code()%3==2; }
    U Losses() const { return step==2?index%5:0; }
    U LostSource(U n) const { return (index+3*n)%4; }
    U OriginalPhase() const { return index%7==2?2:index%9==3?0:7; }
    int State() const { return int(Code()%10)-1; }
    U Source() const { return Code()*17; }
    U Rounds() const { return Code()%9; }
    U Target() const { return Code()*19; }
    std::string Chunk() const {
        return "out={v="+std::to_string((Code()*5u)%800+1)+",fail="+
               (Code()%11==3?"true":"false")+"}";
    }
    const char* Text() const { return Code()&1 ? "50% progress":"message with a longer payload"; }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Host host(Case{i,0});
        for (U j=0;j<5;++j) {
            std::printf("%u/%u ",i,j);
            host.Apply(Case{i,j});
            std::putchar('\n');
        }
    }
    return 0;
}
} // namespace userframesync
