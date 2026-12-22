#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "Message.h"
#include "gsmrequests_fixture.h"

namespace gsmrequests {
using namespace Moho;
static void Display(const GSMGameData& g) {
    std::printf(" count%u",g.mUnknown25);
    for (const auto& item:g.mPlayers)
        ShowSlot(item.first,item.second.mUnknown10,item.second.mUnknown28);
}
struct Native {
    std::shared_ptr<GameSessionManager> s;
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    explicit Native(Trial t) {
        GSMGameData game;
        game.mUnknown28=t.Mask();
        game.mUnknown25=Byte(t.i%5);
        for (U n=0;n<3;++n) {
            auto& p=game.mPlayers.emplace(t.Slot(n),GSMPlayerData{})->second;
            p.mUnknown10=t.Id(n);
            p.mUnknown28=t.Slot(n);
            p.mUnknown2A=n!=1;
            p.mUnknown2B=t.i%3==0;
        }
        auto id=t.Id(t.Local());
        s=GameSessionManager::Create(game,id);
        if (t.Guest()) Check(s->PrepareJoin(game,*GameSessionManager::FindPlayer(game,id)));
        auto actions=std::make_shared<GameSessionManager::Transport>();
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->hostId=t.Host();
        for (U j=0;j<t.Count();++j) lobby->recipients[j+33]=[j](const CMessage& msg) {
            Sent(j,reinterpret_cast<const Byte*>(msg.Data()),msg.Size());
        };
        link->SetLobby(lobby);
        actions->connection=link;
        actions->publish=[](const auto& g) { std::printf(" publish");Display(g); };
        s->SetTransport(actions);
        for (U j=0;j<t.Listeners();++j) Check(s->AddListener(4,[](const auto& e) {
            Removed(e.player->mUnknown10,e.value,e.player->mUnknown2A);
            return false;
        }));
        for (U j=0;j<t.Listeners();++j) Check(s->AddListener(8,[](const auto& event) {
            Chat(event.player->mUnknown10,event.value,event.text.c_str());
            return false;
        }));
    }
    void ChatLine(Trial t) { s->NotifyChat(s->LocalPlayer(),t.Channel(),t.Text()); }
    bool Step(Trial t,U j,U& reason) {
        const auto& p=s->LocalPlayer();
        switch (j) {
        case 0:return s->RequestObserve(reason);
        case 1:return s->RequestMove(t.Target(),reason);
        case 2:return s->RequestMove(p,t.Target(),reason);
        case 3:return s->RequestMove(GSMPlayerData{},t.RejectTarget(),reason);
        case 4:return link->SendMove(p,t.Target());
        case 5:return link->SendObserve(p);
        default:return s->MovePlayer(p,t.Target());
        }
    }
    bool Remove(Trial t,U n,U& reason) {
        GSMPlayerData request;
        request.mUnknown10=t.Id(n);
        request.mUnknown28=n==t.Local()?t.Target():t.Slot(n);
        request.mUnknown2A=n==1;
        return s->HandleRemoval(request,reason);
    }
    void Show() { Display(*s->CopyGame()); }
};
} // namespace gsmrequests
int main(int argc,char** argv) { return gsmrequests::Run<gsmrequests::Native>(argc,argv); }
