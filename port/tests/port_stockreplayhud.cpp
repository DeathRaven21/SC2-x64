#include "rule_entities.h"
#include "../src/moho/DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_replay_session.h"
#include "terrain_frame_native.h"
#include "../src/moho/ReplayHud.h"
#include "../src/moho/UnitOverlay.h"
#include <filesystem>

namespace replayview {
using namespace terrainframe;
using Panel=ui::ReplayHud;
using Action=ui::ReplayAction;
namespace fs=std::filesystem;
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* devices=nullptr;
const char* output=nullptr;

void Observe(Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& control) {
    stockworld::Session s(sim,client);
    s.Prepare("");
    bool active=false;
    Library library;
    draw::UnitOverlay overlay(library);
    ui::ScenePainter painter(*devices);
    Panel panel;
    if (!painter.Initialize(s.L) || !panel.Initialize(painter,s.L,width,height))
        throw std::runtime_error("Replay HUD initialization "+painter.Error());
    World world("SC2_MP_001");
    TerrainRenderData gpu;
    draw::TerrainView terrain;
    draw::TerrainFrame frame;
    Require(gpu.Upload(*world.terrain,*renderer,*devices,library),"Terrain upload");
    Require(terrain.Resize(*renderer,width,height),"Terrain targets");
    auto target=terrain.Color();
    auto* commander=s.receiver.FindUnit({0});
    Require(commander!=nullptr,"Replay commander");
    auto center=commander->mPosition;
    CameraImpl controller(world.map->Width(),world.map->Height());
    ConfigureWorldCamera(controller,*world.map,{0,0},{float(width),float(height)},&center,80.f);
    frame.focusDistance=controller.EyeRange();
    auto draw=[&](const char* file=nullptr,const ui::Element* hover=nullptr) {
        Require(terrain.Draw(*renderer,library,*devices,gpu,*world.terrain,*world.environment,
                             controller.View(),frame,backdrop,{},nullptr,nullptr),"Underlying scene");
        gal::OutputContext context;
        gal::Viewport old;
        renderer->GetOutput(context);
        renderer->GetViewport(old);
        renderer->BeginScene();
        renderer->SetOutput({target,nullptr,~0u,~0u});
        renderer->SetViewport({0,0,width,height,0,1});
        bool ok=!active || panel.Draw(overlay.Primitives(),painter,{int(width),int(height),hover,nullptr,{}});
        renderer->EndScene();
        renderer->SetOutput(context);
        renderer->SetViewport(old);
        Require(ok,"Drawing replay HUD "+painter.Error());
        return Readback(*renderer,target,file);
    };
    auto element=[&](const char* name) -> const ui::Element& {
        auto* e=panel.Find(name);
        Require(e!=nullptr,"Missing replay HUD control "+std::string(name));
        return *e;
    };
    auto pick=[&](const char* name) -> const ui::Element& {
        auto& e=element(name);
        auto r=e.rect;
        int x=(r.x0+r.x1)/2,y=(r.y0+r.y1)/2;
        Require(panel.Pick(x,y)==&e && panel.Hit(x,y),"Replay HUD hit "+std::string(name));
        return e;
    };
    auto update=[&] {
        panel.Update(int(control.Beat()),0,control.Speed(),control.Paused(),control.Finished());
    };
    auto click=[&](const char* name) {
        Require(control.Apply(panel.Click(pick(name))),"Click "+std::string(name));
        update();
    };
    auto blank=draw();
    active=true;
    update();
    Require(control.Beat()==10 && element("label_clock").style.text=="00:00:01" &&
            element("label_speed_val").style.text=="0" && !element("b_end_lit").visible,
            "Replay setup");
    Require(panel.Click(element("b_play"))==Action::None &&
            panel.Click(pick("b_end"))==Action::End &&
            panel.Click(pick("b_pause"),2)==Action::None,"Ignore hidden and alternate controls");
    auto running=draw(output);
    Require(draw()==running && running!=blank &&
            draw(nullptr,&pick("b_speed_plus"))!=running,"HUD appearance and hover");
    click("b_pause");
    Require(control.Paused() && !control.Step() && control.Beat()==10 &&
            !element("b_pause").visible && draw()!=running,"Paused HUD");
    click("b_speed_plus");
    Require(control.Speed()==1 && element("label_speed_val").style.text=="1","Speed up");
    click("b_speed_minus");
    click("b_speed_minus");
    Require(control.Speed()==-1 && element("label_speed_val").style.text=="-1","Speed down");
    Require(control.Apply(Action::NormalSpeed) && control.Speed()==0,"Normal speed");
    panel.Resize(1366,768);
    pick("b_end");
    pick("b_speed_minus");
    click("b_play");
    panel.Resize(width,height);
    Require(!control.Paused() && draw()==running,"Resume");
    while (control.Step()) update();
    update();
    Require(control.Beat()==485 && control.Finished() && !control.EndRequested() &&
            element("label_clock").style.text=="00:00:48" && element("label_speed_val").style.text=="0" &&
            !element("b_speed_minus").enabled && !element("b_speed_plus").enabled &&
            !element("b_end").visible && !element("b_pause").enabled &&
            panel.Click(element("b_pause"))==Action::None && draw()!=running,"Final display");
    click("b_end_lit");
    Require(control.EndRequested(),"Leave replay");
    unsigned changed=0;
    for (unsigned i=0;i<running.size();++i) changed+=running[i]!=blank[i];
    std::printf("Replay HUD ticks %u sizes 1280x720 1366x768 changed %u\n",control.Beat(),changed);
    Require(changed>10000,"Missing replay HUD pixels");
    library.Verify();
}
} // namespace replayview

int main(int argc,char** argv) {
    using namespace replayview;
    if (argc!=5 || fs::exists(argv[3])) return 2;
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
        devices=&resources;
        output=argv[3];
        return stockreplay::Run(argv[4],Observe,argv[1],argv[2],devices);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Replay HUD failed at %s\n",e.what());
        return 1;
    }
}
