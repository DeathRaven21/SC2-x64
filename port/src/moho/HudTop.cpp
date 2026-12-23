#include "HudTop.h"
#include "CameraImpl.h"
#include "MauiControl.h"
#include "ObjectiveHud.h"
#include "ResearchActions.h"
#include "UISceneConsole.h"
#include "UserPrefs.h"
#include "WorldViewTracking.h"
#include "UserFrame.h"
#include "UserWorldInput.h"
#include "STIMap.h"
#include "HudStatus.h"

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

void SetLabel(Element& label,std::string text) {
    label.style.text=std::move(text);
    label.style.localize=false;
}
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

void HudTop::NetworkLost() {
    if (map.scene) SetInfo(host.hud.scenes.scripts.Text("network_lost","x360_warning"));
}
void HudTop::Message(const std::string& text) {
    if (map.scene) SetInfo(text);
}
void HudTop::SetInfo(const std::string& text) {
    if (auto* label=host.hud.topRight) {
        alert=true;
        duration=5.f;
        // A second message replaces the text but retains the elapsed fade.
        SetLabel(*label,text.c_str());
    }
}

void HudTop::UpdateInfo() {
    auto* label=host.hud.topRight;
    auto* back=host.hud.topLeft;
    if (!alert || !label || !back) { elapsed=0;return; }
    elapsed+=.0166f;
    if (elapsed>duration) {
        back->SetVisible(false);
        label->SetVisible(false);
        alert=false;
        return;
    }
    label->SetVisible(true);
    auto alpha=unsigned(255.f-255.f*(elapsed/duration));
    label->style.color=(label->style.color&0xffffffu)|(alpha<<24);
}

void HudTop::UpdateMap(const STIMap& terrain) {
    if (!image || !map.Maximized()) return;
    auto next=terrain.PlayableArea();
    if (next.x0==area.x0 && next.x1==area.x1 && next.y0==area.y0 && next.y1==area.y1) return;
    area=next;
    auto w=terrain.Width(),h=terrain.Height();
    image->style.uv={float(double(area.x0)/w),float(double(area.y0)/h),
                     float(double(area.x1)/w),float(double(area.y1)/h)};
    auto* frame=map.scene->Find("g_map");
    if (!frame) return;
    auto rect=frame->rect;
    int width=area.x1-area.x0,height=area.y1-area.y0;
    if (width==height) {
        // Seven packed words copied directly. Only the non-square branch
        // moves child controls through SetRect.
        image->rect=rect;
        image->mUnknown18=frame->mUnknown18;
        image->mUnknown1C=frame->mUnknown1C;
        image->rotation=frame->rotation;
    } else if (width>height) {
        int mid=rect.y0+(rect.y1-rect.y0)/2;
        int extent=int(float(height)/float(width)*float(rect.y1-rect.y0)*.5f);
        rect.y0=mid-extent;rect.y1=mid+extent;
        image->SetRect(rect,true);
    } else {
        int mid=rect.x0+(rect.x1-rect.x0)/2;
        int extent=int(float(width)/float(height)*float(rect.x1-rect.x0)*.5f);
        rect.x0=mid-extent;rect.x1=mid+extent;
        image->SetRect(rect,true);
    }
}

void HudTop::Update(const UserFrameReceiver& frames,const STIMap* terrain,
                    const UserWorldInput& input,bool recording) {
    Update({terrain,frames.Player().Army(frames.FocusArmy()),&input.pad,frames.tick,frames.fraction,recording});
}

void HudTop::Update(const HudTopFrame& frame) {
    auto* scene=map.scene;
    if (!scene) return;
    auto& hud=host.hud;
    auto& ui=hud.scenes;
    if (frame.terrain) UpdateMap(*frame.terrain);
    HudStatus values;
    values.clock=HudStatus::Clock(frame.tick,frame.fraction);
    values.PaintClock(*scene);
    if (!hud.controller) {
        if (voice) voice->SetVisible(frame.recording);
        if (paused && frame.input) {
            auto& state=*frame.input;
            paused->SetVisible(hud.replayMode?state.thirdBlock:
                               state.secondActive?state.secondBlock:state.firstBlock);
        }
    }
    UpdateInfo();
    auto* army=frame.army;
    if (!army) return;
    const auto econ=army->mVariable.mEconomy;
    if (timer.ElapsedSeconds()>=1.) {
        auto* counts=army->mVariable.mValues17C;
        auto fullColor=cap && counts[3]>=counts[2]?ui.scripts.Color("units_maxed_out"):0xffffffff;
        values.UpdateResources(econ,counts[3],counts[2],fullColor);
        values.PaintResources(*scene,cap);
        timer.Reset();
        if (hud.controller) {
            auto engineers=army->GetIdleEngineers();
            auto factories=army->GetIdleFactories();
            bool available=!factories.empty() || !engineers.empty();
            auto quick=army->GetQuickSelect();
            if (!quick.empty()) if (auto* unit=quick.front().Get())
                available=unit->IsQueueIdle() || available;
            if (idle) idle->style.image.SetTexture(*idle,ui.host.device,icons[available?0:1],&ui.textures);
            if (objective) objective->style.image.SetTexture(*objective,ui.host.device,
                                                            icons[ObjectiveAdded()?2:3],&ui.textures);
        }
    }
    values.UpdateResearch(econ.mValues[0].mResearch);
    values.PaintResearch(*scene);
}
} // namespace Moho::ui
