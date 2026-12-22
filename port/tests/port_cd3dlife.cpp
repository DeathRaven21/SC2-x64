#include "cd3d_probe.h"
#include "cd3dlife_fixture.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/Console.h"
#include "../src/moho/D3DDeviceConsole.h"
#include "../src/moho/D3DTargets.h"
#include "../src/moho/EngineStats.h"
#include "gpg/MeshFormatter.h"

namespace device_test {
static CD3DDevice& d() { return CD3DDevice::Get(); }

struct Backend final : RendererProbe {
    gal::OutputContext heads[2];
    ~Backend() override { if (c.HeadCount() >= 1 && c.HeadCount() <= 2) Trace('D',d().mReady,Id(d().mCursor.texture)); }
    void Initialize(const DeviceContext& cfg) {
        c = cfg;
        for (U i=0; i<2; ++i) {
            heads[i].colors[0] = Ref<gal::RenderTarget>(1+i);
            heads[i].depth = Ref<gal::DepthStencilTarget>(3+i);
        }
    }
    gal::OutputContext& GetHeadOutput(unsigned i) override {
        Trace('H',i);
        return heads[i];
    }
    const gal::OutputContext& GetHeadOutput(unsigned i) const override {
        Trace('h',i);
        return heads[i];
    }
    void Reset(const DeviceContext& cfg) override {
        TraceReset(cfg,&cfg==&c);
        Trace('x',resources[1].use_count(),resources[2].use_count(),
              resources[3].use_count(),resources[4].use_count());
        c = cfg;
    }
    gal::DeviceStatus Test() override { Trace('?',status); return gal::DeviceStatus(status); }
    void Present(U flags) override { Trace('P',flags); }
    std::shared_ptr<gal::RenderTarget> CreateRenderTarget(const gal::RenderTargetContext& cfg) override {
        Trace('G',cfg.width,cfg.height,cfg.format,cfg.asTexture,cfg.option1c);
        return failFactory ? nullptr : Ref<gal::RenderTarget>(5);
    }
    std::shared_ptr<gal::DepthStencilTarget> CreateDepthStencilTarget(
            const gal::DepthStencilTargetContext& cfg) override {
        Trace('g',cfg.width,cfg.height,cfg.format,cfg.asTexture,cfg.option1c,cfg.option20);
        return failFactory ? nullptr : Ref<gal::DepthStencilTarget>(6);
    }
};
struct Client final : ID3DDeviceClient {
    void Refresh(bool erase,const WindowRect* rect) override { Trace('F',erase,bool(rect)); }
    void OnDeviceCreated(bool init) override { Trace('c',init,d().mReady); }
    void OnDeviceLost(bool final) override { Trace('l',final,d().mReady); }
    void Render() override { Trace('R'); }
};
struct Shaders final : D3DShaderLibrary {
    ~Shaders() override { Trace('z'); }
    void Load() override { Trace('L',this==d().GetShaders()); }
    void SetAnisotropicFiltering(unsigned level) override { Trace('A',level); }
};
struct Source final : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {texWidth,texHeight,0}; }
    std::shared_ptr<gal::Texture> GetTexture() const override { Trace('t',7); return Ref<gal::Texture>(7); }
};
struct Pool final : D3DDeviceServices {
    void RestoreResources(bool initial) override { Trace('U',initial,mDevice==&d()); }
    void LoseResources() override { Trace('u'); }
    void ShutdownResources() override { Trace('X'); }
    void ResetCache() override { Trace('K'); }
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char* path) override {
        ShaderPath(path);
        return std::make_unique<Shaders>();
    }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,Moho::ResourceWatcher*,bool) override { std::abort(); }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U x,U y,U format,bool alternate) override {
        Trace('N',x,y,format,alternate);
        return std::make_shared<TextureSheet>(9);
    }
    void RestoreWindow(void* window) override { Trace('W',Pointer(window),SW_RESTORE); }
};
struct Listener final : D3DDeviceListener {
    U id;
    void OnDeviceEvent(const SD3DDeviceEvent&) override;
};
static Client client;
static Listener listeners[4];
static void Subscribe(U i) { d().Subscribe(listeners[i]); }
void Listener::OnDeviceEvent(const SD3DDeviceEvent& e) {
    ListenerEvent(id,e.type,e.initialOrFinal,d().mReady,d().mPaintBackground);
    if (!mutate) return;
    if (id==0 && e.type==SD3DDeviceEvent::Created && e.initialOrFinal) {
        listeners[1].Unlink();
        Subscribe(3);
    }
    if (id==2 && e.type==SD3DDeviceEvent::Lost) Unlink();
}
static void Options(CD3DDevice& instance) {
    Trace('a',instance.mReady,instance.mBlankFrame,instance.mCursorVisible,instance.mPaintBackground,
          instance.mSoftwareVP,instance.mDebug,instance.mInScene);
}
static void Setup() {
    auto& registry = Console::Get();
    for (auto* name: declarations) {
        auto* cmd = registry.Find(name);
        Check(cmd);
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
    }
    Console local;
    {
        D3DDeviceCommands commands(local);
        CheckVariables([&](const char* line) { local.Execute(line); },[](U i) {
            using D=CD3DDevice;
            U values[]{U(D::graphicsFidelity),U(D::graphicsFidelitySupported),
                       U(D::shadowFidelity),U(D::shadowFidelitySupported),
                       U(D::waterFidelity),U(D::waterFidelitySupported),
                       D::useRefRast,D::forceSoftwareVP,D::noPureDevice,D::forceDebug,D::windowsCursor};
            return values[i];
        });
    }
    for (auto* name:declarations) Check(!local.Find(name));
    for (U i=0; i<4; ++i) {
        CD3DDevice::forceSoftwareVP = i&1;
        CD3DDevice::forceDebug = i&2;
        CD3DDevice instance;
        Options(instance);
        listeners[i].id = i;
    }
    Check(&d()==&CD3DDevice::Get());
    Options(d());
    d().SetResources(std::make_unique<Pool>());
    for (U i=1; i<=9; ++i) resources[i]=std::make_shared<U>(i);
}
static void Start(const DeviceContext& c, bool hardware, bool software) {
    gal::Device::Create<Backend,Backend>(c);
    d().RenderFrame();
    for (U i=0; i<3; ++i) Subscribe(i);
    gal::MeshFormatter::hardwareInstancing = hardware;
    Check(d().Initialize(client,CommandLine(software?2:1,args)));
    Check(d().GetClient()==&client && d().GetResources()->mDevice==&d() && d().GetShaders());
    Check(d().Refresh());
    Trace('f',CD3DDevice::graphicsFidelitySupported,CD3DDevice::shadowFidelitySupported,
          gal::MeshFormatter::hardwareInstancing);
}
static void Inspect() {
    for (U i=0; i<4; ++i) {
        CD3DDevice::Color c;
        CD3DDevice::Depth z;
        if (i<2) { c=d().HeadColor(i); z=d().HeadDepth(i); }
        if (i==2) { c=d().DefaultColor(); z=d().DefaultDepth(); }
        if (i==3) { c=d().GetColor(); z=d().GetDepth(); }
        Trace('i',bool(c),bool(z),c?Id(c->GetTarget()):0,z?Id(z->GetDepth()):0);
        if (c && z) {
            auto* color=static_cast<CD3DRenderTarget*>(c.get());
            auto* depth=static_cast<CD3DDepthStencil*>(z.get());
            Check(color->mDevice==(i==2 ? nullptr : &d()) && depth->mDevice==color->mDevice);
            Check(color->mContext.asTexture && !depth->mContext.asTexture && depth->mContext.option1c==1);
        }
    }
}
static void Targets() {
    gpg::DListNode head;
    {
        CD3DRenderTarget color(&d(),Ref<gal::RenderTarget>(3));
        CD3DDepthStencil depth(&d(),Ref<gal::DepthStencilTarget>(4));
        color.MoveToTailOf(&head);
        depth.MoveToTailOf(&head);
        bool c=color.Create(), z=depth.Create();
        Trace('b',c,z,Id(color.GetTarget()),Id(depth.GetDepth()));
        color.mContext.asTexture=false;
        color.mContext.option1c=42;
        depth.mContext.asTexture=true;
        depth.mContext.option1c=42;
        color.mContext.sampleType=depth.mContext.sampleType=5;
        c=color.Configure(nullptr,127,255,63);
        z=depth.Configure(nullptr,511,1023,3);
        Trace('q',c,z,Id(color.GetTarget()),Id(depth.GetDepth()));
        Check(!color.mDevice && !depth.mDevice && color.mContext.sampleType==5 && depth.mContext.sampleType==5);
        color.Release();
        depth.Release();
        Check(!color.mTarget && !depth.mTarget);
    }
    Check(head.Empty());
}
static void Cursor() { Check(d().SetCursor({-73,54},std::make_shared<TextureSheet>(7))); }
static void Clone(U format,bool alternate) {
    auto source=std::make_shared<Source>();
    auto result=d().CloneTexture(source,format,alternate);
    Check(source.use_count()==1 && result.use_count()==1);
}
static void Select(U count) {
    if (count) {
        d().SetColor(d().HeadColor(count-1));
        d().SetDepth(d().HeadDepth(count-1));
    }
}
static void Frame(U mode,bool blank,bool in) {
    status=mode;
    d().SetBlankFrame(blank);
    d().mInScene=in;
    d().RenderFrame();
    auto* item=EngineStats::Get().GetItem("Render_PresentCount",false);
    Trace('v',d().mReady,d().mInScene,item ? U(item->mValue.load()) : ~0u);
}
static void ResetCurrent() { Check(d().Reset()); }
static void ResetTo(const DeviceContext& c) { Check(d().Reset(c)); }
static void Samples(U packed) { d().SetSamples(int32_t(packed)); }
static void Command(U i,const std::string& argument,U n) {
    ConsoleArgs values{declarations[i],argument,"extra"};
    values.resize(n);
    Console::Get().Find(declarations[i])->Execute(values);
}
static void Stop() {
    d().Shutdown();
    d().RenderFrame();
    Check(!d().mReady && !d().GetRenderer() && !d().GetShaders());
    for (auto& listener : listeners) listener.Unlink();
    d().SetColor({});
    d().SetDepth({});
    for (U i=1; i<=9; ++i) Trace('j',resources[i].use_count());
}
static void Complete() {
    // A malformed native context must not index past the two original slots.
    DeviceContext c(DeviceContext::D3D9);
    for (unsigned count : {0u,3u}) {
        c.heads.resize(count);
        gal::Device::Create<Backend,Backend>(c);
        Check(!d().Initialize(client,CommandLine(1,args)) && !d().Reset(c));
        gal::Device::Destroy();
    }
}
} // namespace device_test
#include "cd3dlife_script.inc"
int main(int argc,char** argv) { return device_test::Run(argc>1 ? std::atoi(argv[1]) : 2048); }
