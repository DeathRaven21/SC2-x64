#include "vfs.h"
#include "gsm_game.h"
#include "script_state.h"
#include "../scgameadmit_fixture.h"

namespace scgameadmit {
using bvser32::Word;
static Byte& B(U p) { return *reinterpret_cast<Byte*>(p); }
static long long __cdecl Clock() { return 1; }
static void __cdecl Log(const char*,...) {}
static U actor;
static void Show(U p) {
    Display(Word(p+16),int(Word(p+36)),int(Word(p+28)),int(Word(p+32)),
            B(p+53),B(p+42),B(p+43));
}
static void Roster() {
    U head=Word(actor+0x34);
    for (U it=Word(head);it!=head;Call(0xa7c7d0,{0,0,P(&it)})) {
        std::printf(" #%u",B(it+12));
        Show(it+16);
    }
}
static U __cdecl Publish() {
    std::printf(" pub");
    Roster();
    return 1;
}
static bool __cdecl Gate(U p,U* reason) {
    return Inspect(Word(p+16),int(Word(p+36)),int(Word(p+28)),*reason);
}
struct Original {
    vfs32::Vfs files{{},"."};
    explicit Original(const char* dir) {
        files.Add(dir,"/lua",true);
        files.Add(dir,"/maps",true);
    }
    void Step(gsmhost::Input input) {
        Trial t{input.i};
        gsmgame::Record game;
        U g=P(&game);
        B(g+0x24)=t.Limit();
        B(g+0x25)=t.Humans();
        const char path[]="/maps/lobby.lua";
        Call(0x405770,{0,g+0x64},{P(path),U(std::strlen(path))});
        B(g+0x80)=t.Starts();
        B(g+0x154)=t.Allow();
        B(g+0x1b4)=t.Finalized();
        Word(g+0x1a0)=3;
        for (U j=0;j<t.Count();++j) {
            gsmgame::PlayerPair pair{t.Slot(j),{}};
            U p=P(&pair.data);
            Word(p+0x10)=t.Id(j);
            Word(p+0x24)=U(t.Team(j));
            Word(p+0x1c)=U(t.ArmyColor(j));
            Word(p+0x20)=19;
            B(p+0x28)=t.Slot(j);
            B(p+0x35)=t.Start(j);
            B(p+0x2a)=t.Human(j);
            B(p+0x2b)=t.Observer(j);
            U result[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        U provider[0x658/4]{};
        Word(0x18f207c)=P(provider);
        U s=actor=Call(0xc942f0);
        gsmplayer::Record source,candidate,target;
        U p=P(&source);
        Word(p+16)=t.Local();
        B(p+42)=1;
        B(p+40)=4;
        if (!t.Mode()) Check(Call(bvser32::Slot(s,32),{0,s},{g,p})&255);
        else if (t.Mode()==1) Check(Call(bvser32::Slot(s,13),{0,s},{g,p})&255);
        else Call(0xad54a0,{0,g},{s,p});
        auto dump=[&] {
            Mode(B(s+0x298),int(Word(s+0x29c)),B(s+0x3d),B(s+0x98));
            Roster();
        };
        dump();
        Check(Call(bvser32::Slot(s,15),{0,s},{g})&255);
        if (t.Gate()) Check(Call(0xad4eb0,{0,s},{12,P(reinterpret_cast<void*>(Gate))})&255);
        if (t.Launching()) B(s+0x2a4)=1;
        Team(int(Call(bvser32::Slot(s,30),{0,s})));
        p=P(&candidate);
        Word(p+0x10)=t.Candidate();
        Word(p+0x24)=77;
        Word(p+0x1c)=U(t.ArmyColor(0));
        Word(p+0x20)=15;
        B(p+0x28)=99;
        B(p+0x35)=91;
        U reason=3;
        bool ok=Call(bvser32::Slot(s,11),{0,s},{p,P(&reason)})&255;
        Result(ok,reason);
        Show(p);
        Team(int(Call(bvser32::Slot(s,30),{0,s})));
        Word(P(&target)+16)=t.Target();
        for (int n=0;n<2;++n) {
            reason=5;
            ok=(t.ByRequest()?Call(0xad68c0,{0,s},{P(&reason)}):
                Call(bvser32::Slot(s,4),{0,s},{P(&target),P(&reason)}))&255;
            Result(ok,reason);
        }
        dump();
        Call(bvser32::Slot(s,2),{0,s},{1});
        Word(0x18f207c)=0;
    }
};
} // namespace scgameadmit

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    bvser32::Redirect();
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb81330,reinterpret_cast<void*>(scgameadmit::Clock));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(scgameadmit::Log));
    HookJump(0xaee4c0,reinterpret_cast<void*>(scgameadmit::Publish));
    int result=gsmhost::Run<scgameadmit::Original>(argc,argv);
    disk32::Finish();
    return result;
}
