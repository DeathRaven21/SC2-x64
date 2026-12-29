#include "stock_player_strategic.h"
#include "../src/moho/CommandFeedback.h"
#include "../src/moho/StrategicSettings.h"
#include "../src/moho/UIFocusLua.h"
#include "../src/moho/ConstructionLua.h"
#include "../src/moho/GameRules.h"
#include "stock_play_audio.h"
#include "../src/moho/UserSessionLua.h"
#include "../src/moho/WorldCursorLua.h"
#include "stock_objective.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/UserPanel.h"
#include <cmath>

namespace stockstrategicplay {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
struct Host { HWND window=nullptr;bool quit=false; };
struct View {
    const STIMap& map;
    CameraImpl controller{map.Width(),map.Height()};
    void Focus(float x,float z,float distance) {
        gpg::Vector3 p{x,map.SurfaceHeight(x,z),z};
        ConfigureWorldCamera(controller,map,{0,0},{float(terrainframe::width),float(terrainframe::height)},&p,distance);
    }
};

// The native display supplies projection and scene order without issuing
// hardware calls. The HUD painter resolves the individual authored layers.
struct Batch {
    bool alpha=false,flushed=false;
    void SetProjection(const gpg::Matrix4&) {}
    void SetView(const gpg::Matrix4&) {}
    void Select(const char* name) { alpha=std::string(name)=="TAlphaBlendLinearSampleNoDepth"; }
    void Flush() { flushed=true; }
};

void Play(Sim& sim,freshproduction::LocalClient& client) {
    stockworld::Session s(sim,client);
    UIFocusBindings focus{s.groups,s.orders};
    ui::ConstructionBindings construction{s.groups,&s.construction};
    stockplay::PlayerLayers layers;
    stockplay::AudioScripts sounds{s.groups};
    UserSessionLuaBindings times{s.groups,s.orders};
    CommandFeedback feedback{ResourceManager::Get()};
    feedback.rules=s.sim.mRules;
    CommandFeedbackLuaBindings feedbackBindings{s.groups,feedback};
    s.Prepare("",[&](const SimFrame&) { sounds.Tick(); feedback.tick=sim.mTick; },nullptr,[&](lua_State* L) {
        layers.InitializeSkirmish(L);
        sounds.Install(L,false,true);
    });
    Host host;
    View view{*s.sim.mMap};
    view.Focus(s.initialFocus.x,s.initialFocus.z,55);
    stockplay::PlayerControls<Host,View> controls{host,s,view};
    controls.BindKeys();
    s.frameServices.cameras=&CameraList::Get();
    UserPanel units(s.L,s.orders);
    Script(s.L,"function CurrentTime() return GetGameTimeSeconds() end");
    WorldCursorLua pointer(s.widget,s.input,s.world,s.services,s.cursorState,&s.orders);
    stockobjective::Assets assets;
    ui::GameHud hud(assets);
    if (!hud.Load(s.L,terrainframe::width,terrainframe::height,true)) throw std::runtime_error(hud.Error());
    auto* L=s.L;
    units.AttachUnits();
    stockplay::PlayerRanges ranges{s};
    ranges.Bind();
    auto& viewState=ranges.strategic;
    stockplay::PlayerStrategic strategic{s,viewState};
    auto camera=[&](float value) {
        view.Focus(s.initialFocus.x,s.initialFocus.z,value);
        s.camera=view.controller.View();
        s.cursorState.viewDistance=view.controller.EyeRange();
        Require(view.controller.Distance()==value,"strategic fixture camera distance");
    };
    camera(StrategicSettings::zoomLowerBound);
    draw::Point2 mouse{-1,-1};
    std::vector<std::string> cues;
    strategic.Bind(assets,hud.Painter(),[&] { return view.controller.Distance(); },[&] { return mouse; },
                   [&](const char* path) { cues.emplace_back(path?path:""); });
    auto& scene=strategic.scene;
    auto* front=scene.Foreground();
    auto* back=scene.Background();
    auto& runtime=strategic.runtime;
    Require(front && back && front==runtime.stack.Find("strategic_view") &&
            back==runtime.stack.Find("strategic_bg"),"strategic scene aliases");
    Require(front->Find("count_lrg") && front->Find("cb_lrg") &&
            runtime.stack.Animations(back)->Find("fade_in"),"strategic templates and fade");
    const auto baseLayers=front->Layers().size();
    const char* rollover="SC2/SC2/Interface/Research/snd_UI_Research_Rollover";
    Require(scene.Sounds().at("rollover")==rollover,"stock rollover cue");
    Require(!front->visible && !back->visible,"initially hidden strategic view");
    auto layersShown=[&] {
        Batch batch;
        std::vector<const ui::Scene*> visible;
        strategic.display.Draw(0,batch,terrainframe::width,terrainframe::height,
                               [&](const ui::Scene& panel) { visible.push_back(&panel); });
        Require(batch.alpha && batch.flushed,"strategic display state");
        return visible;
    };
    std::vector<const ui::Scene*> full{front,back},background{back};
    Require(layersShown().empty(),"display before strategic view opens");
    auto step=[&](int count=1) {
        for (int i=0;i<count;++i) {
            client.Advance();
            units.AttachUnits();
            strategic.Advance(.1f,false);
            Require(!lua_gettop(L) && !lua_gettop(sim.mLua),"strategic tick stacks");
        }
    };
    auto toggle=[&] {
        controls.Key(VK_CONTROL,true,0);
        controls.Key('O',true,0);
        controls.Key('O',true,1u<<30);
        controls.Key('O',false,0);
        controls.Key(VK_CONTROL,false,0);
        Require(!lua_gettop(L),"Ctrl-O stack");
    };
    auto shown=[&](bool expected) {
        Require(viewState.Active()==expected && viewState.Requested()==expected &&
                GetUserOption(L,"strategic_overlay")==expected,"strategic view option");
        Require(scene.Shown()==expected && front->visible==expected && back->visible==expected,
                "strategic view visibility");
        Require(expected?layersShown()==full:layersShown().empty(),"strategic display order");
    };
    strategic.Advance(.1f,false);
    shown(true);
    Require(!strategic.Hit(0,0) && !strategic.Pointer({WM_LBUTTONDOWN,MK_LBUTTON,0},true),
            "authored templates must not intercept world clicks");
    toggle();
    step();
    shown(false);
    toggle();
    step();
    shown(true);
    std::puts("Ctrl-O toggled both shipped strategic scenes and left templates passive");

    // Spawn through the same simulation functions used by scenarios. All
    // orders, unit membership and marker updates use normal user frames.
    auto spawn=[&](const char* name,float dx,float dz) {
        auto p=s.initialFocus;
        p.x+=dx;
        p.z+=dz;
        p.y=s.sim.mMap->SurfaceHeight(p.x,p.z);
        char code[256];
        std::snprintf(code,sizeof code,
            "%s=assert(CreateUnitHPR('uul0101',1,%.6f,%.6f,%.6f,0,0,0)); id=%s:GetEntityId()",
            name,p.x,p.y,p.z,name);
        Script(sim.mLua,code);
        lua_getglobal(sim.mLua,"id");
        Require(lua_isnumber(sim.mLua,-1),"spawned tank identifier");
        unsigned id=unsigned(lua_tointeger(sim.mLua,-1));
        lua_pop(sim.mLua,1);
        return id;
    };
    unsigned idA=spawn("tankA",-12,8),idB=spawn("tankB",8,8);
    step(3);
    auto* a=s.receiver.FindUnit({idA});
    auto* b=s.receiver.FindUnit({idB});
    auto* engineer=s.receiver.FindUnit({1});
    Require(a && b && engineer && a!=b && a->mQueue && b->mQueue,"two tank frames");
    Require(viewState.Eligible(*a) && viewState.Eligible(*b) && !viewState.Eligible(*engineer),
            "human army combat unit eligibility");
    Require(viewState.Clumps().empty(),"ungrouped units without a common builder");
    UserSelection group;
    group.try_emplace(a,a);
    group.try_emplace(b,b);
    s.orders.Select(group);
    controls.Key('M',true,0);
    controls.Key('M',false,0);
    Require(GetUserCommandMode(L).name=="order","M starts move mode");
    auto goal=s.initialFocus;
    goal.z+=23;
    goal.y=sim.mMap->SurfaceHeight(goal.x,goal.z);
    auto target=s.Aim(goal);
    Require(target.valid && !target.target.Get(),"ground move target");
    s.event.keyCode=1;
    s.input.Handle(s.event,target);
    s.event.type=MET_ButtonRelease;
    s.event.modifiers=0;
    s.input.Handle(s.event,target);
    Require(a->mQueue->First() && b->mQueue->First(),"both tanks received the world order");
    Script(L,"assert(issued and table.getn(issued.Units)==2)");
    Require(viewState.Clumps().size()==1,"a move issued to two tanks creates a clump");
    strategic.Advance(.1f,false);
    const auto& clump=viewState.Clumps().front();
    auto* box=front->Find("clump_1");
    auto* label=front->Find("label_1");
    Require(clump.id==1 && clump.ReadyCount()==2 && clump.Contains(*a) && clump.Contains(*b) &&
            box && label && label->parent==box && box==scene.Widget(clump),"strategic command group widgets");
    Require(box->visible && label->visible && label->style.text=="2" && box->style.image.sheet,
            "prepared two-unit checkbox and label");
    Require(hud.Painter().Prepare(*box) && hud.Painter().Prepare(*label),
            "dynamic marker texture and count label font");
    const gpg::Rect2f viewport{0,s.camera.size.y,s.camera.size.x,0};
    auto pa=s.camera.Project(a->mPosition,viewport),pb=s.camera.Project(b->mPosition,viewport);
    int x=clump.screenX,y=clump.screenY;
    Require(std::abs(x-(pa.x+pb.x)/2)<=1 && std::abs(y-(pa.y+pb.y)/2)<=1,
            "projected two-unit midpoint");
    Require(strategic.Hit(x,y)==box,"strategic checkbox hit");
    std::puts("M grouped two UEF tanks at their projected midpoint");
    auto send=[&](UINT type,WPARAM state=0,bool enabled=true) {
        mouse={float(x),float(y)};
        Require(strategic.Pointer({type,state,MAKELPARAM(x,y)},enabled),"marker consumes click");
    };
    UserSelection single;
    single.try_emplace(engineer,engineer);
    s.orders.Select(single);
    send(WM_MOUSEMOVE);
    Require(cues.size()==1 && cues.back()==rollover && runtime.host.current==box && box->buttonState==1,
            "marker rollover sound");
    send(WM_MOUSEMOVE);
    Require(cues.size()==1,"a stationary marker does not repeat the cue");
    send(WM_LBUTTONDOWN,MK_LBUTTON);
    Require(strategic.Captured() && runtime.host.capture==box && box->buttonPressed,
            "marker owns left press");
    send(WM_LBUTTONUP,0,false);
    Require(!strategic.Captured() && !runtime.host.capture && !box->buttonPressed &&
            s.orders.Selected().size()==1,"release over a HUD control cancels");
    send(WM_LBUTTONDOWN,MK_LBUTTON);
    send(WM_LBUTTONUP);
    Require(s.view.selected.size()==2 && s.driver.mSelection.Contains(idA) &&
            s.driver.mSelection.Contains(idB) && !s.driver.mSelection.Contains(1),
            "clicking selects both grouped tanks");
    const auto countAfterRelease=cues.size();
    strategic.CaptureChanged();
    send(WM_MOUSEMOVE);
    Require(runtime.host.current==box && cues.size()==countAfterRelease,
            "release capture keeps hover without replaying the marker cue");
    send(WM_LBUTTONDOWN,MK_LBUTTON);
    strategic.CaptureChanged();
    Require(!strategic.Captured() && !runtime.host.current && !runtime.host.capture &&
            !box->buttonPressed && s.view.selected.size()==2,
            "losing capture before release cancels the marker press");
    s.orders.Select(single);
    send(WM_LBUTTONDOWN,MK_LBUTTON|MK_SHIFT);
    send(WM_LBUTTONUP,MK_SHIFT);
    Require(s.view.selected.size()==3 && s.driver.mSelection.Contains(idA) &&
            s.driver.mSelection.Contains(idB) && s.driver.mSelection.Contains(1),
            "Shift-click adds both tanks to an engineer");
    std::puts("Checkbox rollover, cancelled release, selection and Shift selection verified");

    send(WM_LBUTTONDOWN,MK_LBUTTON);
    strategic.Advance(.1f,true);
    Require(!scene.Shown() && !strategic.Captured() && !box->buttonPressed &&
            !runtime.host.current && !runtime.host.capture && !strategic.Hit(x,y),
            "modal suppresses a captured group");
    strategic.Advance(.1f,false);
    shown(true);
    s.frameServices.uiHidden=true;
    strategic.Advance(.1f,false);
    Require(!scene.Shown() && !strategic.Hit(x,y),"hidden HUD suppresses the group");
    s.frameServices.uiHidden=false;
    strategic.Advance(.1f,false);
    shown(true);
    camera(StrategicSettings::zoomLowerBound-1);
    strategic.Advance(0,false);
    Require(!scene.Shown() && viewState.fading && back->visible && !strategic.Hit(x,y),
            "strategic fade leaves background only");
    Require(layersShown()==background,"fade display order");
    strategic.Advance(10,false);
    Require(!viewState.fading && !back->visible && layersShown().empty(),"strategic fade completes");
    camera(StrategicSettings::zoomLowerBound);
    strategic.Advance(.1f,false);
    shown(true);
    send(WM_LBUTTONDOWN,MK_LBUTTON);
    toggle();
    strategic.Advance(.1f,false);
    shown(false);
    Require(!runtime.host.current && !runtime.host.capture && !box->buttonPressed,
            "toggle releases marker references");
    send(WM_LBUTTONUP);
    Require(!strategic.Captured() && s.orders.Selected().size()==3,"paired up does not escape to world");
    toggle();
    strategic.Advance(.1f,false);
    shown(true);
    Require(strategic.Hit(x,y)==box && front->Find("label_1")==label,
            "restoring overlay reuses group membership");
    std::puts("Modal, hidden HUD, display order, camera distance fade and Ctrl-O verified");

    // A member can disappear before the next input event. The receiver's
    // real removal listener must retire the group and all pointer aliases.
    s.orders.Select(single);
    send(WM_LBUTTONDOWN,MK_LBUTTON);
    Script(sim.mLua,"tankA:Destroy()");
    for (int i=0;i<20 && s.receiver.FindUnit({idA});++i) step();
    Require(!s.receiver.FindUnit({idA}) && s.receiver.FindUnit({idB}) &&
            viewState.Clumps().size()==1 && viewState.Clumps().front().ReadyCount()==1 &&
            front->Find("clump_1")==box && !box->visible && !label->visible &&
            !strategic.Hit(x,y) && !runtime.host.current && !runtime.host.capture,
            "one remaining tank is below the visibility threshold");
    Script(sim.mLua,"tankB:Destroy()");
    for (int i=0;i<30 && !viewState.Clumps().empty();++i) step();
    Require(viewState.Clumps().empty() && !runtime.host.current && !runtime.host.capture &&
            !front->Find("clump_1") && !front->Find("label_1") &&
            front->Layers().size()==baseLayers && !strategic.Hit(x,y),"removed group widget cleanup");
    send(WM_LBUTTONUP);
    Require(!strategic.Captured() && s.orders.Selected().size()==1 &&
            s.driver.mSelection.Contains(1),"removed group release");
    std::puts("One tank hid the group and the last removal cleared the active handles");
    step(80-int(sim.mTick));
    scene.Shutdown();
    Require(!runtime.stack.Find("strategic_view") && !runtime.stack.Find("strategic_bg"),
            "strategic scene shutdown");
    s.frameServices.cameras=nullptr;
    std::puts("stockstrategicplay passed");
}
} // namespace stockstrategicplay

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Moho::UserUnit::RegisterReflection();
        return stockskirmish::Run(false,stockstrategicplay::Play,argv[1]);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock strategic view check failed at %s\n",e.what());
        return 1;
    }
}
