#include "HudIdleBuilders.h"
#include "CameraImpl.h"
#include "CameraList.h"
#include "UISceneButton.h"
#include "UISceneConsole.h"
#include "UserResearch.h"

namespace Moho::ui {
namespace {
constexpr const char* alias="pc_hud_idle_builders";
constexpr const char* action="GotoBuilder";
constexpr const char* parts[]={"eng","land","air","sea","special"};
void Visible(Element* e,bool value) { if (e) e->SetVisible(value); }
}
HudIdleHost::HudIdleHost(HudControllerHost& owner):HudIdleHost() {
    hud=&owner;
    load=[&owner](const char* key,const char* file){ return owner.scenes.stack.Load(key,file); };
    remove=[&owner](const char* key){ owner.scenes.stack.Remove(key); };
}
HudIdleHost::HudIdleHost() {
    unavailable=[](const UserUnit& u){return u.mDead;};
    focus=[](const UserSelection& one){
        if (auto* camera=CameraList::Get().Find("WorldCamera"))
            camera->FocusSelection(one,false,camera->Distance(),0.f);
    };
}
HudIdleBuilders::HudIdleBuilders(HudIdleHost& owner):host(owner) {}
HudIdleBuilders::~HudIdleBuilders() { Shutdown(); }
bool HudIdleBuilders::Initialize() {
    Shutdown();
    requested=true;
    if (host.hud) host.hud->idle.requested=true;
    if (host.hud && host.hud->controller) return true;
    auto* scene=host.load?host.load(alias,"hud_idle_builders"):nullptr;
    if (scene) Bind(*scene,true);
    return panel!=nullptr;
}
void HudIdleBuilders::Attach(Scene& scene) {
    if (panel==&scene) return;
    Shutdown();
    requested=true;
    if (host.hud) host.hud->idle.requested=true;
    if (!host.hud || !host.hud->controller) Bind(scene,false);
}
void HudIdleBuilders::Bind(Scene& scene,bool take) {
    prefix="/textures/ui/common/icons/hud/units/";
    owned=take;
    panel=&scene;
    if (host.hud) host.hud->idle.scene=panel;
    lease=std::make_shared<Lease>(Lease{this});
    Show(true);
    if (!panel) return;
    if (host.hud) {
        auto& actions=host.hud->scenes.actions;
        auto n=actions.Size();
        actions.Bind(action,[weak=std::weak_ptr<Lease>(lease)](Element& e,const MauiEvent&,const std::string&){
            auto current=weak.lock();
            if (!current || !current->owner) return false;
            current->owner->Invoke(e);
            return true;
        });
        bound=actions.Size()!=n;
    }
    for (unsigned i=0;i<Commander;++i) {
        auto find=[&](const char* part){return scene.Find((std::string(part)+parts[i]).c_str());};
        rows[i]={find("idlecount_"),find("btn_"),find("icon_")};
    }
    rows[Commander]={scene.Find("g_acu"),scene.Find("btn_acu"),scene.Find("icon_acu")};
    idle=scene.Find("idle_acu");
    for (unsigned i=0;i<3;++i) IconsFor(i);
}
void HudIdleBuilders::IconsFor(unsigned faction) {
    constexpr const char* files[][Count]={
        {"uul0002.dds","UUB0001.dds","UUB0002.dds","UUB0003.dds","UUB0011.dds","uul0001.dds"},
        {"ucl0002.dds","UcB0001.dds","UcB0002.dds","UcB0003.dds","UcB0011.dds","ucl0001.dds"},
        {"uil0002.dds","UiB0001.dds","UiB0002.dds","empty.dds","UiB0011.dds","uil0001.dds"}
    };
    if (faction>=3) faction=0;
    for (unsigned i=0;i<Count;++i) names[i][faction]=files[faction][i];
}
void HudIdleBuilders::Shutdown() {
    if (!panel) return;
    lease->owner=nullptr;
    lease.reset();
    if (host.hud) {
        auto& ui=host.hud->scenes;
        if (bound) ui.actions.Unbind(action);
        for (auto& row:rows) {
            if (row.button) ui.textures.Forget(*row.button);
            if (row.icon) ui.textures.Forget(*row.icon);
        }
        if (host.hud->idle.scene==panel) {
            host.hud->idle.scene=nullptr;
            host.hud->idle.requested=false;
        }
    }
    bound=requested=false;
    rows={};
    panel=nullptr;
    idle=nullptr;
    commander.Set(nullptr);
    for (auto& group:groups) group.clear();
    bool release=owned;
    owned=false;
    if (release && host.remove) host.remove(alias);
}

void HudIdleBuilders::Show(bool state) {
    if (!panel || (host.hud && host.hud->controller)) return;
    requested=state;
    if (host.hud) host.hud->idle.requested=state;
    host.transitions.SetVisible(*panel,state && !(host.hud && host.hud->hidden));
}
void HudIdleBuilders::SetImage(Element* icon,const std::string& path) {
    if (!icon) return;
    auto* ui=host.hud?&host.hud->scenes:nullptr;
    icon->style.image.SetTexture(*icon,ui?ui->host.device:nullptr,path.c_str(),ui?&ui->textures:nullptr);
}
void HudIdleBuilders::Enable(Element* button,bool enabled) {
    if (!button) return;
    button->enabled=enabled;
    SceneButton b;
    if (host.hud) {
        b.device=host.hud->scenes.host.device;
        b.textures=&host.hud->scenes.textures;
    }
    b.Refresh(*button);
}
void HudIdleBuilders::Paint(Row& row,const UserSelection& group,Icons files,unsigned faction) {
    SetImage(row.icon,prefix+files[faction]);
    bool enabled=!group.empty();
    if (!enabled) Visible(row.label,false);
    Enable(row.button,enabled);
    unsigned tint=enabled?0xffffffffu:0x66ffffffu;
    if (row.button) row.button->style.color=tint;
    if (row.icon) row.icon->style.color=tint;
    if (row.label) {
        row.label->style.text=enabled?std::to_string(group.size()):std::string{};
        row.label->style.localize=false;
        if (enabled) Visible(row.label,true);
    }
}
void HudIdleBuilders::Update(UserArmy* army,const RRuleGameRules* rules,bool blocked) {
    if (!panel || (host.hud && host.hud->controller)) return;
    if (!army) { Show(false);return; }
    unsigned faction=unsigned(army->mVariable.mFaction);
    auto& acu=rows[Commander];
    SetImage(acu.icon,prefix+names[Commander][faction]);
    Show(!blocked);
    if (!panel) return;
    for (auto& group:groups) group.clear();
    auto factories=army->GetIdleFactories();
    auto quick=army->GetQuickSelect();
    groups[Engineer]=army->GetIdleEngineers();
    for (auto& entry:factories) {
        auto* u=dynamic_cast<UserUnit*>(entry.second.Get());
        if (!u) continue;
        unsigned i;
        if (u->HasCategory(rules,"EXPERIMENTALFACTORY")) i=Special;
        else if (u->HasCategory(rules,"LAND")) i=Land;
        else if (u->HasCategory(rules,"AIR")) i=Air;
        else if (u->HasCategory(rules,"NAVAL")) i=Sea;
        else continue;
        groups[i].try_emplace(u,u);
    }
    auto* unit=quick.empty()?nullptr:quick.front().Get();
    if (unit) {
        Visible(acu.label,true);
        commander.Set(unit);
        Enable(acu.button,true);
        Visible(idle,unit->IsQueueIdle());
    } else {
        Enable(acu.button,false);
        Visible(acu.label,false);
    }
    for (unsigned i=0;i<Commander;++i) Paint(rows[i],groups[i],names[i],faction);
}

void HudIdleBuilders::Invoke(const Element& source,WorldCamera* camera) {
    if (!panel || !source.enabled) return;
    UserSelection selected;
    if (&source==rows[Commander].button) {
        auto* unit=QuickSelect();
        if (!unit || (host.unavailable && host.unavailable(*unit))) return;
        selected.try_emplace(unit,unit);
    } else {
        unsigned i=0;
        while (i<Commander && rows[i].button!=&source) ++i;
        if (i==Commander) return;
        // The original stores one-based positions and wraps on the next click.
        auto members=groups[i];
        // 0xab4d10 skips members removed between the update and click.
        unsigned live=0;
        for (auto& member:members) if (member.second.Get()) ++live;
        unsigned pos=next[i]>live?1:next[i];
        next[i]=pos+1;
        for (auto& member:members) {
            auto* unit=member.second.Get();
            if (unit && !--pos) { selected.try_emplace(unit,unit);break; }
        }
        if (selected.empty()) return;
    }
    auto current=lease;
    if (camera) camera->FocusSelection(selected,false,camera->Distance(),0.f);
    else if (host.focus) host.focus(selected);
    if (!current->owner) return;
    if (host.submit) host.submit(selected,true);
    else if (host.client) host.client->Select(selected,true);
}
} // namespace Moho::ui
