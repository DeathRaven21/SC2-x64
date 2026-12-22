#include "frontend_scene.h"
#include "../mainmulti_fixture.h"

namespace mainmulti {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f6ae8;
static U profile[0x360/4]{},controller[18]{},setup[14]{},existing,received[0x29c/4]{},response;
static U account,accountVT[3],platform,platformVT[20];
static Text id;
static std::string label;
static void __fastcall Activate(U p,U,U show) {
    Check(p==self && !show);
    if (Byte(self+4)) std::printf(" hide");
    Byte(self+4)=0;
}
static void __fastcall ShowRanked(U p,U,U show) { Check(p==0x18f6bf0);Service("ranked",show); }
static void __fastcall Host(U p,U,U show) { Check(p==0x18f6b38);Service("host",show); }
static void __fastcall ShowGames(U p,U,U show) { Check(p==0x18f6158);Browse(Word(p+0x54),show); }
static void __fastcall RequestExit(U p,U,int reason,U immediate) { Check(p==0x18f2060);Exit(reason,immediate); }
static void __stdcall Open(U mode,U extra) { Skirmish(mode,extra); }
static void __cdecl Mods() { std::printf(" mods"); }
static void __cdecl Chat() { std::printf(" chat"); }
static void __stdcall Boards(U p) { Check(p==P(profile));std::printf(" boards"); }
static U __cdecl Platform() { return P(&platform); }
static void __fastcall Community(U p,U,const char* name) { Check(p==P(&platform));Overlay(name); }
static U __cdecl Account() { return trial.HasIdentity()?P(&account):0; }
static U __fastcall Identity(U p,U,U* out) {
    Check(p==P(&account));
    out[0]=42;out[1]=7;
    return P(out);
}
static U __fastcall AvatarData(U* w,U* h,U p,U,U lo,U hi) {
    Check(p==P(profile) && lo==(trial.HasIdentity()?42u:0u) && hi==(trial.HasIdentity()?7u:0u));
    *w=*h=0;
    return trial.HaveAvatar();
}
static void __fastcall Pixels(U,U,U p,U,U,U,U,U) {
    Check(Byte(p+0x78) && Word(p+0x50)==Avatar);
    std::printf(" avatar");
}
static U __fastcall User(U* out) {
    auto n=U(std::strlen(trial.Name())+1);
    *out=Call(0xefe00e,{},{n});
    std::memcpy(reinterpret_cast<void*>(*out),trial.Name(),n);
    return P(out);
}
static void __stdcall LabelText(U p,const Text* value,U a,U b) {
    Check(Word(p+0x50)==Label && !a && b==1);
    label.assign(value->c_str(),value->size);
}
static U __cdecl GetController() { return trial.HasController()?P(controller):0; }
static void __cdecl Capture() { Byte(P(controller)+0x40)=1;std::printf(" capture"); }
static U __cdecl Current() { return trial.Valid(); }
static U __cdecl Active() { return trial.Hosting(); }
static void __stdcall Close(U show) { Check(!show && Byte(0x18cae00));Byte(0x18cae00)=0;std::printf(" close"); }
static void __stdcall Show(const char* msg,const char* name,U cb,U a,U b,U c,U d,U e,U f,U pause) {
    Check((cb==0 || cb==0xc597e0 || cb==0xc59810) && !a && !b && !c && !d && !e && !f && pause);
    Prompt(msg,name,cb!=0);
    response=cb;
    Byte(0x18cae00)=1;
}
static void __cdecl Cancel() { std::printf(" cancel"); }
static U __cdecl Setup() { return P(setup); }
static void __stdcall Reload(U p,U yes,U dlc) { Check(p==P(setup) && yes);Service("setup",dlc); }
static U __stdcall Last(U p) { Check(p==P(setup));std::printf(" scenario");return setup[11]=P(&id); }
static U __cdecl Ticks() { return trial.Ticks(); }
extern "C" __attribute__((used)) void __cdecl MainMultiMode(int mode) { Mode(mode); }
static __attribute__((naked)) void SetMode() {
    asm volatile("pushl %esi;call _MainMultiMode;addl $4,%esp;ret");
}
// This call site puts two complete 28-byte VC strings in the variadic
// slots. Check each short string directly and format only the supplied ID.
extern "C" __attribute__((used)) U __cdecl MainMultiPath(U* out,const char* format,const Text* pair) {
    Check(!std::strcmp(format,"/maps/%s/%s_scenario.lua"));
    auto n=std::strlen(trial.Map());
    for (int j=0;j<2;++j)
        Check(pair[j].capacity<16 && pair[j].size==n && !std::memcmp(pair[j].small,trial.Map(),n+1));
    auto path=std::string("/maps/")+trial.Map()+"/"+trial.Map()+"_scenario.lua";
    *out=Call(0xefe00e,{},{U(path.size()+1)});
    std::memcpy(reinterpret_cast<void*>(*out),path.c_str(),path.size()+1);
    return P(out);
}
static __attribute__((naked)) void Scenario() {
    asm volatile("leal 8(%esp),%eax;pushl %eax;pushl 8(%esp);pushl %ecx;call _MainMultiPath;addl $12,%esp;ret");
}
static void __stdcall Quick(U g) {
    Check(Byte(g+0xd0) && Word(g+0x44)%65536==1000 && !Byte(g+0xdc) && !Word(g+0x40) &&
          Byte(g+0x24)==8 && Byte(g+0xd1) && Word(g+0xd4)==~0u && !Byte(g+0xdd) && Word(g+0x1a0)==4);
    auto field=[&](U offset) { return reinterpret_cast<Text*>(g+offset)->c_str(); };
    Game(field(0x48),field(0x64),field(0x84),Word(g+0xbc));
}
struct Original {
    frontend32::Scene panel;
    frontend32::Control items[Count];
    U kids[2]{};
    Original() {
        frontend32::Prepare();
        stats32::PrepareValues(true);
        frontend32::localize=Lookup;
        Word(0x18f207c)=P(profile);
        account=P(accountVT);
        accountVT[2]=P(reinterpret_cast<void*>(Identity));
        platform=P(platformVT);
        platformVT[19]=P(reinterpret_cast<void*>(Community));
        SetImport(0x10c5b20,reinterpret_cast<void*>(Platform));
        SetImport(0x10c5b30,reinterpret_cast<void*>(Account));
        for (U i=0;i<Count;++i) {
            items[i].Init(names[i]);
            Word(items[i].Address()+0x50)=i;
        }
        kids[0]=items[Avatar].Address();kids[1]=items[Label].Address();
        Word(items[Group].Address()+0x28)=P(kids);
        Word(items[Group].Address()+0x2c)=P(kids+2);
        HookJump(0xc59130,reinterpret_cast<void*>(Activate));
        HookJump(0xc5c770,reinterpret_cast<void*>(ShowRanked));
        HookJump(0xc5b680,reinterpret_cast<void*>(Host));
        HookJump(0xc4db10,reinterpret_cast<void*>(ShowGames));
        HookJump(0xaf0080,reinterpret_cast<void*>(RequestExit));
        HookJump(0xc6f290,reinterpret_cast<void*>(Open));
        HookJump(0xc4c5e0,reinterpret_cast<void*>(Mods));
        HookJump(0xb03e40,reinterpret_cast<void*>(Chat));
        HookJump(0xb03d60,reinterpret_cast<void*>(Boards));
        HookJump(0xb06390,reinterpret_cast<void*>(AvatarData));
        HookJump(0xb18110,reinterpret_cast<void*>(Pixels));
        HookJump(0xb02e40,reinterpret_cast<void*>(User));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(LabelText));
        HookJump(0x9a31b0,reinterpret_cast<void*>(GetController));
        HookJump(0x9a33e0,reinterpret_cast<void*>(Capture));
        HookJump(0xaea870,reinterpret_cast<void*>(Current));
        HookJump(0xad8350,reinterpret_cast<void*>(Active));
        HookJump(0xc87f20,reinterpret_cast<void*>(Close));
        HookJump(0xc88080,reinterpret_cast<void*>(Show));
        HookJump(0xb01700,reinterpret_cast<void*>(Cancel));
        HookJump(0xaff250,reinterpret_cast<void*>(Setup));
        HookJump(0xac1c80,reinterpret_cast<void*>(Reload));
        HookJump(0xac1a50,reinterpret_cast<void*>(Last));
        HookJump(0x519d60,reinterpret_cast<void*>(Ticks));
        HookJump(0xaeeb20,reinterpret_cast<void*>(SetMode));
        HookJump(0xb930e0,reinterpret_cast<void*>(Scenario));
        HookJump(0xb01730,reinterpret_cast<void*>(Quick));
    }
    ~Original() { Word(self)=Word(0x18f207c)=Word(0x18f60b4)=0; }
    U Received() const { return trial.Missing()?0:P(received); }
    void Start() {
        Check(Call(0xc58b50)==self);
        Byte(0x18f60e3)=trial.DLC();
        Byte(0x18ca540)=trial.Controller();
        Byte(P(profile)+0x359)=trial.Ready();
        Byte(0x18f2340)=trial.Allow();
        Byte(P(controller)+0x40)=trial.Captured();
        Word(0x18f60b4)=trial.Current()?P(&existing):0;
        Byte(0x18cae00)=trial.Dialog();
        Byte(0x18f7070)=Byte(0x18f7071)=0;
        response=0;
        panel.Reset(true,true);
        for (U i=0;i<Count;++i) {
            items[i].Flag(0x78)=0;
            if (i!=Group || trial.HasGroup()) panel.Add(items[i]);
        }
        Word(self)=panel.Address();
        label="old";
        stats32::Init(id,trial.Map());
        Reopen();
    }
    void Reopen() { Byte(self+4)=1; }
    void Refresh() { Call(0xc59960,{0,0,0,0,0,self}); }
    bool Dispatch(U action) {
        constexpr U handlers[]{0,0,0,0,0,0xc5a090,0xc59e90,0xc59f80,0xc59f10,0xc59ff0,0,
                               0xc5a480,0xc5a520,0xc5a660,0,0,0,0,0,0,0xc5a5c0};
        U evt[15]{};
        evt[14]=trial.Select()?2:3;
        return frontend32::Dispatch(handlers[action],items[Avatar],evt,trial.Argument());
    }
    void CancelDialog() { if (response) { Call(response);response=0; } }
    void JoinStarted() { Call(0xc59470); }
    void JoinResult() { Call(0xc59560,{},{U(trial.Success()),trial.Error(),Received()}); }
    void QuickResult() { Check((Call(0xc59830,{},{Received(),U(trial.Status())})&255)==1); }
    void Update() { Call(0xc592e0); }
    void State() {
        auto p=Word(0x18f60b4);
        Dump(Byte(self+4),Byte(0x18cae00),Byte(0x18f7070),Byte(0x18f7071),p==P(&existing)?1:p?2:0,
             items[Group].Flag(0x78),label.c_str());
    }
    void Stop() { Check(!Word(self+8) && !Word(self+0x1c));Call(0xc58bb0);stats32::Take(id); }
};
} // namespace mainmulti
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return mainmulti::Run<mainmulti::Original>(argc,argv);
}
