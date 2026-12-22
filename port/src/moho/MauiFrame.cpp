#include "MauiFrame.h"
#include "MauiFrameInput.h"
#include "MauiControlLua.h"
#include "Joystick.h"
#include "gpg/Log.h"
#include <limits>

namespace Moho {
namespace {
// Boost's weak owner exception reports this literal even though its RTTI
// names boost::bad_weak_ptr. Preserve it through native exception copies.
class BadFrameOwner final : public std::bad_weak_ptr {
public:
    const char* what() const noexcept override { return "tr1::bad_weak_ptr"; }  // 0x99ad20
};

struct FrameType final : gpg::RType {
    FrameType() { gpg::RTYPE_Register(&typeid(CMauiFrame),this,".?AVCMauiFrame@Moho@@"); }
    void Init() override {
        mSize=sizeof(CMauiFrame);
        auto* control=gpg::RTYPE_Of<CMauiControl>();
        AddBase({control->GetName(),control,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiFrame"; }
};
} // namespace

void CMauiFrame::RegisterReflection() {
    CMauiControl::RegisterReflection();
    static FrameType type;
}
gpg::RType* CMauiFrame::GetClass() const { return gpg::RTYPE_Of<CMauiFrame>(); }
gpg::RRef CMauiFrame::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiFrame::CMauiFrame(const LuaObject& table) : CMauiControl(table,nullptr,"frame") {
    RegisterReflection();
    mInput=std::make_unique<MauiFrameInput>(*this);
    mNeedsFrameUpdate=true;
    mRootFrame=this;
    mMapper=std::make_unique<CJoyEventMapper>(table.State());
    auto& joystick=Joystick::Get();
    joystick.SetMapper(mMapper.get());
    joystick.SetHandler([input=mInput.get()](JoystickEvent& e) { input->HandleJoystick(e); },mInput.get());
}
CMauiFrame::~CMauiFrame() {
    auto& joystick=Joystick::Get();
    joystick.ClearMapper(mMapper.get());
    mMapper.reset();
    joystick.ClearHandler(mInput.get());
    Collect();
    mInput.reset();
}
void CMauiFrame::Collect() {
    MauiControlLua::CollectFrame(*this);
}
void CMauiFrame::SetSize(int width,int height) {
    mLeft.Set(0);
    mTop.Set(0);
    mWidth.Set(float(width));
    mHeight.Set(float(height));
}
void CMauiFrame::OnFrame(float seconds) {
    // The callbacks may release the last external owner, or destroy the
    // current control. Acquire a strong reference and advance before calling.
    auto keepAlive=weak_from_this().lock();                                    // 0x99ad50
    if (!keepAlive) throw BadFrameOwner();
    for (auto* c=Next(this);c;) {
        auto* current=c;
        c=current->Next(this);
        if (!current->mDestroyed && current->mNeedsFrameUpdate) current->OnFrame(seconds);
    }
    Collect();
}
float CMauiFrame::GetTopmostDepth() const {
    float depth=-std::numeric_limits<float>::infinity();
    for (auto* c=Next(this);c;c=c->Next(this)) {
        const float value=c->mDepth.Get();
        depth=depth>value ? depth:value;
    }
    return depth;
}
void CMauiFrame::Dump() {
    CMauiControl::Dump();
    gpg::LOG_Printf("Root Frame, head#d\n",mTargetHead);
}
void CMauiFrame::DumpTree() {
    for (CMauiControl* c=this;c;c=c->Next(this)) c->Dump();
}
void CMauiFrame::DumpAt(float x,float y) {
    for (CMauiControl* c=this;c;c=c->Next(this))
        if (c->HitTest(x,y)) c->Dump();
}
void CMauiFrame::CapturePointer(bool capture) { mInput->CapturePointer(capture); }
} // namespace Moho
