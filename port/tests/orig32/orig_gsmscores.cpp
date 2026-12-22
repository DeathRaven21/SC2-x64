#include "gsm_adapter.h"
#include "script_state.h"
#include "statvalues.h"
#include "../gsmscores_fixture.h"

namespace gsmscores {
using gsmadapter32::Field;
using gsmadapter32::link;
using gsmadapter32::B;
using bvser32::Word;
static void Report(char event,U s) {
    Output(event,Word(s+0x58),B(s+0x5c),int(Word(s+0x60)),Word(s+8),Word(s+12),Word(s+0x54));
}
static void __stdcall SyncPlayer(U s) { Report('S',s); }
static void __thiscall SubmitPlayer(U player,U board,U game,U s) {
    Check(board && game && Word(player+0x10)==Word(s+0x58));
    Report('B',s);
}
static void __cdecl Ended() { std::printf(" E"); }
static void Scores(U* table,Trial t,bool final) {
    Call(0x892100,{0,0,0,0,P(table)});
    for (U j=0;j<3;++j) if (t.Present(j,final)) {
        U dest=Call(0x87f980,{0,P(table)},{P(&j)});
        for (U k=0;k<4;++k) if (t.Has(j,k,final)) {
            stats32::Text label{};
            stats32::Init(label,labels[k]);
            Word(Call(0x513ee0,{0,P(&label)},{dest}))=Bits(t.Value(j,k,final));
            stats32::Take(label);
        }
    }
}
struct Original {
    gsmadapter32::Adapter adapter;
    script32::State vm;
    U actor=0,previous=Field(0x1c);
    U provider[0x670/4]{},world[0x580/4]{},army[3][0x1e4/4]{},armies[3]{},scores[3]{};
    explicit Original(Trial t) {
        Check(!vm.Run(script));
        Field(0x1c)=P(provider);
        Word(P(provider)+0x65c)=t.Board()?P(provider):0;
        Word(0x18ca63c)=t.World()?P(world):0;
        Word(P(world)+0x28)=P(vm.wrapper);
        Word(P(world)+0x408)=P(armies);
        Word(P(world)+0x4c0)=t.Focus();
        Scores(world+0x568/4,t,false);
        Scores(scores,t,true);
        gsmgame::Record game;
        B(P(&game)+0xdd)=t.Campaign();
        for (U j=0;j<3;++j) {
            gsmgame::PlayerPair pair{t.Slot(j),{}};
            U p=P(&pair.data);
            Word(p)=U(t.User(j));
            Word(p+4)=U(t.User(j)>>32);
            Word(p+0x10)=11+j;
            Word(p+0x14)=j;
            Word(p+0x24)=U(t.Team(j));
            B(p+0x28)=t.Slot(j);
            B(p+0x2a)=t.Human(j);
            B(p+0x2b)=t.Observer(j);
            U out[2]{};
            Check(Call(0xadd560,{P(&game)+24,0,0,0,P(out)},{P(&pair)})==P(out));
            B(P(army[j])+0x1e0)=t.Defeated(j);
            if (t.Army(j)) armies[j]=P(army[j]);
        }
        actor=Call(0xad5420,{},{P(&game),11+t.Local()});
        Check(actor);
        Field(0x28)=t.Attached()?actor:0;
        Check(Call(0xad4eb0,{0,actor},{13,P((void*)Ended)})&255);
    }
    ~Original() {
        Field(0x28)=Word(0x18ca63c)=0;
        Field(0x1c)=previous;
        Call(bvser32::Slot(actor,2),{0,actor},{1});
        Call(0x871830,{P(scores)});
        Call(0x871830,{P(world)+0x568});
    }
    void Sync(bool repeat) { Call(0xad6e40,{0,actor},{U(repeat)}); }
    void Submit() {
        U copy[3]{};
        Call(0xa8f200,{},{P(copy),P(scores)});
        Call(0xaf07d0,{},{link,copy[0],copy[1],copy[2]});
    }
    void End() { Call(0xaf0a70,{0,link}); }
    void Notify() {
        if (Field(0x28) && B(actor+0x299)) Call(0xad7fe0,{0,actor});
    }
    bool Close() { return (Call(0xad72f0,{0,0,0,0,actor})&255)!=0; }
    void Emit(U address) {
        U copy[3]{};
        Call(0xa8f200,{},{P(copy),P(scores)});
        Call(address,{},{copy[0],copy[1],copy[2]});
    }
    void Frame(bool eliminated,bool victory) {
        if (eliminated) Emit(0xaf09a0);
        if (victory) Emit(0xaf08b0);
    }
    void Snapshot() {
        Check(!vm.Top());
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P("calls")});
        Show(Word(actor+0x29c),B(actor+0x18+0x1b5),Call(0xad73c0,{0,actor})&255,
             reinterpret_cast<const char*>(Call(0x41b060,{},{L,1})));
        Call(0x426690,{},{L,1});
    }
};
} // namespace gsmscores
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    gsmadapter32::Prepare();
    HookJump(0xb04fb0,(void*)gsmscores::SyncPlayer);
    HookJump(0xb098a0,(void*)gsmscores::SubmitPlayer);
    return gsmscores::Run<gsmscores::Original>(argc,argv);
}
