#include "frontend_scene.h"
#include "frontend_preferences.h"
#include "scene_movie.h"
#include "../frontlife_fixture.h"
#include <windows.h>

namespace frontlife {
using frontend32::Word;
using frontend32::Byte;
constexpr U self=0x18f6020,menu=0x18f6ae8,options=0x18f6d10;
static U movie,movieControl,rings,focus,exitFn,gameFn,updateFn,stage,device;
static bool enabled;
static U __thiscall UseNewFrontend(U value) { Check(value==device);return enabled; }
static U __stdcall LoadScene(const char* alias,const char* name) {
    Check(!std::strcmp(alias,name));
    if (!std::strcmp(alias,"frontend_movie")) return movie;
    Check(Controller() && !std::strcmp(alias,"frontend_rings"));
    return rings;
}
static void __stdcall RemoveScene(const char* alias) {
    if (!std::strcmp(alias,"frontend_movie")) {
        // The stack's Remove normally releases the control and its player.
        if (Movie() && Word(movieControl+0x84)) {
            Check(!Byte(movieControl+0xa4));
            scenemovie::MovieHost::ReleasePlayer(reinterpret_cast<void*>(Word(movieControl+0x84)),1);
            Word(movieControl+0x84)=0;
        }
    } else if (std::strcmp(alias,"frontend_rings")) Remove(alias);
}
static void __fastcall DropName(U,const char* name) { Drop(name); }
static void Focus(U p) { focus=p; }
static void __stdcall Subscribe(U fn) { Check(fn==0xc4a900);exitFn=fn; }
static void __stdcall SubscribeGame(U fn) { Check(fn==0xc4a8f0);gameFn=fn; }
static void __stdcall Unsubscribe(U fn) { Check(fn && exitFn==fn);exitFn=0; }
static void __stdcall UnsubscribeGame(U fn) { Check(fn && gameFn==fn);gameFn=0; }
static void __stdcall AddUpdate(U fn) { Check(fn==0xc4ade0);updateFn=fn; }
static void __stdcall RemoveUpdate(U fn) { Check(fn && updateFn==fn);updateFn=0; }
static void __stdcall RemoveTick(U fn) { Check(fn==0xc5b8b0);Shutdown(6); }
static void __cdecl Finalize() { Check(Byte(0x18f2570));Byte(0x18f2570)=0; }
static void __thiscall Clear(U,U) {}
static U __cdecl GetDevice() { return device; }
static U __thiscall GetStage(U) { return stage; }
static void __thiscall Begin(U value) { Check(value==device);Load(true,Byte(stage+0x5c)); }
static void __thiscall Finish(U value) { Check(value==device);Load(false,Byte(stage+0x5c)); }
static void __thiscall RunCommand(const char* name) { Command(name); }
static void __thiscall CloseLoading(U p) {
    Check(p==0x18f4090 && !Byte(0x18f40c9) && !Byte(Word(0x18f40a0)+0x24));
    Word(0x18f40a0)=0;
}
template<int I> static void __cdecl Start() {
    if (I==1) Check(focus==self && Word(0x18f2530)==self && Byte(0x18f2570) && !Byte(0x18f40c9));
    if (I==11) Check(!Word(self+0x94));
    Init(I);
}
template<int I> static void __cdecl End() {
    if (I==1) Check(!focus && Word(0x18f2530)==self && !Word(self+0xb8) && !Word(self+0xbc));
    Shutdown(I);
}
static void __stdcall InitOptions(U p) { Check(p==options);Byte(options+0x6c)=1;Init(4); }
static void __stdcall ReadOptions(U p) { Check(p==options);Init(14); }
static void __stdcall SaveOptions(U p,U first,U second) { Check(p==options);Save(first,second); }
extern "C" __attribute__((used)) void __cdecl FrontMarkOption(stats32::Text* key) { Mark(key->c_str()); }
static __attribute__((naked)) void MarkOption() {
    asm volatile("pushl %edi;call _FrontMarkOption;addl $4,%esp;ret");
}
template<int I> static void __stdcall ShowMenu(U value) {
    Check(value<2);
    if (I==1) {
        Check(focus==self && Word(0x18f2530)==self && !Byte(0x18f2570));
        Byte(menu+4)=value;
    }
    Activate(I,value);
}
static void __cdecl CloseSkirmish() { Activate(10,false); }
static U __thiscall Trim(U p) { Check(p && p==Word(self+0x94));std::printf(" trim");return 1; }
static void __stdcall ShowWarning(const char* text,const char* ok,U a,U b,U c,U d,U e,U f,U g,U h) {
    Check(!a && !b && !c && !d && !e && !f && !g);
    Warning(text,ok,h);
}
static void __stdcall RefreshMaps(U p) {
    Check(p==Word(Word(0x18f207c)+0x65c) && Byte(p+0x3d));
    MapsChanged();
}
static U __cdecl SoundManager() { return 0x100; }
static U __stdcall PlaySound(U p,const char* name,U handle) {
    Check(p==0x100);
    Sound(name);
    if (HasMusic()) Word(handle)=0x1234;
    return 0;
}
static void __stdcall StopSound(U event,U immediate) { Check(event==0x1234);Stop(immediate); }
extern "C" __attribute__((used)) void __cdecl FrontSetReverb(stats32::Text* key) { Reverb(key->c_str()); }
static __attribute__((naked)) void SetReverb() {
    asm volatile("pushl %eax;call _FrontSetReverb;addl $4,%esp;ret");
}

struct Original : scenemovie::MovieHost {
    script32::State vm;
    frontend32::Preferences prefs;
    frontend32::Scene panel,other,load;
    frontend32::Control node;
    U definition[30]{},bounds[7]{},head[3]{},input[24]{},methods[64]{},services[1]{P(methods)};
    U manager[0x660/4]{},maps[16]{};
    Original():MovieHost(trial) {
        Word(0x18ca654)=P(vm.wrapper);
        blueprint32::Run(vm,Script());
        prefs.SetProfile(Preferences());
        Check(Call(0xc49e90)==self);
        Word(self+0x7c)=0;
        Byte(0x18ca540)=Controller();
        Byte(self+0xc0)=ProfileChange();
        Byte(self+0xc1)=NetworkLost();
        Byte(self+0xc3)=InitialDLC();
        Byte(0x18f2341)=Available();
        Byte(0x18f7490)=Lights();
        Word(0x18f747c)=P(reinterpret_cast<void*>(&Color));
        Word(0x18f7478)=P(reinterpret_cast<void*>(&UpdateLights));
        Word(0x18f7494)=Word(0x18f7498)=0;
        Byte(0x18f6a46)=1;
        Byte(0x18f70c4)=Byte(menu+4)=0;
        Word(0x18f207c)=Maps()?P(manager):0;
        manager[0x65c/4]=P(maps);
        head[0]=head[1]=head[2]=Word(0x18f2594)=P(head);
        methods[0x38/4]=P(reinterpret_cast<void*>(&GetStage));
        methods[0xf8/4]=P(reinterpret_cast<void*>(&Begin));
        methods[0xfc/4]=P(reinterpret_cast<void*>(&Finish));
        methods[0x6c/4]=P(reinterpret_cast<void*>(&UseNewFrontend));
        device=Word(0x18ca5d0)=P(services);
        stage=P(input);
        Byte(stage+0x5c)=1;
        movie=panel.Address();
        movieControl=node.Address();
        rings=other.Address();
        panel.Reset(true,true);
        other.Reset(true,true);
        Byte(0x18f40c9)=Loading();
        load.Reset(true,true);
        Word(0x18f40a0)=Loading()?load.Address():0;
        Word(0x18f40a8)=Word(0x18ca66c)=0;
        if (Movie()) {
            definition[4]=P(bounds);
            definition[5]=P("movie");
            definition[6]=P("");
            definition[7]=51;
            definition[27]=P("");
            definition[28]=0x3f800000;
            Check(Call(0xb1def0,{0,P(definition)},{node.Address(),movie})==node.Address());
            Call(0xb1e060,{0,node.Address()});
            Word(0x18f2500)=Word(0x18f2504)=~0u;
            panel.Add(node);
        }
    }
    ~Original() {
        Check(!vm.Top() && !exitFn && !gameFn && !updateFn && !focus);
        if (Movie()) Call(0xb1dfd0,{},{node.Address()});
        Word(self+0x94)=Word(0x18f2088)=0;
        Word(0x18ca654)=Word(0x18ca5d0)=Word(0x18f2594)=Word(0x18f207c)=0;
        Call(0xc49f80,{},{self});
    }
    void Initialize() {
        Word(self+0x94)=P(manager);
        if (!trial) for (U form=Word(0x1528298);form;form=Word(form+16)) {
            auto field=[&](U offset) { return reinterpret_cast<const char*>(Word(form+offset)); };
            std::printf(" %s:%s:%s",field(4),field(8),field(12));
        }
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        enabled=false;
        Check(!vm.Run("if UIFrontEndInit('sentinel')~='sentinel' or UIFrontEndShutdown()~=UIFrontEndShutdown then fail() end","@noop") && !vm.Top());
        Check(Word(self+0x94)==P(manager) && !Byte(self+0x90));
        enabled=true;
        if (trial%3==0) {
            Check(!vm.Run("UIFrontEndInit()","@init") && !vm.Top());
        } else if (trial%3==1) Check(Call(0xc4cc90)==1);
        else Check(Call(0xc4cc00)==1);
        Check(!Word(self+0x94) && !Word(0x18f40a0));
    }
    void Exit(int reason) {
        Byte(self+0x90)=InFront();
        Byte(menu+4)=MainOpen();
        Byte(options+0x6c)=HasOptions();
        Byte(options+0x48)=OptionsOpen();
        if (Current()) Word(0x18f2088)=Word(self+0x94)=P(manager);
        Check(exitFn);
        Call(exitFn,{},{U(reason)});
    }
    void End() {
        enabled=false;
        Check(!vm.Run("UIFrontEndShutdown('sentinel')","@noop") && !vm.Top() && gameFn);
        enabled=true;
        if (trial%3==0) Check(!vm.Run("UIFrontEndShutdown()","@shutdown") && !vm.Top());
        else if (trial%3==1) Check(Call(0xc4cd50)==1);
        else Check(Call(0xc4ccc0)==1);
        Check(!Byte(0x18f6a46));
    }
    void Show() {
        if (updateFn) Call(updateFn);
        Inspect(Call(0xc49e50)&255,Call(0xc49e60)&255,Word(self+0xb8),Word(self+0xbc),Byte(self+0xc3),
                Byte(stage+0x5c),Byte(0x18f70c4),Word(0x18f2530),gameFn,Word(self+0x98),
                Byte(self+0xc0),Byte(self+0xc1),Word(0x18f7494),Word(0x18f7498));
        Check(!vm.Top());
        blueprint32::Run(vm,Profile()?"assert(created==0)":"assert(created==1)");
    }
};
static void Redirect() {
    frontend32::focus=Focus;
    frontend32::localize=Lookup;
    HookJump(0xb27830,reinterpret_cast<void*>(frontend32::Resolve));
    HookJump(0xb26ad0,reinterpret_cast<void*>(LoadScene));
    HookJump(0xb26c20,reinterpret_cast<void*>(RemoveScene));
    HookJump(0xb27250,reinterpret_cast<void*>(DropName));
    HookJump(0xb28320,reinterpret_cast<void*>(frontend32::Focus));
    HookJump(0xb27a70,reinterpret_cast<void*>(frontend32::Localized));
    HookJump(0xb27da0,reinterpret_cast<void*>(Finalize));
    HookJump(0xaf03d0,reinterpret_cast<void*>(Subscribe));
    HookJump(0xaf0410,reinterpret_cast<void*>(Unsubscribe));
    HookJump(0xaf0580,reinterpret_cast<void*>(SubscribeGame));
    HookJump(0xaf05c0,reinterpret_cast<void*>(UnsubscribeGame));
    HookJump(0xb273f0,reinterpret_cast<void*>(AddUpdate));
    HookJump(0xb27490,reinterpret_cast<void*>(RemoveUpdate));
    HookJump(0xb275d0,reinterpret_cast<void*>(RemoveTick));
    HookJump(0xb2bd00,reinterpret_cast<void*>(Clear));
    HookJump(0x4332a0,reinterpret_cast<void*>(GetDevice));
    HookJump(0x420dc0,reinterpret_cast<void*>(RunCommand));
    HookJump(0xbeae20,reinterpret_cast<void*>(CloseLoading));
    HookJump(0xc5e3c0,reinterpret_cast<void*>(InitOptions));
    HookJump(0xc5ef90,reinterpret_cast<void*>(ReadOptions));
    HookJump(0xc61bf0,reinterpret_cast<void*>(SaveOptions));
    HookJump(0xc62c30,reinterpret_cast<void*>(MarkOption));
    HookJump(0xc6f230,reinterpret_cast<void*>(CloseSkirmish));
    HookJump(0xad6280,reinterpret_cast<void*>(Trim));
    HookJump(0xc88080,reinterpret_cast<void*>(ShowWarning));
    HookJump(0xb08fd0,reinterpret_cast<void*>(RefreshMaps));
    HookJump(0x50fd20,reinterpret_cast<void*>(SoundManager));
    HookJump(0x5118a0,reinterpret_cast<void*>(SetReverb));
    HookJump(0x511c40,reinterpret_cast<void*>(PlaySound));
    HookJump(0xdf47c0,reinterpret_cast<void*>(StopSound));
    HookJump(0xc4c8f0,reinterpret_cast<void*>(Transfer));
    HookJump(0xc58bf0,reinterpret_cast<void*>(Start<1>));
    HookJump(0xc583a0,reinterpret_cast<void*>(Start<2>));
    HookJump(0xc4d1e0,reinterpret_cast<void*>(Start<3>));
    HookJump(0xc89300,reinterpret_cast<void*>(Start<5>));
    HookJump(0xc5b300,reinterpret_cast<void*>(Start<6>));
    HookJump(0xc8c4c0,reinterpret_cast<void*>(Start<7>));
    HookJump(0xc89d60,reinterpret_cast<void*>(Start<8>));
    HookJump(0xc5c450,reinterpret_cast<void*>(Start<9>));
    HookJump(0xc6dcc0,reinterpret_cast<void*>(Start<10>));
    HookJump(0xc87b50,reinterpret_cast<void*>(Start<11>));
    HookJump(0xc59010,reinterpret_cast<void*>(End<1>));
    HookJump(0xc58540,reinterpret_cast<void*>(End<2>));
    HookJump(0xc4da00,reinterpret_cast<void*>(End<3>));
    HookJump(0xc5ebf0,reinterpret_cast<void*>(End<4>));
    HookJump(0xc89400,reinterpret_cast<void*>(End<5>));
    HookJump(0xc8c640,reinterpret_cast<void*>(End<7>));
    HookJump(0xc89e20,reinterpret_cast<void*>(End<8>));
    HookJump(0xc6f1e0,reinterpret_cast<void*>(End<10>));
    HookJump(0xc87d80,reinterpret_cast<void*>(End<11>));
    HookJump(0xc2be90,reinterpret_cast<void*>(End<12>));
    HookJump(0xc59130,reinterpret_cast<void*>(ShowMenu<1>));
    HookJump(0xc4db10,reinterpret_cast<void*>(ShowMenu<3>));
    HookJump(0xc5edc0,reinterpret_cast<void*>(ShowMenu<4>));
    HookJump(0xc89450,reinterpret_cast<void*>(ShowMenu<5>));
    HookJump(0xc5b680,reinterpret_cast<void*>(ShowMenu<6>));
    HookJump(0xc46c30,reinterpret_cast<void*>(ShowMenu<13>));
}
} // namespace frontlife
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    scenemovie::MovieHost::Setup();
    frontlife::Redirect();
    Call(0x1066560);
    Call(0x10930b0);
    Call(0x10930c0);
    return frontlife::Run<frontlife::Original>(argc,argv);
}
