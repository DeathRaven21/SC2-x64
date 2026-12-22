#include "stock_frontend_native.h"
#include "InGameChat.h"
#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "UISceneEdit.h"
#include "UserFrameServices.h"

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* path:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(path,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};
struct Test : stockfrontend::Context {
    Console registry;
    SessionRestartData start;
    UserFrameServices frames;
    ui::InGameChatHost host;
    ui::InGameChat chat{host};
    unsigned channel=0,alerts=0;
    std::string last;
    Test() {
        ui.ticks.clock=[] { return 1.; };
        host.Attach(ui);
        host.lua=L;
        SCGameSessionHost h;
        h.ticks=[] { return 42; };
        h.services=host.session=std::make_shared<SCGameSessionServices>();
        h.services->frames=&frames;
        h.services->sendChat=[this](unsigned id,const char* message) { channel=id;last=message; };
        host.play=[this](const char* cue) {
            Require(std::string(cue)=="SC2/SC2/Interface/HUD/snd_UI_HUD_Incoming_Chat","incoming cue");
            ++alerts;
        };
        frames.start=&start;
        start.restrictSpeed=true;
        start.manager=SCGameSessionManager::Create(h);
        GSMPlayerData player;
        player.mUnknown10=23;
        player.mUnknown40="Player";
        start.manager->Host(GSMGameData{},player);
        chat.Register(registry);
    }
    ui::Element& Control(const char* name) {
        auto* item=chat.scene->Find(name);
        if (!item) throw std::runtime_error(std::string("missing control ")+name);
        return *item;
    }
    void Receive(const std::string& text) {
        start.manager->Payload(42,gpg::CopyMemBuffer(text.data(),unsigned(text.size())));
    }
    void Click(ui::Element& item) {
        MauiEvent e;
        e.x=float(item.rect.x0+item.rect.x1)*.5f;
        e.y=float(item.rect.y0+item.rect.y1)*.5f;
        e.keyCode=1;
        e.type=MET_ButtonPress;
        auto* target=ui::PickSceneControl(display.scenes,int(e.x),int(e.y),false);
        if (target!=&item)
            throw std::runtime_error("chat picking "+item.name+" got "+(target?target->name:"none"));
        ui.ticks.Dispatch(item,e);
        e.type=MET_ButtonRelease;
        ui.ticks.Dispatch(item,e);
    }
    void Run() {
        auto actions=ui.actions.Size();
        Require(chat.Initialize(),"loading the chat scene");
        Require(!chat.scene->visible && chat.team && chat.nav,"hidden chat");
        auto& edit=Control("editbox_chat");
        auto& popup=Control("label_popup_area");
        auto& history=Control("label_chat_area");
        auto& label=Control("label_teamchat_color");
        Require(chat.teamName=="TEAM" && label.style.text=="All Players","localized all-players label");
        Receive("[Remote] hello");
        Receive("[Remote] again");
        chat.Update(.125f);
        auto first="[Remote] again\n[Remote] hello";
        Require(alerts==1 && popup.visible && chat.scene->visible && popup.style.text==first &&
                history.style.text==first,"ordered incoming messages");
        chat.Update(4.875f);
        Require(!chat.scene->visible && popup.style.text.empty() && history.style.text==first,"timeout");
        registry.Execute("UIChatShow");
        Require(chat.active && ui.edits.Current()==&edit,"chat focus");
        MauiEvent event;
        event.type=MET_Char;
        for (char ch:std::string("hello")) {
            event.keyCode=ch;
            ui.ticks.Dispatch(edit,event);
        }
        Require(edit.style.text=="hello","typing in chat");
        event.keyCode=13;
        ui.ticks.Dispatch(edit,event);
        Require(channel==1 && last=="[Player] hello" && edit.style.text.empty(),"submit to all");
        Click(*chat.team);
        Require(chat.team->checked && ui.edits.Current()==&edit && label.style.text=="Team Players Only",
                "team focus and label");
        ui::EditBox(edit).SetText("ready");
        Click(Control("send_btn"));
        Require(channel==2 && last=="["+chat.teamName+": Player] ready","submit to team");
        std::printf("chat label %s, channel %u, message %s\n",label.style.text.c_str(),channel,last.c_str());
        Receive("[Remote] ready");
        chat.Update(.25f);
        Require(alerts==2 && chat.active && !popup.visible &&
                history.style.text.find("[Remote] ready")!=std::string::npos,"active delivery");
        ui.ticks.Dispatch(edit,event);
        Require(!chat.active && !ui.edits.Current(),"close empty edit");
        registry.Execute("UIChatShow");
        Click(Control("x_button"));
        Require(!chat.active,"chat close button");
        registry.Execute("UIChatShow");
        registry.Execute("UIChatHide");
        Require(!chat.active && !chat.scene->visible,"chat hide command");
        chat.Shutdown();
        Require(!host.session->chatLog && !ui.stack.Find("chat") && ui.actions.Size()==actions,"chat teardown");
        host.controller=true;
        Require(!chat.Initialize() && !ui.stack.Find("chat") && !host.session->chatLog &&
                ui.actions.Size()==actions,"no controller chat scene");
        Require(!lua_gettop(L),"game chat Lua balance");
    }
};
} // namespace
int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Mount files;
        Test test;
        test.Run();
        std::puts("stockingamechat passed");
        return 0;
    } catch (const std::exception& problem) {
        std::fprintf(stderr,"stockingamechat: %s\n",problem.what());
        return 1;
    }
}
