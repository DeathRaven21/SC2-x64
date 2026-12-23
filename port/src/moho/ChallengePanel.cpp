#include "ChallengePanel.h"
#include "GSMBet.h"
#include "SimDriver.h"
#include "SteamAvatar.h"
#include "UISceneButton.h"
#include "UISceneConsole.h"
#include "UserWorldInput.h"
#include "gpg/Str.h"
#include <map>

namespace Moho::ui {
namespace {
constexpr const char* alias="challenge";
constexpr const char* actions[]{"AcceptChallenge","RejectChallenge"};
// Scene ticks take plain functions. Look up only the currently active
// runtime, including when a nested menu temporarily owns another one.
thread_local std::map<SceneRuntime*,ChallengePanel*> tickOwners;
void Text(Element* item,const std::string& value) {
    if (!item) return;
    item->style.text=value;
    item->style.localize=false;
}
}

ChallengeHost::ChallengeHost(HudControllerHost& owner):hud(owner) {
    load=[&owner](const char* key,const char* file){ return owner.scenes.stack.Load(key,file); };
    remove=[&owner](const char* key){ owner.scenes.stack.Remove(key); };
    text=[&owner](const char* group,const char* key){ return owner.scenes.scripts.Text(key,group); };
}
ChallengePanel::ChallengePanel(ChallengeHost& context):host(context),lease(std::make_shared<Lease>(Lease{this})) {}
ChallengePanel::~ChallengePanel() {
    Shutdown();
}
ChallengePanel::Prompt ChallengePanel::Callback() {
    if (!lease) lease=std::make_shared<Lease>(Lease{this});
    return [weak=std::weak_ptr<Lease>(lease)](unsigned show,const std::string& name,std::int64_t id) {
        auto lock=weak.lock();
        if (lock && lock->owner) lock->owner->Show(show!=0,name,id);
    };
}

bool ChallengePanel::Initialize() {
    if (initialized) return panel || host.hud.controller;
    initialized=true;
    if (host.hud.controller) return true;
    auto* loaded=host.load?host.load(alias,alias):nullptr;
    if (loaded) Bind(*loaded,true);
    return panel!=nullptr;
}
void ChallengePanel::Attach(Scene& scene) {
    if (panel==&scene) return;
    if (initialized) Shutdown();
    initialized=true;
    if (!host.hud.controller) Bind(scene,false);
}
void ChallengePanel::Bind(Scene& scene,bool take) {
    if (!lease) lease=std::make_shared<Lease>(Lease{this});
    host.hud.challenge.scene=panel=&scene;
    owned=take;
    host.transitions.SetVisible(scene,false);
    if (!panel) return;
    accept=scene.Find("b_accept");
    reject=scene.Find("b_reject");
    name=scene.Find("player_name_label");
    image=scene.Find("challenger_avatar");
    current=scene.Find("current_multiplier_value");
    next=scene.Find("new_multiplier_value");
    label=scene.Find("label_reject");
    auto& table=host.hud.scenes.actions;
    for (unsigned i=0;i<2;++i) {
        auto n=table.Size();
        table.Bind(actions[i],[weak=std::weak_ptr<Lease>(lease),i](Element&,const MauiEvent&,const std::string&){
            auto lock=weak.lock();
            if (!lock || !lock->owner) return false;
            lock->owner->Answer(i==0);
            return true;
        });
        if (n!=table.Size()) bound|=1u<<i;
    }
}
void ChallengePanel::Shutdown() {
    if (lease) lease->owner=nullptr;
    lease.reset();
    if (!initialized) return;
    auto& ui=host.hud.scenes;
    for (unsigned i=0;i<2;++i) if (bound&(1u<<i)) ui.actions.Unbind(actions[i]);
    bound=0;
    if (panel) SetTick(false);
    for (auto* item:{accept,reject,image}) if (item) ui.textures.Forget(*item);
    if (host.hud.challenge.scene==panel) host.hud.challenge.scene=nullptr;
    panel=nullptr;
    accept=reject=label=name=image=current=next=nullptr;
    active=initialized=false;
    bool release=owned;
    owned=false;
    if (release && host.remove) host.remove(alias);
}
void ChallengePanel::SetTick(bool enabled) {
    auto& ui=host.hud.scenes;
    if (enabled) {
        tickOwners[&ui]=this;
        ui.ticks.Register(Tick);
    } else {
        auto i=tickOwners.find(&ui);
        if (i!=tickOwners.end() && i->second!=this) return;
        if (i!=tickOwners.end()) tickOwners.erase(i);
        ui.ticks.Unregister(Tick);
    }
}
void ChallengePanel::Tick(float elapsed) {
    auto i=tickOwners.find(SceneRuntime::Current());
    if (i!=tickOwners.end()) i->second->Update(elapsed);
}
void ChallengePanel::Enable(bool yes) {
    SceneButton button;
    button.device=host.hud.scenes.host.device;
    button.textures=&host.hud.scenes.textures;
    for (auto* item:{accept,reject}) if (item) {
        item->enabled=yes;
        button.Refresh(*item);
    }
}
void ChallengePanel::SetAvatar(std::uint64_t id) {
    if (!image) return;
    if (host.avatar) {
        image->SetVisible(host.avatar(*image,id));
        return;
    }
    unsigned width=0,height=0;
    gpg::MemBuffer<char> pixels;
    bool show=host.player && host.source && host.source->Load(*host.player,id,pixels,width,height);
    image->SetVisible(show);
    if (show) if (auto* device=host.hud.scenes.host.device)
        image->style.image.SetPixels(*image,*device,width,height,
                                    reinterpret_cast<const std::uint8_t*>(pixels.mBegin),pixels.Size());
}
void ChallengePanel::PromptText() {
    auto key=host.request->rounds==1?"reject_challenge":"forfeit_challenge";
    auto format=host.text?host.text("pc_matchmaking_messages",key):std::string{};
    int seconds=remaining>=-2147483648.f && remaining<2147483648.f?int(remaining):0;
    Text(label,gpg::STR_Printf(format.c_str(),unsigned(static_cast<unsigned char>(seconds))));
}
void ChallengePanel::Pause(bool state) {
    if (host.pause) host.pause(state);
    else if (host.input) {
        if (state) host.input->Pause();
        else host.input->Resume();
    }
}
void ChallengePanel::Show(bool state,const std::string& player,std::int64_t id) {
    if (!initialized) Initialize();
    if (host.hud.controller || !panel || state==active) return;
    if (!state) {
        active=false;
        host.transitions.SetVisible(*panel,false);
        SetTick(false);
        if (host.request) Pause(false);
        return;
    }
    if (!host.request) return;
    remaining=20.95f;
    active=true;
    delay=0;
    SetAvatar(std::uint64_t(id));
    Text(name,player.empty()?"(null)":player);
    unsigned multiplier=host.request->rounds;
    Text(current,std::to_string(multiplier)+"x");
    Text(next,std::to_string(multiplier+1)+"x");
    PromptText();
    Enable(false);
    host.transitions.SetVisible(*panel,true);
    if (!active || !panel) return;
    SetTick(true);
    Pause(true);
}
void ChallengePanel::Update(float elapsed) {
    if (!host.request || !active || !panel) return;
    if (!host.request->state) Show(false);
    if (!panel || !host.request) return;
    // The dismissal frame still updates the text. Countdown starts on
    // the frame after the buttons become enabled.
    if (accept && accept->enabled) remaining-=elapsed;
    PromptText();
    if (accept && !accept->enabled && delay>1.5f) Enable(true);
    else delay+=elapsed;
    if (remaining<0) Answer(false);
}
void ChallengePanel::Answer(bool yes) {
    if (!active || !lease) return;
    auto guard=lease;
    if (host.respond) host.respond(yes);
    else if (host.input) host.input->Orders().driver.RespondToBet(yes);
    if (guard->owner) Show(false);
}
} // namespace Moho::ui
