#include "frontend_scene.h"
#include "../hudlifecycle_fixture.h"

namespace hudlifecycle {
using frontend32::Word;
using frontend32::Byte;
constexpr U layer=0x18f3aa8;
static U exitHook,gameHook,updateHook,tips;
template<char Stage,U ID> static void __cdecl Step() { Notify(Stage,ID); }
template<char Stage> static void __stdcall Option(U owner) {
    Check(owner==0x18f6d10);
    Notify(Stage,Options);
}
static void __stdcall Save(U owner,U all,U apply) {
    Check(owner==0x18f6d10 && all==1 && apply==1);
    Notify('s',Options);
}
static void Focus(U owner) { Check(!owner || owner==layer);Word(0x18f252c)=owner; }
template<U& Slot,U Target,bool Add> static void __stdcall Register(U handler) {
    Check(handler==Target);
    if (!Add) Check(Slot==Target);
    Slot=Add?Target:0;
}
static void Bind(const char* name,U handler) {
    if (!std::strcmp(name,"ShowToolTip")) { Check(handler==0xbe0950);tips|=1; }
    else { Check(!std::strcmp(name,"HideToolTip") && handler==0xbe0a30);tips|=2; }
}
static void __fastcall Drop(U,const char* name) {
    if (!std::strcmp(name,"ShowToolTip")) tips&=~1u;
    else if (!std::strcmp(name,"HideToolTip")) tips&=~2u;
    else if (!std::strcmp(name,"CloseRequest")) Notify('-',Tip);
    else Check(!std::strcmp(name,"Close") || !std::strcmp(name,"GroupsJoystickButtonHandler"));
}
static void __stdcall Remove(const char* alias) {
    if (!std::strcmp(alias,"cursor")) Notify('-',Reticle);
    else if (!std::strcmp(alias,"hover_box")) Notify('-',Hover);
    else if (!std::strcmp(alias,"group_selection")) Notify('-',Groups);
    else if (!*alias) Notify('-',Custom);
    else Check(!std::strcmp(alias,"hud_tip") && !Byte(0x18ca540));
}
static void __cdecl Finish() { Byte(0x18f2570)=0; }
static void __stdcall Release(U head) { Check(head==Word(0x18f2594)); }
static void __cdecl Clear() {}
template<class T> static void Hook(U code,T fn) { HookJump(code,reinterpret_cast<void*>(fn)); }
static void Prepare() {
    frontend32::Prepare();
    frontend32::focus=Focus;
    frontend32::registration=Bind;
    Hook(0xb27250,Drop);
    Hook(0xb26c20,Remove);
    Hook(0xb27da0,Finish);
    Hook(0xb2bd00,Release);
    Hook(0xb28200,Clear);
    Hook(0xaf03d0,Register<exitHook,0xbdfa40,true>);
    Hook(0xaf0410,Register<exitHook,0xbdfa40,false>);
    Hook(0xaf0580,Register<gameHook,0xbdfa70,true>);
    Hook(0xaf05c0,Register<gameHook,0xbdfa70,false>);
    Hook(0xb273f0,Register<updateHook,0xbdff60,true>);
    Hook(0xb27490,Register<updateHook,0xbdff60,false>);
    Hook(0xc16590,Step<'+',Strategic>);Hook(0xc16980,Step<'-',Strategic>);
    Hook(0xbd0410,Step<'+',Construction>);Hook(0xbd09f0,Step<'-',Construction>);
    Hook(0xbe52b0,Step<'+',Selection>);Hook(0xbe5980,Step<'-',Selection>);
    Hook(0xbe3880,Step<'+',Top>);Hook(0xbe3eb0,Step<'-',Top>);
    Hook(0xbf88b0,Step<'+',Research>);Hook(0xbfa710,Step<'-',Research>);
    Hook(0xc1a040,Step<'+',Hover>);Hook(0xbc2e50,Step<'+',Commands>);
    Hook(0xbc3b50,Step<'-',Commands>);Hook(0xbe3040,Step<'+',Groups>);
    Hook(0xc19040,Step<'+',Tip>);Hook(0xc046b0,Step<'+',Reticle>);
    Hook(0xbf62d0,Step<'+',Transmission>);Hook(0xbf7000,Step<'-',Transmission>);
    Hook(0xbecbd0,Step<'+',Objectives>);Hook(0xbed810,Step<'-',Objectives>);
    Hook(0xc07b50,Step<'+',Scoreboard>);Hook(0xc08c00,Step<'-',Scoreboard>);
    Hook(0xbe92f0,Step<'+',Idle>);Hook(0xbe9820,Step<'-',Idle>);
    Hook(0xbe1b20,Step<'+',Menu>);Hook(0xbe1c80,Step<'-',Menu>);
    Hook(0xc89300,Step<'+',Movie>);Hook(0xc89400,Step<'-',Movie>);
    Hook(0xbbcc90,Step<'+',Campaign>);Hook(0xbbcdc0,Step<'-',Campaign>);
    Hook(0xbc1440,Step<'+',Chat>);Hook(0xbc1630,Step<'-',Chat>);
    Hook(0xc5e3c0,Option<'+'>);Hook(0xc5ebf0,Step<'-',Options>);
    Hook(0xc8c4c0,Step<'+',Saves>);Hook(0xc8c640,Step<'-',Saves>);
    Hook(0xbebcb0,Step<'+',Challenge>);Hook(0xca5ef0,Step<'-',Summary>);
    Hook(0xc89d60,Step<'+',ReplayMenu>);Hook(0xc89e20,Step<'-',ReplayMenu>);
    Hook(0xbf7880,Step<'+',Replay>);Hook(0xbf79c0,Step<'-',Replay>);
    Hook(0xc87b50,Step<'+',Dialog>);Hook(0xc87d80,Step<'-',Dialog>);
    Hook(0xc5ef90,Option<'r'>);Hook(0xc61bf0,Save);
    Hook(0xbd0d40,Step<'r',Construction>);Hook(0xbfaa30,Step<'r',Research>);
    Hook(0xbe9950,Step<'r',Idle>);Hook(0xbc3ed0,Step<'r',Commands>);
}
struct Original {
    Trial t;
    U sentinel[4]{},session[0x570/4]{},armies[4]{},army[0x264/4]{};
    explicit Original(Trial trial):t(trial) {
        Check(Call(0xbdfa80)==layer && Call(0xbdf350)==0x18f3a08);
        Byte(0x18f3b2c)=t.Loaded();
        Word(0x18f2594)=P(sentinel);
        sentinel[1]=P(sentinel);
        Word(0x18ca63c)=t.Session()?P(session):0;
        Byte(0x18ca540)=t.Controller();
        session[0x4c0/4]=U(t.Focus());
        session[0x408/4]=P(armies);
        if (t.HasArmy() && t.Focus()>=0) armies[t.Focus()]=P(army);
        army[0x160/4]=t.Color();
        Byte(0x18f7490)=0;
        Word(0x18f7494)=Word(0x18f7498)=0;
        Word(0x18f24c8)=P(reinterpret_cast<void*>(Input));
    }
    void Initialize() {
        Call(0xbdfc00,{0,layer});
        Check(exitHook && gameHook && tips==3 && Word(0x18ca640)==0xbe0b00 && Word(0x18ca644)==0xbe0c20);
        Check(Word(0x18ca66c)==0xbe0c70 && Word(0x18ca770)==0xbe0cb0);
    }
    void Research() { Check(Call(0xbe1260)==1); }
    void Activate() { Call(0xbdfd10); }
    void Refresh() { if (updateHook) Call(updateHook); }
    void Inspect() {
        Check(Word(0x18f7494)==Word(0x18f7498));
        State(Word(0x18f252c)==layer,gameHook!=0,Word(0x18f2530)==layer,
              Byte(0x18f2570),Byte(0x18f3b2c),tips!=0,Word(0x18f7498));
    }
    void Shutdown() {
        if (t.ResearchOnly()) Check(Call(0xbe13a0)==1);
        else {
            Byte(0x18f3b25)=Byte(0x18f25ac)=1;
            Call(0xbdfda0);
            Check(!Byte(0x18f3b25) && !Byte(0x18f25ac) && !Word(0x18ca66c) && !Word(0x18ca770));
        }
        Check(!exitHook && !gameHook && !tips && !updateHook);
    }
    ~Original() {
        Call(0x10bfc90);
        Call(0x10bfcf0);
        Word(0x18ca63c)=0;
        Word(0x18f2594)=0;
    }
};
} // namespace hudlifecycle

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    hudlifecycle::Prepare();
    return hudlifecycle::Run<hudlifecycle::Original>(argc,argv);
}
