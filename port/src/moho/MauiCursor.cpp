#include "MauiCursor.h"
#include "MauiInputSettings.h"
#include "D3DResources.h"
#include "QuadPrimitives.h"

namespace Moho {
namespace {
struct CMauiCursorTypeInfo final : gpg::RType {
    CMauiCursorTypeInfo() {
        gpg::RTYPE_Register(&typeid(CMauiCursor),this,".?AVCMauiCursor@Moho@@");
    }
    void Init() override {                                                    // 0x98b4d0
        mSize=sizeof(CMauiCursor);
        auto* base=gpg::RTYPE_Of<CScriptObject>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiCursor"; }             // 0x98b4f0
};
} // namespace

void CMauiCursor::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static CMauiCursorTypeInfo info;
}
gpg::RType* CMauiCursor::GetClass() const { return gpg::RTYPE_Of<CMauiCursor>(); }
gpg::RRef CMauiCursor::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiCursor::CMauiCursor(MauiCursorHost& host,const LuaObject& table,bool deviceTexture)
    : mHost(host),mDeviceTexture(deviceTexture) {
    RegisterReflection();
    if (!Attach(table)) throw LuaRuntimeError("Cursor requires a script table");
}
CMauiCursor::~CMauiCursor()=default;

void CMauiCursor::SetNewTexture(const char* name) {
    auto sheet=mHost.resources.LoadCachedTexture(name,nullptr,false);
    if (sheet!=mTexture) {
        mTexture=std::move(sheet);
        mDirty=true;
    }
}

void CMauiCursor::SetDefaultTexture(const char* name) {
    auto sheet=mHost.resources.LoadCachedTexture(name,nullptr,false);
    if (sheet==mDefault) return;
    if (mTexture==mDefault) {
        mTexture=sheet;
        mDirty=true;
    }
    mDefault=std::move(sheet);
}

void CMauiCursor::SetDeviceVisible(bool visible) {
    if (mHost.display) mHost.display(visible);
    mDeviceVisible=visible;
}

void CMauiCursor::ResetToDefault() {
    if (mTexture==mDefault) return;
    mTexture=mDefault;
    mHotspot=mDefaultHotspot;
    mOffset={};
    mDirty=true;
}

void CMauiCursor::SetVisible(bool visible) {
    if (mVisible!=visible) {
        mVisible=visible;
        mDirty=true;
    }
}

void CMauiCursor::UpdateDevice(const MauiPointer& p) {
    if (!mDeviceVisible || !mHost.display) return;
    const bool alternate=p.alternate || MauiInputSettings::disableMouseEvents;
    bool next=mVisible && (!p.world || !alternate || (mHost.controller && p.blocksCancel));
    if (!mDirty && next==mHost.previous) return;
    mDirty=false;
    if (mDeviceTexture && mTexture && mHost.texture) mHost.texture(mHotspot,mTexture);
    mHost.display(mVisible || p.keepVisible);
    mHost.previous=next;
}

void CMauiCursor::Draw(PrimitiveBatch& batch,const MauiPointer& p,
                       const std::function<void(const CursorSheet&)>& bind) const {
    if ((mHost.controller && !mJoystickVisible) || !mQuad || !mTexture) return;
    bind(mTexture);
    const auto size=mTexture->GetSize();
    gpg::Rect2f r{};
    if (mVisible) {
        auto point=p.world && !p.blocksCancel ? *p.world : p.screen;
        const float x=point.x-mHotspot.x,y=point.y-mHotspot.y;
        r={x,y,x+size.x,y+size.y};
    }
    // The original passes the destination rectangle as its own clip.
    // Device clipping handles a pointer overlapping a viewport edge.
    draw::DrawClippedQuad(batch,r,{0,0,1,1},r,mColor);
}
} // namespace Moho
