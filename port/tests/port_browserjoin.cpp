#include "GameBrowser.h"
#include "FrontendPlayer.h"
#include "FrontendSession.h"
#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "GSMHost.h"
#include "UIDialog.h"
#include "UISceneRadio.h"
#include "browserjoin_fixture.h"

namespace browserjoin {
using namespace Moho;
using Action=GameBrowserAction;
struct Native {
    GameBrowserHost host;
    FrontendSession session;
    FrontendPlayer player;
    ui::Element button,group,edit;
    ui::SceneRadio radio;
    bool focused=false,selected=false,dialog=false;
    std::function<void()> cancel;
    GameBrowser menu{host};
    std::shared_ptr<GameSessionManager> Create() {
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=session.connection;
        transport->host=std::make_shared<GSMHostServices>();
        transport->host->join=[this](const GSMPlayerData& user,GSMGameData game) {
            return Submit(user.mUnknown40.c_str(),U(game.mUnknown38),user.mUnknown10,game.mUnknown25,
                          session.Current()!=nullptr);
        };
        auto manager=GameSessionManager::Create();
        manager->SetTransport(transport);
        return manager;
    }
    Native() {
        host.player=&player;
        player.platform=true;
        player.userID=[] { return std::uint64_t(1); };
        player.displayName=[](auto) { return LocalName(); };
        host.sessions=&session;
        session.connection=std::make_shared<GSMConnection>();
        if (Busy()) {
            session.Set(Create());
            Check(session.connection->Attach(session.Stored()));
        }
        host.createManager=[&] { return Create(); };
        host.localize=Localize;
        host.radio=&radio;
        radio.texture=[&](auto& source,U) { Check(&source==&button && !button.checked);Send("clear"); };
        host.dialog=[&](const auto& d) {
            Check(d.pause && d.callbacks[0] && !d.labels[1] && !d.labels[2]);
            Prompt(d.text,d.labels[0]);dialog=true;cancel=d.callbacks[0];
        };
        host.dialogOpen=[&] { return dialog; };
        host.closeDialog=[&] { Send("hide");dialog=false; };
        host.editFocus=[&] { return focused?&edit:nullptr; };
        host.acquireEdit=[&](auto& source) { Check(&source==&edit);Send("focus");focused=true; };
        host.selectAll=[&](auto& source) { Check(&source==&edit);selected=!edit.style.text.empty(); };
        host.releaseInput=[&] { if (focused) Send("release");focused=false; };
        group.visible=false;
        button.checked=true;
        menu.passwordGroup=&group;
        menu.passwordEdit=&edit;
        menu.selected=int(Selected());
        menu.clock=[] { return 0; };
        menu.tab=Tab();
        menu.reason=37;
        for (auto& row:menu.rows) { row.button=&button;row.id=73; }
        if (Exists()) for (bool friends:{false,true}) {
            GSMGameData g;
            g.mUnknown38=73;
            g.mUnknown25=friends?3:8;
            g.mUnknown17C=Locked(friends);
            g.mUnknown180=Phrase();
            menu.Receive(friends,g);
        }
    }
    bool KeyEvent(Action action,U key) {
        MauiEvent event;
        event.type=MET_Char;
        event.keyCode=key;
        return menu.Dispatch(action,event,&edit,"synthetic join action");
    }
    void Request() { Check(KeyEvent(Action::Join,trial%7==2?2:1)); }
    void Input() {
        Check(KeyEvent(Action::PasswordChar,9)==group.visible);
        if (!group.visible) return;
        edit.style.text=Bit(8)?Phrase():"different";
        selected=false;
        switch (Way()) {
        case 0: Check(KeyEvent(Action::Cancel,Key()));break;
        case 1: Check(KeyEvent(Action::PasswordChar,27));break;
        case 2: Check(KeyEvent(Action::EditFocus,Key()));break;
        case 3: Check(KeyEvent(Action::PasswordChar,9));break;
        case 4: Check(KeyEvent(Action::PasswordChar,65));break;
        case 5: Check(KeyEvent(Action::Connect,Key()));break;
        default: Check(KeyEvent(Action::PasswordChar,13));break;
        }
    }
    void Finish() {
        if (!cancel) return;
        if (Bit(4)) {
            if (Bit(6)) dialog=false;
            cancel();
        } else {
            GSMGameData game;
            GSMPlayerData player;
            session.Stored()->NotifyJoin(Bit(2),Error(),game,player);
        }
    }
    void Show() {
        State(group.visible,focused,selected,dialog,menu.status,menu.reason,U(menu.games[0].size()),
              U(menu.games[1].size()),session.Stored(),session.Current(),edit.style.text);
    }
};
static void LateCallbacks() {
    silent=true;
    trial=0;
    auto probe=std::make_unique<Native>();
    probe->menu.selected=0;
    probe->menu.BeginJoin();
    auto callbacks=probe->session.Stored()->Listeners(GameSessionManager::Event::JoinResult);
    auto cancel=probe->cancel;
    Check(callbacks.size()==1 && bool(cancel));
    probe.reset();
    cancel();
    Check((*callbacks.front())(GameSessionManager::Event(GameSessionManager::Event::JoinResult)));
}
} // namespace browserjoin
int main(int argc,char** argv) {
    int result=browserjoin::Run<browserjoin::Native>(argc,argv);
    browserjoin::LateCallbacks();
    return result;
}