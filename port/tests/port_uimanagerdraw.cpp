#include "../src/moho/UIManagerDraw.h"
#include "../src/moho/UIState.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/D3DResources.h"
#include "mauiframe_native.h"
#include "shape_batch.h"
#include "uimanagerdraw_fixture.h"

namespace uimanagerdraw {
using namespace Moho;
struct Resources final : ID3DDeviceResources {
    CursorSheet LoadTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
    CursorSheet LoadCachedTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
};
struct Texture final : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {48,50,1}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { std::abort(); }
};
struct Target final : shapes::Session {
    float alpha=1;
    void SetControlsAlpha(float a) { alpha=a; }
    void SetSheet(CursorSheet s) { Check(bool(s));Sheet(); }
    void Select(const char* name) { uimanagerdraw::Select(name); }
    void Record(Trial& t) { t.Print(&mView,&mProjection,alpha,mTransformsChanged); }
    void Pending() { mVertices.emplace_back(gpg::Vector3{},0,TextureUV{}); }
};
struct Item final : CMauiControl {
    using CMauiControl::CMauiControl;
    void Draw(PrimitiveBatch&,unsigned pass) override { uimanagerdraw::Draw(pass); }
};
struct Native : mauitest::FrameRoot {
    Console registry;
    SimConsoleContext session;
    UIConsole console{registry,session};
    UIState state{console,registry,vm.Get()};
    Resources resources;
    MauiCursorHost host{resources};
    UIWindow windows[2];
    CUIManager& m=CUIManager::Get();
    Trial* trial=nullptr;
    const CursorSheet texture=std::make_shared<Texture>();
    std::unique_ptr<CMauiCursor> cursor;
    std::unique_ptr<Item> item;
    Native() {
        Run(mauitest::frameSetup);
        Run("local fallback=import; function import(path) "
            "if path=='/lua/ui/uimain.lua' then return {SetupUI=function() end} end "
            "return fallback(path) end; a={} b={}");
        cursor=std::make_unique<CMauiCursor>(host,Global("a"),false);
        item=std::make_unique<Item>(Global("b"));
        for (U i=0;i<2;++i) {
            windows[i].clientSize=[this,i] {
                int w=0,h=0;
                if (trial) trial->Size(i,w,h);
                return std::make_pair(w,h);
            };
            Check(m.AddWindow(&windows[i],nullptr)==int(i));
        }
        Check(m.Reset(vm.Get(),state));
        for (U i=0;i<2;++i) m.Frame(i)->mDrawOrder.push_back(item.get());
    }
    ~Native() { CUIManager::Destroy(); }
    void Test(Trial& t) {
        trial=&t;
        Target batch;
        if (t.Pending()) batch.Pending();
        cursor->mQuad=t.Quad();
        cursor->mVisible=t.Visible();
        cursor->mTexture=t.Texture()?texture:nullptr;
        cursor->SetHotspot(7,-3);
        cursor->SetColor(0x4356f015u);
        item->mRenderPass=t.Pass();
        item->mAlpha=t.Fade();
        m.SetMousePosition(t.x,t.y);
        m.SetCursor(t.Cursor()?cursor.get():nullptr);
        m.SetCursorShader(t.shader.c_str());
        m.SetControlsAlpha(floats::FromBits(t.alpha));
        DrawUIControls(m,t.head,batch,4);
        DrawUIControls(m,t.head,batch,8);
        DrawUICursor(m,t.head,batch,{});
        batch.Record(t);
    }
};
} // namespace uimanagerdraw
int main(int argc,char** argv) { return uimanagerdraw::Run<uimanagerdraw::Native>(argc,argv); }