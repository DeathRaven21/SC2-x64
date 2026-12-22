#pragma once
#include "mauicontrol_native.h"
#include "mauieditdraw_fixture.h"
#include "../src/moho/MauiControlLua.h"
#include "../src/moho/MauiText.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/PrimitiveBatch.h"
#include "gpg/Log.h"

namespace mauitest {
using namespace Moho;
inline bool dump;
struct Sink : gpg::LogTarget {
    void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override {
        if (dump) std::puts(s.c_str());
    }
};

struct Target : PrimitiveBatch,IGlyphRenderer {
    void Submit() override { Check(false); }
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& texture) override {
        if (auto* solid=dynamic_cast<CD3DSolidBatchTexture*>(texture.get())) geometry.Solid(solid->Color());
        else {
            auto& glyph=dynamic_cast<CD3DRawBatchTexture&>(*texture);
            auto& bytes=glyph.data->bytes;
            geometry.Glyph(glyph.width,glyph.height,bytes.data(),U(bytes.size()));
        }
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,
                  const TextureVertex& c,const TextureVertex& d) override {
        static_assert(sizeof(a)==24);
        geometry.Quad(&a,&b,&c,&d);
    }
};

struct TextRoot : maui64::State {
    MauiControlLua owner{vm.Get()};
    CMauiControl* root=nullptr;
    TextRoot() { MAUI_RegisterTextMethods(vm.Get()); }
    void Build() {
        root=&owner.Create<CMauiControl>(Global("root"));
        root->mRootFrame=root;
        Run("assert(not pcall(moho.text_methods.GetText,root))");
    }
    CMauiText& View() {
        Check(root->mChildren.size()==1);
        auto& t=dynamic_cast<CMauiText&>(*root->mChildren.front());
        auto ref=t.GetDerivedObjectRef();
        Check(ref.mType==t.GetClass());
        return t;
    }
    void RenderText(Style style) {
        auto& t=View();
        t.mAlpha=style.Alpha();t.mFadeAlpha=style.Fade();
        t.mColor=style.Color(0);
        geometry.Word(t.mTextColor);
        geometry.Word(t.mDropShadow|(t.mClipToWidth<<8)|(t.mCenterX<<16)|(t.mCenterY<<24));
        Target renderer;
        t.Draw(renderer,style.i);
    }
    void End() {
        root->Destroy();
        owner.Collect();
    }
};
} // namespace mauitest
