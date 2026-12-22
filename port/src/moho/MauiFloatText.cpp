#include "MauiFloatText.h"
#include "CameraList.h"
#include "CameraImpl.h"
#include "PrimitiveBatch.h"
#include "RandomStream.h"

namespace Moho {
namespace {
struct FloatTextType final : gpg::RType {
    FloatTextType() { gpg::RTYPE_Register(&typeid(CMauiFloatText),this,".?AVCMauiFloatText@Moho@@"); }
    void Init() override {                                                    // 0x9980f0, 0x999420
        mSize=sizeof(CMauiFloatText);
        // The native type descriptor names CMauiControl directly. The
        // script metatable separately inherits the CMauiText methods.
        auto* control=gpg::RTYPE_Of<CMauiControl>();
        AddBase({control->GetName(),control,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiFloatText"; }
};
draw::Point2 Project(gpg::Vector3 pos) {
    auto* camera=CameraList::Get().Find("WorldCamera");
    if (!camera) throw LuaRuntimeError("Float text requires WorldCamera");
    return camera->Project(pos);
}
} // namespace

void CMauiFloatText::RegisterReflection() {
    CMauiText::RegisterReflection();
    static FloatTextType type;
}
gpg::RType* CMauiFloatText::GetClass() const { return gpg::RTYPE_Of<CMauiFloatText>(); }
gpg::RRef CMauiFloatText::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiFloatText::CMauiFloatText(const LuaObject& table,CMauiControl* parent)
    : CMauiText(table,parent) { RegisterReflection(); }

void CMauiFloatText::OnFrame(float seconds) {
    mElapsed+=seconds;
    if (mElapsed>=mDuration) {
        Destroy();
        return;
    }
    // Every update starts a fresh generator at the default seed.
    CMersenneTwister random;
    const auto screen=Project(mPosition);
    const long double offset=(static_cast<long double>(mXMax)-mXMin)*random.Next()*0x1p-32L+mXMin;
    mScreenBottom=mVelocity.y*mElapsed+screen.y;
    mScreenTop=mScreenBottom-mScreenHeight;
    mScreenLeft=float(offset+static_cast<long double>(mVelocity.x)*mElapsed+screen.x-mScreenWidth*.5L);
    if (mDuration>0) SetAlpha(1.f-mElapsed/mDuration);
}

void CMauiFloatText::UpdateBounds() {
    const auto screen=Project(mPosition);
    if (!mFont) throw LuaRuntimeError("Float text requires a font");
    mScreenWidth=mFont->Width(mText.c_str());
    mScreenLeft=screen.x-mScreenWidth*.5f;
    mScreenRight=mScreenLeft+mScreenWidth;
    mScreenBottom=screen.y;
    mScreenHeight=mFont->Metrics().ascent;
    mScreenTop=mScreenHeight+screen.y;
}

void CMauiFloatText::Draw(PrimitiveBatch& batch,unsigned) {
    if (!mFont) return;
    auto* renderer=dynamic_cast<IGlyphRenderer*>(&batch);
    if (!renderer) return;
    float x=mScreenLeft;
    if (mCenterX) x=x+mScreenWidth*.5f-mFont->Width(mText.c_str())*.5f;
    const auto& metrics=mFont->Metrics();
    float y=mCenterY ? mScreenHeight*.5f+(metrics.ascent-metrics.internalLeading)*.5f+mScreenTop
                     : mScreenTop+metrics.ascent;
    DrawAt(*renderer,x,y,&mScreenWidth);
}
} // namespace Moho
