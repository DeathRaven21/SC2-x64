#include "influence_map.h"
#include "bvser.h"
#include "../teamselect_fixture.h"

namespace teamselect {
using influence32::Word;
struct Original : influence32::Map {
    U sim[0xb70/4]{},army[count][0x320/4]{},brains[count][0xe0/4]{},members[count]{};
    U ages[3]{0,65,65},terrain[6]{P(ages),0,0,0,64,64};
    U team[14]{},plan[0xfc/4]{},recon[0x100/4]{};
    Trial t;
    U caller;
    explicit Original(Trial trial) : t(trial),caller(P(army[t.Self()])) {
        sim[0x8d0/4]=P(terrain);
        sim[0x938/4]=P(members);
        sim[0x93c/4]=sim[0x940/4]=P(members+count);
        Call(0xb7f3f0,{P(sim)+0x58});
        for (U o:{0xe0,0x100}) Call(0x402ec0,{0,caller+o});
        for (U j=0;j<count;++j) {
            U a=members[j]=P(army[j]);
            Word(a)=0x137c9bc;
            Word(a+8)=j;
            Word(a+0x268)=P(sim);
            Word(a+0x26c)=P(brains[j]);
            brains[j][0xcc/4]=P(sim);
            Word(a+0x1ec)=Bits(t.X(j));
            Word(a+0x1f0)=Bits(t.Z(j));
            std::strcpy(reinterpret_cast<char*>(a+0x178),t.Human(j)?"Human":"AI");
            Word(a+0x18c)=15;
            if (t.Ally(j) || t.Neutral(j)) {
                U result[2]{};
                Call(0x404650,{0,0,0,0,j,P(result)},{caller+(t.Ally(j)?0x100:0xe0)});
            }
        }
        Init(P(sim),caller);
        Word(Word(caller+0x26c)+0xd4)=P(plan);
        plan[0xb0/4]=t.Weak();
    }
    ~Original() {
        Call(0x976d00,{0,0,0,0,P(team)});
        Reset();
        for (U o:{0xe0,0x100}) Call(0x402df0,{0,caller+o});
    }
    void Begin() {
        Require(Call(0x976ba0,{},{P(team),caller})==P(team));
        for (U p=team[1];p!=team[2];p+=4) Show(Word(p));
        Show(team[4]);Show(team[5]);
        team[5]=t.InitialTarget();
    }
    void Set(U j,bool dead,S score) {
        army[j][0x1e8/4]=dead;
        ScoresAt(0,j).observed[0]=score;
    }
    void Tick(U step) {
        recon[0x40/4]=(step&1)?P(sim):0;
        Call(0x67d640,{0,P(recon)},{(step+t.i)%3!=0});
        Show(Call(0x67d660,{0,P(recon)})&255);
        Show(recon[0xf8/4]);
        Require(Word(Call(0x80b6c0,{0,caller})+0xd4)==P(plan));
        Call(0x976f10,{},{P(team),caller});
        Call(0x976db0,{},{P(team),caller});
        Show(team[4]);Show(team[5]);
        for (U p=team[7];p!=team[8];p+=16) {
            Show(Word(Word(p)+8));Show(Word(p+4)&65535);Show(Word(p+8));Show(Word(p+12));
        }
        for (auto& b:brains) Show(b[0x38/4] ? Word(b[0x38/4]+8):~0u);
    }
};
} // namespace teamselect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    return teamselect::Run<teamselect::Original>(argc,argv);
}
