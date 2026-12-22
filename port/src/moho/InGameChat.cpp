#include "InGameChat.h"
#include "GameSessionManager.h"
#include "Localization.h"
#include "SCGameSessionServices.h"
#include "SessionLaunch.h"
#include "UISceneChat.h"
#include "UISceneConsole.h"
#include "UISceneEdit.h"
#include "UserFrameServices.h"

namespace Moho::ui {
namespace {
constexpr auto alias="chat";
constexpr auto submit="ChatSubmitPress";
constexpr auto close="ChatClosePress";
constexpr auto check="ChatCheckTeam";
constexpr auto allColor="label_all_chat";
constexpr auto teamColor="label_team_chat";
constexpr auto popup="label_popup_area";
constexpr auto edit="editbox_chat";
}

void InGameChatHost::Attach(SceneRuntime& runtime) {
    actions=&runtime.actions;
    edits=&runtime.edits;
    checkbox.device=runtime.host.device;
    checkbox.textures=&runtime.textures;
    checkbox.dispatch=[&runtime](Element& node,const MauiEvent& e) {
        return runtime.ticks.Dispatch(node,e);
    };
    load=[&runtime](const char* name,const char* file) { return runtime.stack.Load(name,file); };
    remove=[&runtime](const char* name) { runtime.stack.Remove(name); };
    color=[&runtime](const char* name) { return runtime.scripts.Color(name); };
    text=[&runtime](const char* name) { return runtime.scripts.Text(name,"chat_menu"); };
}

InGameChat::~InGameChat() {
    if (scene) Shutdown();
}

const UserFrameServices* InGameChat::World() const { return session?session->frames:nullptr; }

void InGameChat::Register(Console& registry) {
    show.reset();
    hide.reset();
    show=std::make_unique<CConFunc>(registry,"UIChatShow",
        "UIChatShow - Called on key bound request to activate chat.",
        [this](const ConsoleArgs& args) { if (World() && !args.empty()) Activate(true); });
    hide=std::make_unique<CConFunc>(registry,"UIChatHide",
        "UIChatHide - Called on key bound request to activate chat.",
        [this](const ConsoleArgs& args) { if (World() && !args.empty()) Activate(false); });
}

bool InGameChat::Initialize() {
    if (scene) return true;
    if (host.controller || !host.actions || !host.load) return false;
    active=false;
    scene=host.load(alias,"ingame_chat");
    if (!scene) return false;
    session=host.session;
    if (session) session->chatLog=&pending;
    color=host.color?host.color(allColor):0;
    team=scene->Find("cb_chat_team");
    host.transitions.SetVisible(*scene,false);
    nav=scene->Find("rg_navbtns");
    host.actions->Bind(submit,[this](Element&,const MauiEvent& e,const std::string&) { return Submit(e); });
    host.actions->Bind(close,[this](Element&,const MauiEvent& e,const std::string&) { return Close(e); });
    host.actions->Bind(check,[this](Element&,const MauiEvent&,const std::string&) { return Team(); });
    SetTeam(false);
    teamName=LOC(host.lua,"<LOC label_rb_chat_team_0000>TEAM");
    return true;
}

void InGameChat::Shutdown() {
    if (scene) host.transitions.SetVisible(*scene,false);
    scene=nullptr;
    if (session && session->chatLog==&pending) session->chatLog=nullptr;
    session.reset();
    nav=team=nullptr;
    timer=-1;
    if (host.actions) {
        host.actions->Unbind(submit);
        host.actions->Unbind(close);
        host.actions->Unbind(check);
    }
    if (host.remove) host.remove(alias);
}

void InGameChat::Activate(bool enabled) {
    auto* world=World();
    if (!scene || !world) return;
    auto* start=world->start;
    active=enabled && !world->uiHidden && start && start->manager &&
           !start->manager->LocalPlayer().mUnknown2B;
    host.transitions.SetVisible(*scene,active);
    if (!active) return;
    if (auto* group=scene->Find("g_chat")) group->SetVisible(true);
    if (auto* label=scene->Find(popup)) {
        label->SetVisible(false);
        label->style.text.clear();
    }
    if (auto* input=scene->Find(edit);input && host.edits) host.edits->Acquire(*input);
    timer=-1;
}

void InGameChat::Toggle(bool first,bool second,bool third) {
    auto* world=World();
    if (!scene || !world || !world->start || !world->start->restrictSpeed) return;
    Activate(!active);
    if (!active || !team) return;
    if (first && !second && !third) host.checkbox.Select(*team,true);
    SetTeam(team->checked);
}

void InGameChat::SetLabel(bool on,bool changeChannel) {
    auto* label=scene?scene->Find("label_teamchat_color"):nullptr;
    if (!label) return;
    const char* key=on?"team_only_players":"all_players";
    color=host.color?host.color(on?teamColor:allColor):0;
    if (changeChannel) label->style.color=color;
    label->style.text=host.text?host.text(key):key;
    label->style.localize=false;
    if (changeChannel) channel=on?2:1;
    else label->style.color=color;
}

void InGameChat::RefreshTeam() { SetLabel(team && team->checked,false); }
void InGameChat::SetTeam(bool enabled) { SetLabel(enabled,true); }

void InGameChat::Append(const std::string& line) {                               // 0xbc1d40
    AppendChatLine(scene,line,[](Element& label) {
        label.style.localize=false;
        label.style.widget.SetLabelView(LabelView::Bottom);
    });
}

void InGameChat::Send(const std::string& text) {
    auto* world=World();
    if (!world || !world->start || !world->start->manager) return;
    SetTeam(team && team->checked);
    const auto& name=world->start->manager->LocalPlayer().mUnknown40;
    auto line=channel==2?gpg::STR_Printf("[%s: %s] %s",teamName.c_str(),name.c_str(),text.c_str())
                        :ChatLine(name,text);
    if (session->sendChat && (channel==1 || channel==2)) session->sendChat(channel,line.c_str());
    Append(line);
}

bool InGameChat::Submit(const MauiEvent& e) {                                  // 0xbc2520
    auto* input=scene?scene->Find(edit):nullptr;
    if (!input) return false;
    auto& message=input->style.text;
    bool enter=e.keyCode==13;
    if (enter && message.empty()) {
        if (host.edits) host.edits->Release(*input);
        Activate(false);
        return true;
    }
    if ((enter || (e.type==22 && e.keyCode==1)) && !message.empty()) {
        Send(message);
        EditBox(*input).SetText({});
    }
    if (host.edits) host.edits->Acquire(*input);
    return true;
}

bool InGameChat::Close(const MauiEvent& e) {                                   // 0xbc2660
    if (e.keyCode==1) Activate(false);
    return true;
}

bool InGameChat::Team() {                                                     // 0xbc26e0
    RefreshTeam();
    if (auto* input=scene?scene->Find(edit):nullptr;input && host.edits) host.edits->Acquire(*input);
    return true;
}

void InGameChat::Update(float delta) {
    if (!scene) return;
    if (!pending.empty()) {
        if (!active) {
            timer=0;
            if (!scene->visible) {
                host.transitions.SetVisible(*scene,true);
                if (auto* group=scene->Find("g_chat")) group->SetVisible(false);
            }
            if (auto* label=scene->Find(popup)) {
                auto& text=label->style.text;
                text=text.empty()?std::string(pending.c_str()):
                     gpg::STR_Printf("%s\n%s",text.c_str(),pending.c_str());
                label->style.localize=false;
                label->style.widget.SetLabelView(LabelView::TrimOldest);
                label->SetVisible(true);
            }
        }
        Append(pending);
        pending.clear();
        if (host.play) host.play("SC2/SC2/Interface/HUD/snd_UI_HUD_Incoming_Chat");
    }
    if (timer<0) return;
    timer+=delta;
    if (timer>=5.f) {
        timer=-1;
        host.transitions.SetVisible(*scene,false);
        if (auto* label=scene->Find(popup)) label->style.text.clear();
    }
}
} // namespace Moho::ui
