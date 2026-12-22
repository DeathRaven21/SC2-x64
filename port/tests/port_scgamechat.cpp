#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "GSMConnection.h"
#include "GSMCallbacks.h"
#include "UISceneEdit.h"
#include "scgamechat_fixture.h"

namespace scgamechat {
using namespace Moho;
struct Native {
    void Step(Trial t) {
        ui::Scene scene;
        ui::Element label,edit;
        label.name="label_chat_area";
        label.kind=ui::Kind::Label;
        label.style.text=t.Initial();
        edit.name="editbox_chat";
        edit.kind=ui::Kind::Edit;
        edit.style.text=t.Text();
        auto& caret=ui::EditBox(edit).c;
        caret.cursor=4;
        caret.first=2;
        caret.visible=7;
        if (t.Label()) scene.AddLayer(label);
        if (t.Edit()) scene.AddLayer(edit);
        std::string log=t.Existing();
        SCGameSessionHost host;
        host.ticks=scgameowner::Ticks;
        auto services=host.services=std::make_shared<SCGameSessionServices>();
        services->summary=t.Scene()?&scene:nullptr;
        services->summaryVisible=t.Summary();
        services->chatLog=t.Log()?&log:nullptr;
        services->scrollBottom=[](auto& e) { Scroll(e.style.text); };
        services->sendChat=Sent;
        auto manager=SCGameSessionManager::Create(host);
        GSMPlayerData local;
        local.mUnknown10=42;
        local.mUnknown40=t.Name();
        manager->Host(GSMGameData{},local);
        auto transport=std::make_shared<GameSessionManager::Transport>();
        auto link=transport->connection=std::make_shared<GSMConnection>();
        manager->SetTransport(transport);
        Check(link->Attach(manager.get()));
        GSMCallbacks routes(link);
        auto deliver=[&](U j) {
            auto message=t.Message(j);
            auto data=gpg::CopyMemBuffer(message.data(),U(message.size()));
            routes.Payload(42,data);
        };
        auto dump=[&] { Snapshot(log,label.style.text,edit.style.text,caret.cursor,caret.first,caret.visible); };
        deliver(0);
        if (t.Marked()) manager->MarkClosed();
        deliver(1);
        dump();
        manager->MarkClosedOnce();
        deliver(2);
        deliver(3);
        dump();
        if (t.Scene()) {
            manager->SubmitSummaryChat();
            manager->SubmitSummaryChat();
        }
        dump();
    }
};
} // namespace scgamechat
int main(int argc,char** argv) { return scgamechat::Run<scgamechat::Native>(argc,argv); }
