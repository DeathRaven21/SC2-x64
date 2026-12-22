#include "frontend_scene.h"
#include "script_state.h"
#include "../constructactive_fixture.h"

namespace constructactive {
using frontend32::Word;
using frontend32::Byte;
static U panel,radial,window;
static bool miniHidden;
static void __cdecl Show(U p) { Transition(p==panel?0:1,true); }
static void __cdecl Hide(U p) { Transition(p==panel?0:1,false); }
static void FocusControl(U p) { Check(p==radial || p==0x18f3aa8);Focus(p==radial?0:1); }
static void __cdecl HideGestures() { Gesture(false); }
static void __cdecl ShowGestures() { Gesture(true); }
static U __fastcall Window(U) { return window; }
static void __fastcall Select(U,U,U show) { Selection(Byte(window+0x5c),show); }
static void __fastcall SetHidden(U,U,U hide) { miniHidden=hide!=0; }
static U __fastcall IsHidden(U) { return miniHidden; }

static void Prepare() {
    frontend32::Prepare();
    frontend32::focus=FocusControl;
    HookJump(0xc28290,reinterpret_cast<void*>(HideGestures));
    HookJump(0xc283f0,reinterpret_cast<void*>(ShowGestures));
    HookJump(0xbe59d0,reinterpret_cast<void*>(Select));
    Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
    Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
}
struct Original {
    script32::State vm;
    frontend32::Scene scene,hud,other;
    frontend32::Control items[Count];
    U client[16]{},methods[15]{},display[24]{},owner[44]{},session[0x564/4]{};
    U mini[11]{},viewMethods[9]{};
    explicit Original(Trial t) {
        Check(!vm.Run(init));
        scene.Reset(t.Visible(),t.Active());
        other.Reset(t.Extra(),t.Active());
        hud.Reset(true,true);
        for (unsigned i=0;i<Count;++i) {
            auto& c=items[i];
            c.Init(names[i]);
            c.Flag(0x78)=i!=Rotate || t.Rotation();
            if (i<Rotate) scene.Add(c);
            else if (i==Rotate?t.WithRotate():t.Background()) hud.Add(c);
        }
        panel=scene.Address();
        radial=items[Radial].Address();
        window=P(display);
        display[0x5c/4]=1;
        client[0]=P(methods);
        methods[0x38/4]=P(reinterpret_cast<void*>(Window));
        client[0x30/4]=P(vm.wrapper);
        mini[0x28/4]=P(viewMethods);
        viewMethods[7]=P(reinterpret_cast<void*>(SetHidden));
        viewMethods[8]=P(reinterpret_cast<void*>(IsHidden));
        Word(0x18ca5d0)=P(client);
        Word(0x18ca63c)=P(session);
        Word(0x18f3d98)=hud.Address();
        Word(0x18f3dac)=P(mini);
        Word(0x18f50a0)=t.Secondary()?other.Address():0;
        Byte(0x18f50a4)=t.Extra();
        Byte(0x18f50a5)=1;
        Byte(0x18ca540)=t.Pad();
        if (t.Present()) owner[0]=panel;
    }
    void Map(bool show) {
        Call(0xbe4b00,{},{U(show)});
        std::printf(" m%u%u%u",items[Maximized].Flag(0x78),items[Minimized].Flag(0x78),Call(0xbe4b70)&255);
    }
    void Activate(bool show,bool hidden) {
        Byte(P(session)+0x560)=hidden;
        Call(0xbd0ad0,{0,0,0,0,0,P(owner)},{U(show)});
        Status(scene.Visible(),Byte(P(owner)+5),other.Visible(),Byte(0x18f50a4),Byte(0x18f50a5),
               Byte(P(owner)+0x8c),Byte(P(owner)+0x8d),Call(0xbe4bc0)&255,
               items[Repeat].Flag(0x78),items[Pause].Flag(0x78),Byte(window+0x5c));
    }
    void Verify(unsigned n) {
        Check(!vm.Top() && !vm.Run(("assert(resets=="+std::to_string(n)+")").c_str()));
        Word(0x18ca5d0)=Word(0x18ca63c)=Word(0x18f3d98)=Word(0x18f3dac)=Word(0x18f50a0)=0;
    }
};
} // namespace constructactive

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    constructactive::Prepare();
    return constructactive::Run<constructactive::Original>(argc,argv);
}
