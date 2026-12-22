#include "MauiWheelSelector.h"
#include "RotationMath.h"
#include "GlyphRenderer.h"
#include "QuadPrimitives.h"
#include "gpg/Log.h"
#include <climits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
constexpr float pi=3.1415927410125732f;
constexpr float circle=2*pi;
LuaObject Item(lua_State* L,unsigned id) {
    lua_pushnumber(L,float(int(id)));
    LuaObject value(L,-1);
    lua_pop(L,1);
    return value;
}
struct WheelSelectorInfo final : gpg::RType {
    WheelSelectorInfo() {
        gpg::RTYPE_Register(&typeid(CMauiWheelSelector),this,".?AVCMauiWheelSelector@Moho@@");
    }
    void Init() override {
        mSize=sizeof(CMauiWheelSelector);
        auto* base=gpg::RTYPE_Of<CMauiBitmap>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiWheelSelector"; }
};
} // namespace

void CMauiWheelSelector::RegisterReflection() {
    CMauiBitmap::RegisterReflection();
    static WheelSelectorInfo info;
}
gpg::RType* CMauiWheelSelector::GetClass() const { return gpg::RTYPE_Of<CMauiWheelSelector>(); }
gpg::RRef CMauiWheelSelector::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiWheelSelector::CMauiWheelSelector(const LuaObject& value,CMauiControl* parent)
    : CMauiBitmap(value,parent,"WheelSelector"),
      mOrientation(draw::Rotation::Between({0,0,1},{0,0,1},{1,0,0})) {
    mNeedsFrameUpdate=true;
    RegisterReflection();
}

void CMauiWheelSelector::Dump() {
    CMauiBitmap::Dump();
    gpg::LOG_Printf("CMauiWheelSelector");
}

bool CMauiWheelSelector::Query(const char* method,const LuaObject& arg) {
    std::vector<LuaObject> results;
    if (!Call(method,results,arg) || results.empty() || !results.front().Push()) return false;
    auto* L=results.front().State();
    const bool answer=lua_toboolean(L,-1)!=0;
    lua_pop(L,1);
    return answer;
}
bool CMauiWheelSelector::Selectable(unsigned index) {
    return Query("IsSelectableItem",Item(Table().State(),index));
}

bool CMauiWheelSelector::HandleEvent(const MauiEvent& event) {
    if (CMauiControl::HandleEvent(event)) return true;
    if (!Query("HasSelectableItems") || event.type!=MET_JoystickAnalogMotion ||
        unsigned(event.axis)!=mAnalogControl ||
        (event.axis!=EMJA_LeftThumbstick && event.axis!=EMJA_RightThumbstick)) return false;
    if (!event.joystickX && !event.joystickY) {
        mActive=false;
        ClearSelection();
        return true;
    }
    // The dead-zone test and angle computation use different samples.
    mInputAngle=float(draw::Atan2(float(-int(event.sampleY)),float(event.sampleX)));
    const bool first=!mActive;
    mActive=true;
    RethinkSelection();
    if (first) mDisplayAngle=mAngle;
    return true;
}

unsigned CMauiWheelSelector::Search(unsigned index,bool forward) {
    const unsigned delta=forward?1u:~0u;
    unsigned current=index;
    // The candidate is one-based but the adjacent search uses modulo N
    // directly. Index zero can therefore be queried and even selected.
    for (unsigned steps=1;mSelections && steps<=mSelections;++steps) {
        current=(mSelections+delta+current)%mSelections;
        if (Selectable(current) || current==index)
            return mSelections?steps%mSelections:0;
    }
    return 0;
}

void CMauiWheelSelector::RethinkSelection() {
    if (!mActive || !Query("HasSelectableItems") || !mSelections) {
        ClearSelection();
        return;
    }
    const float span=float(double(circle)/mSelections);
    const float half=span*.5f;
    float relative=mInputAngle+half+pi;
    relative=mOffset<=relative ? relative-mOffset : (circle-mOffset)+relative;
    const float ordinal=relative/span;
    const int sector=ordinal>=-0x1p31f && ordinal<0x1p31f ? int(ordinal):INT_MIN;
    unsigned index=unsigned(sector)%mSelections+1;
    if (!Selectable(index)) {
        const int back=int(Search(index,false)),next=int(Search(index,true));
        if (!mSelections) { ClearSelection();return; }
        const bool forward=next<back || (next==back && relative-float(sector)*span>half);
        index=(index+(forward ? mSelections+next:mSelections-back))%mSelections;
    }
    mAngle=float(int(index-1))*span+mOffset;
    if (mAngle>=circle) mAngle-=circle;
    else if (mAngle< -circle) mAngle+=circle;
    Select(index);
}
void CMauiWheelSelector::ClearSelection() {
    if (!mSelected) return;
    mSelected=false;
    std::vector<LuaObject> unused;
    Call("OnSelectionChanged",unused);
}
void CMauiWheelSelector::Select(unsigned index) {
    const unsigned previous=mSelected?mSelection:0;
    if (mSelected && previous==index) return;
    mSelected=true;
    mSelection=index;
    auto* L=Table().State();
    std::vector<LuaObject> unused;
    Call("OnSelectionChanged",unused,Item(L,index),Item(L,previous));
}
void CMauiWheelSelector::SetHidden(bool hidden) {
    mActive=false;
    ClearSelection();
    CMauiControl::SetHidden(hidden);
}

void CMauiWheelSelector::OnFrame(float delta) {
    CMauiControl::OnFrame(delta);
    if (mActive) {
        mElapsed+=delta;
        if (mElapsed>1.f/60.f) {
            mElapsed=0;
            AdvanceAngle();
        }
    }
}
void CMauiWheelSelector::AdvanceAngle() {
    float gap=mAngle-mDisplayAngle;
    if (gap==0) return;
    if (std::fabs(gap)<.0001) { mDisplayAngle=mAngle;return; }
    if (std::fabs(gap)>pi) gap+=gap>0?-circle:circle;
    mDisplayAngle=gap*.6666666865348816f+mDisplayAngle;
    if (mDisplayAngle>=pi) mDisplayAngle-=circle;
    if (mDisplayAngle<=-pi) mDisplayAngle+=circle;
}

gpg::Vector3 CMauiWheelSelector::Center() const {
    const float top=mTop.Get(),height=mHeight.Get(),left=mLeft.Get(),width=mWidth.Get();
    return {float(width*.5+left),float(height*.5+top),0};
}
draw::Point2 CMauiWheelSelector::IconPosition(unsigned index,unsigned total) const {
    // Round the angle arithmetic to the original 53-bit precision before
    // feeding FSIN and FCOS. Large unsigned indices expose this difference.
    const double angle=(1./total)*index*circle+mOffset;
    const auto up=mOrientation.Rotate({0,-mRadius,0})*float(draw::Sine(angle));
    const auto left=mOrientation.Rotate({-mRadius,0,0})*float(draw::Cosine(angle));
    const auto y=Center().y,x=Center().x;
    return {x+(left.x+up.x),y+(left.y+up.y)};
}
void CMauiWheelSelector::SetUnderlayTexture(std::shared_ptr<CD3DBatchTexture> value) {
    mUnderlay.batch=std::move(value);
    mUnderlay.direct=false;
}

void CMauiWheelSelector::Draw(PrimitiveBatch& batch,unsigned) {
    auto* renderer=dynamic_cast<IGlyphRenderer*>(&batch);
    if (mUnderlay.batch && !mUnderlay.direct) {
        for (unsigned i=0;i<mSelections;++i) {
            auto texture=mUnderlay.batch;
            if (renderer) renderer->SetTexture(texture);
            const auto p=IconPosition(i,mSelections);
            const float w=float(texture->width>>1),h=float(texture->height>>1);
            const gpg::Rect2f rect{p.x-w,p.y-h,p.x+w,p.y+h};
            if (mRotation!=0)
                draw::DrawRotatedQuad(batch,rect,mUV,rect,mColor,{mRotationX,mRotationY},mRotation);
            else draw::DrawClippedQuad(batch,rect,mUV,rect,mColor);
        }
    }
    // The current bitmap is rebound here without emitting another quad.
    const auto* current=Current();
    if (renderer && current && current->batch) renderer->SetTexture(current->batch);
}
} // namespace Moho
