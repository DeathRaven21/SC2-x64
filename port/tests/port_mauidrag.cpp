#include "mauicontrol_native.h"
#include "mauidrag_fixture.h"
#include <memory>
#include "../src/moho/MauiDragger.h"

namespace mauitest {
using namespace Moho;
struct Frame : CMauiControl {
    using CMauiControl::CMauiControl;
    void CapturePointer(bool active) override { Capture(active); }
};
struct Drag : IMauiDragger {
    U id;
    explicit Drag(U value):id(value) {}
    void OnCancel() override { Cancel(id); }
};
struct Native : maui64::State {
    Drag a{1},b{2};
    std::unique_ptr<Frame> frame;
    Native() {
        Run("root={}");
        frame=std::make_unique<Frame>(Global("root"));
    }
    void Set(U id,int key,bool capture) {
        auto event=MAUI_MakePointerEvent();
        Check(int(event.type)==0 && event.x==-1 && event.y==-1 && !event.keyCode && event.button==EMJB_None);
        event.keyCode=key;
        MAUI_SetDragger(capture?frame.get():nullptr,id==1?&a:id==2?&b:nullptr,&event);
        auto* p=MAUI_GetDragger();
        Trace(p==&a?1:p==&b?2:0,MAUI_DragKey());
    }
    void Default(int key) {
        auto event=MAUI_MakePointerEvent();
        event.keyCode=key;
        IMauiDragger drag;
        ScopedWeakPtr<IMauiDragger> external(&drag);
        MAUI_SetDragger(nullptr,&drag,&event);
        drag.OnMove(1,2);
        drag.OnMove(event);
        drag.OnRelease(event);
        Check(!external.Get());
        Trace(MAUI_GetDragger()!=nullptr,MAUI_DragKey());
    }
};
} // namespace mauitest

int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }
