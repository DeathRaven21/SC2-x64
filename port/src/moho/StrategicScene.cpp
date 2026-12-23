#include "StrategicScene.h"
#include "StrategicClumps.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "StrategicSettings.h"
#include "StretchCursor.h"
#include "UISceneConsole.h"
#include "UserFrame.h"
#include "UserWorldInput.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
constexpr const char* frontName="strategic_view";
constexpr const char* backName="strategic_bg";
constexpr const char* selectName="SelectClump";

std::string Text(const LuaObject& value) {
    const char* s=value.PushArgument().ToString();
    std::string result=s?s:"";
    lua_pop(value.State(),1);
    return result;
}
} // namespace

void StrategicSceneHost::Attach(ui::SceneRuntime& runtime) {
    owner=&runtime.host;
    actions=&runtime.actions;
    projection.checkbox.device=runtime.host.device;
    projection.checkbox.textures=&runtime.textures;
    projection.checkbox.dispatch=[&runtime](ui::Element& e,const MauiEvent& ev) {
        return runtime.ticks.Dispatch(e,ev);
    };
    load=[&runtime](const char* alias,const char* file) { return runtime.stack.Load(alias,file); };
    remove=[&runtime](const char* alias) { runtime.stack.Remove(alias); };
    animations=[&runtime](ui::Scene* s) { return runtime.stack.Animations(s); };
}

StrategicScene::StrategicScene(StrategicView& view,StrategicSceneHost& host)
    : view(view),host(host),listeners(view) {}

StrategicScene::~StrategicScene() { Shutdown(); }

const SSTIArmyVariableData* StrategicScene::FocusArmy() const {
    auto* session=view.session;
    if (!session || session->view.army>=session->armies.size()) return nullptr;
    return session->armies[session->view.army];
}

void StrategicScene::ReadSettings(lua_State* L) {
    if (!L) return;
    auto settings=LuaImportedField(L,"/lua/ui/game/strategicsettings.lua","strategic_settings");
    if (LuaIsNil(settings)) return;
    sounds.clear();
    for (LuaTableIterator it(LuaRawField(settings,"sounds"));it;++it) {
        auto name=Text(it.Key());
        sounds[std::move(name)]=Text(it.Value());
    }
}

bool StrategicScene::Initialize() {
    if (foreground || !host.load || !view.session || view.foreground || view.background) return false;
    foreground=host.load(frontName,"/ui/scenes/strategic_view/strategic_view.bdf");
    if (!foreground) return false;
    Visible(*foreground,false);
    background=host.load(backName,"/ui/scenes/strategic_bg/strategic_bg.bdf");
    if (!background) {
        if (host.remove) host.remove(frontName);
        foreground=nullptr;
        return false;
    }
    Visible(*background,false);
    if (host.owner) markers=std::make_unique<StrategicMarkers>(*foreground,*host.owner);
    else markers=std::make_unique<StrategicMarkers>(*foreground);

    active=std::make_shared<bool>(true);
    front.notify=back.notify=true;
    view.foreground=&front;
    view.background=&back;
    savedHide=std::move(view.onHide);
    savedChange=std::move(view.onChange);
    view.onHide=[this](StrategicLayer& layer) {
        Visible(&layer==&front?*foreground:*background,false);
        if (savedHide) savedHide(layer);
    };
    view.onChange=[this](StrategicView::Change change,const StrategicClump& group) {
        Change(change,group);
        if (savedChange) savedChange(change,group);
    };
    if (host.actions) {
        std::weak_ptr<bool> live=active;
        host.actions->Bind(selectName,[this,live](ui::Element& item,const MauiEvent& event,const std::string&) {
            return !live.expired() && view.HandleClick(unsigned(item.userData),event,
                                                      host.projection.gamepad,host.trigger);
        });
    }
    auto& world=view.session->view;
    if (world.frames) listeners.Attach(*world.frames);
    ReadSettings(host.lua?host.lua:world.lua);
    army=FocusArmy();
    view.SetActive(view.Requested());
    return true;
}

ui::Element* StrategicScene::Widget(const StrategicClump& group) const {
    auto* marker=markers?markers->Find(group.id):nullptr;
    return marker?&marker->box:nullptr;
}

void StrategicScene::Change(StrategicView::Change kind,const StrategicClump& group) {
    using Event=StrategicView::Change;
    auto& checkbox=host.projection.checkbox;
    if (kind==Event::Create) {
        view.showClumps=StrategicSettings::alwaysVisible;
        auto sound=sounds.find("rollover");
        markers->Create(group.id,sound!=sounds.end()?sound->second:"",checkbox);
        return;
    }
    auto* marker=markers->Find(group.id);
    if (!marker) return;
    switch (kind) {
    case Event::Count: marker->Refresh(group);break;
    case Event::Visibility:
        marker->box.SetVisible(group.visible);
        marker->label.SetVisible(group.visible);
        break;
    case Event::Destroy:
        if (host.reticle && host.reticle->overlayTarget==&marker->box)
            host.reticle->overlayTarget=nullptr;
        markers->Remove(group.id);
        break;
    case Event::Highlight:
    case Event::Unhighlight: checkbox.Select(marker->box,group.highlighted);break;
    case Event::Refresh: checkbox.SetState(marker->box,group.hover);break;
    case Event::Create: break;
    }
}

void StrategicScene::ClearClumps() {
    for (auto& group:view.mClumps) view.Notify(StrategicView::Change::Destroy,group);
    EraseStrategicClumps(view.mClumps,view.mClumps.begin(),view.mClumps.end());
}

void StrategicScene::Shutdown() {
    if (!active) return;
    active.reset();
    ClearClumps();
    markers.reset();
    if (host.actions) host.actions->Unbind(selectName);
    if (host.remove) {
        host.remove(frontName);
        host.remove(backName);
    }
    foreground=background=nullptr;
    view.foreground=view.background=nullptr;
    view.onHide=std::move(savedHide);
    view.onChange=std::move(savedChange);
    listeners.Detach();
}

bool StrategicScene::Shown() const {
    return foreground && !view.fading && foreground->visible;
}

void StrategicScene::Visible(ui::Scene& scene,bool visible) {
    (&scene==foreground?front:back).visible=visible;
    host.transitions.SetVisible(scene,visible);
}

void StrategicScene::Fade(bool show) {
    if (!foreground || !background) return;
    if (!show) Visible(*foreground,false);
    auto* animations=host.animations?host.animations(background):nullptr;
    if (animations) {
        if (show) animations->Play("fade_in",false);
        else {
            std::weak_ptr<bool> live=active;
            animations->Play("fade_in",true,[this,live] {
                if (!live.expired()) view.HideBackground();
            });
        }
    }
    if (show) {
        Visible(*background,true);
        Visible(*foreground,true);
    }
    view.fading=!show;
}

void StrategicScene::Update() {
    auto* session=view.session;
    if (!session || host.hidden || (session->view.frames && session->view.frames->UIHidden()) ||
        host.cursorBlocked || !view.Requested()) {
        Fade(false);
        return;
    }
    if (view.Active()!=StrategicSettings::viewClumping) {
        view.SetActive(StrategicSettings::viewClumping);
        if (!StrategicSettings::viewClumping) Fade(false);
    }
    if (!view.Active() || !foreground) return;
    auto* world=session->view.world;
    auto* camera=host.camera?host.camera:(world?world->selection.camera:nullptr);
    const auto zoomedOut=[&] {
        if (!camera) return false;
        if (host.distance) return host.distance()>=StrategicSettings::zoomLowerBound;
        return world && world->camera && world->camera->Distance()>=StrategicSettings::zoomLowerBound;
    };
    if (!zoomedOut()) {
        if (Shown()) Fade(false);
        return;
    }
    if (!Shown()) {
        if (host.reticle && host.reticle->panel.enabled) host.reticle->ResetDash();
        Fade(true);
    }
    if (army!=FocusArmy()) {
        ClearClumps();
        army=FocusArmy();
    }
    if (view.mClumps.empty()) return;
    auto projection=host.projection;
    UserSelection selected;
    if (projection.gamepad && !projection.selection) {
        selected=session->Selected();
        projection.selection=&selected;
    }
    for (auto& group:view.mClumps)
        if (auto* marker=markers->Find(group.id)) marker->Update(group,*camera,projection);
}
} // namespace Moho
