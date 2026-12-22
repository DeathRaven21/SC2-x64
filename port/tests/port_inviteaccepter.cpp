#include "InviteAccepter.h"
#include "SessionExit.h"
#include "GSMPlayerData.h"
#include "asyncnetwork_native.h"
#include "inviteaccepter_fixture.h"
#include "gpg/Log.h"

namespace inviteaccepter {
struct Native : gpg::LogTarget {
    Trial& t;
    asyncnetwork::Queue q;
    Moho::SessionPhase phase;
    Moho::SessionExit exit{phase};
    U gate=0;
    Moho::InviteAccepter accepter;
    explicit Native(Trial& trial):t(trial),accepter(Services()) {
        gpg::GetLogBuffer()->AddTarget(this);
    }
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::printf(" [%s]",text.c_str());
    }
    Moho::InviteAccepter::Services Services() {
        Moho::InviteAccepter::Services services;
        services.worker=q.Services();
        services.worker.sleep=[this](U ms) {
            q.Sleep(ms);
            if (!accepter.Active()) return;
            gate=t.Step();
            if (gate && exit.Pending()) exit.Apply();
            accepter.SetReady(gate!=4);
        };
        services.exit=&exit;
        services.canAccept=[this] { return gate!=1 && gate!=2 && gate!=3; };
        services.local=[this] {
            Moho::FrontendPlayer local;
            local.platform=t.Platform();
            if (t.UserPresent()) local.userID=[this] { return t.User(); };
            local.displayName=[this](Id id) { return t.Name(id); };
            return local;
        };
        services.queue=[this](Id lobby,Id sender,U direct,const GSMPlayerData& player,bool active) {
            t.Record(lobby,sender,direct,Id(player.mId),player.mUnknown10,player.mUnknown40,active);
        };
        return services;
    }
    bool Accept(Id sender,Id lobby,bool direct) {
        return direct?accepter.Accept(lobby):accepter.Accept(sender,lobby);
    }
    void Pump() {
        q.Pump();
        Check(accepter.Current()==Moho::InviteAccepter::Status::Complete);
    }
};
} // namespace inviteaccepter
int main(int argc,char** argv) { return inviteaccepter::Run<inviteaccepter::Native>(argc,argv); }
