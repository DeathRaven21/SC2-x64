#include "frontend_scene.h"
#include "../menushortcuts_fixture.h"

namespace menushortcuts {
using frontend32::Word;
using frontend32::Byte;
constexpr U game=0x18f6b38,main=0x18f6ae8,live=0x18f6ab4,ranked=0x18f6bf0;
static U app,methods[18]{};
static frontend32::Control* controls;
static void __fastcall Main(U p,U,U show) { Check(p==main);Service("main",show); }
static void __stdcall Campaign(U show) { Service("campaign",show); }
static void __stdcall Listen(U cb) { Check(cb==0xc58af0);Service("frame",true); }
static void __cdecl Shown(U ptr) { Check(ptr==Word(live));mainmenu::Transition(true); }
static U __fastcall Event(U sender,U,U* e) {
    Check(sender==controls[Lock].Address() || sender==controls[Private].Address());
    Toggle(sender==controls[Private].Address(),Byte(sender+0x84),e[0]);
    return 0;
}
static void __cdecl Refresh() { std::printf(" refresh"); }
static void __fastcall Quit(U self,U) { Check(self==P(&app));Exit(); }
static void Prepare() {
    frontend32::Prepare();
    frontend32::focus=[](U ptr) { Check(ptr==controls[Wheel].Address());Service("focus",true); };
    Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
    methods[17]=P(reinterpret_cast<void*>(Quit));
    app=P(methods);
    Word(0x157841c)=P(&app);
    HookJump(0xc59130,reinterpret_cast<void*>(Main));
    HookJump(0xc2bf40,reinterpret_cast<void*>(Campaign));
    HookJump(0xb27530,reinterpret_cast<void*>(Listen));
    HookJump(0xb11c10,reinterpret_cast<void*>(Event));
    HookJump(0xb10f60,reinterpret_cast<void*>(Refresh));
}
struct Original {
    frontend32::Scene home,scene,hostScene;
    frontend32::Control items[Count];
    void Start() {
        controls=items;
        for (int j=0;j<Count;++j) items[j].Init(names[j]);
        Word(game)=hostScene.Address();
        Word(game+0x1c)=items[Lock].Address();
        Word(game+0x20)=items[LockMark].Address();
        Word(game+0x28)=items[Private].Address();
        Word(game+0x2c)=items[PrivateMark].Address();
        Byte(game+0x31)=trial.Flag(4);
        items[Lock].Flag(0x84)=trial.Flag(5);
        items[LockMark].Flag(0x78)=trial.Flag(6);
        items[Private].Flag(0x84)=trial.Flag(7);
        items[PrivateMark].Flag(0x78)=trial.Flag(8);
        items[Private].Flag(0x85)=trial.Flag(9);
        Word(ranked+0xc4)=trial.Mode();
        Word(ranked+0xc8)=trial.Faction();
        Word(main)=home.Address();
        Word(live)=scene.Address();
        Byte(0x18ca540)=trial.Controller();
        scene.Reset(trial.Flag(1),trial.Flag(2));
        if (trial.Flag(0)) scene.Add(items[Wheel]);
        Byte(live+4)=trial.Flag(3);
        Byte(0x18f253c)=trial.Flag(10);
    }
    void Show() {
        MainState(Call(0xc58b30)==home.Address(),Byte(live+4),scene.Visible(),Byte(0x18f253c),
                  Byte(0x18f6a98),Word(0x18f7290));
    }
    void Transition() {
        Call(0xc58b10);
        U cb=P(reinterpret_cast<void*>(Credits));
        Call(0xc58b40,{cb});
        Show();
        Check(Word(0x18f7290)==cb);
        Credits();
        Call(0xc58b40,{0});
        Call(0xc58af0);
        Call(0xc59d30);
        Call(0xc5a3f0);
        Show();
        stats32::Text argument{};
        stats32::Init(argument,trial.Argument());
        U a[7];
        std::memcpy(a,&argument,sizeof a);
        Check(Call(0xc5a950,{},{a[0],a[1],a[2],a[3],a[4],a[5],a[6]})&255);
        Call(0xc5c3a0,{items[Private].Address()});
        Service("enabled",items[Private].Flag(0x85));
        Service("ranked",Call(0xc5d2b0,{ranked})&255);
    }
    void Key() { Call(0xc5bc00); }
    void Privacy() { Call(0xc5bf30); }
    void Dump() {
        Hosting(Call(0xc5b250,{game})==hostScene.Address(),Call(0xc5b240,{game})&255,
                items[Lock].Flag(0x84),items[LockMark].Flag(0x78),
                items[Private].Flag(0x84),items[PrivateMark].Flag(0x78));
    }
};
} // namespace menushortcuts
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    menushortcuts::Prepare();
    return menushortcuts::Run<menushortcuts::Original>(argc,argv);
}
