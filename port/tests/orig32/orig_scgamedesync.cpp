#include "frontend_scene.h"
#include "gsm_adapter.h"
#include "console_args.h"
#include "../scgamedesync_fixture.h"

namespace scgamedesync {
using frontend32::Word;
using gsmadapter32::B;
using gsmadapter32::Field;
static U first;
static bool syncLog;
static void __stdcall Ask(const char* text,const char* a,U f,const char* b,U g,U c,U h,U tutorial,
                          U waiting,U pause) {
    Check(!g && !c && !h && !tutorial && (!f || f==0xbe1fd0 || f==0xca7570));
    Show(text,a,b,bool(f),waiting,pause);
    first=f;
}
static void __thiscall Eject(U) { scgamedisconnect::Eject(); }
static void __thiscall Stop(U,U* beat) { *beat=19;scgamedisconnect::Stop(); }
static void __thiscall Quit(U,U* beat) { *beat=20;scgamedisconnect::Quit(); }
static void __stdcall Toggle(U active) {
    Activate(active);
    B(0x18f77c4)=active;
}
static U __cdecl Command(const char* name,U out) {
    Check(!std::strcmp(name,"/synclog") && out);
    return syncLog;
}
struct Original {
    gsmadapter32::Adapter adapter;
    Original() { frontend32::localize=Label; }
    void Step(Trial t) {
        U s=Call(0xc942f0);
        B(s+0x18+0x1a5)=t.Ranked();
        B(s+0x18+0xdd)=t.Campaign();
        U frame[0x580/4]{},armies[2]{},table[20]{},driver=P(table);
        if (t.Army() && t.Focus()>=0) armies[t.Focus()]=P(armies);
        Word(P(frame)+0x408)=P(armies);
        Word(P(frame)+0x4c0)=U(t.Focus());
        U scores=P(frame)+0x568;
        Call(0x892100,{0,0,0,0,scores});
        U index=0;
        if (t.Scores()) Call(0x87f980,{0,scores},{P(&index)});
        table[1]=P(reinterpret_cast<void*>(Eject));
        table[18]=P(reinterpret_cast<void*>(Quit));
        table[19]=P(reinterpret_cast<void*>(Stop));
        Word(0x18ca63c)=t.World()?P(frame):0;
        Word(0x18f0698)=t.Driver()?P(&driver):0;
        B(0x18f77c4)=t.Summary();
        Word(0x18f60b4)=Field(0x28)=s;
        B(gsmadapter32::link+0xa5)=0;
        syncLog=t.SyncLog();
        first=0;
        Call(bvser32::Slot(s,24),{0,s});
        auto dump=[&] {
            Status(B(s+0x2ae),B(s+0x18+0x1b6),B(0x18f77c4),B(gsmadapter32::link+0xa5));
        };
        console32::TempArgs names;
        for (const auto& name:t.Names()) names.Push(name.c_str());
        U copy[4]{};
        Call(0x4231a0,{},{P(copy),P(&names)});
        Call(0xaf10a0,{},{t.i,copy[0],copy[1],copy[2],copy[3]});
        dump();
        if (t.Detach()) Field(0x28)=0;
        U quit=first;
        first=0;
        if (t.Quit() && quit) Call(quit);
        dump();
        if (t.Accept() && first) Call(first);
        dump();
        Word(0x18f60b4)=Field(0x28)=Word(0x18ca63c)=Word(0x18f0698)=0;
        B(0x18f77c4)=0;
        Call(0x871830,{scores});
        Call(bvser32::Slot(s,2),{0,s},{1});
    }
};
} // namespace scgamedesync

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    HookJump(0xb81330,reinterpret_cast<void*>(scgamedisconnect::Clock));
    HookJump(0xf21edc,reinterpret_cast<void*>(stats32::Format));
    HookJump(0xb27a70,reinterpret_cast<void*>(frontend32::Localized));
    HookJump(0xc88080,reinterpret_cast<void*>(scgamedesync::Ask));
    HookJump(0x41f790,reinterpret_cast<void*>(scgamedesync::Command));
    HookJump(0xca5b70,reinterpret_cast<void*>(scgamedesync::Initialize));
    HookJump(0xca6c60,reinterpret_cast<void*>(scgamedesync::Populate));
    HookJump(0xca5f60,reinterpret_cast<void*>(scgamedesync::Toggle));
    return scgamedesync::Run<scgamedesync::Original>(argc,argv);
}
