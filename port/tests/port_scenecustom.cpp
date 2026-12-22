#include "UISceneDraw.h"
#include "UISceneEditInput.h"
#include "UISceneScrollBar.h"
#include "MauiEvent.h"
#include "D3DDevice.h"
#include "BatchAtlas.h"
#include "PrimBatcher.h"
#include "scenecustom_fixture.h"

namespace scenecustom {
using namespace Moho;
using namespace Moho::ui;
// No renderer or hardware is created. A successful shader lookup lets
// the painter select its screen transform on the CPU-only batch.
struct Resources : D3DDeviceServices {
    void RestoreResources(bool) override {}
    void LoseResources() override {}
    void ShutdownResources() override {}
    void ResetCache() override {}
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { return {}; }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override { return {}; }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U,U,U,bool) override { return {}; }
};
struct Shaders : ShaderBindings {
    int GetProgram(const std::string&,const std::string&,const ShaderDefines&,
                   const std::string&,unsigned,bool,bool) override { return 17; }
};

static void Invoke(const Element& e,PrimBatcher& batch) {
    Draw(e.id,batch.Empty());
    batch.DrawPoint(TextureVertex{});
}

struct Native {
    CD3DDevice device;
    Resources& resources;
    Shaders shaders;
    BatchAtlas atlas;
    PrimBatcher batch;
    ScenePainter painter;
    ScenePainter::State state{1280,720,nullptr,nullptr,{}};
    SceneEditInput input;
    std::vector<Element> items;
    Resources& Install() {
        auto service=std::make_unique<Resources>();
        auto& result=*service;
        device.SetResources(std::move(service));
        return result;
    }

    Native() : resources(Install()),atlas(device),batch(device,atlas,shaders),painter(resources) {
        Check(!device.GetRenderer());
        Surface();
        Lifetime();
    }
    void Surface() {
        unsigned count=0;
        std::vector<Element> nodes(2);
        nodes[0].kind=Kind::Movie;
        nodes[1].kind=Kind::Image;
        for (auto& e:nodes) {
            e.rect={1,1,5,4};
            e.style.widget.SetDraw(Invoke);
        }
        state.surface=[&](const Element& e) {
            Check(&e==&nodes[count]);
            ++count;
            return true;
        };
        Check(painter.Draw(batch,nodes,state) && count==2);
        count=0;
        state.surface=[&](const Element& e) { ++count;return e.kind!=Kind::Movie; };
        Check(!painter.Draw(batch,nodes,state) && count==1);
        state.surface={};
    }
    void Lifetime() {
        Element e;
        e.kind=Kind::Group;
        e.style.widget.SetDraw(Invoke);
        input.Acquire(e);
        auto copy=e;
        e.style.widget.SetDraw(nullptr);
        Check(input.Current()==&e && !e.style.widget.GetDraw());
        Check(!copy.style.widget.GetEdit() && copy.style.widget.GetDraw()==Invoke);
        input.Acquire(copy);
        auto moved=std::move(copy);
        Check(!input.Current() && moved.style.widget.GetDraw()==Invoke);
    }
    void Begin(U n) {
        items.resize(3);
        Kind types[]{Kind::Group,Kind::RadioGroup,Kind::Menu};
        for (U i=0;i<3;++i) {
            auto& e=items[i];
            e.kind=types[i];
            e.id=3*n+i;
            if (n&1) e.rect={3,4,90,100};
            Check(!e.style.widget.GetDraw());
        }
    }
    void End() {
        for (auto& e:items) Check(!e.style.widget.GetEdit());
        items.clear();
        Check(!input.Current());
    }
    void Print() {
        auto* p=input.Current();
        Focus(p?int(p-items.data()):-1,input.keyboard);
    }
    void Acquire(U i,bool keys) { input.Acquire(items[i],keys);Print(); }
    void Release(U i) { input.Release(items[i]);Print(); }
    void Scroll(U axis,float amount) {
        auto& target=items.front();
        SceneScrollBar bar;
        bar.axis=axis;
        bar.target=&target;
        bar.Move(SceneScroll::Down);
        if (bar.pages) bar.pages(axis,amount);
        if (bar.position) bar.position(axis,amount);
        Range(axis,target.Scrollable(axis),bar.GetRange().data());
    }
    void Paint(U draw,U visible) {
        for (U i=0;i<3;++i) {
            auto& e=items[i];
            e.visible=(visible>>i)&1;
            e.style.widget.SetDraw(draw>>i&1?Invoke:nullptr);
        }
        Check(painter.Draw(batch,items,state));
        Check(batch.Empty());
    }
};
} // namespace scenecustom

int main(int argc,char** argv) { return scenecustom::Run<scenecustom::Native>(argc,argv); }