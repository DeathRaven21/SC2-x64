#include "frontend_scene.h"
#include "../hudcontrols_fixture.h"

namespace hudcontrols {
using frontend32::Control;
using bvser32::Word;
static Control* controls;
static void Refreshed(U p) {
    for (int i=0;i<6;++i)
        if (controls[i].Address()==p) { Refresh(i,controls[i].Flag(0x9d));return; }
    Need(false);
}
static void __stdcall LabelChanged(U p,const stats32::Text* text,U a,U b) {
    Need(!a && !b && p==controls[Label].Address());
    LabelText(std::string(text->c_str(),text->size));
}
static void __stdcall FireOrder(U mode) { Sent(mode); }

struct Original {
    frontend32::Scene scene;
    Control items[Count];
    U event[16]{};
    explicit Original(Trial t) {
        controls=items;
        scene.Reset(true,true);
        for (int i=0;i<Count;++i) {
            auto& item=items[i];
            item.Init(names[i]);
            item.Flag(0x78)=item.Flag(0x9d)=t.State(i);
            if (t.Present(i)) scene.Add(item);
        }
        Word(0x18f33d0)=scene.Address();
        Word(0x18f33dc)=t.Present(First)?items[First].Address():0;
        Word(0x18f33e0)=t.Present(Second)?items[Second].Address():0;
    }
    ~Original() {
        Word(0x18f33d0)=Word(0x18f33dc)=Word(0x18f33e0)=0;
    }
    void SetCommon(U caps) {
        Word(0x18f3414)=caps;
        Call(0xbc4200);
    }
    void Show(const char* key) { Need(frontend32::Dispatch(0xbced40,items[Move],event,key)); }
    void Toggle(U button) {
        event[6]=button;
        Need(frontend32::Dispatch(0xbcea70,items[Fire],event,""));
    }
    void Choose(U button,const char* key) {
        event[6]=button;
        Need(frontend32::Dispatch(0xbce960,items[Fire],event,key));
    }
    void Hide(bool source) {
        Need(frontend32::Dispatch(0xbcee30,items[Move],event,""));
        Need((Call(0xbcecb0,{},{source?items[Move].Address():0,P(event),0,0,0,0,0,0,15})&255)==1);
    }
    void Report() {
        U bits=0;
        for (int i=0;i<Count;++i) bits|=U(items[i].Flag(i<6?0x9d:0x78))<<i;
        std::printf(" %03x",bits);
    }
};
} // namespace hudcontrols
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace hudcontrols;
    frontend32::Prepare();
    frontend32::refresh=Refreshed;
    frontend32::localize=Localize;
    HookJump(0xb1b3d0,reinterpret_cast<void*>(LabelChanged));
    HookJump(0xbcbc80,reinterpret_cast<void*>(FireOrder));
    return Run<Original>(argc,argv);
}
