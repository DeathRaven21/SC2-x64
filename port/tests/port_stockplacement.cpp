#include "stock_frame_view.h"
#include "stock_build_input.h"
#include "../src/moho/PlacementOverlay.h"
#include "../src/moho/UnitOverlay.h"

namespace stockframe {
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;
const char* invalid=nullptr;
const char* selection=nullptr;

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    Require(a.size()==b.size(),"Frame dimensions");
    unsigned count=0;
    for (size_t i=0;i<a.size();++i) count+=a[i]!=b[i];
    return count;
}

struct PlacementScene final : draw::SceneGeometry {
    View& view;
    stockworld::Session& s;
    draw::UnitOverlay overlay;
    draw::PlacementOverlay placement;
    explicit PlacementScene(View& v)
        : view(v),s(v.session),overlay(v.library),placement(v.renderer,v.library,v.device,overlay) {
        Require(placement.LoadLighting("/maps/SC2_MP_001"),"Placement lighting");
    }
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Depth(const draw::Camera& c,gal::RenderTarget* fog,bool water,unsigned mask) override {
        view.scene.Depth(c,fog,water,mask);
    }
    void Opaque(const draw::Camera& c,const draw::TerrainTargets& targets) override {
        view.scene.Opaque(c,targets);
    }
    void Blended(const draw::Camera& c,const draw::TerrainTargets& targets) override {
        view.scene.Blended(c,targets);
        Require(placement.Draw(c,targets),"Building preview draw");
        Require(placement.DrawBox(s.input,c),"Selection box draw");
    }
    Snapshot Capture(const WorldCursor& cursor,const char* name=nullptr) {
        Require(placement.Prepare(s.input,s.orders,s.world,s.services,cursor,s.camera),
                "Building preview update");
        for (int i=0;i<3000 && !placement.Ready();++i) Sleep(2);
        Require(placement.Ready(),"Placement textures");
        return view.Capture(this,name);
    }
};

void Render(stockworld::Session& s) {
    View v(s,*renderer,*device);
    v.Focus(663,342,40);
    v.Prepare();
    PlacementScene scene(v);
    auto& preview=scene.placement;
    auto before=v.Capture(&v.scene);
    auto& e=s.event;
    auto& input=s.input;
    auto* commander=s.receiver.FindUnit({0});
    Require(commander,"Commander");
    auto origin=s.Aim(commander->mPosition);
    e.keyCode=1;
    Require(input.Handle(e,origin) && input.SelectionDrag(),"Selection start");
    Require(before==scene.Capture(origin),"Box below drag threshold");
    e.x-=128;e.y+=80;e.type=MET_MouseMotion;
    Require(input.Handle(e,origin) && input.SelectionDrag()->Dragging(),"Mouse drag");
    auto box=scene.Capture(origin,selection);
    auto delta=Changed(before,box);
    std::printf("Selection pixels %u\n",delta);
    Require(delta>=128*80 && delta<132*84,"Drag coverage");
    input.CancelSelection();
    Require(before==scene.Capture(origin),"Removed selection box");

    s.Select(*commander);
    stockskirmish::Script(s.L,"choosePower(commander)");
    auto pick=[&](float x,float z) {
        return s.Aim({x,s.sim.mMap->SurfaceHeight(x,z),z});
    };
    auto verify=[&](const WorldCursor& cursor,const char* path,bool allowed) {
        auto image=scene.Capture(cursor,path);
        const auto& ghosts=preview.Ghosts();
        Require(ghosts.size()==1,"Single power preview");
        auto& g=ghosts.front();
        unsigned changed=Changed(before,image);
        std::printf("Preview %.1f %.1f %08x state %u tiles %u draws %u pixels %u\n",
                    g.position.x,g.position.z,g.color,unsigned(g.state),
                    preview.Tiles(),preview.ModelDraws(),changed);
        Require(g.color==(allowed?0xd800d800u:0xd8d80000u) && preview.ModelDraws() &&
                preview.Tiles() && changed>100,"Placement feedback");
        return image;
    };
    auto blocked=verify(pick(662,351),invalid,false);
    auto* bp=s.sim.mRules->FindUnit(RResId("uub0702"));
    BuildSite site{};
    WorldCursor cursor;
    bool found=false;
    for (int z=346; z>=336 && !found;--z) for (int x=652;x<678;++x) {
        if (!s.world.CanBuild(s.services,*bp,{float(x),float(z)},site)) continue;
        std::printf("Found candidate %d %d\n",x,z);
        cursor=pick(float(x),float(z));
        found=true;
        break;
    }
    Require(found,"Unoccupied generator site");
    auto allowed=verify(cursor,output,true);
    Require(Changed(allowed,blocked)>100,"Distinct site previews");
    Require(input.Handle(e,cursor) && input.BuildDrag(),"Start build drag");
    Require(allowed==scene.Capture(cursor),"Initial build drag");
    input.CancelBuild();
    stockskirmish::Script(s.L,"mode.EndCommandMode(true)");
    Require(before==scene.Capture(cursor) && preview.Ghosts().empty(),"Cleared preview");
    Require(commander->mQueue->Commands().empty(),"Previews do not queue work");
    v.library.Verify();
}
void Observe(Sim& sim,freshproduction::LocalClient& client) {
    stockbuild::WithSession(sim,client,Render);
}
} // namespace stockframe

int main(int argc,char** argv) {
    using namespace stockframe;
    if (argc!=6) return 2;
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
        output=argv[3];invalid=argv[4];selection=argv[5];
        return stockskirmish::Run(false,Observe,argv[1],argv[2],device);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock preview check failed at %s\n",e.what());
        return 1;
    }
}
