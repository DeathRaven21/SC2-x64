#include "mauicontrol_native.h"
#include "cameradrag_fixture.h"
#include "../src/moho/CameraDragger.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/IndicatorConsole.h"
#include "../src/moho/WorldViewSettings.h"

namespace mauitest {
using namespace Moho;
struct View : CMauiControl {
    using CMauiControl::CMauiControl;
    bool HitTest(float x,float y) override { return Hit(x,y); }
};
struct Native : maui64::State {
    std::unique_ptr<View> view;
    CameraImpl camera{512,512};
    CameraList cameras;
    WorldPointer pointer;
    WorldPointer::Point input;
    WorldCursor cursor;
    std::string target;
    std::unique_ptr<IMauiDragger> drag;
    ScopedWeakPtr<IMauiDragger> link;
    bool dirty=false,visible=true,session=false;
    Native() {
        Run("window={}");
        view=std::make_unique<View>(Global("window"));
        cameras.Add(camera);
        // Exercise the unmodified camera path once in addition to the
        // captured member-call arguments used by the paired fixtures.
        WorldViewSettings::disableCursorFixing=true;
        camera.SetViewport({0,0},{512,512});
        camera.View().inverseView.row[0][0]=1;
        camera.View().inverseView.row[0][1]=camera.View().inverseView.row[0][2]=0;
        camera.View().inverseView.row[1][0]=camera.View().inverseView.row[1][1]=0;
        camera.View().inverseView.row[1][2]=1;
        camera.distance=256;
        camera.strength=1;
        camera.controls.keyPanSpeed=3;
        camera.goal={110,5,85};
        {
            CameraDragger direct(pointer,*view,camera,{100,90});
            MauiEvent e;
            e.x=120;e.y=60;
            direct.OnMove(e);
            Check(camera.pad.scrolled && camera.goal.x==100 && camera.goal.z==70);
        }
        pointer.read=[&]() { return input; };
        pointer.move=[](WorldPointer::Point p) { Pointer(p.x,p.y); };
        pointer.visible=[&](bool v) { if (visible!=v) { visible=v;dirty=true; } };
        pointer.window=[](unsigned head) {
            int p[4];
            Window(head,p);
            return gpg::Rect2i{p[0],p[1],p[2],p[3]};
        };
    }
    void Begin(const DragPlan& p) {
        WorldViewSettings::disableCursorFixing=p.absolute;
        WorldViewSettings::autoResetPivot=p.autoReset;
        draw::defaultIndicators.freeCamera=p.freeCamera;
        pointer.active=false;
        pointer.saved=pointer.center=pointer.delta={};
        pointer.secondary=p.second;
        input={p.startX,p.startY};
        dirty=false;visible=true;
        view->mLeft.Set(p.left);view->mTop.Set(p.top);
        view->mWidth.Set(p.width);view->mHeight.Set(p.height);
        camera.StartOrbit();
        auto scroll=[](draw::Point2 d,bool key) { Scroll(d.x,d.y,key); };
        drag=std::make_unique<CameraDragger>(pointer,*view,camera,draw::Point2{p.X(0),p.Y(0)},scroll);
        link.Set(drag.get());
        pointer.Capture(view.get(),true);
    }
    void Step(int x,int y,bool show) {
        if (show) visible=true;
        input={x,y};
        pointer.Update();
    }
    void Move(float x,float y) {
        MauiEvent event;
        event.x=x;event.y=y;
        drag->OnMove(event);
    }
    void Show() {
        ShowPointer(pointer.active,pointer.delta.x,pointer.delta.y,pointer.center.x,pointer.center.y,
              dirty,visible,camera.resetting);
        dirty=false;
    }
    void End(U mode) {
        if (!mode) drag->OnCancel();
        if (mode==1) drag->OnRelease(MauiEvent{});
        if (mode!=2) Check(!link.Get());
        drag.reset();
        Check(!link.Get());
    }
    void Mini(const DragPlan& p) {
        target=p.Name();
        cursor.feedback={7.25f,-11.75f,0};
        camera.FocusPosition({2,3,4},0);
        drag=std::make_unique<CMiniMapDragger>(target,*view,cameras,
            [&]() { return session?&cursor:nullptr; });
        link.Set(drag.get());
    }
    void FocusAt(float x,float y,U mask,U step) {
        session=mask&1;
        cursor.valid=mask&2;
        camera.tracking.name=mask&4?target:"unrelated";
        cursor.position={float(step)+.5f,float(step)-12.f,float(step*10)};
        Move(x,y);
        const auto& p=camera.Focus();
        Focus(p.x,p.y,p.z,cursor.feedback.x,cursor.feedback.y);
    }
    void Close(U mode) { End(mode); }
};
} // namespace mauitest

int main(int argc,char** argv) { return mauitest::DragCases<mauitest::Native>(argc,argv); }
