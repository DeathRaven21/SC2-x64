#include "shape_batch.h"
#include "mauicursor_fixture.h"
#include "../src/moho/D3DResources.h"
#include "../src/moho/MauiCursorLua.h"
#include "../src/moho/ScopedWeakPtr.h"
#include "../src/moho/ScriptState.h"

namespace pointers {
using namespace Moho;
struct Sheet final : ID3DTextureSheet {
    U id;
    explicit Sheet(U i):id(i) {}
    gpg::Vector3 GetSize() const override { return {sizes[id].x,sizes[id].y,1}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
static U Id(const CursorSheet& s) { return s?static_cast<Sheet&>(*s).id:0; }
struct Resources final : ID3DDeviceResources {
    CursorSheet entries[4]{{},std::make_shared<Sheet>(1),std::make_shared<Sheet>(2),std::make_shared<Sheet>(3)};
    CursorSheet LoadTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
    CursorSheet LoadCachedTexture(const char* name,ResourceWatcher* w,bool fallback) override {
        Check(!w && !fallback);
        return entries[Load(name)];
    }
};

struct Native {
    ScriptState vm;
    Resources resources;
    MauiCursorHost service{resources};
    MauiCursorLua owner{vm.Get(),service};
    shapes::Session batch;
    MauiPointer point;
    CMauiCursor* c=nullptr;
    explicit Native(const Sample& s) {
        point.screen={s.screen.x,s.screen.y};
        if (s.Test(5)) point.world=draw::Point2{s.world.x,s.world.y};
        point.blocksCancel=s.Test(6);
        point.alternate=s.Test(7);
        point.keepVisible=s.Test(9) && !s.Test(16);
        service.controller=s.Test(4);
        service.previous=s.Test(18);
        service.texture=[](CursorHotspot p,const CursorSheet& sheet){ Texture(p.x,p.y,Id(sheet)); };
        service.display=Enable;
    }
    void Run(const char* code) { Check(!vm.Run(code,"@fixture")); }
    void Verify() {
        c=owner.Current();
        Check(c && c->GetClass()==gpg::RTYPE_Of<CMauiCursor>());
        auto ref=c->GetDerivedObjectRef();
        Check(ref.mObj==c && ref.mType==c->GetClass());
        Check(ref.mType->mSize==sizeof(*c) && std::string(ref.mType->GetName())=="CMauiCursor");
        auto* previous=c->mWeakHead;
        {
            ScopedWeakPtr<CScriptObject> source(c),copy(source);
            Check(copy.Get()==c && c->mWeakHead==&copy && copy.mNext==&source);
            ScopedWeakPtr<CScriptObject> empty,none(empty);
            Check(!none.Get() && !none.mNext);
        }
        Check(c->mWeakHead==previous);
        c->mOffset={13.25f,-5.5f};
    }
    void Direct() {
        c->SetHotspot(7,-5);
        c->SetDefaultHotspot(17,8);
        c->SetColor(0xa1b2c3d4);
        c->SetJoystickVisible(false);
        c->UseQuadCursor(false);
        c->SetDeviceVisible(false);
        c->Hide();
        c->SetVisible(true);
        c->Show();
        c->SetDeviceVisible(true);
        c->SetJoystickVisible(true);
        c->UseQuadCursor(true);
    }
    void Display() {
        c->UpdateDevice(point);
        c->Draw(batch,point,[](const CursorSheet& sheet){ SetSheet(Id(sheet)); });
        batch.Flush();
    }
    void Trace() {
        U flags=c->mDirty|c->mVisible<<1|c->mJoystickVisible<<2|c->mDeviceVisible<<3|
                c->mDeviceTexture<<4|c->mQuad<<5|service.previous<<6;
        State(Id(c->mTexture),Id(c->mDefault),flags,c->mHotspot.x,c->mHotspot.y,
              c->mDefaultHotspot.x,c->mDefaultHotspot.y,c->mColor,c->mOffset.x,c->mOffset.y);
    }
};
} // namespace pointers

int main(int argc,char** argv) {
    pointers::Run<pointers::Native>(argc>1?std::atoi(argv[1]):1024);
}
