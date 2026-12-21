#include "cd3d_probe.h"
#include "../src/moho/D3DViewport.h"
#include "../src/moho/QuadBuffers.h"
#include "cd3dwindow_fixture.h"

namespace device_test {

struct DC final : D3DPaintContext {
    bool paint;
    explicit DC(bool p) : paint(p) {}
    ~DC() override { if (paint) Trace('e'); }
    void SetBrush(Brush b) override { device_test::Brush(b==Black); }
    WindowSize GetSize() const override { Trace('s'); return {area.width,area.height}; }
    void DrawRectangle(int x,int y,int w,int h) override { Rectangle(x,y,w,h); }
};
struct Window final : D3DWindowHost {
    bool created=false;
    ~Window() override { if (created) Trace('d'); }
    bool Create(WindowHost* parent,int id,WindowPoint p,WindowSize s,int32_t style,const wchar_t* name) override {
        created=true;
        Created(bool(parent),id,p.x,p.y,s.width,s.height,style,name);
        return true;
    }
    std::unique_ptr<D3DPaintContext> BeginPaint() override {
        Trace('a');
        return std::make_unique<DC>(true);
    }
    HWND GetHandle() const override { return handle ? reinterpret_cast<HWND>(31) : nullptr; }
    void Invalidate(HWND h,const RECT* rect,bool erase) override {
        Check(h==GetHandle());
        device_test::Invalidate(erase,rect);
    }
    void ClearWindowCursor() override { Trace('Z'); }
    std::intptr_t WindowProc(unsigned msg,std::uintptr_t w,std::intptr_t l) override {
        return Base(msg,U(w),U(l));
    }
};
struct Attachment final : WD3DViewport::Attachment { ~Attachment() override { Trace('p'); } };
struct Backend final : RendererProbe {
    gal::DeviceStatus Test() override { Trace('T'); return gal::DeviceStatus::Ready; }
    void Present(U flags) override { Trace('P',flags); }
};
struct Client final : ID3DDeviceClient {
    void Refresh(bool,const WindowRect*) override { std::abort(); }
    void OnDeviceCreated(bool) override { std::abort(); }
    void OnDeviceLost(bool final) override { Trace('L',final); }
    void Render() override { Trace('r'); }
};
struct Pool final : D3DDeviceServices {
    void RestoreResources(bool) override { std::abort(); }
    void LoseResources() override { Trace('l'); }
    void ShutdownResources() override { Trace('S'); }
    void ResetCache() override { std::abort(); }
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { std::abort(); }
    CD3DDevice::Texture LoadTexture(const char*,Moho::ResourceWatcher*,bool) override { std::abort(); }
    CD3DDevice::Texture CreateTexture(U,U,U,bool) override { std::abort(); }
};
struct Indices final : ID3DIndexSheet {
    U id;
    explicit Indices(U i) : id(i) {}
    ~Indices() override { Trace('i',id); }
    U GetCount() const override { std::abort(); }
    void Bind() override { std::abort(); }
    void Unbind() override { std::abort(); }
};
static std::unique_ptr<WD3DViewport> view;
static Client client;
static void PrepareViewport() {
    auto& game=CD3DDevice::Get();
    game.mClient=&client;
    game.SetResources(std::make_unique<Pool>());
    resources[7]=std::make_shared<U>(7);
}
static void Construct(bool parent,const char* name,Dimensions size) {
    static Window parentWindow;
    auto host=std::make_unique<Window>();
    WindowHost* parentHost=parent ? &parentWindow : nullptr;
    view=std::make_unique<WD3DViewport>(std::move(host),parentHost,name,WindowSize{size.width,size.height});
    Check(!view->mAttachment);
    const auto* events=view->GetEventTable();
    Check(events==view->GetEventTable());
    for (int i=0; i<2; ++i) Trace('t',events[i].first,events[i].last,events[i].event);
    view->OnDeviceCreated(true);
    view->Render();
    view->Slot214();
    view->OnDeviceLost(true);
    Trace('N',bool(view->GetPrimitiveBatch()));
}
static void Configure(bool active,bool paint,bool visible,bool cursor,bool windowsCursor) {
    if (active) {
        gal::DeviceContext c(gal::DeviceContext::D3D9);
        gal::Device::Create<Backend,Backend>(c);
    } else gal::Device::Destroy();
    auto& game=CD3DDevice::Get();
    game.mReady=visible;
    game.mCursorVisible=visible;
    game.mPaintBackground=paint;
    game.mCursor.texture=cursor ? Ref<gal::Texture>(7) : nullptr;
    game.windowsCursor=windowsCursor;
}
static void Refresh(bool erase,int x,int y) {
    auto& game=CD3DDevice::Get();
    game.mClient=view.get();
    Check(game.Refresh());
    const WindowRect rect{x,y,area.width,area.height};
    game.GetClient()->Refresh(erase,&rect);
    game.mClient=&client;
}
static void Attach() {
    if (!view->mAttachment) view->mAttachment=std::make_unique<Attachment>();
}
static void Erase() { DC dc(false); view->OnEraseBackground(dc); }
static void Paint() { view->OnPaint(); Trace('v',bool(view->mAttachment)); }
static U Message(U message,U w,U l) { return U(view->WindowProc(message,w,l)); }
static void ReleaseWindow() { view.reset(); }
static void ShutdownCases() {
    for (int i=0; i<4; ++i) {
        Configure(true,false,false,false,false);
        std::unique_ptr<ID3DIndexSheet> secondary;
        if (i&1) QuadBuffers::Get().ResetIndices(std::make_unique<Indices>(1));
        if (i&2) secondary=std::make_unique<Indices>(2);
        ShutdownGraphics(secondary,ClearCache);
        Check(!secondary && !gal::Device::GetInstance());
    }
}
} // namespace device_test
#include "cd3dwindow_script.inc"
int main(int argc,char** argv) { return device_test::Run(argc>1 ? std::atoi(argv[1]) : 4096); }
