#include "frontend_scene.h"
#include "../rankedmenu_fixture.h"

namespace rankedmenu {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f6bf0;
constexpr U handlers[]{0xc5ca30,0xc5df70,0xc5dff0,0xc5cc10,0xc5ccb0,0xc5cd50,0xc5cdf0,
                       0xc5ce90,0xc5cf30,0xc5d190,0xc5d220,0xc5cfd0,0xc5d070,0xc5d100};
static frontend32::Scene* scene;
static U profile[0x360/4]{},setup[14]{},prefs,methods[11],match;
static std::string text[Count];
static int stored;
static U __stdcall Load(const char* name,const char* file) { mainmenu::Load(name,file);return scene->Address(); }
static void __cdecl Shown(U p) { Check(p==scene->Address());mainmenu::Transition(true); }
static void __cdecl Hidden(U p) { Check(p==scene->Address());mainmenu::Transition(false); }
static void __stdcall Listen(U f) { Check(f==0xc5c960);Service("frame",true); }
static void __stdcall Ignore(U f) { Check(f==0xc5c960);Service("frame",false); }
static void __fastcall Main(U p,U,U yes) { Check(p==0x18f6ae8);Service("main",yes); }
static U __cdecl Prefs() { return trial.Prefs()?P(&prefs):0; }
static int __fastcall Read(U p,U,const Text* key,int fallback) {
    Check(p==P(&prefs));
    if (!std::strcmp(key->c_str(),"profile.current")) { Check(!fallback);return trial.Index(); }
    Check(key->c_str()==trial.Key() && fallback==1);
    return stored==-2?fallback:stored;
}
static void __fastcall Write(U p,U,const Text* key,int value) {
    Check(p==P(&prefs) && key->c_str()==trial.Key());
    stored=value;
}
static void __stdcall Texture(U) {}
static U __fastcall Event(U p,U,U* evt) {
    Check(evt[0]==21 && !evt[6]);
    CheckRadio(Word(p+0x50));
    return 0;
}
static void __cdecl Mods() { std::printf(" mods"); }
static U __cdecl Setup() { return P(setup); }
static void __stdcall Reload(U p,U yes,U value) { Check(p==P(setup) && yes==1);Service("setup",value); }
static U __cdecl Ticks() { return trial.Ticks(); }
static void __cdecl Mode() { std::printf(" mode3"); }
static const char* Field(U ptr) { return reinterpret_cast<Text*>(ptr)->c_str(); }
static U __stdcall Request(U p,U g,U* data) {
    Check(p==P(profile) && !Byte(g+0xd0) && Word(g+0x44)%65536==1000 && !Byte(g+0xdc) &&
          !Word(g+0x40) && Byte(g+0x24)==2 && Byte(g+0xd1) && Word(g+0xd4)==99 &&
          !Byte(g+0xdd) && !Byte(g+0x154) && Word(g+0x14)==3);
    Game(Field(g+0x48),Field(g+0x64),Field(g+0x84),Field(g+0xa0),Word(g+0xbc),Byte(g+0x1b7),
         data[0],data[1],data[2]&255);
    return trial.Accepted();
}
static void __cdecl Cancel() { std::printf(" cancel"); }
static void __cdecl Increase() { Service("range",true); }
static void __cdecl Decrease() { Service("range",false); }
static U __fastcall User(U* out) {
    auto* name=trial.Name();
    auto size=U(std::strlen(name)+1);
    *out=Call(0xefe00e,{},{size});
    std::memcpy(reinterpret_cast<void*>(*out),name,size);
    return P(out);
}
static U __cdecl Identity() { return P(profile); }
static U __fastcall AvatarData(U* h,U* w,U p,U,U,U) {
    Check(p==P(profile));
    *h=*w=0;
    return trial.AvatarReady();
}
static void __fastcall Pixels(U,U,U ptr,U,U,U,U,U) {
    Check(Byte(ptr+0x78) && Word(ptr+0x50)==Avatar);
    std::printf(" avatar");
}
static void __stdcall Label(U ptr,const Text* value,U a,U b) {
    Check(!a && !b);
    text[Word(ptr+0x50)].assign(value->c_str(),value->size);
}
static U __cdecl Valid() { return 1; }
static void __fastcall ListenMatch(U p,U,U id,U callback) {
    Check(p==P(profile));
    if (id==9) {
        Check(callback==0xc5df10);
        match=callback;
        std::printf(" event9");
    } else {
        Check(id==13 && callback==0xca7520);
        std::printf(" event13");
    }
}
struct Original {
    frontend32::Scene panel;
    frontend32::Control items[Count];
    U kids[Count][Count]{},fields[Count][39]{},maps[2][69]{};
    Original() {
        scene=&panel;
        frontend32::Prepare();
        stats32::PrepareValues(true);
        frontend32::localize=Lookup;
        frontend32::registration=[](const char* name,U f) {
            for (U i=0;i<actions;++i) if (handlers[i]==f) { mainmenu::Add(name,i);return; }
            Check(false);
        };
        frontend32::refresh=[](U ptr) { Refresh(Word(ptr+0x50),Byte(ptr+0x9d)); };
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
        Word(0x18f207c)=P(profile);
        prefs=P(methods);
        methods[4]=P(reinterpret_cast<void*>(Read));
        methods[10]=P(reinterpret_cast<void*>(Write));
        for (U i=0;i<Count;++i) {
            items[i].Init(names[i]);
            U p=items[i].Address();
            Word(p+0x50)=i;
            Word(p+0x54)=trial.Radio(i)?9:i==Modes || i==Tabs || i==Factions?5:3;
            Word(p+0x7c)=Word(p+0x48)=P(fields[i]);
            fields[i][23]=i;
            Word(p+0x28)=Word(p+0x2c)=P(kids[i]);
        }
        for (U i=0;i<Count;++i) if (parents[i]!=Count) {
            auto p=items[parents[i]].Address();
            Word(items[i].Address()+0x40)=p;
            Word(Word(p+0x2c))=items[i].Address();
            Word(p+0x2c)+=4;
        }
        for (U i=0;i<2;++i) {
            Call(0xac14d0,{},{P(maps[i])});
            const auto name="arena_"+std::to_string(i+1);
            Call(0x405770,{0,P(maps[i])},{P(name.c_str()),U(name.size())});
            Byte(P(maps[i])+0x110+i)=1;
        }
        HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
        HookJump(0xb27530,reinterpret_cast<void*>(Listen));
        HookJump(0xb275d0,reinterpret_cast<void*>(Ignore));
        HookJump(0xc59130,reinterpret_cast<void*>(Main));
        HookJump(0xaca9b0,reinterpret_cast<void*>(Prefs));
        HookJump(0xb1f380,reinterpret_cast<void*>(Texture));
        HookJump(0xb11c10,reinterpret_cast<void*>(Event));
        HookJump(0xc4c5e0,reinterpret_cast<void*>(Mods));
        HookJump(0xaff250,reinterpret_cast<void*>(Setup));
        HookJump(0xac1c80,reinterpret_cast<void*>(Reload));
        HookJump(0x519d60,reinterpret_cast<void*>(Ticks));
        HookJump(0xaeeb20,reinterpret_cast<void*>(Mode));
        HookJump(0xb01360,reinterpret_cast<void*>(Request));
        HookJump(0xb01670,reinterpret_cast<void*>(Cancel));
        HookJump(0xb012a0,reinterpret_cast<void*>(Increase));
        HookJump(0xb01300,reinterpret_cast<void*>(Decrease));
        HookJump(0xb02e40,reinterpret_cast<void*>(User));
        HookJump(0xb031f0,reinterpret_cast<void*>(Identity));
        HookJump(0xb06390,reinterpret_cast<void*>(AvatarData));
        HookJump(0xb18110,reinterpret_cast<void*>(Pixels));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
        HookJump(0xaea870,reinterpret_cast<void*>(Valid));
        HookJump(0xad4eb0,reinterpret_cast<void*>(ListenMatch));
    }
    ~Original() {
        for (auto& m:maps) Call(0xac36a0,{0,0,0,0,P(m)});
        Word(0x18ca66c)=Word(0x18ca770)=Word(0x18f207c)=Word(0x18f60b4)=0;
    }
    void Start() {
        Byte(0x18ca540)=trial.Controller();
        Byte(P(profile)+0x359)=trial.Ready();
        stored=trial.Preference();
        setup[1]=P(maps);
        setup[2]=trial.Maps()?P(maps+2):P(maps);
        Call(0x411580,{trial.Seed(),0,0x18cb2e8});
        Byte(0x18f60e3)=trial.DLC();
        Byte(0x18f60b0)=1;
        match=Word(0x18f60b4)=0;
        panel.Reset(trial.Visible(),trial.Active());
        for (U i=0;i<Count;++i) {
            U p=items[i].Address();
            Byte(p+0x78)=1;
            Word(p+0x80)=~0u;
            Byte(p+0x9d)=Byte(p+0x85)=trial.Enabled();
            Byte(p+0x95)=0;
            Word(p+0xe8)=0;
            text[i]="initial";
            panel.Add(items[i]);
        }
        Check(Call(0xc5c3b0)==self);
        Word(self+0xc0)=Word(self+0xc4)=Word(self+0xc8)=0;
        Byte(self+0xcc)=trial.i&1;
        if (trial.i&1) Call(0xc5c450,{0,0,0,0,self});
    }
    void Activate(bool yes) { Call(0xc5c770,{0,self},{U(yes)}); }
    bool Dispatch(U id,U code) {
        U evt[15]{};
        evt[6]=code;
        return frontend32::Dispatch(handlers[id],items[Source],evt,trial.Arg());
    }
    void Status() {
        unsigned short args[20]{trial.Min(),trial.Max()};
        args[16]=trial.PlayerRating();
        Check((Call(0xc5d720,{},{trial.Session()?P(profile):0,U(trial.Status()),P(args)})&255)==1);
    }
    void Matched() { Check(match==0xc5df10);Call(match); }
    void Dump() {
        U visible=0,enabled=0,checked=0;
        for (U j=0;j<Count;++j) {
            if (items[j].Flag(0x78)) visible|=1u<<j;
            if (items[j].Flag(j==Challenge?0x85:0x9d)) enabled|=1u<<j;
            if (items[j].Flag(0x95)) checked|=1u<<j;
        }
        State(Byte(self+0x62),Byte(self+0x61),panel.Visible(),Byte(self+0xcc),Word(0x18f60b4)!=0,
              Byte(0x18f60b0),Word(self+0xc4),Word(self+0xc8),Word(self+0xc0),visible,enabled,checked,
              Word(items[RankedText].Address()+0xe8),Word(items[UnrankedText].Address()+0xe8),stored);
        for (auto id:labels) std::printf(" [%s]",text[id].c_str());
    }
    void Stop() {
        Call(0xc5c960);
        Call(0xc5c970,{0,0,0,0,self});
        Check(!Word(self) && !Byte(self+0x62));
        Call(0xc5c410);
    }
};
} // namespace rankedmenu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return rankedmenu::Run<rankedmenu::Original>(argc,argv);
}
