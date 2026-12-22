#include "SteamConnectionCallback.h"
#include "steamcallback_fixture.h"
#include "gpg/Log.h"

namespace steamcallback {
using namespace Moho;
struct Native : gpg::LogTarget {
    SteamCallbackQueue q;
    SteamLobbyEvents events{q};
    SteamConnectionCallbacks calls{events,[](SteamConnectionCallback& target,Id request,bool active) {
        Watch(target.Id(),target.Size(),target.Server(),request,active);
    }};
    SteamConnectionCallback* at[7]={&calls.players,&calls.serversConnected,&calls.serversDisconnected,
                                    &calls.created,&calls.entered,&calls.data,&calls.invite};
    Native() {
        gpg::GetLogBuffer()->AddTarget(this);
        auto& cb=events.Callbacks();
        cb.lobbyEntered=[](Id lobby,bool failure) { Dispatch('E',lobby,failure); };
        cb.lobbyCreated=[](Id lobby,U result) { Dispatch('C',lobby,result); };
        cb.inviteAccepted=[](Id sender,Id lobby) { Dispatch('I',lobby,sender); };
    }
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::printf(" [%s]",text.c_str());
    }
    void Register(Slot s) { at[s]->Register(); }
    void Set(Slot s,Id value) { at[s]->Set(value); }
    Id Request(Slot s) { return at[s]->Pending(); }
    void Run(Slot s,U* data,bool extended,bool error,Id handle) {
        auto* target=at[s];
        if (extended) target->Run(data,error,handle);
        else target->Run(data);
        std::printf(" (%u.%d.%zu)",U(calls.connected.load()),calls.currentPlayers.load(),q.Count());
    }
    void Flush() { q.Dispatch(); }
};
} // namespace steamcallback
int main(int argc,char** argv) { return steamcallback::Run<steamcallback::Native>(argc,argv); }
