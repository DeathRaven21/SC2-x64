#include "mauiedit_native.h"
#include "mauieditdraw_fixture.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/PrimitiveBatch.h"

namespace mauitest {
using namespace Moho;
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
struct Native : maui64::Edit {
    void Render(Style style) {
        auto& e=*edit;
        e.mDropShadow=style.Shadow();
        e.mShowBackground=style.Background();
        e.mShowCaret=style.Caret();
        e.mFirst=style.First();e.mVisible=style.Visible();
        e.mSelectionStart=style.SelectionStart();e.mSelectionEnd=style.SelectionEnd();
        e.mCaret=style.Position();
        e.mAlpha=style.Alpha();e.mFadeAlpha=style.Fade();
        e.mColor=style.Color(0);
        e.mForeground=style.Color(1);e.mBackground=style.Color(2);
        e.mHighlightForeground=style.Color(3);e.mHighlightBackground=style.Color(4);
        e.mCaretColor=style.Color(5)&0xffffff;e.mCaretAlpha=style.Color(6)&0xff;
        geometry.Word(e.TextColor(style.Color(7)));
        Target renderer;
        e.Draw(renderer,style.i);
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::DrawCases<mauitest::Native>(argc,argv); }
