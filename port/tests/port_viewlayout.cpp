#include "viewlayout_fixture.h"
#include "mauicontrol_native.h"
#include "../src/moho/ViewportLayout.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/Joystick.h"
#include "../src/moho/StrategicSettings.h"
#include "gpg/Log.h"

namespace mauitest {
using namespace Moho;
struct Native : maui64::State,gpg::LogTarget {
    std::unique_ptr<CMauiControl> control;
    CameraImpl camera{1024,1024};
    draw::ViewportLayout layout;
    draw::ViewportIndicators view;
    WorldCursor cursor;
    Native() {
        Run("window={}");
        control=std::make_unique<CMauiControl>(Global("window"));
        view.camera=&camera;
        gpg::GetLogBuffer()->AddTarget(this);
    }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Check(category==1);
        std::printf("%s",text.c_str());
    }
    void Begin(bool pending) {
        view.secondary=pending;
        view.UpdateView();
        view.PrepareView();
        Check(view.SuppressLabels()==pending && !view.IRenderWorldView::SuppressLabels());
        UserWorldInput::Button b;
        auto& order=b.event;
        Check(!order.kind && !order.action && !order.blueprint && !order.modifiers);
        Check(order.commandId==~0u && order.index==~0u);
        for (const auto* cursor:{static_cast<WorldCursor*>(&order),&order.secondary}) {
            Check(!cursor->valid && !cursor->target.Get() && cursor->hoveredCommand==~0u);
            for (float v:{cursor->position.x,cursor->position.y,cursor->position.z,
                          cursor->feedback.x,cursor->feedback.y}) Check(Bits(v)==0);
        }
        layout.resetPending=pending;
        camera.StartOrbit();
        cursor.feedback={-3.5f,7.25f,19};
        Check(!view.SkipWorld());
    }
    void Apply(const Geometry& t) {
        Joystick::Get().useJoystickInput=t.joystick;
        draw::defaultIndicators.freeCamera=t.free;
        StrategicSettings::zoomLowerBound=t.threshold;
        camera.distance=t.distance;
        control->mLeft.Set(t.x);
        control->mTop.Set(t.y);
        control->mWidth.Set(t.width);
        control->mHeight.Set(t.height);
        layout.Prepare(*control,view,cursor,t.update);
        draw::Point2 start,size;
        camera.GetViewport(start,size);
        Check(layout.origin.x==start.x && layout.origin.y==start.y &&
              layout.size.x==size.x && layout.size.y==size.y && cursor.feedback.z==19);
        View(start.x,start.y,size.x,size.y,cursor.feedback.x,cursor.feedback.y,
             layout.resetPending,camera.resetting);
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::LayoutCases<mauitest::Native>(argc,argv); }
