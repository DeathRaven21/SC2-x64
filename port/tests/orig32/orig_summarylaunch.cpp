#include "script_state.h"
#include "statvalues.h"
#include "gsm_game.h"
#include "../summarylaunch_fixture.h"

namespace summarylaunch {
using bvser32::Word;
static constexpr U self=0x18f32d8;
static auto& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static Case trial{};
static U manager=0,scene[24]{},input[32]{};
static bool current;
static std::int64_t start=0x143278af1;
static U __cdecl Valid() { return current; }
static U __thiscall Input(U) { return P(input); }
static void __cdecl Deactivate(U p) { Check(p==P(scene));Hide(); }
extern "C" __attribute__((used)) void __cdecl SummaryFocus(U target) {
    Check(!target);Focus(Byte(P(scene)+0x24),Byte(0x18f253c),Byte(P(input)+0x5c));
}
static __attribute__((naked)) void SetFocus() {
    asm volatile("pushl %esi;call _SummaryFocus;addl $4,%esp;ret");
}
static U __thiscall Release(U receiver,U force) {
    Check(receiver==manager && current);
    Close(force!=0);
    current=false;
    return receiver;
}
static U __stdcall Open(char* name,char* scenario) {
    campaignlaunch::Open(name,scenario);
    std::free(name);std::free(scenario);
    current=trial.Open();
    if (current) Word(0x18f60b4)=manager;
    return current;
}
static U __cdecl StartTicks() { return P(&start); }
static std::int64_t __cdecl Ticks() { campaignlaunch::Clock();return start+trial.Seed(); }
static void __thiscall Submit(U receiver,U p,U owner) {
    Check(receiver==manager);
    using sti32::strings::Text;
    campaignlaunch::Game(owner,Text(p+0x84).c_str(),Text(p+0x48).c_str(),Text(p+0x64).c_str(),
        Word(p+0xbc),Byte(p+0xd0),Byte(p+0xdc),Word(p+0x40),Byte(p+0x24),Byte(p+0xd1),
        int(Word(p+0xd4)),Byte(p+0xdd),Word(p+0x14),int(Word(p+0x158)),Byte(p+0x15c),Word(p+0x28));
}
static U __thiscall Begin(U receiver,U force) {
    Check(receiver==manager);
    campaignlaunch::Start(force!=0);
    return trial.Start();
}

struct Original {
    U table[7]{},old=0,controls[16]{},owner[1]{};
    Original() {
        HookJump(0xb28320,reinterpret_cast<void*>(SetFocus));
        HookJump(0xaea870,reinterpret_cast<void*>(Valid));
        HookJump(0xc4b4a0,reinterpret_cast<void*>(Open));
        HookJump(0xb81660,reinterpret_cast<void*>(StartTicks));
        HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
        HookJump(0xad6760,reinterpret_cast<void*>(Submit));
        Check(Call(0xbbcb40)==self);
        Word(self)=P(scene);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Deactivate));
        controls[14]=P(reinterpret_cast<void*>(Input));
        owner[0]=P(controls);
        Word(0x18ca5d0)=P(owner);
        manager=Call(0xad53c0);
        old=Word(manager);
        std::memcpy(table,reinterpret_cast<void*>(old),sizeof table);
        table[2]=P(reinterpret_cast<void*>(Release));
        table[6]=P(reinterpret_cast<void*>(Begin));
        Word(manager)=P(table);
    }
    ~Original() {
        Word(0x18f60b4)=0;
        Word(manager)=old;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
        Call(0xbbcbd0);
    }
    bool Test(Case t) {
        trial=t;
        gsmgame::Record game;
        gsmplayer::Record player;
        Word(P(&game)+0x28)=t.i^3121;
        Word(P(&game)+0x40)=321;
        Byte(P(&game)+0xd1)=1;
        Word(P(&player)+0x10)=t.Owner();
        Call(0xad54a0,{0,P(&game)},{manager,P(&player)});
        current=t.Valid();
        Word(0x18f60b4)=t.Manager()?manager:0;
        Byte(0x18ca540)=t.i&1;
        Byte(P(scene)+0x24)=bool(t.i&8);
        Byte(P(scene)+0x25)=bool(t.i&16);
        Byte(0x18f253c)=1;
        Byte(P(input)+0x5c)=0;
        Word(self+0x38)=t.Difficulty();
        Byte(self+0x3c)=1;
        Byte(self+0x3d)=t.NoNis();
        stats32::Text next{};
        stats32::Init(next,t.Operation().c_str());
        bool result=Call(0xbc08a0,{},{P(&next)})&255;
        Check(!Byte(self+0x3c) && !Byte(P(scene)+0x24));
        Check(stats32::Take(next)==t.Operation());
        Session(current,Word(0x18f60b4)!=0);
        return result;
    }
};
} // namespace summarylaunch

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    Call(0x1066560);
    Call(0x108d820);
    return campaignlaunch::Run<summarylaunch::Original>(argc,argv);
}
