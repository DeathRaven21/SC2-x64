#include "stock_frame_view.h"
#include "stock_build_input.h"
#include "../src/moho/SceneShadows.h"

namespace stockframe {
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    Require(a.size()==b.size(),"Frame dimensions");
    unsigned count=0;
    for (std::size_t i=0;i<a.size();++i) count+=a[i]!=b[i];
    return count;
}

void Render(stockworld::Session& s) {
    View view(s,*renderer,*device);
    auto& world=view.world;
    UserOrderContext emptyOrders{s.driver,s.db,s.view};
    emptyOrders.rules=s.orders.rules;
    UserFrameReceiver empty(emptyOrders,world.map->Width(),world.map->Height());
    draw::SceneShadows shadows(*renderer,view.library,*device,*world.map);
    auto prepare=[&](UserFrameReceiver& receiver) {
        Require(shadows.Prepare(receiver,ResourceManager::Get(),view.controller,1,
                                *world.environment),"Prepare shadows");
        for (int i=0;i<3000 && !shadows.Ready();++i) Sleep(2);
        Require(shadows.Ready(),"Shadow texture timeout");
    };
    auto capture=[&](const char* path=nullptr) {
        draw::TerrainTargets inputs{};
        Require(shadows.Draw(inputs),"Draw shadows");
        Require(unsigned(bool(inputs.shadow))+unsigned(bool(inputs.shadowDepth))==
                unsigned(shadows.Layout().Enabled()),"Shadow sampler");
        view.Draw(&view.scene,inputs);
        return Readback(*renderer,view.target.Color(),path);
    };
    auto check=[&](float x,float z,float zoom,int quality,bool save,bool fallback=false) {
        view.Focus(x,z,zoom);
        view.Prepare();
        auto baseline=view.Capture(&view.scene);
        auto head=renderer->GetContext().heads.front();
        if (fallback) head.depthFormats.clear();
        Require(shadows.Initialize("/maps/SC2_MP_001",quality,head),"Shadow settings");
        auto& layout=shadows.Layout();
        std::printf("Shadow settings %u color %u depth %u texture %d\n",
                    layout.color.width,layout.color.format,layout.depth.format,layout.depth.asTexture);
        prepare(s.receiver);
        auto full=capture(save?output:nullptr);
        auto first=shadows.Counts();
        prepare(s.receiver);
        auto repeat=capture();
        prepare(empty);
        auto unshadowed=capture();
        Require(!shadows.Counts().draws,"Empty shadow draw");
        prepare(s.receiver);
        auto restored=capture();
        view.library.Verify();
        Require(shadows.Initialize("/maps/SC2_MP_001",0),"Disable shadows");
        prepare(s.receiver);
        auto disabled=capture();
        auto off=Changed(baseline,disabled),reset=Changed(full,unshadowed);
        auto delta=Changed(full,baseline),drift=Changed(full,repeat)+Changed(full,restored);
        std::printf("Shadow %d %.1f %.1f range %.1f candidates %u enabled %u casters %u groups %u draws %u changed %u clear %u off %u repeat %u\n",
                    quality,x,z,zoom,first.visible,first.eligible,first.casters,first.groups,
                    first.draws,delta,reset,off,drift);
        Require(first.draws && first.casters && delta && reset && !off && !drift,"Shadow pixels");
    };
    check(663,342,40,2,true);
    check(709.5f,286.5f,40,1,false);
    check(672,313,135,2,false);
    check(663,342,40,2,false,true);
    view.library.Verify();
}

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    stockbuild::WithSession(sim,client,Render);
}
} // namespace stockframe

int main(int argc,char** argv) {
    using namespace stockframe;
    if (argc!=4) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Display display;
        renderer=&display.Open();
        UserUnit::RegisterReflection();
        CDiskWatchHost watch;
        D3DResourceCalls calls;
        calls.watch=&watch;
        calls.resources=&ResourceManager::Get();
        calls.read=DISK_CopyFile;
        CD3DDeviceResources resources(calls);
        device=&resources;
        output=argv[3];
        return stockskirmish::Run(false,Observe,argv[1],argv[2],device);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Shadow frame check failed at %s\n",e.what());
        return 1;
    }
}
