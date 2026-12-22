#include "MauiWheelBackdrop.h"
#include "GameTime.h"
#include "GlyphRenderer.h"
#include "QuadPrimitives.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
struct BackdropInfo final : gpg::RType {
    BackdropInfo() {
        gpg::RTYPE_Register(&typeid(CMauiWheelBackdrop),this,".?AVCMauiWheelBackdrop@Moho@@");
    }
    void Init() override {
        mSize=sizeof(CMauiWheelBackdrop);
        auto* base=gpg::RTYPE_Of<CMauiBitmap>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiWheelBackdrop"; }
};
} // namespace

void CMauiWheelBackdrop::RegisterReflection() {
    CMauiBitmap::RegisterReflection();
    static BackdropInfo info;
}
gpg::RType* CMauiWheelBackdrop::GetClass() const { return gpg::RTYPE_Of<CMauiWheelBackdrop>(); }
gpg::RRef CMauiWheelBackdrop::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiWheelBackdrop::CMauiWheelBackdrop(const LuaObject& value,CMauiControl* parent)
    : CMauiBitmap(value,parent,"WheelBackdrop"),mCreated(float(GameSeconds())) {
    RegisterReflection();
}

void CMauiWheelBackdrop::Dump() {
    CMauiBitmap::Dump();
    gpg::LOG_Printf("CMauiWheelBackdrop");
}

gpg::Vector3 CMauiWheelBackdrop::HalfSize() const {
    const float height=mHeight.Get(),width=mWidth.Get();
    return {width*.5f,height*.5f,0};
}
gpg::Vector3 CMauiWheelBackdrop::Center() const {
    const float top=mTop.Get(),height=mHeight.Get(),left=mLeft.Get(),width=mWidth.Get();
    return {float(width*.5+left),float(height*.5+top),0};
}

void CMauiWheelBackdrop::Draw(PrimitiveBatch& batch,unsigned) {
    auto* current=Current();
    if (!current || !current->batch) return;
    // Layout variables can execute Lua, so keep the evaluation order and
    // select the texture again after the bounds have been evaluated.
    mBottom.Get();
    mRight.Get();
    mTop.Get();
    mLeft.Get();
    current=Current();
    if (!current) return;
    auto texture=current->batch;
    if (auto* renderer=dynamic_cast<IGlyphRenderer*>(&batch)) renderer->SetTexture(texture);
    if (mTiled) return;

    constexpr float circle=6.283185482025146484375f;
    float sweep=circle;
    if (mHoldTimeout!=0) {
        float elapsed=float(GameSeconds()-mCreated);
        if (mHoldTimeout>elapsed) sweep=(elapsed/mHoldTimeout)*circle;
    }

    const auto color=mColor;
    const auto x=HalfSize().x;
    const auto innerX=-(mInnerThickness*HalfSize().x-x);
    const auto y=HalfSize().y;
    const auto innerY=HalfSize().y*mInnerThickness-y;
    const auto outerX=-(-HalfSize().x-mOuterThickness);
    const auto outerY=-HalfSize().y-mOuterThickness;
    const auto segments=mSegments;
    // The sweep begins above the center and rotates clockwise.
    draw::DrawEllipseBand(batch,Center(),{0,outerY,0},{outerX,0,0},
                          {0,innerY,0},{innerX,0,0},color,segments,sweep);
}
} // namespace Moho
