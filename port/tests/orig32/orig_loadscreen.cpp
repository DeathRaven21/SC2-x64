#include "frontend_scene.h"
#include "scene_movie.h"
#include "blueprint.h"
#include "gsm_game.h"
#include "../loadscreen_fixture.h"

namespace loadscreen {
using frontend32::Word;
using frontend32::Byte;
constexpr U screen=0x18f4090;
static U scene,cleanup,onExit,onGame,onFrame,actions[2];
static std::string text;
static U __cdecl End(U callback) { cleanup=callback;return 0; }
static void __thiscall RunCommand(const char* name) { Command(name); }
static void __cdecl DropFile(const char* name) { Evict(name); }
static U __cdecl Manager() { return 0x100; }
static U __stdcall PlaySound(U manager,const char* name,U handle) {
    Check(manager==0x100);
    Sound(name);
    if (HasMusic() && !std::strcmp(name,"fixture/music")) Word(handle)=0x1234;
    return 0;
}
static void __cdecl ResetParameters() {
    if (Word(screen+0x18)) std::printf(" reset0");
}
static void __stdcall Stop(U event,U flag) {
    Check(event==0x1234);
    std::printf(" stop%u",flag);
}
static void __thiscall NotifyPlayer(stats32::Text* value) { Notice(value->c_str()); }
static U __stdcall Load(const char* alias,const char* name) {
    Check(!std::strcmp(alias,"loading_screen") && !std::strcmp(alias,name));
    return scene;
}
static void __stdcall Remove(const char* alias) {
    Check(!std::strcmp(alias,"loading_screen"));
    scene=0;
}
static void __fastcall RaiseScene(U,U p) { Check(p==scene); }
static void __cdecl ShowScene(U panel) { Check(panel==scene);Transition(true); }
static void __cdecl HideScene(U panel) { Check(panel==scene);Transition(false); }
static void __stdcall SetText(U,stats32::Text* value,U a,U b) {
    Check(!a && !b);
    text.assign(value->c_str(),value->size);
}
static void __stdcall Listen(U fn) { Check(fn==0xbeaea0);onFrame=fn; }
static void __stdcall Ignore(U fn) { Check(fn && fn==onFrame);onFrame=0; }
static void __stdcall WatchExit(U fn) { Check(fn==0xbeaa00);onExit=fn; }
static void __stdcall WatchGame(U fn) { Check(fn==0xbeaa10);onGame=fn; }
static void __stdcall ClearExit(U fn) { Check(fn && fn==onExit);onExit=0; }
static void __stdcall ClearGame(U fn) { Check(fn && fn==onGame);onGame=0; }
static U Slot(const char* name) {
    if (!std::strcmp(name,"PlayerReady")) return 0;
    Check(!std::strcmp(name,"LoadingScreenButtonHandler"));
    return 1;
}
static void Bind(const char* name,U fn) {
    U index=Slot(name);
    Check(fn==(index?0xbeb690u:0xbeb620u));
    actions[index]=fn;
}
static void __fastcall Drop(U,const char* name) { actions[Slot(name)]=0; }
static void __cdecl Hold() { Pause(true); }
static void __cdecl Resume() { Pause(false); }
static void __cdecl Clear() { Keys(false); }
static void __cdecl Reload() { Keys(true); }
static void Focus(U p) { Check(p!=0 && Controller()); }
extern "C" __attribute__((used)) U __cdecl NextTip(U low,U high) { return Random(low,high); }
static __attribute__((naked)) void Generate() {
    asm volatile("pushl %eax;pushl %edi;call _NextTip;addl $8,%esp;ret");
}

struct Original : scenemovie::MovieHost {
    script32::State vm;
    frontend32::Control tip,complete,movie;
    frontend32::Scene panel;
    U world[0x4c0/4]{},definition[30]{},bounds[7]{};
    Original():MovieHost(trial) {
        Word(0x18ca654)=P(vm.wrapper);
        Byte(0x18ca540)=Controller();
        Word(0x18ca63c)=P(world);
        Byte(P(world)+0x4be)=Blocked();
        Word(0x18ca66c)=P(reinterpret_cast<void*>(HideScene));
        Word(0x18ca770)=P(reinterpret_cast<void*>(ShowScene));
        Word(0x18f24c8)=P(reinterpret_cast<void*>(Input));
        Byte(0x18f25ac)=1;
        Byte(0x18f60e0)=0;
        text.clear();
        blueprint32::Run(vm,Script());
        scene=panel.Address();
        panel.Reset(true,true);
        tip.Init("label_tip");
        tip.Flag(0x78)=1;
        panel.Add(tip);
        complete.Init("g_load_complete");
        complete.Flag(0x78)=0;
        panel.Add(complete);
        if (Movie()) {
            definition[4]=P(bounds);
            definition[5]=P("movie_bg");
            definition[6]=P("");
            definition[7]=52;
            definition[27]=P("");
            definition[28]=Bits(1);
            Check(Call(0xb1def0,{0,P(definition)},{movie.Address(),scene})==movie.Address());
            Call(0xb1e060,{0,movie.Address()});
            Word(0x18f2500)=Word(0x18f2504)=~0u;
            panel.Add(movie);
        }
        Call(0x1091050);
        Check(cleanup==0x10bfe40);
    }
    ~Original() {
        Check(!scene && !onExit && !onGame && !onFrame && !actions[0] && !actions[1]);
        Check(!Byte(0x18f25ac) && !vm.Top());
        if (Movie()) Call(0xb1dfd0,{},{movie.Address()});
        Word(0x18f2088)=0;
        if (auto manager=Word(0x18f60b4)) {
            Call(bvser32::Slot(manager,2),{0,manager},{1});
            Word(0x18f60b4)=0;
        }
        Call(cleanup);
        Word(0x18ca654)=Word(0x18ca63c)=0;
    }
    void Eval(const std::string& script) { blueprint32::Run(vm,script); }
    void BindLoading() {
        for (auto group:{0x1528284u,0x1528294u}) {
            if (trial==2) for (U p=Word(group+4);p;p=Word(p+16))
                std::printf(" %s %s %s",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                            reinterpret_cast<char*>(Word(p+12)));
            Call(0x500e80,{group,0,0,0,0,P(vm.wrapper)});
            Check(!vm.Top());
        }
    }
    void DirectComplete(bool immediate) {
        Check(!Call(0xbeb9b0));
        Eval(immediate?"expect=true":"expect=false");
        Call(0x46f8c0,{},{vm.Get(),P("expect")});
        Check(Call(0xbeba80,{P(vm.wrapper)})==1 && vm.Top()==1);
        Call(0x426690,{},{vm.Get(),1});
        Check(!Call(0xbeb8f0));
        Check(Call(0xbebb70,{P(vm.wrapper)})==1 && vm.Top()==1);
        U arg[]={P(vm.wrapper),1};
        Check(bool(Call(0x41ae00,{P(arg)})&255)==immediate);
        Call(0x426690,{},{vm.Get(),1});
    }
    void Initialize() {
        stats32::Text path{};
        stats32::Init(path,Path());
        Call(0xbeab00,{0,P(&path)});
        stats32::Take(path);
        Check(onExit && onGame && onFrame && actions[0] && actions[1]);
        Call(onGame,{},{P(world)});
    }
    void Raise() { Call(0xbeb610); }
    void SelectPlayer() {
        Call(0xbeb700,{Player()});
        if (trial%11==2) return;
        gsmgame::Record game;
        gsmgame::PlayerPair pair{0,{}};
        U addr=P(&game);
        U id=trial%9==1?58:57;
        Word(P(&pair.data)+16)=id;
        Byte(P(&pair.data)+42)=Human();
        Byte(P(&pair.data)+43)=Disconnected();
        Byte(addr+0x25)=1;
        U result[2]{};
        Check(Call(0xadd560,{addr+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        U manager=Call(0xad5420,{},{addr,id});
        Check(manager && (Call(0xaea750,{},{manager})&255));
        Word(0x18f60b4)=manager;
    }
    void Activate(bool value) { Call(0xbeb120,{},{value}); }
    void SetEnabled(bool value) { Call(0xbeb530,{value}); }
    void SetReady(bool value) { Call(0xbeb550,{},{value}); }
    void Exit(int reason) { Call(onExit,{},{U(reason)}); }
    void Tick(float value) { Call(onFrame,{},{Bits(value)}); }
    void Press(bool keyboard,bool accept) {
        U event[16]{};
        event[14]=accept?2:3;
        Check(frontend32::Dispatch(actions[keyboard?0:1],tip,event,""));
    }
    void Shutdown() { Call(0xbeae20,{0,screen}); }
    void Show() {
        auto* time=reinterpret_cast<float*>(screen);
        Inspect(time[0],time[1],Byte(screen+20),Byte(screen+21),Byte(screen+22),Byte(screen+56),
                Call(0xc49e80)&255,Byte(0x18f60e0),scene!=0,scene && complete.Flag(0x78),
                scene && tip.Flag(0x78),scene?text:"");
    }
};
static void Redirect() {
    frontend32::registration=Bind;
    frontend32::focus=Focus;
    HookJump(0xefdfec,reinterpret_cast<void*>(End));
    HookJump(0x512940,reinterpret_cast<void*>(ResetParameters));
    HookJump(0xdf47c0,reinterpret_cast<void*>(Stop));
    HookJump(0xbe4ce0,reinterpret_cast<void*>(NotifyPlayer));
    HookJump(0x420dc0,reinterpret_cast<void*>(RunCommand));
    HookJump(0x475380,reinterpret_cast<void*>(DropFile));
    HookJump(0x50fd20,reinterpret_cast<void*>(Manager));
    HookJump(0x511c40,reinterpret_cast<void*>(PlaySound));
    HookJump(0xb27830,reinterpret_cast<void*>(frontend32::Resolve));
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xb26c20,reinterpret_cast<void*>(Remove));
    HookJump(0xb26e50,reinterpret_cast<void*>(RaiseScene));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetText));
    HookJump(0xb27530,reinterpret_cast<void*>(Listen));
    HookJump(0xb275d0,reinterpret_cast<void*>(Ignore));
    HookJump(0xaf03d0,reinterpret_cast<void*>(WatchExit));
    HookJump(0xaf0580,reinterpret_cast<void*>(WatchGame));
    HookJump(0xaf0410,reinterpret_cast<void*>(ClearExit));
    HookJump(0xaf05c0,reinterpret_cast<void*>(ClearGame));
    HookJump(0xb27110,reinterpret_cast<void*>(frontend32::Bind));
    HookJump(0xb27250,reinterpret_cast<void*>(Drop));
    HookJump(0xb28320,reinterpret_cast<void*>(frontend32::Focus));
    HookJump(0xa89bf0,reinterpret_cast<void*>(Hold));
    HookJump(0xa89ca0,reinterpret_cast<void*>(Resume));
    HookJump(0xa37240,reinterpret_cast<void*>(Clear));
    HookJump(0xa373e0,reinterpret_cast<void*>(Reload));
    HookJump(0xac15d0,reinterpret_cast<void*>(Generate));
}
} // namespace loadscreen
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    scenemovie::MovieHost::Setup();
    loadscreen::Redirect();
    for (unsigned init:{0x1066540,0x1066560,0x1091070,0x1091080,0x1091090,0x10910a0,0x10910b0})
        Call(init);
    return loadscreen::Run<loadscreen::Original>(argc,argv);
}
