#include "strategicscene_fixture.h"
#include "worldview_native.h"
#include "worldclump_fixture.h"
#include "StrategicScene.h"
#include "StrategicSettings.h"
#include "UISceneAnimation.h"
#include "UISceneBindings.h"
#include "ScriptState.h"
#include "UserFrame.h"
extern "C" {
#include <lua.h>
}

namespace strategicscene {
using namespace Moho;
struct Native {
    ScriptState vm;
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext world;
    UserOrderContext orders{driver,db,world};
    SSTIArmyVariableData armies[2];
    std::unique_ptr<UserFrameReceiver> frames;
    std::unique_ptr<StrategicView> view;
    draw::Camera camera;
    float distance=0;
    ui::Scene front,back;
    ui::SceneAnimations animations;
    ui::SceneActions actions;
    StrategicSceneHost host;
    std::unique_ptr<StrategicScene> scene;
    explicit Native(RRuleGameRules* rules) {
        orders.rules=rules;
        world.lua=vm.Get();
        frames=std::make_unique<UserFrameReceiver>(orders,16,16);
        orders.armies={armies,armies+1};
        Check(!vm.Run(setup,"@strategy"));
        host.actions=&actions;
        host.load=[this](const char* name,const char* path) { return Load(name,path)?&front:&back; };
        host.remove=Close;
        host.transitions.show=[this](ui::Scene& scene) { events+=&scene==&front?'V':'S'; };
        host.transitions.hide=[this](ui::Scene& scene) { events+=&scene==&front?'H':'X'; };
        host.distance=[this] { events+='D';return distance; };
        host.animations=[this](ui::Scene* p) { Check(p==&back);return &animations; };
    }
    void Links(bool subscribed) {
        for (auto* channel:{&frames->UnitCreated(),&frames->UnitRemoved()}) {
            auto* first=channel->First();
            Check(bool(first)==subscribed && (!first || !channel->Next(*first)));
        }
    }
    void Begin(Trial t) {
        Check(!vm.Run(t.Init(),"@strategy"));
        world.army=t.Army();
        front.active=t.Active(true);
        front.visible=t.Visible(true);
        back.active=t.Active(false);
        back.visible=t.Visible(false);
        animations.items.clear();
        auto& animation=*animations.items.emplace_back(std::make_unique<ui::SceneAnimation>());
        animation.name=t.Animate()?"fade_in":"other";
        animation.rate=8;
        animation.last=6;
        animation.scene=&back;
        view=std::make_unique<StrategicView>(&orders);
        scene=std::make_unique<StrategicScene>(*view,host);
        Check(view->Clumps().empty() && !scene->Foreground() && !scene->Army() && scene->Sounds().empty());
        Check(!view->Active() && view->Requested() && !view->fading);
        StrategicSettings::zoomLowerBound=t.Bound();
        Enable(t.Requested());
        Check(scene->Initialize() && actions.Size()==1);
        Check(!vm.Run("assert(imports==1)","@strategy") && !lua_gettop(world.lua));
        Check(scene->Foreground()==&front && scene->Background()==&back);
        Links(true);
        Settings(scene->Sounds());
    }
    void Enable(bool enabled) { view->Enable(enabled); }
    void FrameUpdate(Frame f) {
        view->session=f.world?&orders:nullptr;
        world.army=f.army;
        host.hidden=f.hidden;
        host.cursorBlocked=f.blocked;
        StrategicSettings::viewClumping=f.clumping;
        host.camera=f.camera?&camera:nullptr;
        distance=Trial{trial}.Bound()+f.delta;
        scene->Update();
        view->session=&orders;
    }
    void Fade(bool show) { scene->Fade(show); }
    void Step(float seconds) { animations.items.front()->Update(seconds); }
    void Dump() {
        auto& anim=*animations.items.front();
        auto* army=scene->Army();
        Check(!army || army==armies || army==armies+1);
        State(view->Active(),view->Requested(),view->fading,front.visible,back.visible,
              scene->Shown(),army?U(army==armies+1):~0u,anim.state,anim.current,anim.elapsed,bool(anim.finished));
    }
    void End() {
        scene->Shutdown();
        Links(false);
        Check(!view->foreground && !view->background && !actions.Size() && !lua_gettop(world.lua));
        scene.reset();
        view.reset();
        Step(1);
    }
};
} // namespace strategicscene
int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::strategicUnits);
    catalog.Publish();
    strategicscene::Native driver(catalog.rules.get());
    return strategicscene::Run(driver,argc,argv);
}
