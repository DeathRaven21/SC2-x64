#include "MauiBorder.h"
#include "GlyphRenderer.h"
#include "GridLine.h"
#include "PrimitiveBatch.h"
#include "gpg/Log.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct BorderInfo final : gpg::RType {
    BorderInfo() {
        gpg::RTYPE_Register(&typeid(CMauiBorder),this,".?AVCMauiBorder@Moho@@");
    }
    void Init() override {
        mSize=sizeof(CMauiBorder);
        auto* base=gpg::RTYPE_Of<CMauiControl>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiBorder"; }
};
} // namespace

void CMauiBorder::RegisterReflection() {
    CMauiControl::RegisterReflection();
    static BorderInfo info;
}
gpg::RType* CMauiBorder::GetClass() const { return gpg::RTYPE_Of<CMauiBorder>(); }
gpg::RRef CMauiBorder::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiBorder::CMauiBorder(const LuaObject& table,CMauiControl* parent)
    : CMauiControl(table,parent,"border"),mBorderWidth(table.State()),mBorderHeight(table.State()) {
    RegisterReflection();
    auto* L=table.State();
    table.Push();
    if (!mBorderWidth.Object().Push()) lua_pushnil(L);
    lua_setfield(L,-2,"BorderWidth");
    if (!mBorderHeight.Object().Push()) lua_pushnil(L);
    lua_setfield(L,-2,"BorderHeight");
    lua_pop(L,1);
}
CMauiBorder::~CMauiBorder()=default;

void CMauiBorder::Dump() {
    CMauiControl::Dump();
    gpg::LOG_Printf("CMauiBorder");
    const float height=mBorderHeight.Get(),width=mBorderWidth.Get();
    gpg::LOG_Printf("BorderWidth = %.3f BorderHeight = %.3f",width,height);
}

void CMauiBorder::SetTextures(const Textures& parts) {
    for (std::size_t i=0;i<parts.size();++i) {
        if (!parts[i]) continue;
        mTextures[i]=parts[i];
        if (i==0) mBorderWidth.Set(float(parts[i]->width));
        if (i==1) mBorderHeight.Set(float(parts[i]->height));
    }
}

void CMauiBorder::Draw(PrimitiveBatch& batch,unsigned) {
    for (const auto& t:mTextures) if (!t) return;
    const float l=mLeft.Get(),t=mTop.Get(),r=mRight.Get(),b=mBottom.Get();
    const float w=float(FloorToInt(mBorderWidth.Get())),h=float(FloorToInt(mBorderHeight.Get()));
    auto* renderer=dynamic_cast<IGlyphRenderer*>(&batch);
    if (!renderer) return;
    auto quad=[&](float x0,float y0,float x1,float y1,float u=0,float v=0) {
        renderer->DrawQuad({{x0,y0,0},mColor,{u,v}},{{x1,y0,0},mColor,{1-u,v}},
                           {{x1,y1,0},mColor,{1-u,1-v}},{{x0,y1,0},mColor,{u,1-v}});
    };
    renderer->SetTexture(mTextures[2]);
    quad(l,t,l+w,t+h);
    renderer->SetTexture(mTextures[3]);
    quad(r-w,t,r,t+h);
    renderer->SetTexture(mTextures[4]);
    quad(l,b-h,l+w,b);
    renderer->SetTexture(mTextures[5]);
    quad(r-w,b-h,r,b);
    if (w*2<r-l) {
        renderer->SetTexture(mTextures[1]);
        quad(l+w,t,r-w,t+h);
        quad(l+w,b-h,r-w,b,0,1);
    }
    if (h*2<b-t) {
        renderer->SetTexture(mTextures[0]);
        quad(l,t+h,l+w,b-h);
        quad(r-w,t+h,r,b-h,1,0);
    }
}
} // namespace Moho
