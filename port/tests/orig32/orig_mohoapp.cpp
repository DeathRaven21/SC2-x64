#include "console.h"
#include "classic_locale.h"
#include "taskcounts.h"
#include "../mohoapp_fixture.h"

namespace appcase {
static U& W(U a) { return *reinterpret_cast<U*>(a); }
template<class T> static void* Fn(T p) { return reinterpret_cast<void*>(p); }
static U appTable[40],gameTable[7],game[1];
static U App() { return W(0x157841c); }
static void Exit(unsigned mode) {
    if (!mode) Call(0x523480);
    else if (mode==1) console32::ExecuteCommand("exit");
    else Call(0x522f20,{0,App()});
}
static void Request(float ms) {
    U bits;
    std::memcpy(&bits,&ms,sizeof(ms));
    Call(0x5235e0,{},{bits});
}
static bool Running() { return (Call(0x522f10,{App()})&255)!=0; }
static bool Consume(int code,unsigned message,unsigned key) {
    return Call(0x5230f0,{},{U(code),message,P(&key)})==1;
}
static U __stdcall Forward(U token,int,U,U) {
    Check(token==(input?0x89u:0u));
    return 9;
}
static U __stdcall Module(U p) { Check(!p);return 0x55; }
static U __stdcall BeginFake(U type,U route,U module,U thread) {
    Check(type==13 && route==0x5230f0 && module==0x55 && !thread);
    return Begin()?0x89:0;
}
static U __stdcall Instance(U mode,U route,U* module) {
    Check(mode==6 && route==0x5230f0);
    *module=0x62;
    return 1;
}
static U __stdcall EndFake(U token) { Check(token==0x89);End();return 1; }
static U __stdcall Query(U* info) {
    Check(info[0]==0x114);
    return Platform(info[4]);
}
static U __stdcall Show(U owner,const wchar_t* text,const wchar_t* title,U flags) {
    Check(!owner);
    Notice(title,text,flags);
    return 1;
}
static U __stdcall Controls() { Emit('c');return 1; }
static U __stdcall Com(U data) { Check(!data);Emit('m');return 1; }
static U __stdcall Process() { return 0x38; }
static U __stdcall Thread() { return 0x13; }
static U __stdcall ExitRequest(U process,U code) {
    Check(process==0x38);
    DeniedExit(code);
    return 0;
}
static U __stdcall SleepFake(U ms,U alertable) { Sleep(ms,alertable!=0);return 0; }
static void __cdecl Symbols() { Emit('y'); }
static void __cdecl Exceptions() { Emit('x'); }
static void __cdecl DestroyWindows() { Emit('w'); }
static void __cdecl StopSymbols() { Emit('z'); }
static void __cdecl StopResources() { resourceStopped=true; }
static std::int64_t __cdecl Ticks() { return ticks; }
static U __cdecl WXVersion(int* info) { Version(info[0],info[1],*reinterpret_cast<bool*>(info+2));return 1; }
static void __thiscall InitWX(U self) { Construct();std::memset(reinterpret_cast<void*>(self),0,0x60); }
static void __thiscall EndWX(U) { Destroy(); }
static U __thiscall HasEvents(U self) { Check(self==App());return Pending(); }
static void __thiscall DispatchOne(U self) { Check(self==App());Dispatch(); }
static U __thiscall IdleOnce(U self) { Check(self==App());return Idle(); }
static U __thiscall OnExit(U self) { Check(self==App());Emit('O');return 0; }
static void __cdecl FloatState(U value,U mask) { Check(W(App()+0x44)==1);FloatControl(value,mask); }

static U __cdecl StartWX(U module,U a,U b,U c,U d) {
    Check(module==0x62 && !a && !b && !c && !d);
    StartGui();
    W(0x157841c)=Call(W(0x157843c));
    Check(Call(0x523090)==App() && W(App())==0x134b24c);
    std::memcpy(appTable,reinterpret_cast<void*>(W(App())),sizeof(appTable));
    appTable[0x38/4]=P(Fn(OnExit));
    appTable[0x4c/4]=P(Fn(HasEvents));
    appTable[0x50/4]=P(Fn(DispatchOne));
    appTable[0x58/4]=P(Fn(IdleOnce));
    W(App())=P(appTable);
    Call(0x522f00,{App()});
    Check(Running());
    Call(0x522f20,{0,App()});
    Check(!Running());
    return Call(appTable[0x2c/4],{0,App()})&255;
}
static void __cdecl StopWX() {
    Check(App()!=0);
    StopGui();
    if (trial%2) Call(appTable[1],{0,App()},{1});
    else {
        Call(0x523050,{},{App()});
        Call(0xbbc8a0,{},{App()});
    }
    W(0x157841c)=0;
}
static U __thiscall DeleteTask(U self,U flags) {
    Call(0x408150,{0,self});
    if (flags&1) std::free(reinterpret_cast<void*>(self));
    return self;
}
static int __thiscall TickTask(U self) { StageTick(W(self+24)!=0);return 1; }
static void Stages() {
    static U vt[]={P(Fn(DeleteTask)),P(Fn(TickTask))};
    for (U i=0;i<2;++i) {
        U stage=Call(i?0x523570:0x523500);
        Check(stage==(i?0x1937328u:0x1937340u));
        auto* task=static_cast<U*>(std::calloc(7,4));
        Call(0x4080f0,{0,0,0,0,P(task)});
        task[0]=P(vt);
        task[6]=i;
        Call(0x408e30,{0,0,0,0,P(task),stage},{1});
    }
}
static U __thiscall InitGame(U self) {
    Check(self==P(game) && Call(0x523490)==self);
    return Initialize();
}
static void __thiscall NextFrame(U self) { Check(self==P(game));Frame(); }
static void __thiscall EndGame(U self) { Check(self==P(game));Shutdown(); }
static U __thiscall Filter(U self) { Check(self==P(game));return Block(); }

static void Exercise() {
    Call(0x1067370);
    Call(0x1067380);
    Call(0x10673a0);
    Call(0x10673c0);
    Call(0x10673e0);
    Call(0x10673f0);
    Call(0x1067400);
    Call(0x1067410);
    Call(0x1067420);
    // The terrain and decal startup entries retain references to the same
    // two error categories used by the host.
    for (U i=0;i<5;++i) {
        U expected=(i==0 || i==4) ? 0x1688114:0x168811c;
        Call(0x108a0c0+16*i);
        Check(W(0x18ed4e4+4*i)==expected && W(expected));
    }
    Call(0x1067430);
    Call(0x1067450);
    Call(0x522c50);
    Check(W(0x157843c)==0x522f30);
    W(0x157843c)=0;
    Check(Call(0x522c90)==0x18cef70 && W(0x157843c)==0x522f30);
    W(0x157843c)=0;
    Call(0x1067470);
    Call(0x1067480);
    Check(W(0x18cef68)==0xff800000 && (W(0x18cef90)&0x7f800000)==0x7f800000);
    Check(!Call(0x523090) && !App());
    Check(W(0x157843c)==0x522f30 && W(0x18cef94)==0x7f800000);
    auto* cmd=console32::FindCommand("exit");
    Check(cmd && !std::strcmp(cmd->help,"Exit the application."));
    Call(0x523150,{},{trial%17?P(game):0});
    Check(Call(0x523490)==0);
    if (trial%17==1) {
        Check(App()!=0);
        // Original returns with the GUI still alive. Release the synthetic
        // resources here as the native owner does when it leaves scope.
        StopWX();
        if (input) End();
    }
    Check(!App());
    if (W(0x1937218)&1) { Call(0x109c970);W(0x1937218)=0; }
    if (W(0x193733c)&1) { Call(0x109c990);W(0x193733c)=0; }
    if (W(0x1937354)&1) { Call(0x109c980);W(0x1937354)=0; }
    Call(0x109c9a0);
    Call(0x109c940);
    Check(!console32::FindCommand("exit"));
}
static void Prepare() {
    console32::SetupCommands();
    taskcounts32::Prepare();
    game[0]=P(gameTable);
    gameTable[3]=P(Fn(InitGame));
    gameTable[4]=P(Fn(NextFrame));
    gameTable[5]=P(Fn(EndGame));
    gameTable[6]=P(Fn(Filter));
    SetImport(0x10c54f0,Fn(Module));
    SetImport(0x10c58c4,Fn(BeginFake));
    SetImport(0x10c54fc,Fn(Instance));
    SetImport(0x10c58cc,Fn(EndFake));
    SetImport(0x10c58b8,Fn(Forward));
    SetImport(0x10c54e8,Fn(Query));
    SetImport(0x10c58d0,Fn(Show));
    SetImport(0x10c50a0,Fn(Controls));
    SetImport(0x10c5b04,Fn(Com));
    SetImport(0x10c559c,Fn(Process));
    SetImport(0x10c54e4,Fn(ExitRequest));
    SetImport(0x10c54f4,Fn(SleepFake));
    SetImport(0x10c5574,Fn(Thread));
    SetImport(0x10c557c,Fn(Affinity));
    SetImport(0x10c5578,Fn(Pin));
    SetImport(0x10c5570,Fn(CreateWait));
    SetImport(0x10c55bc,Fn(CloseWait));
    SetImport(0x10c55b4,Fn(NoSignal));
    SetImport(0x10c58ec,Fn(Wait));
    HookJump(0xcf0e40,Fn(StartWX));
    HookJump(0xcf0c60,Fn(StopWX));
    HookJump(0xcefe90,Fn(InitWX));
    HookJump(0xcefec0,Fn(EndWX));
    HookJump(0xd088b0,Fn(WXVersion));
    HookJump(0xf03fc8,Fn(FloatState));
    HookJump(0x4ce730,Fn(Symbols));
    HookJump(0x4cf3c0,Fn(Exceptions));
    HookJump(0x5249a0,Fn(DestroyWindows));
    HookJump(0x4ce820,Fn(StopSymbols));
    HookJump(0x4d8690,Fn(StopResources));
    HookJump(0xb81330,Fn(Ticks));
    W(0x18ca790)=1000000;
    *reinterpret_cast<float*>(0x18ca78c)=1.f/1000000.f;
}
} // namespace appcase

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    appcase::Prepare();
    auto result=appcase::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
    console32::FinishCommands();
    return result;
}
