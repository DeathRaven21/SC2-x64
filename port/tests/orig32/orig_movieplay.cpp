#include "frontend_scene.h"
#include "scene_movie.h"
#include "blueprint.h"
#include "../movieplay_fixture.h"

namespace movieplay {
using frontend32::Byte;
using frontend32::Word;
static U scene,handler,cleanup;
static U cursor[0x80/4]{},manager[1]{},methods[16]{};
static U __cdecl End(U fn) { cleanup=fn;return 0; }
static U __stdcall Load(const char* alias,const char* name) {
    Check(!std::strcmp(alias,"movieplayback") && !std::strcmp(name,"movie"));
    return scene;
}
static void __stdcall Remove(const char* alias) {
    Check(!std::strcmp(alias,"movieplayback"));
    scene=0;
}
static void __cdecl ShowScene(U panel) { Check(panel==scene);Visible(true); }
static void __cdecl HideScene(U panel) { Check(panel==scene);Visible(false); }
static void Bind(const char* name,U callback) {
    Check(!std::strcmp(name,"SkipMovieHandler") && !handler);
    handler=callback;
}
static void __fastcall Drop(U,const char* name) {
    Check(!std::strcmp(name,"SkipMovieHandler") && handler);
    handler=0;
}
static void Focus(U) { Check(Controller()); }
static U __thiscall Cursor(void* self) { Check(P(self)==P(manager));return P(cursor); }
static U __cdecl Sound() { return 0x100; }
static void __stdcall Mute(stats32::Text* key) { Muted(key->c_str()); }
static void __cdecl Unmute() { Muted(""); }
static void __thiscall Execute(const char* key) { Command(key); }
static void __cdecl Request() { if (!Blocked()) Pause(true); }
static void __cdecl Hold() { Pause(true); }
static void __cdecl Resume() { Pause(false); }

struct Original : scenemovie::MovieHost {
    script32::State vm;
    frontend32::Control movie,label;
    frontend32::Scene panel;
    U definition[30]{},bounds[7]{0,1280,0,720},world[0x4c0/4]{};
    Original():MovieHost(trial) {
        Word(0x18ca5d0)=P(manager);
        methods[0x38/4]=P(reinterpret_cast<void*>(Cursor));
        manager[0]=P(methods);
        Byte(P(cursor)+0x44)=0;
        Byte(P(cursor)+0x45)=1;
        Byte(0x18ca540)=Controller();
        Word(0x18ca63c)=P(world);
        Byte(P(world)+0x4be)=Blocked();
        Byte(P(world)+0x480)=InitialPause();
        Word(0x18ca66c)=P(reinterpret_cast<void*>(HideScene));
        Word(0x18ca770)=P(reinterpret_cast<void*>(ShowScene));
        Word(0x18f2500)=Word(0x18f2504)=~0u;
        scene=panel.Address();
        panel.Reset(true,true);
        label.Init("l_subtitle");
        label.Flag(0x78)=1;
        panel.Add(label);
        definition[4]=P(bounds);
        definition[5]=P("movie");
        definition[6]=definition[27]=P("");
        definition[7]=51;
        definition[8]=1;
        definition[28]=scenemovie::Bits(1);
        Check(Call(0xb1def0,{0,P(definition)},{movie.Address(),scene})==movie.Address());
        Call(0xb1e060,{0,movie.Address()});
        panel.Add(movie);
        Call(0x1093d10);
        Check(cleanup==0x10c0ba0);
        Word(0x18f7290)=P(reinterpret_cast<void*>(Done));
    }
    ~Original() {
        Check(!scene && !handler && !vm.Top());
        Call(cleanup);
        Word(0x18ca5d0)=Word(0x18ca63c)=0;
    }
    void Initialize() {
        for (U group:{0x1528284u,0x1528294u}) {
            if (!trial) for (U p=Word(group+4);p;p=Word(p+16))
                std::printf(" %s %s %s",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                            reinterpret_cast<char*>(Word(p+12)));
            Call(0x500e80,{group,0,0,0,0,P(vm.wrapper)});
        }
        Call(0xc89300);
        Call(0xc89300);
        Check(Call(0xc891f0)&255);
        Check(Word(movie.Address()+0xac)==label.Address());
        Call(0xc89220,{movie.Address(),label.Address()});
        Check(Call(0xc891e0)&255);
        Call(0xc891d0,{0});
        Check(!(Call(0xc891e0)&255));
        Call(0xc891d0,{1});
    }
    void Eval(const std::string& script) { blueprint32::Run(vm,script); }
    void Set(bool value) { Call(0xc89200,{value}); }
    void Subtitles(bool value) { Call(0xc89850,{},{value}); }
    void Add(const char* path) { Call(0xc89770,{0,0,P(path)}); }
    void Tick() { Call(0xc89670); }
    void Press(U type,U key) {
        U event[16]{};
        event[0]=type;
        event[6]=key;
        Check(handler && frontend32::Dispatch(handler,movie,event,""));
    }
    bool Visible() { return panel.Visible(); }
    void Stop() { Call(0xb1e660,{movie.Address()}); }
    void Hide() { Call(0xc89450,{},{0}); }
    void Shutdown() {
        Call(0xc89400);
        Call(0xb1dfd0,{},{movie.Address()});
        Check(!(Call(0xc891f0)&255) && !Word(0x18f7290));
    }
    void Show() {
        movieplay::Show(Word(0x18f7288),(Word(0x18f7280)-Word(0x18f727c))/28,
                        Call(0xc891e0)&255,Visible(),Byte(0x18f7296),Call(0xc89210)&255,
                        movie.Flag(0xa4),label.Flag(0x78),Word(0x18c98a8)==movie.Address(),
                        Byte(P(cursor)+0x45),Byte(P(cursor)+0x44),handler!=0);
    }
};
void Register() {
    frontend32::registration=Bind;
    frontend32::focus=Focus;
    frontend32::Prepare();
    scenemovie::MovieHost::Setup();
    HookJump(0xefdfec,reinterpret_cast<void*>(End));
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xb26c20,reinterpret_cast<void*>(Remove));
    HookJump(0xb27250,reinterpret_cast<void*>(Drop));
    HookJump(0x50fd20,reinterpret_cast<void*>(Sound));
    HookJump(0x511600,reinterpret_cast<void*>(Mute));
    HookJump(0x5116c0,reinterpret_cast<void*>(Unmute));
    HookJump(0x420dc0,reinterpret_cast<void*>(Execute));
    HookJump(0xa89c80,reinterpret_cast<void*>(Request));
    HookJump(0xa89bf0,reinterpret_cast<void*>(Hold));
    HookJump(0xa89ca0,reinterpret_cast<void*>(Resume));
    for (U f:{0x1066540,0x1066560,0x1093d30,0x1093d40,0x1093d50}) Call(f);
}
} // namespace movieplay
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    movieplay::Register();
    return movieplay::Run<movieplay::Original>(argc,argv);
}
