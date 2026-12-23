#include "stock_frontend_native.h"
#include "worldview_native.h"
#include "worldclump_fixture.h"
#include "StrategicScene.h"
#include "StrategicSettings.h"
#include "UserFrame.h"
#include "StretchCursor.h"

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* path:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(path,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};

void Test(stockfrontend::Context& context,RRuleGameRules* rules,bool controller) {
    auto& ui=context.ui;
    const auto bindings=ui.actions.Size();
    const auto pending=ui.textures.WidgetCount();
    ui.textures.collecting=true;
    worldselect::Data data;
    worldselect::Native world(data,rules);
    world.army.mPersonality="Human";
    world.view.army=0;
    world.view.lua=context.L;
    world.orders.allowEndMode=[](bool) { return false; };
    UserOrderContext events{world.driver,world.db,world.view};
    events.rules=rules;
    UserFrameReceiver frames(events,16,16);
    for (unsigned i=0;i<2;++i) {
        auto& unit=world.units[i];
        unit.mBlueprint=static_cast<RUnitBlueprint*>(rules->AtOrdinal(0));
        unit.mBuilder.Set(world.units+2);
        unit.mPosition={i?.5f:-.5f,0,0};
    }

    draw::Camera camera;
    camera.matrices.viewProjection={};
    for (int i=0;i<4;++i) camera.matrices.viewProjection.row[i][i]=1;
    camera.size={1280,720};
    float distance=StrategicSettings::zoomLowerBound;
    StrategicView view(&world.orders);
    ReticleHost reticleHost;
    UIReticleManager reticle(reticleHost);
    StrategicSceneHost host;
    host.Attach(ui);
    host.camera=&camera;
    host.distance=[&] { return distance; };
    host.projection.gamepad=controller;
    host.reticle=&reticle;
    StrategicScene scene(view,host);
    Require(scene.Initialize() && view.Active(),"strategic scene startup");
    Require(scene.Sounds().at("rollover")=="SC2/SC2/Interface/Research/snd_UI_Research_Rollover",
            "strategic settings");
    auto* front=scene.Foreground();
    auto* back=scene.Background();
    Require(front && front==ui.stack.Find("strategic_view") && !front->visible,"foreground");
    Require(back && back==ui.stack.Find("strategic_bg") && !back->visible,"background");
    Require(front->Find("count_lrg") && front->Find("cb_lrg"),"marker templates");
    Require(ui.stack.Animations(back)->Find("fade_in"),"background fade");
    auto layers=front->Layers().size();
    auto initial=ui.textures.WidgetCount();
    scene.Update();
    Require(scene.Shown() && back->visible,"inclusive zoom boundary");
    frames.UnitCreated().Notify(world.units);
    scene.Update();
    Require(view.Clumps().size()==1 && !view.Clumps()[0].visible,"one ready unit");
    frames.UnitCreated().Notify(world.units+1);
    scene.Update();
    auto* marker=front->Find("clump_1");
    auto* label=front->Find("label_1");
    Require(marker && label && marker==scene.Widget(view.Clumps()[0]) && label->parent==marker,
            "builder group widgets");
    Require(marker->visible && label->visible && label->style.text=="2","ready unit count");
    Require(view.Clumps()[0].screenX==640 && view.Clumps()[0].screenY==360,"projected center");
    Require(ui.textures.WidgetCount()>initial,"marker texture queue");
    MauiEvent click;
    click.type=EMauiEventType(22);
    Require(ui.ticks.Dispatch(*marker,click) && world.view.selected.size()==2,"SelectClump");
    Require(marker->checked==controller,"controller checkbox");
    distance-=1;
    scene.Update();
    Require(!scene.Shown() && view.fading && back->visible,"zoom fade begins");
    ui.stack.Update(10);
    Require(!view.fading && !back->visible,"fade completes");

    ui.host.current=ui.host.capture=marker;
    ui.ticks.focus=label;
    reticle.overlayTarget=marker;
    world.view.army=~0u;
    ++distance;
    scene.Update();
    Require(scene.Shown() && view.Clumps().empty() && front->Layers().size()==layers,"focus army change");
    Require(!ui.host.current && !ui.host.capture && !ui.ticks.focus && !reticle.overlayTarget,
            "released marker handles");
    Require(ui.textures.WidgetCount()==initial,"released deferred texture");
    world.view.army=0;
    scene.Update();
    auto commands=world.orders.Selected();
    view.Issued(commands);
    scene.Update();
    Require(view.Clumps().size()==1 && front->Find("clump_2") && front->Find("label_2"),
            "command group keeps increasing id");
    frames.UnitRemoved().Notify(world.units+1);
    scene.Update();
    Require(!front->Find("clump_2")->visible,"unit removal");
    scene.Shutdown();
    Require(!frames.UnitCreated().First() && !frames.UnitRemoved().First(),"listeners released");
    Require(!ui.stack.Find("strategic_view") && !ui.stack.Find("strategic_bg") &&
            ui.actions.Size()==bindings && view.Clumps().empty(),"strategic shutdown");
    Require(ui.textures.WidgetCount()==pending && !lua_gettop(context.L),"resources released");
    ui.textures.collecting=false;
    ui.textures.ClearPending();
    std::printf("strategic scene controller=%u, %zu base layers\n",unsigned(controller),layers);
}
} // namespace

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        bindtest::Entities resources;
        bindtest::EntitiesSession catalog(worldselect::strategicUnits);
        catalog.Publish();
        Mount mount;
        stockfrontend::Context context;
        for (bool controller:{false,true}) Test(context,catalog.rules.get(),controller);
        std::puts("stockstrategicscene passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"stockstrategicscene: %s\n",error.what());
        return 1;
    }
}
