#include "InGameChat.h"
#include "GameSessionManager.h"
#include "SCGameSessionServices.h"
#include "ScriptState.h"
#include "SessionLaunch.h"
#include "UISceneEdit.h"
#include "UISceneEditInput.h"
#include "UserFrameServices.h"
#include "ingamechat_fixture.h"

namespace ingamechat {
using namespace Moho;
struct Native {
    ScriptState vm;
    Console registry;
    ui::Scene scene;
    ui::Element nodes[count];
    ui::SceneActions bindings;
    ui::SceneEditInput input;
    UserFrameServices frames;
    SessionRestartData start;
    ui::InGameChatHost host;
    std::unique_ptr<ui::InGameChat> chat;
    Native() {
        Check(!vm.Run(script,"@ingamechat"));
        host.lua=vm.Get();
        host.actions=&bindings;
        host.edits=&input;
        host.session=std::make_shared<SCGameSessionServices>();
        host.session->sendChat=Sent;
        host.color=Color;
        host.text=Text;
        host.transitions.show=[](auto&) { std::printf(" show"); };
        host.transitions.hide=[](auto&) { std::printf(" hide"); };
        host.load=[this](const char* alias,const char* name) {
            Check(!std::strcmp(alias,"chat") && !std::strcmp(name,"ingame_chat"));
            return &scene;
        };
        host.remove=[](const char* alias) { Check(!std::strcmp(alias,"chat")); };
        start.manager=GameSessionManager::Create();
        frames.start=&start;
    }
    void Init(Trial t) {
        host.controller=t.Pad();
        scene=ui::Scene{};
        scene.visible=t.Visible();
        scene.active=t.Active();
        for (int i=0;i<count;++i) {
            nodes[i]=ui::Element{};
            nodes[i].name=names[i];
            if (t.Has(i)) scene.AddLayer(nodes[i]);
        }
        nodes[0].kind=ui::Kind::Checkbox;
        nodes[5].kind=ui::Kind::Edit;
        host.session->frames=t.World()?&frames:nullptr;
        frames.uiHidden=t.Hidden();
        start.restrictSpeed=t.AllowsToggle();
        GSMPlayerData player;
        player.mUnknown2B=t.Observer();
        player.mUnknown40=t.Player();
        start.manager->Host(GSMGameData{},player);
        chat=std::make_unique<ui::InGameChat>(host);
        Check(!chat->scene && !chat->active && chat->channel==1 && chat->timer==-1);
        chat->Register(registry);
        for (const char* name:commands) {
            auto* command=registry.Find(name);Check(command);
            Registration(command->Name(),command->Help());
        }
        Check(chat->Initialize()!=t.Pad());
        Check(bindings.Size()==(t.Pad()?0u:3u));
        if (!t.Pad()) {
            Check(chat->team==nodes && chat->nav==nodes+1);
            Check(host.session->chatLog==&chat->pending);
        }
        std::printf(" team[%s]",chat->teamName.c_str());
    }
    void State() {
        Attached(chat->active,scene.visible,nodes[3].visible,nodes[4].visible,input.Current()==nodes+5,
                nodes[0].checked,chat->channel,chat->color,nodes[2].style.color,nodes[2].style.text.c_str(),
                nodes[5].style.text.c_str());
    }
    void Command(bool show) { registry.Execute(commands[show?0:1]); }
    void Toggle(bool a,bool b,bool c) { chat->Toggle(a,b,c); }
    void Checkbox(bool checked) { nodes[0].checked=checked; }
    void Content(const std::string& text) { ui::EditBox(nodes[5]).SetText(text); }
    void Dispatch(int which,int kind,int key) {
        MauiEvent event;
        event.type=EMauiEventType(kind);
        event.keyCode=key;
        Check(bindings.Dispatch(nodes[5],event,actions[which],which?"":"unused long callback argument"));
    }
    void History() { std::printf(" history{%s}",nodes[6].style.text.c_str()); }
    void Finish() {
        chat->Shutdown();
        Check(!chat->scene && !bindings.Size() && !host.session->chatLog);
        chat.reset();
        for (const char* name:commands) Check(!registry.Find(name));
    }
};
} // namespace ingamechat

int main(int argc,char** argv) { return ingamechat::Run<ingamechat::Native>(argc,argv); }
