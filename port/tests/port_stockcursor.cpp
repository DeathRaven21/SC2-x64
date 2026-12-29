#include "stock_frame_view.h"
#include "stock_build_input.h"
#include "stock_cursor.h"
#include "../src/moho/UnitOverlay.h"

namespace stockframe {
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;
const char* buildImage=nullptr;
const char* patrolImage=nullptr;

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    Require(a.size()==b.size(),"Frame dimensions");
    unsigned count=0;
    for (size_t i=0;i<a.size();++i) count+=a[i]!=b[i];
    return count;
}

struct CursorScene final : draw::SceneGeometry {
    View& view;
    stockworld::Session& s;
    draw::UnitOverlay overlay;
    MauiCursorUI pointer;
    explicit CursorScene(View& v)
        : view(v),s(v.session),overlay(v.library),pointer(v.device,overlay) {
        if (!pointer.Attach(s.widget,s.input,s.world,s.services,s.cursorState,stockcursor::setup,&s.orders))
            throw std::runtime_error(pointer.Error());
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
        Require(pointer.Draw(c,{float(s.event.x),float(s.event.y)}),"Cursor draw");
    }
    void Step(float dt=0,bool worldHover=true) {
        if (!pointer.Advance(dt,worldHover)) throw std::runtime_error(pointer.Error());
    }
};

void Render(stockworld::Session& s) {
    View v(s,*renderer,*device);
    v.Focus(663,342,40);
    v.Prepare();
    CursorScene scene(v);
    auto before=v.Capture(&v.scene);
    auto* commander=s.receiver.FindUnit({0});
    Require(commander,"Commander");
    s.Select(*commander);
    auto cursor=s.Aim({652,s.sim.mMap->SurfaceHeight(652,346),346});
    auto& e=s.event;
    e.keyCode=e.modifiers=0;
    e.type=MET_MouseEnter;
    s.input.Handle(e,cursor);
    e.type=MET_MouseMotion;
    s.input.Handle(e,cursor);
    Require(s.input.mouse.inside,"Mouse entered world");
    scene.Step();
    auto* pointer=scene.pointer.Current();
    auto texture=[&](const char* filename,int hotspot) {
        std::string full=std::string("/textures/ui/common/game/cursors/")+filename+".dds";
        auto expected=device->LoadCachedTexture(full.c_str(),nullptr,false);
        if (!expected || pointer->mTexture!=expected || pointer->mHotspot.x!=hotspot ||
                pointer->mHotspot.y!=hotspot) throw std::runtime_error("Expected "+full);
    };
    auto report=[&](const char* mode,const char* image) {
        auto frame=v.Capture(&scene,image);
        unsigned changed=Changed(before,frame);
        std::printf("%s hotspot %d %d changed %u pixels at %.0f %.0f\n",mode,
                    pointer->mHotspot.x,pointer->mHotspot.y,changed,e.x,e.y);
        Require(changed>0,"Composited cursor");
        const auto size=pointer->mTexture->GetSize();
        float left=e.x-pointer->mHotspot.x,top=e.y-pointer->mHotspot.y;
        for (size_t i=0;i<before.size();++i) if (before[i]!=frame[i]) {
            float x=float(i%width),y=float(i/width);
            Require(x>=left && y>=top && x<left+size.x && y<top+size.y,"Cursor bounds");
        }
        return frame;
    };
    texture("selectable",2);
    auto normal=report("Normal",output);
    stockskirmish::Script(s.L,"UI_HideCursor()");
    Require(v.Capture(&scene)==before,"Hidden cursor");
    stockskirmish::Script(s.L,"UI_ShowCursor()");
    Require(v.Capture(&scene)==normal,"Restored cursor");
    auto overHud=[&] {
        scene.Step(.2f,false);
        Require(s.input.mouse.inside,"HUD retains the window pointer");
        texture("selectable",2);
        stockskirmish::Script(s.L,"assert(not world.bMouseIn and not world.LastCursor "
            "and not world.TargetDecal and not GetCursor()._animThread)");
        Require(v.Capture(&scene)==normal,"Default pointer over HUD");
    };
    s.cursorState.current.hoveredCommand=42;
    scene.Step();
    texture("waypoint-hover",7);
    overHud();
    scene.Step(); // A panel can close without moving the mouse.
    texture("waypoint-hover",7);
    s.input.canConvert=true;
    scene.Step();
    texture("patrol",15);
    s.input.canConvert=false;
    s.cursorState.current.hoveredCommand=~0u;
    scene.Step();
    texture("selectable",2);
    stockskirmish::Script(s.L,"choosePower(commander)");
    scene.Step();
    texture("selectable-01",2);
    auto build=report("Build",buildImage);
    scene.Step(.08f);
    texture("selectable-01",2);
    scene.Step(.004f);
    texture("selectable-02",2);
    Require(v.Capture(&scene)!=build,"Animated build texture");
    // A stall can wake the animation once. The next texture then
    // receives a full wait, regardless of the previous overshoot.
    scene.Step(.5f);
    texture("selectable-03",2);
    scene.Step(.08f);
    texture("selectable-03",2);
    scene.Step(.004f);
    texture("selectable-04",2);
    for (int i=0;i<4;++i) scene.Step(.084f);
    Require(v.Capture(&scene)==build,"Build frame wrap");
    stockskirmish::Script(s.L,"mode.EndCommandMode(true)");
    scene.Step();
    Require(v.Capture(&scene)==normal,"Return from build");
    stockskirmish::Script(s.L,"mode.StartCommandMode('order',{name='RULEUCC_Patrol'})");
    scene.Step();
    texture("patrol-01",15);
    auto patrol=report("Patrol",patrolImage);
    Require(patrol!=normal && patrol!=build,"Distinct patrol cursor");
    stockskirmish::Script(s.L,"mode.EndCommandMode(true)");
    scene.Step(.1f);
    Require(v.Capture(&scene)==normal,"Cancel patrol");
    stockskirmish::Script(s.L,"mode.StartCommandMode('order',{name='RULEUCC_Attack'})");
    scene.Step();
    texture("attack-01",15);
    auto attack=report("Attack",nullptr);
    s.input.Handle(e,cursor); // Cache the same order on a world mouse motion.
    stockskirmish::Script(s.L,"assert(world.LastCursor and world.TargetDecal and world.DecalScale)");
    overHud();
    s.input.Handle(e,cursor);
    scene.Step();
    texture("attack-01",15);
    stockskirmish::Script(s.L,"assert(world.bMouseIn and world.TargetDecal and GetCursor()._animThread)");
    Require(v.Capture(&scene)==attack,"Attack cursor on world reentry");
    std::puts("HUD crossing restored waypoint and attack cursors");
    scene.Step(.751f);
    texture("attack-02",15);
    for (int i=0;i<8;++i) scene.Step(.084f);
    texture("attack-10",15);
    Require(attack!=normal && attack!=patrol,"Distinct attack cursor");
    stockskirmish::Script(s.L,"mode.EndCommandMode(true)");
    scene.Step();
    stockskirmish::Script(s.L,"assert(not world.TargetDecal)");
    Require(v.Capture(&scene)==normal,"Cancel attack");
    e.type=MET_MouseExit;
    s.input.Handle(e,cursor);
    Require(v.Capture(&scene)==before,"Mouse left the viewport");
    Require(commander->mQueue->Commands().empty(),"Cursor modes do not queue work");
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
        output=argv[3];buildImage=argv[4];patrolImage=argv[5];
        return stockskirmish::Run(false,Observe,argv[1],argv[2],device);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock cursor check failed at %s\n",e.what());
        return 1;
    }
}
