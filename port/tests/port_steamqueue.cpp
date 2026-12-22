#include "SteamCallbackQueue.h"
#include "steamqueue_fixture.h"
#include "gpg/Log.h"
#include <stdexcept>

namespace steamqueue {
using namespace Moho;
struct Native : gpg::LogTarget {
    Trial& trial;
    SteamCallbackQueue queue;
    SteamLobbyEvents events{queue};
    explicit Native(Trial& t):trial(t) {
        gpg::GetLogBuffer()->AddTarget(this);
        auto& handlers=events.Callbacks();
        handlers.launchedFromInvite=[this](Id lobby) { Notify('L',lobby,0); };
        handlers.inviteAccepted=[this](Id sender,Id lobby) { Notify('A',lobby,sender); };
        handlers.lobbyEntered=[this](Id lobby,bool failure) { Notify('E',lobby,failure); };
        handlers.lobbyCreated=[this](Id lobby,U result) { Notify('C',lobby,result); };
    }
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::printf(" [%s]",text.c_str());
    }
    void Launch(Id lobby) { events.LaunchedFromInvite(lobby); }
    void Accept(Id lobby,Id sender) { events.OnInviteAccepted(lobby,sender); }
    void Enter(Id lobby,U result,bool failed) { events.OnLobbyEntered(lobby,result,failed); }
    void Create(Id lobby,U result,bool failed) { events.OnLobbyCreated(lobby,result,failed); }
    void Notify(char type,Id lobby,Id data) {
        trial.Notify(type,lobby,data,U(queue.Count()));
        if (trial.echo) {
            trial.echo=false;
            Launch(lobby+1);
        }
    }
    void CheckQueue(U count) {
        Check(queue.Count()==count && queue.Empty()==!count);
    }
    void Dispatch() { queue.Dispatch(); }
};

void Lifetime() {
    SteamCallbackQueue q;
    std::weak_ptr<int> lifetime;
    {
        auto owner=std::make_shared<int>(3);
        lifetime=owner;
        q.Post([owner] { Check(*owner==3); });
    }
    Check(!lifetime.expired());
    q.Dispatch();
    Check(lifetime.expired());
    bool called=false;
    {
        SteamLobbyEvents events(q);
        events.Callbacks().launchedFromInvite=[&](Id) { called=true; };
        events.LaunchedFromInvite(1);
    }
    q.Dispatch();
    Check(!called && q.Empty());
    for (U offset=0;offset<4;++offset) {
        U size=0x3ffffff8u+((4-offset)&3);
        SteamCallbackQueue::CheckPush(size-1,offset);
        bool threw=false;
        try {
            SteamCallbackQueue::CheckPush(size,offset);
        } catch (const std::length_error& e) {
            threw=std::strcmp(e.what(),"deque<T> too long")==0;
        }
        Check(threw);
    }
}
} // namespace steamqueue
int main(int argc,char** argv) {
    steamqueue::Lifetime();
    return steamqueue::Run<steamqueue::Native>(argc,argv);
}
