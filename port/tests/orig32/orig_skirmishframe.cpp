#include "frontend_scene.h"
#include "gsm_game.h"
#include "../skirmishframe_fixture.h"

namespace skirmishframe {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static std::string labels[2];
static U __cdecl Valid() { return trial.Valid(); }
static void __fastcall LeaveSession(U p) { Check(p==Word(0x18f60b4));Cancel(); }
static U __fastcall LaunchSession(U p,U,U force) {
    Check(p==Word(0x18f60b4));
    Launch(force);
    return 1;
}
static void __fastcall Main(U p,U,U show) { Check(p==0x18f6ae8);MainMenu(show); }
static void __stdcall Prompt(const char* msg,const char* ok,U a,U b,U c,U d,U e,U f,U g,U h) {
    Check(!a && !b && !c && !d && !e && !f && !g && h);
    Warning(msg,ok);
}
static void __stdcall Players(U p) { Check(p==self);RefreshPlayers(); }
static void __stdcall Map(U p) { Check(p==self);SyncMap(); }
static void __stdcall Options(U p,U data) { Check(p==self);DisplayOptions(Word(data+0xcc)); }
static U __fastcall Voice(U p,U,U id) { Check(p==0x18f0b38);return HasVoice(id); }
static U __fastcall Mute(U p,U,U id) { Check(p==0x18f0b38);return Muted(id); }
extern "C" __attribute__((used)) U __cdecl SkirmishLatency(U id) { return Bits(Ping(id)); }
static __attribute__((naked)) void Sample() {
    asm volatile("pushl 4(%esp);call _SkirmishLatency;addl $4,%esp;movd %eax,%xmm0;ret $4");
}
static void __fastcall PrepareTexture(const Text* path) { Texture(path->c_str()); }
static void __stdcall SetLabel(U p,const Text* text,U a,U b) {
    Check(!a && !b);
    auto* key=reinterpret_cast<Text*>(p+0x58)->c_str();
    for (U j=0;j<2;++j) if (!std::strcmp(key,controls[j])) {
        labels[j].assign(text->c_str(),text->size);
        return;
    }
    Check(false);
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Localize;
    frontend32::refresh=[](U p) { Refresh(reinterpret_cast<Text*>(p+0x58)->c_str()); };
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xad6280,reinterpret_cast<void*>(LeaveSession));
    HookJump(0xad6c60,reinterpret_cast<void*>(LaunchSession));
    HookJump(0xc59130,reinterpret_cast<void*>(Main));
    HookJump(0xc88080,reinterpret_cast<void*>(Prompt));
    HookJump(0xc71850,reinterpret_cast<void*>(Players));
    HookJump(0xc78240,reinterpret_cast<void*>(Map));
    HookJump(0xc76cc0,reinterpret_cast<void*>(Options));
    HookJump(0xa9aad0,reinterpret_cast<void*>(Voice));
    HookJump(0xa9ab80,reinterpret_cast<void*>(Mute));
    HookJump(0xaec750,reinterpret_cast<void*>(Sample));
    HookJump(0xb28260,reinterpret_cast<void*>(PrepareTexture));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
}
static void Walk(U node,U end) {
    if (node==end) return;
    Walk(Word(node),end);
    Level(int(Word(node+12)),Word(node+16));
    Walk(Word(node+8),end);
}
struct Original {
    frontend32::Scene scene;
    frontend32::Control items[Count];
    Text& TextureName(U j,U n) { return *reinterpret_cast<Text*>(items[j].Address()+0xa0+28*n); }
    Original() {
        Check(Call(0xc6d930)==self);
        scene.Reset(true,true);
        for (U j=0;j<Count;++j) {
            auto& item=items[j];
            item.Init(controls[j]);
            item.Flag(0x78)=trial.Visible(j);
            if (j<2) {
                labels[j]="initial";
                Word(item.Address()+0xe8)=0xffabc123;
            } else if (j<4) for (U n=0;n<4;++n) stats32::Init(TextureName(j,n),"");
            scene.Add(item);
        }
        gsmgame::Record game;
        if (trial.Options()) gsmgame::Option(P(&game),"option");
        for (U j=0;j<2;++j) {
            gsmgame::PlayerPair pair{j,{}};
            U id=j?21:17;
            Word(P(&pair.data)+0x10)=id;
            Byte(P(&pair.data)+0x28)=j;
            Byte(P(&pair.data)+0x2a)=trial.Active(id);
            U out[2]{};
            Check(Call(0xadd560,{P(&game)+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
            if (trial.Level(j)>0) {
                U value=Call(0xc0b1f0,{self+0x8c,0,0,0,0,P(&j)});
                Word(value)=Bits(trial.Level(j));
            }
        }
        Word(0x18f60b4)=Call(0xad5420,{},{P(&game),17});
        Byte(0x18ca540)=trial.Controller();
        Word(self)=scene.Address();
        Byte(self+0x98)=1;
        Byte(self+0x50)=trial.Multiplayer();
        Byte(self+0x5d)=trial.Lost();
        Byte(self+0x5e)=trial.Kicked();
        Byte(self+0x5c)=trial.Launch();
        Byte(self+0x70)=trial.RefreshMap();
        Byte(self+0x71)=trial.RefreshSlots();
    }
    void Speaking() { if (trial.Valid()) Call(0xc71180,{},{trial.Speaking()}); }
    void Frame(float elapsed) { Call(0xc706f0,{},{Bits(elapsed)}); }
    void Leave() { Call(0xc7de70); }
    void Dump() {
        U mask=0;
        for (U j=0;j<Count;++j) if (items[j].Flag(0x78)) mask|=1u<<j;
        State(Byte(self+0x5d),Byte(self+0x5e),Byte(self+0x5c),Byte(self+0x70),Byte(self+0x71),
              Word(self+0x74),Word(self+0x78),mask);
        for (U j=0;j<2;++j) Label(labels[j],Word(items[j].Address()+0xe8));
        U end=Word(self+0x90);
        Walk(Word(end+4),end);
    }
    ~Original() {
        for (U j=2;j<4;++j) for (U n=0;n<4;++n) stats32::Take(TextureName(j,n));
        Call(0xc6db60);
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
};
} // namespace skirmishframe
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmishframe::Prepare();
    return skirmishframe::Run<skirmishframe::Original>(argc,argv);
}
