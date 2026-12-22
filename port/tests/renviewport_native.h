#pragma once
#include "renviewport_fixture.h"
#include "../src/moho/RenderViewport.h"
#include "../src/moho/BatchAtlas.h"
#include "../src/moho/D3DDevice.h"
#include "../src/moho/PrimBatcher.h"

namespace renview {
using namespace Moho;
struct Window final : D3DWindowHost {
    bool created=false;
    ~Window() override { if (created) std::printf(" D"); }
    bool Create(WindowHost* parent,int id,WindowPoint pos,WindowSize size,
                std::int32_t style,const wchar_t* name) override {
        created=true;
        Created(bool(parent),id,pos.x,pos.y,size.width,size.height,style,name);
        return true;
    }
    HWND GetHandle() const override { return nullptr; }
    std::unique_ptr<D3DPaintContext> BeginPaint() override { std::abort(); }
    std::intptr_t WindowProc(unsigned,std::uintptr_t,std::intptr_t) override { std::abort(); }
};
struct Pool : D3DDeviceServices {
    void RestoreResources(bool) override { std::abort(); }
    void LoseResources() override { std::abort(); }
    void ShutdownResources() override { std::abort(); }
    void ResetCache() override { std::abort(); }
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { std::abort(); }
    CD3DDevice::Texture LoadTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
    CD3DDevice::Texture CreateTexture(U,U,U,bool) override { return {}; }
};
struct Host : RenderViewportHost {
    Window parentWindow;
    CD3DDevice device;
    ShaderBindings shaders;
    std::unique_ptr<WRenViewport> view;
    explicit Host(std::unique_ptr<Pool> services=std::make_unique<Pool>()) {
        device.SetResources(std::move(services));
    }
    CD3DDevice& Device() override { return device; }
    ShaderBindings& Shaders() override { return shaders; }
    void Create(bool factory,bool parent,const char* name,Size size,bool dual) {
        auto window=std::make_unique<Window>();
        auto* p=parent?&parentWindow:nullptr;
        WindowSize s{size.width,size.height};
        if (factory) view=WRenViewport::Create(std::move(window),p,name,s,dual,*this);
        else view=std::make_unique<WRenViewport>(std::move(window),p,name,s,dual,*this);
        WRenViewport::Set(view.get());
        Check(WRenViewport::Get()==view.get());
    }
    void ResetMeshes(bool) override { std::abort(); }
    void SetDisplaySize(unsigned,unsigned) override { std::abort(); }
    void DrawMiniMap(WRenViewport&) override { std::abort(); }
    void UpdateView(draw::ViewportIndicators&) override { std::abort(); }
    void PrepareView(draw::ViewportIndicators&) override { std::abort(); }
    void DrawHead(unsigned,const draw::ViewportList::List&,int,int) override { std::abort(); }
    void Capture(int,int,bool,std::shared_ptr<ID3DRenderTarget>) override { std::abort(); }
};
} // namespace renview
