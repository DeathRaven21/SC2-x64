#include "HudTop.h"
#include "CameraImpl.h"
#include "MauiControl.h"
#include "ObjectiveHud.h"
#include "ResearchActions.h"
#include "UISceneConsole.h"
#include "UserPrefs.h"
#include "WorldViewTracking.h"

namespace Moho::ui {
namespace {
constexpr const char* actions[]{"HudOpenMenu","HudOpenResearch","MiniMapToggle"};
constexpr const char* icons[]{
    "/textures/ui/common/360/hd/ingame/hud/icon_idle_u.dds",
    "/textures/ui/common/360/hd/ingame/hud/icon_idle_d.dds",
    "/textures/ui/common/360/hd/ingame/hud/icon_obj_u.dds",
    "/textures/ui/common/360/hd/ingame/hud/icon_obj_d.dds"
};
thread_local HudTop* active=nullptr;
}

HudTopHost::HudTopHost(HudControllerHost& owner):hud(owner) {
    load=[&owner](const char* key,const char* name){return owner.scenes.stack.Load(key,name);};
    remove=[&owner](const char* key){owner.scenes.stack.Remove(key);};
}
HudTop::HudTop(HudTopHost& context):host(context) {
    host.hud.top.requested=true;
}
HudTop::~HudTop() { Shutdown(); }
bool HudTop::ObjectiveAdded() const { return host.objectives && host.objectives->added; }

void HudTop::Register(Id id) {
    auto& table=host.hud.scenes.actions;
    auto n=table.Size();
    table.Bind(actions[id],[weak=std::weak_ptr<Lease>(lease),id]
               (Element&,const MauiEvent& e,const std::string&) {
        auto p=weak.lock();
        return p && p->owner && p->owner->Action(id,e);
    });
    if (table.Size()!=n) bound|=1u<<id;
}
void HudTop::Unregister() {
    if (lease) lease->owner=nullptr;
    lease.reset();
    for (auto id:{OpenMenu,OpenResearch,ToggleMap})
        if (bound&(1u<<id)) host.hud.scenes.actions.Unbind(actions[id]);
    bound=0;
}
bool HudTop::Initialize() {
    Shutdown();
    lease=std::make_shared<Lease>(Lease{this});
    host.hud.top.requested=true;
    Register(OpenMenu);
    Register(OpenResearch);
    auto* scene=host.load?host.load("hud","hud"):nullptr;
    if (!scene) { Shutdown();return false; }
    Bind(*scene,true);
    return true;
}
void HudTop::Attach(Scene& scene) {
    if (map.scene==&scene) return;
    Shutdown();
    lease=std::make_shared<Lease>(Lease{this});
    host.hud.top.requested=true;
    Register(OpenMenu);
    Register(OpenResearch);
    Bind(scene,false);
}

void HudTop::Bind(Scene& scene,bool take) {
    owned=take;
    auto& hud=host.hud;
    auto& ui=hud.scenes;
    hud.top.scene=map.scene=&scene;
    cap=scene.Find("label_unitcap_val");
    hud.topLeft=scene.Find("info_bg");
    hud.topRight=scene.Find("label_info");
    if (hud.topRight) hud.topRight->SetVisible(false);
    if (hud.topLeft) hud.topLeft->SetVisible(false);
    if (hud.controller) {
        if (auto* group=scene.Find("g_unitselection")) group->SetVisible(false);
        idle=scene.Find("i_idle");
        objective=scene.Find("i_objective");
        for (auto path:icons) ui.textures.Queue(path);
    }
    host.transitions.SetVisible(scene,!hud.hidden && !hud.replayMode);
    if (map.scene!=&scene || hud.controller || !map.mini) return;
    paused=scene.Find("paused_bg");
    tracking=scene.Find("tracking_bg");
    if (host.tracking) host.tracking->SetPanel(&scene);
    voice=scene.Find("voicechat_bg");
    Register(ToggleMap);
    image=scene.Find("map_image");
    if (host.camera) host.camera->SetOrthographic(true);
    if (image && host.draw) {
        previousDraw=image->style.widget.GetDraw();
        image->style.widget.SetDraw(installedDraw=host.draw);
    }
    Resize();
    if (host.preferences) {
        int profile=host.preferences->ReadInt("profile.current",0);
        map.SetMaximized(host.preferences->ReadBool(
            "profile.profiles["+std::to_string(profile)+"].stratview",false));
    }
    auto dot=host.mapPath.find('.');
    if (image && dot!=std::string::npos && host.exists) {
        auto name=host.mapPath.substr(0,dot)+".minimap.dds";
        if (host.exists(name.c_str()) && image)
            image->style.image.SetTexture(*image,ui.host.device,name.c_str(),&ui.textures);
    }
    if (map.scene==&scene && ui.host.display) {
        if (active && active!=this && active->display) {
            active->display->UnregisterResize(ResizeActive);
            active->display=nullptr;
        }
        active=this;
        display=ui.host.display;
        display->RegisterResize(ResizeActive);
    }
}

void HudTop::ResizeActive() { if (active) active->Resize(); }
void HudTop::Resize() {
    if (!image || !map.mini) return;
    map.mini->mLeft.Set(float(image->rect.x0));
    map.mini->mTop.Set(float(image->rect.y0));
    map.mini->mRight.Set(float(image->rect.x1));
    map.mini->mBottom.Set(float(image->rect.y1));
}

void HudTop::Shutdown() {
    if (!lease) return;
    Unregister();
    if (active==this) active=nullptr;
    if (display) display->UnregisterResize(ResizeActive);
    display=nullptr;
    if (host.tracking && host.tracking->indicator==tracking) host.tracking->indicator=nullptr;
    if (image) {
        if (installedDraw && image->style.widget.GetDraw()==installedDraw)
            image->style.widget.SetDraw(previousDraw);
        host.hud.scenes.textures.Forget(*image);
    }
    installedDraw=previousDraw=nullptr;
    auto& hud=host.hud;
    if (hud.top.scene==map.scene) {
        hud.top.scene=nullptr;
        hud.top.requested=false;
        hud.topLeft=hud.topRight=nullptr;
    }
    map.scene=nullptr;
    image=idle=objective=cap=paused=tracking=voice=nullptr;
    bool release=owned;
    owned=false;
    if (release && host.remove) host.remove("hud");
}

bool HudTop::Action(Id id,const MauiEvent& e) {
    if (id==OpenResearch && host.research)
        return host.research->HudOpenResearch(unsigned(e.keyCode));
    if (e.keyCode==1) {
        if (id==OpenMenu) host.hud.menu.Activate(true);                        // 0xbe4ec0
        if (id==OpenResearch) host.hud.research.Activate(!host.hud.research.requested);
        if (id==ToggleMap) map.SetMaximized(!map.Maximized());                // 0xbe4f40
    }
    return true;
}
} // namespace Moho::ui
