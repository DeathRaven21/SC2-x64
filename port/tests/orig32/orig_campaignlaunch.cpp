#include "campaign_display.h"
#include "gsm_game.h"
#include "../campaignlaunch_fixture.h"
#include <cstdarg>

namespace campaignlaunch {
using campaignmenu::Word;
using campaignmenu::Byte;
using campaignmenu::self;
using stats32::Text;
namespace d=campaigndisplay;
inline U prefsTable[21]{},sink[16]{},manager=0;
inline Case trial{};
inline bool current;
inline std::int64_t start=0x143278af1;
static U __stdcall ThreadId() { return 1; }
static int __cdecl Print(char* dest,size_t count,const char* fmt,va_list args) {
    return _vsnprintf(dest,count,fmt,args);
}
static void __stdcall Active(U active) { Activate(active!=0); }
extern "C" __attribute__((used)) void __cdecl LaunchFocus(U target) {
    Check(!target);
    Focus(Byte(0x18f60b0)!=0);
}
static __attribute__((naked)) void SetFocus() {
    asm volatile("pushl %esi;call _LaunchFocus;addl $4,%esp;ret");
}
static void __thiscall StoreRoot(U owner,Text* key,U root) {
    Check(owner==P(d::prefs) && Word(root) && Word(root+4)==5);
    Store(key->c_str());
}
static void __cdecl UpdateRoot() {
    Update();
    if (!trial.Flush()) Word(0x18f1c90)=0;
}
static void __thiscall FlushRoot(U owner) { Check(owner==P(sink));Flush(); }
static U __cdecl Valid() { return current; }
static U __stdcall Create(char* name,char* scenario) {
    Open(name,scenario);
    std::free(name);std::free(scenario);
    current=trial.Open();
    if (current) Word(0x18f60b4)=manager;
    return current;
}
static U __cdecl StartTicks() { return P(&start); }
static std::int64_t __cdecl Ticks() { Clock();return start+trial.Seed(); }
static void __thiscall SendGame(U receiver,U p,U owner) {
    Check(receiver==manager);
    using sti32::strings::Text;
    Game(owner,Text(p+0x84).c_str(),Text(p+0x48).c_str(),Text(p+0x64).c_str(),
         Word(p+0xbc),Byte(p+0xd0),Byte(p+0xdc),Word(p+0x40),Byte(p+0x24),Byte(p+0xd1),
         int(Word(p+0xd4)),Byte(p+0xdd),Word(p+0x14),int(Word(p+0x158)),Byte(p+0x15c),Word(p+0x28));
}
static void __thiscall SendPlayer(U receiver,U p,U owner) {
    Check(receiver==manager);
    Player(owner,Word(p+0x10),Byte(p+0x29),Word(p+0x30));
}
static U __thiscall Begin(U receiver,U force) {
    Check(receiver==manager);
    Start(force!=0);
    return trial.Start();
}
struct Original : campaignmenu::Original {
    U table[7]{},old=0;
    Original() {
        d::game=&vm;
        d::prefs[0]=sink[0]=P(prefsTable);
        prefsTable[4]=P(reinterpret_cast<void*>(d::Integer));
        prefsTable[16]=P(reinterpret_cast<void*>(d::Read));
        prefsTable[18]=P(reinterpret_cast<void*>(StoreRoot));
        prefsTable[20]=P(reinterpret_cast<void*>(FlushRoot));
        HookJump(0xc2bf40,reinterpret_cast<void*>(Active));
        HookJump(0xb28320,reinterpret_cast<void*>(SetFocus));
        HookJump(0xaca9b0,reinterpret_cast<void*>(d::Preferences));
        HookJump(0xacaa50,reinterpret_cast<void*>(UpdateRoot));
        HookJump(0xaea870,reinterpret_cast<void*>(Valid));
        HookJump(0xf21edc,reinterpret_cast<void*>(Print));
        HookJump(0xc4b4a0,reinterpret_cast<void*>(Create));
        HookJump(0xb81660,reinterpret_cast<void*>(StartTicks));
        HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
        HookJump(0xad6760,reinterpret_cast<void*>(SendGame));
        HookJump(0xad65f0,reinterpret_cast<void*>(SendPlayer));
        manager=Call(0xad53c0);
        old=Word(manager);
        std::memcpy(table,reinterpret_cast<void*>(old),sizeof(table));
        table[6]=P(reinterpret_cast<void*>(Begin));
        Word(manager)=P(table);
    }
    ~Original() {
        Word(0x18f60b4)=Word(0x18f1c90)=0;
        Word(manager)=old;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
    bool Test(Case t) {
        campaignlaunch::trial=t;
        Check(!vm.Run(t.Init().c_str()));
        d::current=t.Current();
        sink[13]=t.Update();
        Word(0x18f1c90)=t.Sink()?P(sink):0;
        gsmgame::Record game;
        gsmplayer::Record player;
        Word(P(&game)+0x28)=t.i^3121;
        Word(P(&game)+0x40)=321;
        Byte(P(&game)+0xd1)=1;
        Word(P(&player)+0x10)=t.Owner();
        Byte(P(&player)+0x29)=t.Fallback();
        Word(P(&player)+0x30)=t.i^5412;
        Call(0xad54a0,{0,P(&game)},{manager,P(&player)});
        current=t.Valid();
        Word(0x18f60b4)=t.Manager()?manager:0;
        Byte(0x18f60b0)=1;
        auto name=t.Operation();
        Call(0x405770,{0,self+8},{P(t.Faction()),U(std::strlen(t.Faction()))});
        Call(0x405770,{0,self+0x24},{P(name.c_str()),U(name.size())});
        Word(self+0x68)=t.Difficulty();
        Byte(self+0x79)=t.NoNis();
        bool result=(Call(0xc2db20)&255)!=0;
        Check(!Byte(0x18f60b0) && !vm.Top());
        Check(!vm.Run(t.Verify().c_str()));
        return result;
    }
};
} // namespace campaignlaunch

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(campaignlaunch::ThreadId));
    Call(0x1066560);
    Call(0x108d820);
    return campaignlaunch::Run<campaignlaunch::Original>(argc,argv);
}