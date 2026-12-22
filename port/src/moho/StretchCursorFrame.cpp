#include "StretchCursor.h"
#include "Camera.h"
#include "UserFrame.h"
#include "UserWorldInput.h"
#include "WorldViewPad.h"
#include <cmath>
#include <limits>

namespace Moho {
namespace {
int Truncate(double v) {
    return v>=-0x1p31 && v<0x1p31?int(v):std::numeric_limits<int>::min();
}
} // namespace

void UIReticleManager::UpdateLine() {
    if (!connector) return;
    if (!stretch || (!Target() && !(Overlay() && Widget()))) {
        connector->SetVisible(false);
        return;
    }
    if (!host.world) return;
    auto& input=*host.world;
    auto& view=input.Orders().view;
    if (auto* target=Target()) {
        auto* frames=view.frames;
        auto world=frames?frames->Interpolate(*target,frames->fraction).position:target->mPosition;
        if (host.project || input.selection.camera) {
            auto screen=host.project?host.project(world):input.selection.camera->Project(world);
            Position(Truncate(screen.x),Truncate(screen.y));
        }
    }
    const auto& r=stretch->rect;
    // Both axes use half the cursor width, even for a nonsquare widget.
    int half=(r.x1-r.x0)/2;
    int x=r.x0+half,y=r.y0+half;
    int dx=int(unsigned(Truncate(view.pointerX))-unsigned(x));
    int dy=int(unsigned(Truncate(view.pointerY))-unsigned(y));
    int cx=x+dx/2,cy=y+dy/2;
    // The original squares each delta in 32 bits before the x87 sum.
    int xx=int(unsigned(dx)*unsigned(dx)),yy=int(unsigned(dy)*unsigned(dy));
    int length=Truncate(std::sqrt(double(xx)+double(yy)))/2;
    auto& image=connector->style.image;
    image.tiled=true;
    connector->SetVisible(true);
    image.scroll={host.dashScroll,0};
    if (length<1) {
        connector->SetVisible(false);
        return;
    }
    auto& old=connector->rect;
    int span=std::abs(old.x1-old.x0);
    int height=(old.y1-old.y0)/2;
    auto& uv=connector->style.uv;
    uv.x1=(uv.x1-uv.x0)/float(span)*float(length*2-span)+uv.x1;
    uv.y0=0;
    uv.y1=1;
    // The authored quad swaps its two vertical edges with each update.
    connector->SetRect({cx-length,cy+height,cx+length,cy-height},true);
    connector->SetRotation(float(std::atan2(double(dy),double(dx))));
}

void UIReticleManager::Update(float) {
    UpdateLine();
    if (!panel.enabled) return;
    if (host.controller) UpdateController();
    if (AreaMode()!=WorldViewPad::held) {
        SetArea(WorldViewPad::held);
        if (host.world && host.world->areaSelection) host.world->CancelSelection();
    }
    if (host.world && host.world->areaSelection) PaintArea();
}
} // namespace Moho
