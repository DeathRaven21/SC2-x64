#include "frontend_scene.h"
#include "gsm_game.h"
#include "../scgamedisconnect_fixture.h"

namespace scgamedisconnect {
using frontend32::Word;
using frontend32::Byte;
constexpr U pending=0x18f5cc0,players=pending+8,game=players+16;
static void __cdecl Log(const char*,...) {}
static void __stdcall Ask(const char* text,const char* label,U b,U c,U d,U e,U f,U g,U waiting,U pause) {
    Check(!b && !c && !d && !e && !f && !g);
    Prompt(text,label,waiting,pause);
}
static void __stdcall Hide(U value) { Toggle(value); }
static void __thiscall EjectClients(U) { Eject(); }
static void __thiscall StopDriver(U,U* beat) { *beat=19;Stop(); }
static void __thiscall QuitDriver(U,U* beat) { *beat=20;Quit(); }
static void __thiscall SavePrefs(U) { Save(); }
static void __thiscall Complete(U) { Followup(); }
static void __thiscall Shutdown(U self) { Check(self==0x18f0b38);Voice(); }

struct Original {
    Original() {
        frontend32::localize=Label;
        Word(0x18ca790)=1024;
        Word(0x18ca794)=0;
        float scale=1.f/1024;
        std::memcpy(&Word(0x18ca78c),&scale,4);
        Check(Call(0xc45150,{},{players})==players);
    }
    ~Original() { Call(0xc451a0,{},{players}); }
    void Step(Trial t) {
        U s=Call(0xc942f0);
        U data=s+24;
        Word(data+0x1a0)=3;
        Byte(data+0x1a5)=t.Ranked();
        Byte(data+0x1b6)=t.Lost();
        Word(s+0x1d0)=1;
        Byte(s+0x298)=1;
        gsmgame::PlayerPair pair{0,{}};
        Word(P(&pair.data)+16)=1;
        Byte(P(&pair.data)+0x2b)=t.Observer();
        U result[2]{};
        Check(Call(0xadd560,{data+24,0,0,0,P(result)},{P(&pair)})==P(result));
        U frame[0x500/4]{},armies[2]{},table[20]{},driver=P(table);
        if (t.Army() && t.Focus()>=0) armies[t.Focus()]=P(armies);
        Word(P(frame)+0x408)=P(armies);
        Word(P(frame)+0x4c0)=U(t.Focus());
        table[1]=P(reinterpret_cast<void*>(EjectClients));
        table[18]=P(reinterpret_cast<void*>(QuitDriver));
        table[19]=P(reinterpret_cast<void*>(StopDriver));
        Word(0x18ca63c)=P(frame);
        Word(0x18f0698)=t.Driver()?P(&driver):0;
        Byte(0x18f77c4)=t.Summary();
        auto dump=[&] {
            long long last;
            std::memcpy(&last,&Word(s+0x2b0),8);
            Flags(Byte(s+0x2ad),Byte(s+0x2ae),last);
        };
        auto call=[&](U index) { Call(bvser32::Slot(s,index),{0,s}); };
        call(22);
        call(22);
        dump();
        ticks+=10;
        call(24);
        dump();
        ticks+=t.Elapsed();
        call(22);
        dump();
        if (t.Clear()) call(23);
        call(25);
        dump();
        Byte(0x18f77c4)=0;
        call(22);
        call(23);
        call(23);
        dump();
        Word(0x18ca63c)=Word(0x18f0698)=0;
        if (t.Countdown()) Call(0xc91920,{},{s});
        Word(pending)=0;
        Word(pending+0x1d0)=131;
        Word(game+0xc0)=51;
        call(27);
        float left;
        std::memcpy(&left,&Word(s+0x2a0),4);
        State(Byte(s+0x2a4),left);
        Result(Byte(pending),Word(pending+0x1d0),Word(game+0xc0),Word(game+0xfc),
               Word(players+4)==Word(players+8));
        U prefs[0x78/4]{},vt[21]{};
        vt[20]=P(reinterpret_cast<void*>(Complete));
        prefs[0]=P(vt);
        Word(P(prefs)+0x34)=t.File()?9:0;
        Word(0x18f1c90)=t.Prefs()?P(prefs):0;
        for (U j=0;j<4;++j) Call(bvser32::Slot(s,31),{0,s},{U(t.Repeat(j))});
        Word(0x18f1c90)=0;
        Call(bvser32::Slot(s,2),{0,s},{1});
    }
};
} // namespace scgamedisconnect
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb81330,reinterpret_cast<void*>(scgamedisconnect::Clock));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(scgamedisconnect::Log));
    HookJump(0xb27a70,reinterpret_cast<void*>(frontend32::Localized));
    HookJump(0xc88080,reinterpret_cast<void*>(scgamedisconnect::Ask));
    HookJump(0xc87f20,reinterpret_cast<void*>(scgamedisconnect::Hide));
    HookJump(0xca7580,reinterpret_cast<void*>(scgamedisconnect::Summary));
    HookJump(0xa9b510,reinterpret_cast<void*>(scgamedisconnect::Shutdown));
    HookJump(0xacaa50,reinterpret_cast<void*>(scgamedisconnect::SavePrefs));
    return scgamedisconnect::Run<scgamedisconnect::Original>(argc,argv);
}
