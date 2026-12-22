#include "mauicontrol_native.h"
#include "mauidraglua_fixture.h"
#include "../src/moho/MauiDraggerLua.h"
#include "../src/moho/MauiFrame.h"
#include "../src/moho/MauiFrameInput.h"

namespace mauitest {
using namespace Moho;
struct Native : maui64::State {
    MauiDraggerLua owner{vm.Get()};
    std::shared_ptr<CMauiFrame> frame;
    Native() {
        Run(frameScript);
        frame=std::make_shared<CMauiFrame>(Global("frame"));
        frame->Input().capture=Capture;
    }
    void Trace() { Status(MAUI_GetDragger()!=nullptr,MAUI_DragKey()); }
    void Update(int x,int y,float a,float b) {
        auto* d=MAUI_GetDragger();
        auto* c=dynamic_cast<CMauiLuaDragger*>(d);
        Check(c && c->GetDerivedObjectRef().mObj==c);
        Check(!std::strcmp(c->GetClass()->GetName(),"CMauiLuaDragger"));
        Check(c->GetClass()->mSize==sizeof(*c));
        d->OnMove(x,y);
        MauiEvent e=MAUI_MakePointerEvent();
        e.x=a;e.y=b;
        d->OnMove(e);
        d->OnRelease(e);
    }
    void Drop() {
        ScopedWeakPtr<IMauiDragger> link(MAUI_GetDragger());
        owner.Destroy(dynamic_cast<CMauiLuaDragger*>(link.Get()));
        Check(!link.Get() && !link.mNext);
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    using namespace mauitest;
    int status=Cases<Native>(argc,argv);
    // The original holds a raw replacement across the old OnCancel.
    // Avoid exercising an expired pointer in the original runner.
    Native d;
    d.Run(dragScript);
    d.Run("a.OnCancel=function() m.Destroy(b) end PostDragger(nil,301,a) PostDragger(nil,302,b)");
    Check(!MAUI_GetDragger() && !MAUI_DragKey());
    return status;
}
