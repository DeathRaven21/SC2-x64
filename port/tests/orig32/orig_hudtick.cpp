#include "frontend_scene.h"
#include "../hudtick_fixture.h"

namespace hudtick {
using frontend32::Word;
using frontend32::Byte;
constexpr U layer=0x18f3aa8;
static U controls[32]{},focus;
static U __thiscall Input(U) { return P(controls); }
static void __cdecl SetFocus(U address) { focus=address; }
template<U Code> static void __cdecl Refresh() { Note(Code); }
template<U Code> static void __stdcall Timed(float step) { Time(Code,step); }
static void __stdcall Lights(float) {}
static void __stdcall DismissDialog(U show) { Check(!show);Byte(0x18cae00)=0;Note(CloseDialog); }
static void __stdcall DismissSaves(U show) { Check(!show);Byte(0x18f7400)=0;Note(CloseSave); }
static void __stdcall SetupOptions(U options) { Check(options==0x18f6d10);Note(InitOptions); }
static void __stdcall DismissOptions(U show) { Check(!show && !Byte(0x18f6d58));Note(CloseOptions); }
template<class T> static void Hook(U address,T call) { HookJump(address,reinterpret_cast<void*>(call)); }
static void Prepare() {
    frontend32::Prepare();
    frontend32::focus=SetFocus;
    Hook(0xbfaac0,Refresh<Research>);
    Hook(0xbe3fa0,Refresh<Top>);
    Hook(0xbeebf0,Timed<Goals>);
    Hook(0xbf6dc0,Timed<Transmission>);
    Hook(0xc051d0,Timed<Reticle>);
    Hook(0xc1ae20,Refresh<Hover>);
    Hook(0xc16bc0,Refresh<Strategic>);
    Hook(0xc89670,Refresh<Movie>);
    Hook(0xbc3de0,Refresh<Commands>);
    Hook(0xc093a0,Timed<Scoreboard>);
    Hook(0xca68d0,Refresh<Summary>);
    Hook(0xc87df0,Timed<Dialog>);
    Hook(0xbc1820,Timed<Chat>);
    Hook(0xbf7a70,Refresh<Replay>);
    Hook(0xc97a20,Lights);
    Hook(0xbf7dd0,Refresh<Toggle>);
    Hook(0xc87f20,DismissDialog);
    Hook(0xa89d30,Refresh<Resume>);
    Hook(0xc283f0,Refresh<Gestures>);
    Hook(0xc8c6b0,DismissSaves);
    Hook(0xc5e3c0,SetupOptions);
    Hook(0xc5edc0,DismissOptions);
}
struct Original {
    Trial t;
    frontend32::Scene tip,options,menu;
    U session[0x570/4]{},methods[32]{},manager=P(methods);
    explicit Original(Trial trial):t(trial) {
        Check(Call(0xbdfa80)==layer);
        Word(0x18ca63c)=t.Session()?P(session):0;
        Byte(P(session)+0x4bc)=t.IsReplay();
        Byte(P(session)+0x4be)=t.Blocked();
        Byte(0x152b8b1)=t.Ended();
        Byte(0x18f4588)=t.ResearchOpen();
        Word(0x18f50a0)=t.HasHover()?P(session):0;
        Word(0x18f7274)=t.HasMovie()?P(session):0;
        Word(0x18f33d0)=t.HasCommands()?P(session):0;
        tip.Reset(t.Visible(),true);
        Word(0x18f4f78)=tip.Address();
        Word(0x18f4f7c)=Bits(t.Fade());
        Word(0x18f4f80)=Bits(.25f);
        Word(0x18f3b30)=t.Pending()?P(session):0;
        Word(0x18f3b50)=Bits(t.Wait());
        Word(0x151e040)=Bits(t.Duration());
        Word(0x18ca5d0)=P(&manager);
        methods[0x38/4]=P(reinterpret_cast<void*>(Input));
        Byte(P(controls)+0x5c)=0;
        focus=0;
        Byte(0x18ca540)=t.Controller();
        Byte(0x18cae00)=t.DialogUp();
        Byte(0x18f3d14)=t.MenuUp();
        Byte(0x18f7400)=t.SavesUp();
        Byte(0x18f6d58)=t.OptionsUp();
        Byte(0x18f6d7c)=t.OptionsReady();
        Byte(0x18f3d15)=t.CanDismiss();
        menu.Reset(true,true);
        options.Reset(t.OptionsVisible(),true);
        Word(0x18f3d10)=menu.Address();
        Word(0x18f6d28)=options.Address();
    }
    void Update() {
        Call(0xbdff80,{0,layer},{Bits(t.Delta())});
        Timers(Word(0x18f3b30)!=0,Word(0x18f3b50),Word(0x18f4f7c),Word(0x18f4f80));
    }
    bool Blocked() { return Call(0xbe0c20)&255; }
    void Clear() {
        Call(0xbe0b00);
        State(focus==layer,Byte(P(controls)+0x5c),menu.Visible(),Byte(0x18f3d14),!Byte(0x18f6d58));
    }
    ~Original() { Call(0x10bfcf0); }
};
} // namespace hudtick

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    hudtick::Prepare();
    return hudtick::Cases<hudtick::Original>(argc,argv);
}
