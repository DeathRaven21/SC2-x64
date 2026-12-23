#include "../src/moho/StrategicMarker.h"
#include "../src/moho/StrategicSettings.h"
#include "strategicmarker_fixture.h"

namespace strategicmarker {
using namespace Moho;
static gpg::Rect2i Bounds(Rect r) { return {r.left,r.top,r.right,r.bottom}; }
static Rect Read(gpg::Rect2i r) { return {r.x0,r.x1,r.y0,r.y1}; }
struct Native {
    Trial t;
    UserEntity raw[units];
    UserSelection selected;
    StrategicClump group{{},1};
    StrategicMarker marker;
    StrategicProjection host;
    draw::Camera camera;
    explicit Native(Trial t):t(t) {
        camera.matrices.viewProjection={};
        for (U i=0;i<4;++i) camera.matrices.viewProjection.row[i][i]=1;
        camera.size={853,719};
        camera.origin={101,73};
        for (U i=0;i<t.Count();++i) {
            auto& u=raw[i];
            u.mPosition={t.X(i),t.Y(i),0};
            u.mBeingBuilt=t.Building(i);
            u.mDead=t.Dead(i);
            group.units.try_emplace(&u,&u);
            if (t.Selected(i)) selected.try_emplace(&u,&u);
            if (t.Expire(i)) WEAK_InvalidateAll(u.mWeakHead);
        }
        group.visible=!t.Hide();
        group.screenX=-23;
        group.screenY=91;
        marker.box.rect=Bounds(t.Box());
        marker.label.rect=Bounds(t.Label());
        marker.label.SetParent(&marker.box);
        marker.box.SetVisible(group.visible);
        marker.box.checked=group.highlighted=t.Checked();
        marker.box.buttonState=t.State();
        marker.hidden=t.Hide();
        marker.height=t.Height();
        marker.width=t.Width();
        marker.box.style.opacity=.25f;
        host.selection=&selected;
        host.gamepad=t.Pad();
        host.random=Draw;
        host.pointer=[t] { ++polls;return draw::Point2{t.PointerX(),t.PointerY()}; };
        host.checkbox.dispatch=[](ui::Element& e,const MauiEvent& event) {
            Check(!e.checked && event.type==23);
            ++events;
            return true;
        };
        using namespace StrategicSettings;
        freezeOnHover=t.Freeze();
        scaleToNumUnits=t.Scale();
        minUnits=t.Min();
        smallUnits=t.Small();
        largeUnits=t.Large();
    }
    void Refresh() { marker.Refresh(group); }
    void Update() { marker.Update(group,camera,host); }
    void Revive() {
        for (U i=0;i<t.Count();++i) raw[i].mDead=raw[i].mBeingBuilt=false;
        StrategicSettings::minUnits=1;
    }
    void Dump() {
        State(group.screenX,group.screenY,group.visible,marker.hidden,marker.displayed,
              Read(marker.box.rect),Read(marker.label.rect),marker.box.visible,marker.label.visible,
              marker.box.checked,Bits(marker.box.style.opacity),marker.label.style.text);
    }
};
} // namespace strategicmarker
int main(int argc,char** argv) { return strategicmarker::Run<strategicmarker::Native>(argc,argv); }
