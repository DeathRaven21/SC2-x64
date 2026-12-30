#include "CameraDragger.h"
#include "CameraImpl.h"
#include "CameraList.h"
#include "IndicatorConsole.h"
#include "MauiControl.h"
#include "WorldViewSettings.h"
#include "../gpg/FloatMath.h"
#include <climits>

namespace Moho {
namespace {
int CenterPixel(int origin,float offset,float size) {
    const float v=(size*.5f+float(origin))+offset;
    return v>=-0x1p31f && v<0x1p31f?int(v):INT_MIN;
}
} // namespace

void WorldPointer::Capture(const CMauiControl* view,bool enabled) {
    if (WorldViewSettings::disableCursorFixing || active==enabled) return;
    active=enabled;
    if (visible) visible(!enabled);
    if (!enabled) {
        if (move) move(saved);
        return;
    }
    saved=read?read():Point{};
    delta={};
    auto bounds=window?window(0):gpg::Rect2i{};
    if ((saved.x<bounds.x0 || saved.x>bounds.x1 || saved.y<bounds.y0 || saved.y>bounds.y1) &&
        secondary && window) bounds=window(1);
    // The standalone player supplies the full viewport as its window.
    float top=view?view->mTop.Get():0.f;
    float height=view?view->mHeight.Get():float(bounds.y1-bounds.y0);
    center.y=CenterPixel(bounds.y0,top,height);
    float left=view?view->mLeft.Get():0.f;
    float width=view?view->mWidth.Get():float(bounds.x1-bounds.x0);
    center.x=CenterPixel(bounds.x0,left,width);
    if (move) move(center);
}

void WorldPointer::Update() {
    if (!active) return;
    auto p=read?read():center;
    delta.x=int(unsigned(delta.x)+unsigned(p.x)-unsigned(center.x));
    delta.y=int(unsigned(delta.y)+unsigned(p.y)-unsigned(center.y));
    if (move) move(center);
    if (visible) visible(false);
}

CameraDragger::CameraDragger(WorldPointer& pointer,CMauiControl& view,CameraImpl& camera,
                             draw::Point2 p,Scroll scroll)
    : mPointer(pointer),mCamera(camera),mPrevious{gpg::LoadX87(p.x),gpg::LoadX87(p.y)},
      mScroll(std::move(scroll)) {
    mPointer.Capture(&view,true);
}
CameraDragger::~CameraDragger() {
    if (!mComplete) mPointer.Capture(nullptr,false);
}
void CameraDragger::OnMove(const MauiEvent& event) {
    if (mComplete) return;
    const bool absolute=WorldViewSettings::disableCursorFixing;
    draw::Point2 delta=absolute?draw::Point2{event.x-mPrevious.x,event.y-mPrevious.y}
                              :draw::Point2{float(mPointer.delta.x),float(mPointer.delta.y)};
    if (mScroll) mScroll(delta,false);
    else mCamera.Scroll(delta,false);                                           // 0xc2b6f0
    if (absolute) mPrevious={event.x,event.y};
    else mPointer.delta={};
}
void CameraDragger::Finish() {
    if (mComplete) return;
    mComplete=true;
    if (!draw::defaultIndicators.freeCamera && WorldViewSettings::autoResetPivot)
        mCamera.Reset();
    mPointer.Capture(nullptr,false);
    IMauiDragger::OnCancel();
}
void CameraDragger::OnRelease(const MauiEvent&) { Finish(); }
void CameraDragger::OnCancel() { Finish(); }

CMiniMapDragger::CMiniMapDragger(std::string name,CMauiControl& view,CameraList& cameras,Cursor cursor)
    : mName(std::move(name)),mControl(&view),mCameras(cameras),mCursor(std::move(cursor)) {}
void CMiniMapDragger::OnMove(const MauiEvent& event) {
    auto* cursor=mCursor?mCursor():nullptr;
    if (!cursor || !cursor->valid) return;
    auto* camera=mCameras.Find(mName.c_str());
    auto* control=static_cast<CMauiControl*>(mControl.Get());
    if (!camera || !control || !control->HitTest(event.x,event.y)) return;
    cursor=mCursor();
    if (!cursor) return;
    WorldCursor next=*cursor;
    next.feedback.x=event.x;
    next.feedback.y=event.y;
    *cursor=next;
    camera->FocusPosition(next.position,0);
}
void CMiniMapDragger::OnCancel() {
    mControl.Set(nullptr);
    std::string().swap(mName);
    mCursor={};
    IMauiDragger::OnCancel();
}
void CMiniMapDragger::OnRelease(const MauiEvent&) { OnCancel(); }
} // namespace Moho
