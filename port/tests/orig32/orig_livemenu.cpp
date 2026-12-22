#include "frontend_scene.h"
#include "../livemenu_fixture.h"

namespace livemenu {
using frontend32::Word;
using frontend32::Byte;
constexpr U handlers[]{0xc58670,0xc58740,0xc587a0,0xc58800,0xc58860,0xc588c0,0xc58920,0xc58980};
static frontend32::Scene* scene;
static frontend32::Control* controls;
static std::string label;
static U __stdcall Load(const char* alias,const char* name) {
    mainmenu::Load(alias,name);
    return scene->Address();
}
static void __cdecl Shown(U ptr) {
    Check(ptr==scene->Address() && scene->Visible() && scene->Active());
    mainmenu::Transition(true);
}
static void __cdecl Hidden(U ptr) {
    Check(ptr==scene->Address() && !scene->Visible() && scene->Active());
    mainmenu::Transition(false);
}
static void __stdcall Text(U ptr,const stats32::Text* value,U a,U b) {
    Check(!a && !b && ptr==controls[Label].Address());
    label.assign(value->c_str(),value->size);
}
static void __stdcall Listen(U f) { Check(f==0xc58af0);mainmenu::Service("frame",true); }
static void __stdcall Ignore(U f) { Check(f==0xc58af0);mainmenu::Service("frame",false); }
static void __fastcall Main(U self,U,U active) {
    Check(self==0x18f6ae8);
    mainmenu::Service("main",active);
}
static void __fastcall Sound(U owner,U,const stats32::Text* arg) {
    Check(owner==0x18f0c20);
    Back(arg->c_str());
}
struct Original {
    frontend32::Scene panel;
    frontend32::Control items[Count];
    U vt[8]{};
    Original() {
        scene=&panel;
        controls=items;
        frontend32::Prepare();
        frontend32::registration=[](const char* name,U f) {
            for (U i=0;i<8;++i) if (f==handlers[i]) { mainmenu::Add(name,i);return; }
            Check(false);
        };
        frontend32::focus=[](U ptr) {
            Check(ptr==0x18f6020 || ptr==controls[Wheel].Address());
            mainmenu::Service("focus",ptr!=0x18f6020);
        };
        frontend32::refresh=[](U ptr) {
            Check(!Byte(ptr+0x9d) && (ptr==controls[Rankings].Address() || ptr==controls[Market].Address()));
            Refresh(ptr==controls[Rankings].Address()?Rankings:Market);
        };
        frontend32::localize=Lookup;
        for (int i=0;i<Count;++i) items[i].Init(names[i]);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
        vt[7]=P(reinterpret_cast<void*>(Sound));
        Word(0x18f0c20)=P(vt);
        HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Text));
        HookJump(0xb27530,reinterpret_cast<void*>(Listen));
        HookJump(0xb275d0,reinterpret_cast<void*>(Ignore));
        HookJump(0xc59130,reinterpret_cast<void*>(Main));
    }
    ~Original() { Word(0x18ca66c)=Word(0x18ca770)=Word(0x18f0c20)=Word(0x18f6ab4)=0; }
    void Start() {
        Byte(0x18ca540)=trial.Controller();
        Byte(0x18f253c)=Byte(0x18f6ab8)=1;
        Word(0x18f6ab4)=0;
        panel.Reset(trial.Visible(),trial.Active());
        for (int j=0;j<Count;++j) {
            items[j].Flag(0x9d)=items[j].Flag(0x94)=1;
            if (trial.Has(j)) panel.Add(items[j]);
        }
        label.clear();
        Call(0xc583a0);
    }
    void Activate(bool show) { Call(0xc585b0,{},{U(show)}); }
    bool Dispatch(U id) {
        U event[15]{U(trial.Type())};
        event[14]=trial.Button();
        return frontend32::Dispatch(handlers[id],items[Source],event,trial.Arg());
    }
    void Status() {
        U mask=!items[Rankings].Flag(0x9d) | (U(!items[Market].Flag(0x9d))<<1) | (U(!items[Wheel].Flag(0x94))<<2);
        livemenu::Status(Byte(0x18f6ab8),panel.Visible(),Byte(0x18f253c),mask,label);
    }
    void Stop() {
        Byte(0x18f6a98)=trial.i%3==0;
        Call(0xc58af0);
        Check(!Byte(0x18f6a98));
        Call(0xc58540);
    }
};
} // namespace livemenu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return livemenu::Run<livemenu::Original>(argc,argv);
}
