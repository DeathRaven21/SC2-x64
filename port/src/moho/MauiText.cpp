#include "MauiText.h"
#include "PrimitiveBatch.h"
#include "gpg/Log.h"
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct TextType final : gpg::RType {
    TextType() { gpg::RTYPE_Register(&typeid(CMauiText),this,".?AVCMauiText@Moho@@"); }
    void Init() override {                                                    // 0x9ad720, 0x9aeea0
        mSize=sizeof(CMauiText);
        auto* control=gpg::RTYPE_Of<CMauiControl>();
        AddBase({control->GetName(),control,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiText"; }
};
} // namespace

void CMauiText::RegisterReflection() {
    CMauiControl::RegisterReflection();
    static TextType type;
}
gpg::RType* CMauiText::GetClass() const { return gpg::RTYPE_Of<CMauiText>(); }
gpg::RRef CMauiText::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiText::CMauiText(const LuaObject& table,CMauiControl* parent)
    : CMauiControl(table,parent,"text"),mAdvance(table.State()),mAscent(table.State()),
      mDescent(table.State()),mExternalLeading(table.State()) {
    RegisterReflection();
    auto* L=table.State();
    table.Push();
    auto attach=[L](const char* key,const MauiLazyVar& var) {
        if (!var.Object().Push()) lua_pushnil(L);
        lua_setfield(L,-2,key);
    };
    attach("TextAdvance",mAdvance);
    attach("FontAscent",mAscent);
    attach("FontDescent",mDescent);
    attach("FontExternalLeading",mExternalLeading);
    lua_pop(L,1);
}
CMauiText::~CMauiText()=default;

void CMauiText::Dump() {
    CMauiControl::Dump();
    gpg::LOG_Printf("CMauiText");
    gpg::LOG_Printf("Color = %#08X",mTextColor);
    gpg::LOG_Printf("Text = %s",mText.c_str());
}
void CMauiText::SetFont(CD3DFont::Ptr font) {
    mFont=font;
    mAdvance.Set(font ? font->Width(mText.c_str()):0.f);
    mAscent.Set(font ? font->Metrics().ascent:0.f);
    mDescent.Set(font ? font->Metrics().descent:0.f);
    mExternalLeading.Set(font ? font->Metrics().externalLeading:0.f);
}
void CMauiText::SetText(const char* s) {
    mText=s;
    if (mFont) mAdvance.Set(mFont->Width(mText.c_str()));
}
void CMauiText::Draw(PrimitiveBatch& batch,unsigned) {
    if (!mFont) return;
    auto* renderer=dynamic_cast<IGlyphRenderer*>(&batch);
    if (!renderer) return;
    float x,y;
    if (mCenterX) {
        const float advance=mFont->Width(mText.c_str());
        const float left=mLeft.Get();
        x=float((left+mWidth.Get()*.5L)-advance*.5L);
    } else x=mLeft.Get();
    if (mCenterY) {
        const float delta=mFont->Metrics().ascent-mFont->Metrics().internalLeading;
        const float top=mTop.Get();
        y=float(mHeight.Get()*.5L+delta*.5L+top);
    } else {
        const float top=mTop.Get();
        y=top+mFont->Metrics().ascent;
    }
    DrawAt(*renderer,x,y);
}

void CMauiText::DrawAt(IGlyphRenderer& renderer,float x,float y,const float* fixedWidth) {
    auto limit=[&] {
        if (!mClipToWidth) return std::numeric_limits<float>::quiet_NaN();       // 0x1086fb0
        return fixedWidth ? *fixedWidth:mWidth.Get();
    };
    if (mDropShadow) {
        auto color=TextColor(mTextColor&0xff000000u);
        mFont->Draw(mText.c_str(),renderer,{x+1,y+1,0},{1,0,0},{0,-1,0},color,limit());
    }
    const float width=limit();
    mFont->Draw(mText.c_str(),renderer,{x,y,0},{1,0,0},{0,-1,0},TextColor(mTextColor),width);
}
} // namespace Moho
