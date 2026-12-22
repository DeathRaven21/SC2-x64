#include "steamowner_native.h"
#include "steamjoin_fixture.h"
#include "GSMUpdate.h"

namespace steamjoin {
using namespace Moho;
void CheckLink() {
    SteamConnObject::Services hooks;
    GSMGameData game;
    GSMPlayerData player;
    player.mUnknown40="Local invite";
    auto link=std::make_shared<GSMConnection>();
    hooks.BindConnection(link);
    hooks.invites.queue(1,2,1,player,true);
    Check(link->InviteQueued() && link->InvitationPlayer().mUnknown40==player.mUnknown40);
    Check(!hooks.readGame(game));
    hooks.connectLobby(3);
    hooks.failJoin();
    std::weak_ptr<GSMConnection> weak=link;
    link.reset();
    Check(weak.expired() && !hooks.readGame(game));
    hooks.connectLobby(4);
    hooks.failJoin();
    hooks.invites.queue(5,6,0,player,false);
}
struct Native : Runtime {
    Case& c;
    GSMUpdateServices user;
    std::shared_ptr<SteamConnObject> owner;
    SteamConnObject::Services Services() {
        auto s=Runtime::Services();
        s.joinLobby=[this](Id id) { return c.Join(id); };
        s.lobbyOwner=[this](Id id) { return c.Owner(id); };
        s.connectLobby=Case::Connect;
        s.failJoin=Case::Fail;
        return s;
    }
    explicit Native(Case& data):Runtime(data),c(data),owner(std::make_shared<SteamConnObject>(Services())) {
        SteamConnObject::BindJoin(user,owner);
    }
    ~Native() {
        owner.reset();
        Check(!user.acceptInvite(false,0,1,2));
    }
    bool Join(bool direct,U allow,Id expected,Id id) {
        return user.acceptInvite(direct,static_cast<unsigned char>(allow),expected,id);
    }
    void Show() {
        Check(owner->Acknowledge());
        auto state=owner->Snapshot();
        State(state.state,state.kind,state.progress,state.id,state.expected,state.allowOther,
              owner->Callbacks().entered.Pending(),owner->Callbacks().data.Pending());
    }
    void Result(U* args,bool fail,Id request) { owner->Callbacks().entered.Run(args,fail,request); }
    void Flush() { owner->Queue().Dispatch(); }
    bool Leave() { return owner->LeaveLobby(); }
    void Close() { owner->Close(); }
};
} // namespace steamjoin
int main(int argc,char** argv) {
    steamjoin::CheckLink();
    return steamjoin::Run<steamjoin::Native>(argc,argv);
}
