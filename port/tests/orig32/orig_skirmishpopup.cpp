#include "frontend_scene.h"
#include "gsm_game.h"
#include "../skirmishpopup_fixture.h"

namespace skirmishpopup {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7108;
static frontend32::Scene* panel;
static frontend32::Control* controls;
static U methods[8]{};
static U IdOf(U p) {
    if (!p) return Count;
    for (U j=0;j<Count;++j) if (controls[j].Address()==p) return j;
    Check(false);
    return Count;
}
static U __stdcall Load(const char* alias,const char* name) {
    mainmenu::Load(alias,name);
    return panel->Address();
}
static void __cdecl Shown(U p) { Check(p==panel->Address());mainmenu::Transition(true); }
static void __cdecl Hidden(U p) { Check(p==panel->Address());mainmenu::Transition(false); }
static void __fastcall Sound(U p,U,const Text* path) { Check(p==0x18f0c20);Play(path->c_str()); }
static void __fastcall Step(unsigned char reverse) { Cycle(reverse); }
static void __cdecl Draw() { Display(Word(self+4),Word(self+0x18),Byte(self+0xb6)); }
static void __stdcall RemoveAI(U p,U seat,U value) {
    Check(p==0x18f7000 && !value);
    RemoveSeat(seat);
}
struct Player { U words[41]; };
static void __stdcall Send(U p,Player player) {
    Check(p==0x18f7000);
    Apply(player.words[4],Byte(P(&player)+0x28),Byte(P(&player)+0x2a));
    Call(0xa7c6f0,{},{P(&player)});
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::registration=[](const char* name,U fn) {
        Check(fn==0xc87970 || fn==0xc87810);
        mainmenu::Add(name,fn==0xc87970?0:1);
    };
    frontend32::focus=[](U p) { Word(0x18f252c)=p;Focus(IdOf(p)); };
    frontend32::refresh=[](U p) { Refresh(IdOf(p),Word(p+0x98)); };
    methods[7]=P(reinterpret_cast<void*>(Sound));
    Word(0x18f0c20)=P(methods);
    Word(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
    Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xc86030,reinterpret_cast<void*>(Draw));
    HookJump(0xc872c0,reinterpret_cast<void*>(Step));
    HookJump(0xc787d0,reinterpret_cast<void*>(RemoveAI));
    HookJump(0xc75710,reinterpret_cast<void*>(Send));
}
struct Original {
    frontend32::Scene scene;
    frontend32::Control items[Count];
    U nodes[4],settings[4][24]{};
    Original() {
        Check(Call(0xc85cb0)==self && !Word(self+4) && !Byte(self+0xb4) &&
              !Byte(self+0xb5) && !Byte(self+0xb6));
        panel=&scene;
        controls=items;
        scene.Reset(trial.Visible(),trial.Active());
        items[Group].data[10]=P(nodes);
        items[Group].data[11]=items[Group].data[12]=P(nodes+4);
        for (U j=0;j<Count;++j) {
            auto& w=items[j];
            w.Init(Name(j).c_str());
            w.Flag(0x78)=trial.ControlVisible(j);
            if (j<Left) {
                nodes[j]=w.Address();
                w.data[16]=items[Group].Address();
                w.data[21]=7;
                w.data[18]=P(settings[j]);
                settings[j][23]=j;
                w.data[2]=10;w.data[3]=110;w.data[4]=20*j;w.data[5]=20*j+18;
                w.data[0x98/4]=trial.InitialState(j);
            }
            if (trial.Has(j)) scene.Add(w);
        }
        Word(0x18f252c)=trial.InitialFocus()?items[Previous].Address():0;
        Byte(0x18ca540)=trial.Controller();
    }
    void Initialize() { Call(0xc85d70,{0,0,0,0,self}); }
    void Activate(bool on) { Call(0xc85e80,{0,self},{U(on)}); }
    void Open() {
        gsmplayer::Record player;
        U p=P(&player);
        Word(p+0x10)=trial.Index();
        Byte(p+0x28)=trial.Slot();
        Byte(p+0x2a)=trial.Human();
        Call(0xc85fe0,{trial.Mode()},{p,trial.Added()});
    }
    void Select(U row) { Call(0xc87050,{0,0,0,0,0,items[row].Address()}); }
    void Motion(int type,int axis,int x,int y,int dx,int dy) {
        U event[15]{U(type)};
        event[10]=axis;
        event[11]=(U(x)&65535)|(U(y)<<16);
        event[12]=(U(dx)&65535)|(U(dy)<<16);
        Check(frontend32::Dispatch(0xc87970,items[Group],event,""));
    }
    bool Button(int type,U key) {
        U event[15]{U(type)};
        event[14]=key;
        return frontend32::Dispatch(0xc87810,items[Group],event,"player button action");
    }
    void CancelAdded() { Call(0xc85fb0); }
    void Dump() {
        U mask=0;
        for (U j=0;j<Count;++j) if (items[j].Flag(0x78)) mask|=1u<<j;
        State(Byte(self+0xb4),Byte(self+0xb5),scene.Visible(),IdOf(Word(self+0xac)),IdOf(Word(self+0xb0)),mask);
    }
    void Shutdown() { Call(0xc85e40);Check(!Byte(self+0xb4)); }
    ~Original() { Call(0xc85d30); }
};
} // namespace skirmishpopup
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmishpopup::Prepare();
    return skirmishpopup::Run<skirmishpopup::Original>(argc,argv);
}
