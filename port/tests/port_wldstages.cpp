#include "SessionLaunch.h"
#include "WldSessionUI.h"
#include "WldUIProvider.h"
#include "D3DResources.h"
#include "wldstages_fixture.h"

namespace wldstages {
using namespace Moho;
struct Clients : CClientManagerImpl {
    Clients() : CClientManagerImpl(1,0,true) {}
    void Ready() override { Log('Y'); }
    bool EveryoneReady() const override { return wldstages::EveryoneReady(); }
    bool CheckTimeouts() override { return Timeout(); }
};
struct Texture : DeferredResource {
    const char* GetName() const override { return "scene.dds"; }
    bool IsReady() const override { return SheetsReady(); }
};
struct Native : IWldUIProvider,ID3DDeviceResources {
    SessionPhase phase;
    SessionLaunchQueue queue{phase};
    WldSessionUI stages{phase,queue};
    Clients clients;
    bool showUI=true;
    void StartLoadingDialog(const std::string&) override { std::abort(); }
    void UpdateLoadingDialog(float) override { std::abort(); }
    bool StopLoadingDialog() override { std::abort(); }
    void StartWaitingDialog() override { Log('W'); }
    void StopWaitingDialog() override { Log('D'); }
    void UpdateWaitingDialog(float) override { std::abort(); }
    void PrefetchTextures() override { Log('P'); }
    bool TexturesReady() const override { return MauiReady(); }
    void CreateGameInterface(bool replay) override { Log(replay?'R':'G'); }
    void CreateNewUI() override { Log('N'); }
    void PostNewUIInit() override { Log('I'); }
    void OnStart() override { Check(phase.phase==11);Log('S'); }
    void DestroyGameInterface() override { std::abort(); }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override {
        std::abort();
    }
    std::shared_ptr<DeferredResource> RequestTexture(const char* name) override {
        Check(!std::strcmp(name,"scene.dds"));
        Log('T');
        return std::make_shared<Texture>();
    }
    void Begin(bool replay,U value) {
        auto launch=std::make_unique<SessionLaunch>();
        launch->mReplay=replay;
        queue.Begin(std::move(launch));
        phase.phase=value;
        stages.provider=[this] { return showUI?this:nullptr; };
        stages.resources=this;
        stages.textures.Queue("scene.dds");
        stages.attach=[this]{ Check(!queue.Pending());Log('A'); };
        stages.sampleMemory=[this]{ Check(phase.phase==9);Log('M'); };
        stages.poll=[]{ Log('p'); };
        stages.release=[]{ Log('r'); };
        stages.showTimeout=Show;
        stages.hideTimeout=Hide;
    }
    bool Advance(bool available,bool exit) {
        showUI=available;
        phase.pendingExit=exit;
        return stages.Advance(clients);
    }
    U Phase() const { return U(phase.phase); }
    U Pending() const { return !!queue.Pending(); }
    void CheckTimeouts(bool present) { stages.UpdateTimeouts(present?&clients:nullptr); }
};
} // namespace wldstages

int main(int argc,char** argv) { return wldstages::Run<wldstages::Native>(argc,argv); }
