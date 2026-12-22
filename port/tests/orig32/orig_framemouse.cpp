#include "maui_frame.h"
#include "maui_mouse.h"
#include "../framemouse_fixture.h"

namespace mauitest {
struct Original : FrameRoot {
    mousepick::Layers layers;
    U sceneMethods[13]{},sessionMethods[17]{},session[20]{},window[0x10c/4]{},windowMethods[97]{};
    U dragMethods[5]{},drag[2]{},label=0;
    bool tracking=false;
    int x=0,y=0;
    static inline Original* host;
    int ControlId(U item) {
        Check(!item || item==RootPtr() || item==label);
        return item==RootPtr()?1:item==label?2:0;
    }
    static void Trace(int id,U* e) {
        TraceMouse(id,e[0],e[2],e[3],e[4],e[5],e[6],e[8],host->ControlId(e[9]));
    }
    static bool __thiscall Scene(void* self,U* e) {
        Trace(host->layers.Id(P(self)),e);
        return true;
    }
    static void __thiscall Move(void*,U* e) { Trace(-2,e); }
    static void __thiscall Release(void*,U* e) { Trace(-3,e); }
    static void __thiscall Cancel(void*) { std::printf("cancel "); }
    static void __thiscall Lose(void*) { std::printf("lose "); }
    static void __thiscall Change(void*) { std::printf("change "); }
    static void __thiscall Screen(void*,int* x,int* y) { Convert(*x,*y); }
    static bool __thiscall Track(void*) { return host->tracking; }
    static void __thiscall Motion(void*,float x,float y) { std::printf("move %x,%x ",Bits(x),Bits(y)); }
    static float* __thiscall Position(void*,float* p) { p[0]=host->x+.75f;p[1]=host->y-.25f;return p; }
    void Setup() {
        host=this;
        label=Call(0x983d70,{0,RootPtr(),RootPtr()});
        Check(label && Call(0x9b6be0,{input})==RootPtr());
        HookJump(0xb11c10,reinterpret_cast<void*>(Scene));
        sceneMethods[10]=P(reinterpret_cast<void*>(Lose));
        sceneMethods[12]=P(reinterpret_cast<void*>(Change));
        for (U i=0;i<mousepick::count*mousepick::perLayer;++i)
            Word(layers.Element(i))=P(sceneMethods);
        Word(0x18f252c)=layers.Element(1);
        Word(Word(0x18f252c)+0x54)=2;
        Check(Call(0x9b6b90)==layers.Element(1) && Call(0x9b6bd0,{layers.Element(1)})==2);
        Word(0x18f252c)=0;
        sessionMethods[3]=P(reinterpret_cast<void*>(Track));
        sessionMethods[15]=P(reinterpret_cast<void*>(Motion));
        sessionMethods[16]=P(reinterpret_cast<void*>(Position));
        session[0]=P(sessionMethods);
        session[12]=P(vm.wrapper);
        Word(0x18ca5d0)=P(session);
        windowMethods[96]=P(reinterpret_cast<void*>(Screen));
        window[0]=P(windowMethods);
        window[0x108/4]=4321;
        dragMethods[2]=P(reinterpret_cast<void*>(Move));
        dragMethods[3]=P(reinterpret_cast<void*>(Release));
        dragMethods[4]=P(reinterpret_cast<void*>(Cancel));
        drag[0]=P(dragMethods);
    }
    void Submit(MouseCase t,mousepick::Sample sample) {
        tracking=t.Track();
        x=sample.x;y=sample.y;
        Word(input+0x2c)=t.HasWindow()?P(window):0;
        Byte(0x18f25ac)=t.Disabled();
        Word(0x18f25b0)=t.WrongRoot()?0:RootPtr();
        Word(0x18f2568)=t.SceneRelease()?layers.Element(1):0;
        Check(Call(0x9b6ba0)==Word(0x18f2568) && Call(0x9b6bc0)==Word(0x18f25b0));
        if (t.SceneKeyboard()) Call(0xb12160,{0,layers.Element(2)},{1});
        if (t.Keyboard()) Call(0x9a58d0,{},{label,1});
        if (t.Capture() || t.Expired()) Call(0x9b6c00,{},{t.Expired()?0:label});
        if (t.Hold() && t.HasWindow()) Call(0x9b7070,{},{input,1});
        if (t.Drag()) {
            U event[15]{};
            event[6]=t.DragKey();
            Call(0x98d580,{0,0,0,0,P(drag),0},{P(event)});
        }
        mousepick::Mouse m(sample);
        Call(0x9b70e0,{0,input},{P(m.data)});
        if (t.Refresh()) Call(0x9b6dc0);
        std::printf("%d %d %d %d ",m.Skipped(),ControlId(Call(0x9b70c0)),layers.Id(Call(0x9b70d0)),Byte(0x18ca545));
        Call(0x98d580,{},{0});
        Call(0x9b6da0);
        Call(0x9a58d0,{},{0,1});
        Call(0xb12190,{0,layers.Element(2)});
    }
    ~Original() {
        Word(0x18f25b0)=Word(0x18f2568)=Word(0x18ca5d0)=0;
        Byte(0x18f25ac)=0;
        host=nullptr;
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace mauitest;
    PrepareFrame();
    Call(0x1087420);
    Call(0x1087430);
    int result=FrameMouseCases<Original>(argc,argv);
    Call(0x10b9d70);
    Call(0x10b9d40);
    FinishFrame();
    return result;
}
