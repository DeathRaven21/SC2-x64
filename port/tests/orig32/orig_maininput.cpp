#include "bvser.h"
#include "statvalues.h"
#include "script_state.h"
#include "../maininput_fixture.h"

namespace maininput {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U scene[0x44/4]{},layers[Count]{},items[Count][0xb0/4]{};
static U user[0x360/4]{},world[0x4c0/4]{},wrapper;
static U movie[0xb0/4]{},backdrop[0x44/4]{},player,playerVT[5],app,appVT[18];
static std::string tooltip;
static U __cdecl Script() { return wrapper; }
extern "C" __attribute__((used)) U __cdecl MainLoc(const char* table,const char* key,stats32::Text* text) {
    stats32::Init(*text,Lookup(table,key).c_str());
    return P(text);
}
static __attribute__((naked)) void Localized() {
    asm volatile("pushl 4(%esp);pushl %edi;pushl %ecx;call _MainLoc;addl $12,%esp;ret $4");
}
static void __stdcall LabelText(U ptr,const stats32::Text* text,U a,U b) {
    Check(ptr==P(items[Tooltip]) && !a && !b);
    tooltip.assign(text->c_str(),text->size);
}
static void __fastcall Activate(U self,U,U show) { Check(self==0x18f6ae8);State(show); }
static void __cdecl Resume() { std::printf(" resume"); }
static void __cdecl Tutorial() { std::printf(" tutorial"); }
static void __fastcall Quit(U self,U) { Check(self==P(&app));std::printf(" exit"); }
static void __stdcall CampaignMenu(U show) { mainmenu::Service("campaign",show); }
static void __fastcall Options(U self,U,U show) {
    Check(self==0x18f6d10);
    mainmenu::Service("options",show);
}
static void __fastcall Saves(U self,U,U show) {
    Check(self==0x18f73b0);
    Saved(Word(0x18f73b4),Byte(0x18f7402),show);
    Word(0x18f73b4)=0;
    Byte(0x18f7402)=!Byte(0x18f7402);
}
static void __fastcall Replays(U self,U,U show) {
    Check(self==0x18f7344);
    Choice("replay",Word(0x18f7348),show);
    Word(0x18f7348)=0;
}
static void __cdecl Pause() { std::printf(" pause"); }
static void __stdcall SetDLC(U yes) {
    Check(yes<=1);
    mainmenu::Service("dlc",yes);
    if (trial.Accept()) Byte(0x18f60e3)=yes;
}
static void __stdcall Dialog(const char* msg,const char* yes,U f,const char* no,U a,U b,U c,U d,U e,U last) {
    Check(!a && !b && !c && !d && !e && last==1);
    Check(!f || f==0xc5acf0 || f==0xc5b180);
    Prompt(msg,yes,no,f!=0);
    if (f && trial.Accept()) Call(f);
}
static void __cdecl Mods() { std::printf(" mods"); }
static U __cdecl Setup() { return P(&scene); }
static void __stdcall Load(U setup,U a,U b) { Check(setup==P(&scene));Choice("load",a,b); }
static U __stdcall OpenSession(U args,U mode) {
    for (int i=0;i<3;++i) Check(!reinterpret_cast<stats32::Text*>(args)[i].size);
    Check(!Word(args+0x54) && !Word(args+0x58));
    return Open(mode);
}
static void __stdcall SkirmishMenu(U mode,U value) { Choice("skirmish",mode,value); }
static void __fastcall Backdrop(U self,U,U value) {
    Check(self==P(&player));
    mainmenu::Service("backdrop",value);
}
static void __fastcall SetMovie(U,const char* path) { Check(Word(0x18f7290)==0xc5af80);Movie(path); }
static void __stdcall Credits(U active) { mainmenu::Service("credits",active); }
static stats32::Text& Name(U* item) { return *reinterpret_cast<stats32::Text*>(item+22); }
struct Original {
    script32::State vm;
    Original() {
        wrapper=P(vm.wrapper);
        Word(0x18f6ae8)=P(scene);
        Word(0x18f60d8)=P(backdrop);
        app=P(appVT);
        appVT[17]=P(reinterpret_cast<void*>(Quit));
        Word(0x157841c)=P(&app);
        player=P(playerVT);
        playerVT[4]=P(reinterpret_cast<void*>(Backdrop));
        static U ptr=P(movie);
        backdrop[2]=P(&ptr);
        backdrop[3]=backdrop[4]=P(&ptr+1);
        stats32::Init(Name(movie),"movie");
        for (int i=0;i<Source;++i) stats32::Init(Name(items[i]),names[i]);
        HookJump(0xac1100,reinterpret_cast<void*>(Script));
        HookJump(0xb27a70,reinterpret_cast<void*>(Localized));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(LabelText));
        HookJump(0xc59130,reinterpret_cast<void*>(Activate));
        HookJump(0xc8f6a0,reinterpret_cast<void*>(Resume));
        HookJump(0xc2e200,reinterpret_cast<void*>(Tutorial));
        HookJump(0xc2bf40,reinterpret_cast<void*>(CampaignMenu));
        HookJump(0xc5ed90,reinterpret_cast<void*>(Options));
        HookJump(0xc8c6b0,reinterpret_cast<void*>(Saves));
        HookJump(0xc89e70,reinterpret_cast<void*>(Replays));
        HookJump(0xa89bf0,reinterpret_cast<void*>(Pause));
        HookJump(0xc4c1b0,reinterpret_cast<void*>(SetDLC));
        HookJump(0xc88080,reinterpret_cast<void*>(Dialog));
        HookJump(0xc4c5e0,reinterpret_cast<void*>(Mods));
        HookJump(0xaff250,reinterpret_cast<void*>(Setup));
        HookJump(0xac1c80,reinterpret_cast<void*>(Load));
        HookJump(0xc4bff0,reinterpret_cast<void*>(OpenSession));
        HookJump(0xc6f290,reinterpret_cast<void*>(SkirmishMenu));
        HookJump(0xc89770,reinterpret_cast<void*>(SetMovie));
        HookJump(0xc89450,reinterpret_cast<void*>(Credits));
        Check(!vm.Run(setup));
    }
    ~Original() {
        for (int i=0;i<Source;++i) stats32::Take(Name(items[i]));
        stats32::Take(Name(movie));
        Word(0x18f6ae8)=Word(0x18f60d8)=Word(0x18ca63c)=Word(0x18f207c)=Word(0x157841c)=0;
    }
    void Start() {
        Byte(0x18ca540)=trial.Controller();
        Byte(0x18f60e3)=trial.Enabled();
        Byte(0x18f2340)=trial.Allow();
        Word(0x18f207c)=trial.i%6?P(user):0;
        Byte(P(user)+0x359)=trial.Ready();
        if (trial.Ready()) Word(0x18f207c)=P(user);
        Word(0x18ca63c)=trial.i%3?P(world):0;
        Byte(P(world)+0x4be)=!trial.Pause();
        movie[0x84/4]=trial.Backdrop()?P(&player):0;
        stats32::Init(Name(items[Source]),trial.SourceName());
        scene[2]=scene[3]=P(layers);
        scene[4]=P(layers+Count);
        tooltip.clear();
        for (int i=0;i<Count;++i) {
            Byte(P(items[i])+0x78)=1;
            if (trial.Has(Item(i))) { Word(scene[3])=P(items[i]);scene[3]+=4; }
        }
        Check(!vm.Run(("i="+std::to_string(trial.i)).c_str()));
    }
    bool Dispatch(U id) {
        constexpr U handlers[]{
            0xc59af0,0xc59bc0,0xc59c30,0xc59ca0,0xc59d50,0,0,0,0,0,0xc5b190,0,0,0,
            0xc5a390,0xc5a6f0,0xc5a750,0xc5a7e0,0xc5ad00,0xc5aef0,0,0xc5aa40,0xc5a9c0,
            0xc5aac0,0xc5afc0
        };
        Check(handlers[id]!=0);
        U event[15]{U(trial.Type())};
        event[6]=trial.i%3;
        event[14]=trial.Button();
        stats32::Text arg{};
        stats32::Init(arg,trial.Arg());
        U words[9]{P(items[Source]),P(event)};
        std::memcpy(words+2,&arg,sizeof arg);
        U result=Call(handlers[id],{},{words[0],words[1],words[2],words[3],words[4],
                                        words[5],words[6],words[7],words[8]})&255;
        if (Word(0x18f7290)) {
            Check(id==18 && Word(0x18f7290)==0xc5af80);
            Call(0xc5af80);
            Check(!Word(0x18f7290));
        }
        Check(!vm.Top() && result<2);
        return result;
    }
    U Mask() const {
        U mask=Byte(0x18f60e3)?0x80:0;
        for (int i=0;i<Count;++i) if (Byte(P(items[i])+0x78)) mask|=1u<<i;
        return mask;
    }
    const char* Label() {
        stats32::Take(Name(items[Source]));
        return tooltip.c_str();
    }
};
} // namespace maininput

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return maininput::Run<maininput::Original>(argc,argv);
}
