#include "bvser.h"
#include "../simcontrols_fixture.h"

namespace simcontrols {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static void __cdecl Ignore(const char*,...) {}
static void __thiscall Terminated(U army,U sender) { Show(100+Word(army+4));Show(sender); }
static void __thiscall Quit(U army,U sender) { Show(200+Word(army+4));Show(sender); }
static void __thiscall Issue(U army,U* p) {
    Show(300+Word(army+4));Show(p[0]);Show(p[1]);Show(p[2]);
}

struct Original {
    U memory[0xb00/4]{},sim=P(memory),players[5][9]{};
    U table[72]{},army[4][0x200/4]{},armies[4]{},discrepancy[10]{},head[2]{};
    Original(const Sample& x) {
        Word(sim)=0x1381b24;
        Call(0xb7f3f0,{sim+0x58});
        Byte(sim+0x50)=1;
        head[0]=head[1]=P(head);Word(sim+0x48)=P(head);
        Word(sim+0x918)=x.beat;Word(sim+0x920)=x.tick;
        Word(sim+0x900)=x.paused;Byte(sim+0x904)=x.step;
        Word(sim+0x9b0)=x.rounds;Byte(sim+0x9b8)=x.enabled;
        Word(sim+0x9a8)=x.state;Word(sim+0x9ac)=x.challenger;Word(sim+0x9b4)=x.target;
        Word(sim+0x948)=P(players);Word(sim+0x94c)=P(players+x.players);
        for (U j=0;j<x.players;++j) {
            auto* p=players[j];p[0]=x.id[j];p[2]='p';p[6]=1;p[7]=15;p[8]=x.pauses[j];
        }
        table[16]=P(reinterpret_cast<void*>(Terminated));
        table[17]=P(reinterpret_cast<void*>(Quit));
        table[71]=P(reinterpret_cast<void*>(Issue));
        for (U j=0;j<4;++j) {
            auto a=armies[j]=P(army[j]);
            Word(a)=P(table);Word(a+4)=j;
            Word(a+0x150)=P(x.mask+j);Word(a+0x154)=P(x.mask+j+1);
            Word(sim+0xb8+(x.bt&127)*16+4*j)=x.local[j];
        }
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=P(armies+4);
        Word(sim+0x8bc)=Word(sim+0x8c0)=P(discrepancy);Word(sim+0x8c4)=P(discrepancy+10);
        Call(0x87b7a0,{0,sim},{x.source});
    }
    void Fire(const Sample& x) {
        switch (x.kind) {
        case 0:Call(0x87b7f0,{0,sim});break;
        case 1:Call(0x87b970,{0,sim},{P(x.remote),x.bt});break;
        case 2:Call(0x87ba00,{0,sim});break;
        case 3:Call(0x87ba40,{0,sim});break;
        case 4:Call(0x87ba60,{0,sim});break;
        case 5:Call(0x87bb40,{0,sim});break;
        case 6:Call(0x87bc30,{0,sim},{x.accept});break;
        case 7:Call(0x87bd20,{0,sim});break;
        case 8:Call(0x87ba00,{0,sim});Call(0x87bd20,{0,sim});Call(0x87b7f0,{0,sim});break;
        case 9:{
            U cmd[8]{2,x.owner,x.army};
            Call(0x87ccb0,{0,sim},{P(cmd)});break;
        }
        }
    }
    void Report(const Sample& x) {
        Show(Word(sim+0x954));Show(Word(sim+0x900));Show(Byte(sim+0x904));
        Show(Word(sim+0x9a8));Show(Word(sim+0x9ac));Show(Word(sim+0x9b0));
        Show(Word(sim+0x9b4));Show(Byte(sim+0x9b8));
        for (U j=0;j<x.players;++j) Show(players[j][8]);
        Show(Byte(sim+0x50));U count=(Word(sim+0x8c0)-Word(sim+0x8bc))/40;
        Show(count);
        if (count) for (U v:discrepancy) Show(v);
        U digest[4];
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (U v:digest) Show(v);
    }
};
} // namespace simcontrols
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(simcontrols::Ignore));
    return simcontrols::Run<simcontrols::Original>(argc,argv);
}
