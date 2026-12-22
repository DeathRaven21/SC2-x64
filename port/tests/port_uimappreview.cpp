#include "mauitextures_native.h"
#include "shape_batch.h"
#include "uimappreview_fixture.h"
#include "../src/moho/UIMapPreview.h"

namespace mauitest {
using namespace Moho;
struct Sheet final : ID3DTextureSheet {
    U n;
    explicit Sheet(U index):n(index) {}
    ~Sheet() override { std::printf(" R"); }
    gpg::Vector3 GetSize() const override {
        gpg::Vector3 size{};
        Size(n,size.x,size.y);
        return size;
    }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
struct Resources final : ID3DDeviceResources {
    U sample=0;
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* name,ResourceWatcher* w,bool fallback) override {
        Check(!w && fallback);
        return Load(name)?std::make_shared<Sheet>(sample):nullptr;
    }
};
struct Native : maui64::TextureState {
    Resources resources;
    explicit Native(U n) {
        resources.sample=n;
        MAUI_RegisterMapPreviewMethods(vm.Get(),&resources);
    }
    CUIMapPreview& Preview() { return dynamic_cast<CUIMapPreview&>(*root->mChildren.front()); }
    void Draw(bool visible) {
        auto& c=Preview();
        auto ref=c.GetDerivedObjectRef();
        Check(ref.mObj==&c && ref.mType==c.GetClass() && ref.mType->mSize==sizeof(c));
        Check(!std::strcmp(ref.mType->GetName(),"CUIMapPreview"));
        Check(bool(c.mSheet)==visible);
        shapes::Session batch;
        batch.SetUV(-.125f,.25f,1.5f,-.5f);
        c.SetAlpha(.25f);
        c.Draw(batch,1);
        Check(c.mSheet.use_count()==int(visible));
        batch.Flush();
    }
    void Direct() {
        auto& c=Preview();
        Check(!c.SetTextureFromMap(nullptr));
        c.ClearTexture();
        Check(c.SetTexture("direct.dds",&resources));
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }