#include "classic_locale.h"
#include "gameapplicationstats.h"
#include "../gameapplicationframe_fixture.h"

namespace appframe {
using bvser32::Word;
static U windowTable[94],window=P(windowTable),loopTable[18],loop=P(loopTable);
static U uiTable[8],ui=P(uiTable),graphicsTable[6],graphics=P(graphicsTable);
static U driverTable[11],driver=P(driverTable),sessionTable[4],player[0x480/4];
static auto& Byte(U a) { return *reinterpret_cast<unsigned char*>(a); }
static void __cdecl BeginProfile() {}
static void __stdcall EndProfile(U) {}
static U Stub() { return 214; }
static void __stdcall Dispatch(U key) { Check(key==214);Trace('D'); }
static void __stdcall Lock(U) {}
static double SampleTime() { return Elapsed()*.001; }
static U __thiscall Event(U self) { Check(self==P(&driver));return 13; }
static void __thiscall Remove(U self,U key) { Check(self==214 && key==13);Trace('-'); }
static void __stdcall Add(U self,U key) { Check(self==214 && key==13);Trace('+'); }
static void FilePoll() { Trace('F'); }
static void __thiscall ExitFrame(U self) { Check(self==P(&loop));Trace('E'); }
static void __stdcall Advance(U self,float fraction,float seconds) { Check(self==214);Cameras(fraction,seconds); }
static void __stdcall Joystick(float dt) { Seconds('j',dt); }
static void __thiscall Tasks(U self) { Check(self==214);Trace('T'); }
static void __thiscall UpdateUI(U self,float dt) { Check(self==P(&ui));Seconds('u',dt); }
static void __stdcall Scenes(float dt) { Seconds('s',dt); }
static void __thiscall Hud(U self,float dt) { Check(self==0x18f3aa8);Seconds('h',dt); }
static void __thiscall Session(U self,float fraction) { Check(self==0x18f0c20);Seconds('f',fraction); }
static void __thiscall Mixer(U self,float dt) { Check(self==214);Seconds('m',dt); }
static void __stdcall Poll(float dt) { Seconds('n',dt); }
static U __thiscall Window(U self) { Check(self==P(&window));return 17; }
static U __stdcall Iconic(U key) { Check(key==17);return Hidden(); }
static float __vectorcall Pending() { return Delay(); }
static U Renderer() { return P(&graphics); }
static void __thiscall Render(U self) { Check(self==P(&graphics));Trace('R'); }
static void Commands() { Trace('A'); }
static void Mute(U value) { Flag('M',value&255); }
static void __thiscall Pause(U self,U value) { Check(self==P(&ui));Flag('p',value&255); }
static void Movies() { Trace('V'); }
template<class T> static U Address(T fn) { return P(reinterpret_cast<void*>(fn)); }
struct Original {
    U owner[0x98/4]{};
    const char* args[3]{};
    Original() {
        SetImport(0x10c5488,reinterpret_cast<void*>(Lock));
        SetImport(0x10c5484,reinterpret_cast<void*>(Lock));
        SetImport(0x10c5860,reinterpret_cast<void*>(Iconic));
        HookJump(0x5190e0,reinterpret_cast<void*>(BeginProfile));
        HookJump(0x5191a0,reinterpret_cast<void*>(EndProfile));
        HookJump(0x9a31b0,reinterpret_cast<void*>(Stub));
        HookJump(0x9a4420,reinterpret_cast<void*>(Dispatch));
        HookJump(0x9a3930,reinterpret_cast<void*>(Joystick));
        HookJump(0x4cfbb0,reinterpret_cast<void*>(SampleTime));
        HookJump(0x482800,reinterpret_cast<void*>(Elapsed));
        HookJump(0xb81330,reinterpret_cast<void*>(Now));
        HookJump(0x5234a0,reinterpret_cast<void*>(Stub));
        HookJump(0x4188a0,reinterpret_cast<void*>(Remove));
        HookJump(0x418730,reinterpret_cast<void*>(Add));
        HookJump(0x5235e0,reinterpret_cast<void*>(Wake));
        HookJump(0x47f0b0,reinterpret_cast<void*>(FilePoll));
        HookJump(0xa82280,reinterpret_cast<void*>(World));
        HookJump(0x9c12a0,reinterpret_cast<void*>(Stub));
        HookJump(0x9c1260,reinterpret_cast<void*>(Advance));
        HookJump(0x408ec0,reinterpret_cast<void*>(Tasks));
        HookJump(0xb26500,reinterpret_cast<void*>(Scenes));
        HookJump(0xbdff80,reinterpret_cast<void*>(Hud));
        HookJump(0x50fd20,reinterpret_cast<void*>(Stub));
        HookJump(0x511150,reinterpret_cast<void*>(Mixer));
        HookJump(0xaef0f0,reinterpret_cast<void*>(Poll));
        HookJump(0xa8cce0,reinterpret_cast<void*>(Pending));
        HookJump(0x4332a0,reinterpret_cast<void*>(Renderer));
        HookJump(0xc9a520,reinterpret_cast<void*>(Commands));
        HookJump(0x512090,reinterpret_cast<void*>(Mute));
        HookJump(0xb270c0,reinterpret_cast<void*>(Movies));
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        windowTable[93]=Address(Window);
        driverTable[10]=Address(Event);
        loopTable[17]=Address(ExitFrame);
        uiTable[5]=Address(UpdateUI);
        uiTable[7]=Address(Pause);
        graphicsTable[5]=Address(Render);
        sessionTable[3]=Address(Session);
        Word(0x18ca4d8)=P(&window);
        Word(0x18f0c20)=P(sessionTable);
        Word(0x157841c)=P(&loop);
        Word(0x18c98f4)=Word(0x18ca490)=214;
        Byte(0x18ca781)=1;
    }
    void Begin(int argc,const char* const* argv) {
        for (int i=0;i<argc;++i) args[i]=argv[i];
        Word(0x16875a0)=U(argc);
        Word(0x16875a4)=P(args);
        std::memset(owner,0,sizeof(owner));
        Byte(P(owner)+0x54)=1;
        auto start=Now();
        std::memcpy(owner+0x58/4,&start,sizeof(start));
    }
    void Frame() {
        Byte(0x18ca540)=Input();
        Byte(0x18cad4b)=Sample();
        Word(0x18c98ac)=Recording();
        Word(0x15268e4)=Bits(Rate());
        Word(0x151dc24)=Bits(Minimum());
        Word(0x18ca5d0)=UI()?P(&ui):0;
        Word(0x18ca63c)=Player()?P(player):0;
        Word(0x18f0698)=Driver()?P(&driver):0;
        player[0x474/4]=U(Tick());
        player[0x47c/4]=Bits(Fraction());
        auto heap=Totals();
        for (U i=0;i<5;++i) Word(0x18ca7b0+4*i)=heap[i];
        appstats::Select(appstats::Regions(trial));
        Call(0xc9e030,{0,P(owner)});
        Check(appstats::offset==((Sample() && Elapsed()>3000)?0x80000000u:0u));
        U n=(owner[0x8c/4]+10-owner[0x88/4])%10;
        U median=n?CallSSE(0xca29e0,{0,P(owner)+0x60}):0;
        State(Byte(P(owner)+0x48),Byte(P(owner)+0x49),Byte(P(owner)+0x54),
              owner[0x58/4],owner[0x5c/4],n,median,int(Word(0x18c98b4)),Word(0x18c98b0),Word(0x18ca58c));
    }
    void Dump(U index) { appstats::Dump(index); }
};
} // namespace appframe
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    appstats::Prepare();
    return appframe::Run<appframe::Original>(argc,argv);
}
