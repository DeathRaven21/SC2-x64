#include "ConstructionController.h"
#include "ArmyVariableData.h"
#include "HudMap.h"
#include "UserEntityIndex.h"
#include "gpg/Str.h"
#include "LuaCallObserver.h"
#include "LuaUtility.h"
#include "ObjectivePanel.h"

namespace Moho::ui {
namespace {
using ActionId=ConstructionAction;
constexpr const char* actions[]{
    "ConstructionJoystickButtonHandler","ConstructionJoystickAnalogHandler",
    "StripNavigateNext","StripNavigatePrevious","ConstructUnit","ConstructSelect",
    "ConstructDeselect","ContextQueueAction","ShowToolTipCon","HideToolTipCon",
    "RepeatQueue","PauseConstruction","ConstructionTabSelect"
};
} // namespace

void ConstructionController::Initialize() {
    builders.clear();
    active=false;
    scene=host.load?host.load("construction","construction"):nullptr;
    auto find=[&](const std::string& key) { return scene?scene->Find(key.c_str()):nullptr; };
    auto bind=[&](ActionId id) { if (host.bind) host.bind(actions[unsigned(id)],id); };
    if (host.controller) {
        bind(ActionId::Button);
        bind(ActionId::Analog);
        unitCap=find("label_unitcap");
        for (unsigned i=0;i<slots.size();++i) {
            const auto n=std::to_string(i+1);
            slots[i]={find("selectbar_slot_"+n),find(n+"_icon"),find(n+"_idle"),find(n+"_bg")};
        }
        for (auto* name:{"repeat_check","pause_check"})
            if (auto* e=find(name)) e->SetVisible(false);
        iconDirectory="/textures/ui/common/icons/hud/units";
    } else {
        bind(ActionId::Next);
        bind(ActionId::Previous);
        for (unsigned i=1;i<=13;++i) {
            auto n=std::to_string(i);
            auto* row=find("buildqueue_"+n);
            if (!row) continue;
            if (auto* box=find("addon_checkbox_"+n)) box->SetVisible(false);
            row->SetVisible(false);
        }
        for (auto* name:{"repeat_queue","pause_queue"}) {
            if (auto* toggle=find(name)) {
                toggle->checked=false;
                host.radio.Refresh(*toggle);
            }
        }
        iconDirectory="/textures/ui/common/icons/hud/pc_units";
        background=find("buildbar_bg");
    }
    if (scene) host.transitions.SetVisible(*scene,false);
    for (unsigned i=unsigned(ActionId::Build);i<std::size(actions);++i) bind(ActionId(i));
}

void ConstructionController::Shutdown() {
    // The engine unregisters both input layouts, with strip navigation
    // after the three slot callbacks even though it was bound first.
    if (host.unbind) {
        for (auto id:{ActionId::Button,ActionId::Analog,ActionId::Build,ActionId::Select,
                      ActionId::Deselect,ActionId::Next,ActionId::Previous,ActionId::Queue,
                      ActionId::ShowTip,ActionId::HideTip,ActionId::Repeat,ActionId::Pause,ActionId::Tab})
            host.unbind(actions[unsigned(id)]);
    }
    builders.clear();
    if (host.remove) host.remove("construction");
    scene=nullptr;
    unitCap=nullptr;
    // The original leaves the retired scene's cached pointers behind.
    // Do not let a later display layout use those addresses.
    slots={};
    radialItems={};
    background=nullptr;
    cargo.clear();
}

void ConstructionController::ResetBuildMode() const {
    auto* L=host.lua;
    if (!L) return;
    const int top=lua_gettop(L);
    auto reset=LuaImportedField(L,"/lua/ui/game/buildmode.lua","ResetBuildMode");
    if (reset.Push()) LuaCallback(L,0,0,"ResetBuildMode");
    lua_settop(L,top);
}

void ConstructionController::Activate(bool show) {
    if (!scene) return;
    show=show && !host.hidden;
    if (!show && !active) return;
    host.transitions.SetVisible(*scene,show);
    if (!host.controller) {
        if (!show) ResetBuildMode();
        active=show;
        return;
    }

    auto* pad=host.input;
    if (pad) {
        pad->current=show?scene->Find("construction_item_radial"):host.world;
        if (pad->focus) pad->focus(pad->current);
        if (pad->gestures) pad->gestures(!show);
    }
    if (host.allowInput) host.allowInput(!show);
    if (host.selection) host.selection(!show);
    if (pad) {
        if (show) restoreSecondary|=pad->secondaryActive;
        pad->secondaryAllowed=!show;
        if (restoreSecondary && pad->secondary) {
            pad->secondaryActive=!show;
            host.transitions.SetVisible(*pad->secondary,!show && !host.hidden);
        }
    }
    if (show) {
        if (!restoreRotation && host.hud) restoreRotation=host.hud->RotateMode();
        if (restoreRotation && host.hud) host.hud->SetRotateMode(false);
        for (auto* key:{"repeat_check","pause_check"})
            if (auto* e=scene->Find(key)) e->SetVisible(false);
    } else {
        restoreSecondary=false;
        if (restoreRotation && host.hud) host.hud->SetRotateMode(true);
        restoreRotation=false;
    }
    active=show;
}

UserUnit* ConstructionController::HoverBuilder(UserOrderContext& client) const {
    if (!host.controller) return nullptr;
    auto* unit=dynamic_cast<UserUnit*>(client.cursorTarget.Get());
    return unit && construction::Eligible(*unit,client,true)?unit:nullptr;
}

UserSelection ConstructionController::RefreshBuilders(UserOrderContext& client) {
    return RefreshBuilders(client,client.Selected());
}

UserSelection ConstructionController::RefreshBuilders(UserOrderContext& client,const UserSelection& selection) {
    auto group=construction::Builders(client,selection,host.controller);
    builders.clear();
    for (auto* unit:group) builders.try_emplace(unit,unit);
    return builders;
}

UserUnit* ConstructionController::CurrentBuilder(UserOrderContext& client) {
    if (auto* hover=HoverBuilder(client)) return hover;
    // The selection iterator unlinks only expired entries preceding
    // the first live member. Visiting the entire map changes its lifetime.
    auto it=builders.begin();
    while (it!=builders.end() && !it->second.Get()) it=builders.erase(it);
    return it==builders.end()?nullptr:dynamic_cast<UserUnit*>(it->second.Get());
}

bool ConstructionController::Available(UserOrderContext& client,bool selection) {
    RefreshBuilders(client);
    return selection?builders.size()==1:HoverBuilder(client)!=nullptr;
}

void ConstructionController::Present(UserOrderContext& client,UserUnit* target,const Presentation& view) {
    RefreshBuilders(client);
    if (!target) {
        target=CurrentBuilder(client);
        if (target && !builders.count(target)) {
            builders.clear();
            InsertUserSelection(builders,target,target);
            client.Select(builders,true);
        }
    }
    if (host.controller) {
        if (view.radial && view.radial(target,0)) return;
        if (view.cycle) view.cycle(0,target);
        return;
    }

    ShowStrip(target,view);
}

void ConstructionController::SelectionChanged(UserOrderContext& client,
                                               const UserSelection& selection,const Presentation& view) {
    if (host.controller) return;
    const auto previous=builders.size();
    auto group=RefreshBuilders(client,selection);
    if (group.empty()) {
        selected.Set(nullptr);
        Activate(false);
        return;
    }
    if (group.begin()->second.Get()!=selected.Get() || group.size()!=previous) {
        if (view.tabs) view.tabs();
        if (scene)
            if (auto* first=scene->Find("rb_tab_1")) host.radio.Select(*first,true,true);
        ResetBuildMode();
    }
    auto* unit=dynamic_cast<UserUnit*>(group.begin()->second.Get());
    ShowStrip(unit,view);
}

void ConstructionController::RefreshStrip(UserUnit* unit,const Presentation& view) {
    if (unit) selected.Set(unit);
    if (view.strip) view.strip(unit);
}

void ConstructionController::ShowStrip(UserUnit* unit,const Presentation& view) {
    Activate(true);
    offset=0;
    RefreshStrip(unit,view);
    if (view.hotkeys) view.hotkeys();
}

unsigned ConstructionController::ChoiceCount(UserOrderContext& client) {
    return unsigned(construction::Options(client,CurrentBuilder(client)).size());
}

void ConstructionController::NextStrip(UserOrderContext& client,const Presentation& view) {
    // This handler tests equality against ten unfiltered choices. The
    // caller normally checks the arrow's enabled state before dispatch.
    if (ChoiceCount(client)-offset==10) return;
    ++offset;
    RefreshStrip(CurrentBuilder(client),view);
}

void ConstructionController::PreviousStrip(UserOrderContext& client,const Presentation& view) {
    if (!offset) return;
    --offset;
    RefreshStrip(CurrentBuilder(client),view);
}

void ConstructionController::SelectTab(UserOrderContext& client,ConstructionTab next,const Presentation& view,
                                       ID3DDeviceResources* device,SceneTextures* textures) {
    tab=next;
    RefreshStrip(CurrentBuilder(client),view);
    if (view.hotkeys) view.hotkeys();
    if (!scene) return;
    for (unsigned i=1;i<=3;++i) {
        const auto suffix=std::to_string(i);
        auto* button=scene->Find(("rb_tab_"+suffix).c_str());
        auto* arrow=scene->Find(("arrow_tab_"+suffix).c_str());
        if (!arrow || !button) continue;
        arrow->style.image.SetTexture(*arrow,device,button->checked?
            "/textures/ui/common/pc/frontend/common/arr_01_dn_o.dds":
            "/textures/ui/common/pc/frontend/common/arr_01_dn_d.dds",textures);
    }
}

void ConstructionController::Update(UserOrderContext& client,const Updates& update) {
    if (!scene || !active) return;
    auto* unit=CurrentBuilder(client);
    // Closing on a lost selection does not skip the final refresh.
    if (unit && !unit->IsSelectable(client.rules)) Activate(false);
    pending=false;
    if (update.queue) update.queue();

    bool factory=unit && unit->HasCategory(client.rules,"FACTORY");
    bool canPause=factory || (unit && unit->HasCategory(client.rules,"ENGINEER"));
    auto visible=[&](const char* key,bool shown) {
        auto* e=scene?scene->Find(key):nullptr;
        if (e) e->SetVisible(shown);
        return e;
    };
    if (host.controller) {
        visible("repeat_check",factory && unit->mFlag220);
        visible("pause_check",canPause && unit->mFlag221);
    } else {
        auto* repeat=visible("repeat_queue",factory);
        auto* pause=visible("pause_queue",canPause);
        if (canPause) {
            bool allRepeating=true,allPaused=true;
            UserEntityIndex::Visit(builders,[&](UserEntity& entity) {
                if (auto* current=entity.ToUserUnit()) {
                    allRepeating=allRepeating && current->mFlag220;
                    allPaused=allPaused && current->mFlag221;
                }
            });
            if (factory && repeat) host.radio.Select(*repeat,allRepeating,true);
            if (pause) host.radio.Select(*pause,allPaused,true);
        }
    }

    auto focus=unsigned(client.view.army);
    auto* army=focus<client.armies.size()?client.armies[focus]:nullptr;
    if (unitCap && army) {
        const auto* cap=army->mValues17C;
        auto text=gpg::STR_Printf("%0.0f/%0.0f",cap[3],cap[2]);
        if (update.label) update.label(*unitCap,text);
        else unitCap->style.text=text;
    }
    if (update.builderStrip) update.builderStrip();
    else if (update.world) ShowBuilders(client,*update.world,update.device,update.textures);
}
} // namespace Moho::ui
