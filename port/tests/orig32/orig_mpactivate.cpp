#include "frontend_scene.h"
#include "gsm_game.h"
#include "vfs.h"
#include "script_state.h"
#include "../mpactivate_fixture.h"

namespace mpactivate {
using frontend32::Word;
using frontend32::Byte;
using frontend32::Control;
struct Widget : Control { std::string image; };
static U release,joy[0x80/4],mouse[0x60/4];
static bool hasJoystick;
static int __cdecl RegisterExit(U fn) { release=fn;return 0; }
static U __thiscall Mouse(U) { return P(mouse); }
static U __cdecl Joystick() { return hasJoystick?P(joy):0; }
static void __stdcall Motors(U right) { Check(!right);Stop(); }
static void __stdcall Close(U visible) { Check(!visible);Dialog(); }
static void __cdecl Display(U) { Show(); }
static void __cdecl Remove(U) { Hide(); }
static void __stdcall SetText(Control* w,const stats32::Text* text,U a,U b) {
    Check(!a && !b);
    if (w) Write(w->Name().c_str(),text->c_str());
}
extern "C" __attribute__((used)) void __cdecl SetMapImage(Widget* w,const char* name) {
    Check(w);
    w->image=name;
}
static __attribute__((naked)) void Texture() {
    asm volatile("pushl 4(%esp);pushl %edi;call _SetMapImage;addl $8,%esp;ret $4");
}
// The overview is compared separately, including the controller markers.
static void __cdecl Overview() {}
static void Prepare() {
    frontend32::Prepare();
    frontend32::localize=Localize;
    frontend32::focus=[](U item) {
        Word(0x18f252c)=item;
        Focus(item?gsmgame::Text(item+0x58).c_str():"nil");
    };
    stats32::PrepareValues();
    HookJump(0xcaa130,reinterpret_cast<void*>(Overview));
    HookJump(0xefdfec,reinterpret_cast<void*>(RegisterExit));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetText));
    HookJump(0xb17f00,reinterpret_cast<void*>(Texture));
    HookJump(0x9a31b0,reinterpret_cast<void*>(Joystick));
    HookJump(0x9a3ac0,reinterpret_cast<void*>(Motors));
    HookJump(0xbe0490,reinterpret_cast<void*>(Hud));
    HookJump(0xc87f20,reinterpret_cast<void*>(Close));
    HookJump(0x421000,reinterpret_cast<void*>(Command));
    Word(0x18ca770)=P(reinterpret_cast<void*>(Display));
    Word(0x18ca66c)=P(reinterpret_cast<void*>(Remove));
}
static void SetString(U s,const std::string& text) {
    Call(0x405770,{0,s},{P(text.data()),U(text.size())});
}
static unsigned Profiles(U node,U end) {
    if (node==end) return 0;
    return ((1+Byte(node+16))<<(2*Word(node+12))) |
           Profiles(Word(node),end) | Profiles(Word(node+8),end);
}
static void Play(Trial t,U lua) {
    std::memset(reinterpret_cast<void*>(0x18f76f8),0,0x1f0);
    Call(0x1094dd0);
    Check(release==0x10c0f60);
    frontend32::Scene scene;
    scene.Reset(t.Visible(),t.Active());
    Widget items[std::size(names)];
    for (U j=0;j<std::size(names);++j) {
        items[j].Init(names[j]);
        if (j!=10 || t.Clock()) scene.Add(items[j]);
    }
    U table[15]{},input=P(table),world[0x580/4]{};
    table[14]=P(reinterpret_cast<void*>(Mouse));
    Word(0x18ca5d0)=P(&input);
    Word(0x18ca63c)=P(world);
    unsigned char platform[0x360]{};
    Word(0x18f207c)=P(platform);
    Word(P(world)+0x28)=lua;
    Word(P(world)+0x474)=t.Ticks();
    Word(P(world)+0x47c)=floats::Bits(t.Fraction());
    Byte(P(world)+0x4be)=t.Paused();
    Word(0x18f77bc)=t.Scene()?scene.Address():0;
    Byte(0x18ca540)=t.Pad();
    Byte(0x18cae00)=t.Dialog();
    Byte(0x18f253c)=false;
    Byte(P(mouse)+0x5c)=true;
    hasJoystick=t.HasJoy();
    joy[0x60/4]=0;
    Control old;
    old.Init("old");
    Word(0x18f252c)=t.Focused()?old.Address():0;
    Word(0x18f781c)=3;
    Word(0x18f7820)=t.Current();
    if (t.Pad()) {
        for (U j=0;j<4;++j) Word(0x18f7838+4*j)=items[6+j].Address();
        Word(0x18f78e0)=items[5].Address();
    }
    gsmgame::Record game;
    SetString(P(&game)+0x48,t.Map());
    SetString(P(&game)+0x64,t.Script());
    for (U j=0;j<t.Players();++j) {
        gsmgame::PlayerPair pair{U(j),{}};
        U data=P(&pair.data),out[2]{};
        Word(data+0x14)=j;
        Word(data+0x1c)=0;Byte(data+0x29)=0;
        Byte(data+0x2a)=t.Remote(j);
        Byte(data+0x2b)=t.Observer(j);
        Check(Call(0xadd560,{P(&game)+24,0,0,0,P(out)},{P(&pair)})==P(out));
        U row=Call(0xcac580,{0,0,0,0,0,0x18f77dc},{P(&j)});
        Word(row+0x6c)=Call(0x87f980,{0,0x18f77d0},{P(&j)});
    }
    U actor=Word(P(world)+0x564)=Call(0xad5420,{},{P(&game),0});
    Check(actor);
    for (U state:{1u,0u}) {
        Call(0xca5f60,{},{state});
        unsigned markers=0;
        for (U j=0;j<4;++j) markers|=items[6+j].Flag(0x78)<<j;
        U end=Word(0x18f78d8);
        State(Byte(0x18f77c4),scene.Visible(),Byte(0x18f253c),Byte(P(mouse)+0x5c),
              Word(0x18f781c),markers,Profiles(Word(end+4),end),items[5].Flag(0x78));
        if (state) for (U j:{2u,3u}) Write(names[j],items[j].image.c_str());
        Check(joy[0x60/4]==(t.HasJoy() && t.Pad() && t.Scene()?floats::Bits(2.f):0u));
    }
    Word(0x18ca63c)=Word(0x18f207c)=Word(0x18ca5d0)=Word(0x18f252c)=0;
    Call(bvser32::Slot(actor,2),{0,actor},{1});
    Call(release);
}
} // namespace mpactivate

int main(int argc,char** argv) {
    using namespace mpactivate;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    Call(0x1065f10);
    int result;
    {
        Scripts scripts;
        vfs32::Vfs mounts({},".");
        for (auto* root:{"/lua","/maps","/lua/common"}) mounts.Add(scripts.directory.c_str(),root,true);
        script32::State state;
        Check(!state.Run(mpactivate::locale));
        Prepare();
        U lua=frontend32::Word(0x18ca654)=P(state.wrapper);
        result=Run(argc,argv,[&](Trial t) { Play(t,lua);Check(state.Top()==0); });
        frontend32::Word(0x18ca654)=0;
    }
    Call(0x109b920);
    disk32::Finish();
    return result;
}
