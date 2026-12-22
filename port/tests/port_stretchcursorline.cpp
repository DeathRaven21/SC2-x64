#include "stretchcursorline_fixture.h"
#include "ClientManager.h"
#include "StrategicView.h"
#include "StretchCursor.h"
#include "UserWorldInput.h"

namespace stretchcursor {
using namespace Moho;
struct NativeLine {
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } control;
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserWorldView world{orders};
    WorldOrderServices services;
    UserWorldInput input{world,services,control};
    StrategicView strategy{&orders};
    StrategicLayer layer;
    UserEntity entity;
    ui::Element icon,dash,child;
    ReticleHost host;
    UIReticleManager m{host};
    NativeLine() {
        services.sound={};
        host.world=&input;
        host.strategic=&strategy;
        host.project=[](gpg::Vector3 p) {
            Check(p.y==12.5f);
            return draw::Point2{p.x,p.z};
        };
        strategy.foreground=&layer;
    }
    void Begin(LineTrial t) {
        m.panel.enabled=t.Enabled();
        m.stretch=&icon;
        m.connector=t.HasConnector()?&dash:nullptr;
        m.overlayTarget=t.Overlay()?&icon:nullptr;
        layer.visible=t.Overlay();
        strategy.fading=t.Fading();
        if (t.Target()) m.target.Set(&entity);
        entity.mPosition={float(t.X()),12.5f,float(t.Y())};
        host.dashScroll=t.Speed();
        icon.rect={t.X()-17,t.Y()+17,t.X()-17+t.Width(),t.Y()+17+t.Height()};
        dash.rect={9,7,9+t.Span(),7+t.Thickness()};
        dash.rotation=.625f;
        if (t.Child()) child.SetParent(&dash);
        dash.visible=true;
        child.visible=false;
        dash.style.image.tiled=false;
        dash.style.uv={t.U0(),.125f,t.U1(),.625f};
        dash.style.image.scroll={2,-3};
    }
    void Step(float x,float y) {
        view.pointerX=x;view.pointerY=y;
        m.Update(.25f);
        auto& d=dash.rect;
        auto& uv=dash.style.uv;
        auto& image=dash.style.image;
        LineState(dash.visible,child.visible,image.tiled,icon.rect.x0,icon.rect.y0,
                  d.x0,d.y0,d.x1,d.y1,Bits(dash.rotation),Bits(image.scroll.x),Bits(image.scroll.y),
                  {Bits(uv.x0),Bits(uv.y0),Bits(uv.x1),Bits(uv.y1)});
    }
    void End() {
        child.SetParent(nullptr);
        m.target.Set(nullptr);
        Check(!entity.mWeakHead);
    }
};
} // namespace stretchcursor

int main(int argc,char** argv) {
    return stretchcursor::Lines<stretchcursor::NativeLine>(argc,argv);
}
