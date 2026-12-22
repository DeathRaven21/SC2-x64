#include "GameBrowser.h"
#include "FrontendPlayer.h"
#include "FrontendSession.h"
#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "UIDialog.h"
#include "UISceneEdit.h"
#include "UISceneEditInput.h"

namespace Moho {
void GameBrowserHost::BindEdits(ui::SceneEditInput& edits) {
    editFocus=[&edits] { return edits.Current(); };
    acquireEdit=[&edits](ui::Element& item) { edits.Acquire(item); };
    releaseInput=[&edits] { edits.Release(); };
    selectAll=[](ui::Element& item) { ui::EditBox(item).SelectAll(); };
    setEdit=[](ui::Element& item,const std::string& value) { ui::EditBox(item).SetText(value); };
}

// Retire both search and join deliveries before any menu members go away.
GameBrowser::~GameBrowser() { ReleaseCallbacks(); }

void GameBrowser::ResetSession() {
    if (host.resetSession) host.resetSession();
    else if (host.sessions) host.sessions->Reset();
}

void GameBrowser::CancelJoin() {
    ResetSession();
    if (host.dialogOpen && host.dialogOpen() && host.closeDialog) host.closeDialog();
}

void GameBrowser::Acquire(ui::Element& edit) {
    if (host.acquireEdit) host.acquireEdit(edit);
    else if (host.focus) host.focus(&edit);
}

void GameBrowser::SelectPassword() {
    if (!passwordEdit) return;
    Acquire(*passwordEdit);
    if (host.selectAll) host.selectAll(*passwordEdit);
}

void GameBrowser::Join() {
    if (unsigned(selected)>=rows.size() || (host.sessions && host.sessions->Current())) return;
    const Id key=rows[selected].id;
    bool locked;
    {
        std::lock_guard lock(mutex);
        auto& game=GetGame(tab==1,key).settings;
        locked=game.mUnknown17C;
        if (locked) password=game.mUnknown180.c_str();
    }
    if (locked) {
        if (passwordGroup) passwordGroup->SetVisible(true);
        SelectPassword();
    } else BeginJoin();
}

void GameBrowser::BeginJoin() {
    if (unsigned(selected)>=rows.size() || !host.sessions) return;
    GSMPlayerData player;
    player.mUnknown40=host.player?host.player->Name():"Player";
    auto manager=host.createManager?host.createManager():GameSessionManager::Create();
    if (!manager) {
        JoinResult(false,0x80);
        return;
    }
    auto& session=*host.sessions;
    if (!host.createManager) {
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=session.connection;
        manager->SetTransport(std::move(transport));
    }
    session.Set(manager);
    auto target=Target(this);
    manager->AddListener(GameSessionManager::Event::JoinResult,[target](const auto& event) {
        if (auto receiver=target.lock()) {
            std::lock_guard lock(receiver->mutex);
            if (receiver->menu) receiver->menu->JoinResult(event.success,event.value);
        }
        return true;
    });
    if (host.dialog) {
        auto text=host.localize?host.localize(nullptr,"dialog_cancel"):"dialog_cancel";
        auto message=host.localize?host.localize("join_game","connecting"):"connecting";
        DialogRequest request;
        request.text=message.c_str();
        request.labels[0]=text.c_str();
        request.callbacks[0]=[target] {
            if (auto receiver=target.lock()) {
                std::lock_guard lock(receiver->mutex);
                if (receiver->menu) receiver->menu->CancelJoin();
            }
        };
        request.pause=true;
        host.dialog(request);
    }
    if (session.connection) session.connection->Attach(manager.get());
    {
        std::lock_guard lock(mutex);
        status=1;
    }
    if (unsigned(selected)>=rows.size()) return;
    if (auto* button=rows[selected].button) Select(*button,false,true);
    Game game;
    {
        std::lock_guard lock(mutex);
        if (unsigned(selected)>=rows.size()) return;
        game=GetGame(tab==1,rows[selected].id);
    }
    if (!manager->BeginJoin(game.settings,player)) JoinResult(false,0x80);
}

void GameBrowser::ConfirmPassword() {
    if (!passwordEdit) return;
    if (passwordEdit->style.text==password) {
        if (passwordGroup) passwordGroup->SetVisible(false);
        BeginJoin();
        return;
    }
    auto text=host.localize?host.localize("join_game","failpassword"):"failpassword";
    if (host.setEdit) host.setEdit(*passwordEdit,text);
    else passwordEdit->style.text=text;
    SelectPassword();
}

void GameBrowser::HidePassword() {
    if (passwordGroup) passwordGroup->SetVisible(false);
    if (host.releaseInput) host.releaseInput();
}
} // namespace Moho