#include "StrategicMarker.h"
#include "StrategicCircle.h"
#include "StrategicSettings.h"
#include <climits>

namespace Moho {
namespace {
int Pixel(double value) {
    return value>=-0x1p31 && value<0x1p31 ? int(value) : INT_MIN;
}
void Center(int& low,int& high,int& textLow,int& textHigh,int size) {
    const int middle=(high-low)/2+low;
    low=middle-size/2;
    high=middle+size/2;
    // Use the original signed offset, even when the authored label center
    // is slightly different from its checkbox center.
    const int delta=(textHigh-textLow)/2+textLow-middle;
    textLow+=delta;
    textHigh+=delta;
}
} // namespace

void StrategicMarker::Refresh(const StrategicClump& group) {
    using namespace StrategicSettings;
    int ready=int(group.ReadyCount());
    label.style.text=std::to_string(ready);
    label.style.localize=false;
    if (!scaleToNumUnits) return;

    auto& r=box.rect;
    const int w=r.x1-r.x0,h=r.y1-r.y0;
    float scale=1.f;
    if (ready<smallUnits && (h>=height || w>=width)) scale=scaleSmall;
    else if (ready>largeUnits && (h<=height || w<=width)) scale=scaleLarge;
    else if (ready<smallUnits || ready>largeUnits || (h==height && w==width)) return;

    auto& t=label.rect;
    Center(r.x0,r.x1,t.x0,t.x1,Pixel(std::floor(double(width)*scale)));
    Center(r.y0,r.y1,t.y0,t.y1,Pixel(std::floor(double(height)*scale)));
}

void StrategicMarker::Update(StrategicClump& group,const draw::Camera& camera,
                             const StrategicProjection& host) {
    using namespace StrategicSettings;
    const int ready=int(group.ReadyCount());
    if (group.units.empty()) return;
    group.hover=box.buttonState;
    if (ready<minUnits) {
        group.visible=false;
        box.SetVisible(false);
        label.SetVisible(false);
        hidden=true;
        return;
    }

    box.style.opacity=box.checked?selectedAlpha:unselectedAlpha;
    std::vector<draw::Point2> points;
    points.reserve(ready);
    const gpg::Rect2f viewport{0,camera.size.y,camera.size.x,0};
    for (auto& entry:group.units) {
        auto* unit=entry.second.Get();
        if (!unit || unit->mBeingBuilt || unit->mDead) continue;
        points.push_back(camera.Project(unit->mPosition,viewport));
    }
    const auto center=StrategicCircle(points,host.random).center;
    const auto pointer=host.pointer?host.pointer():draw::Point2{};
    const bool hovering=host.gamepad ? box.buttonState==1 :
        ui::Control::Contains(box.rect,Pixel(pointer.x),Pixel(pointer.y));
    if (!freezeOnHover || !hovering) {
        const int w=box.rect.x1-box.rect.x0,h=box.rect.y1-box.rect.y0;
        const double x=draw::Floor(center.x),y=draw::Floor(center.y);
        int left=Pixel(x-w/2),top=Pixel(y-h/2);
        const int right=int(unsigned(left)+unsigned(w)),bottom=int(unsigned(top)+unsigned(h));
        box.SetRect({left,top,right,bottom},true);
        group.screenX=Pixel(x);
        group.screenY=Pixel(y);
    }
    if (ready!=displayed) {
        Refresh(group);
        displayed=ready;
    }
    if (host.gamepad && box.checked) {
        const UserSelection empty;
        if (!group.AllReadySelected(host.selection?*host.selection:empty)) {
            group.highlighted=false;
            host.checkbox.Select(box,false);
        }
    }
    if (hidden) {
        group.visible=true;
        box.SetVisible(true);
        label.SetVisible(true);
        hidden=false;
    }
}
} // namespace Moho
