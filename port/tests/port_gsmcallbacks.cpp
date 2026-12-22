#include "GSMCallbacks.h"
#include "GSMConnectionAdapter.h"
#include "GSMUpdate.h"
#include "GameSessionManager.h"
#include "MainMenu.h"
#include "NetConnector.h"
#include "SessionLaunch.h"
#include "UserFrameServices.h"
#include "WldClientEvents.h"
#include "WldSessionUI.h"
#include "gpg/Log.h"
#include "gsmcallbacks_fixture.h"

namespace gsmcallbacks {
using namespace Moho;

struct Connector final : CNetNullConnector {
    std::weak_ptr<INetConnector> self;
    std::weak_ptr<INetConnector> Self() const override { return self; }
};
struct Factory final : NetConnectorFactory {
    std::shared_ptr<Connector> connector=std::make_shared<Connector>();
    Factory() { connector->self=connector; }
    INetConnector* CreateUDP(unsigned short,const std::weak_ptr<INetNATTraversalProvider>&) override {
        return connector.get();
    }
    INetConnector* CreateTCP(unsigned short) override { std::abort(); }
    INetConnector* CreateSteam() override { std::abort(); }
};
// A child method may be reached only when the matching handler is absent.
struct Child final : GameSessionManager {
    bool blocked=false;
    U starts=0,ends=0;
    void DefaultHook70(const GSMBet& r) override {
        Check(r.state==4 && r.source==9 && r.target==12 && r.rounds==3);
        ++starts;
    }
    void DefaultHook74(const GSMBet& r) override {
        Check(r.state==6 && r.source==12 && r.target==9 && r.rounds==5);
        ++ends;
    }
    void PendingPlayer(U id) override { Check(!blocked);gsmcallbacks::Event(id); }
    void Payload(U id,const gpg::MemBuffer<const char>& bytes) override {
        Check(!blocked);
        gsmcallbacks::Payload(id,bytes.mBegin,U(bytes.Size()));
    }
    void Desync(int tick,std::vector<std::string> names) override {
        Check(!blocked);
        Names(U(tick),names);
    }
    void DisconnectDetected() override { Check(!blocked);gsmcallbacks::Event(1); }
    void DisconnectCleared() override { Check(!blocked);gsmcallbacks::Event(2); }
    void DisconnectDismissed() override { Check(!blocked);gsmcallbacks::Event(3); }
    void DisconnectQuit() override { Check(!blocked);gsmcallbacks::Event(4); }
};
struct Native : gpg::LogTarget {
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    CWldUiInterface receiver;
    UserFrameServices frames;
    SessionPhase phase;
    SessionLaunchQueue queue{phase};
    WldSessionUI ui{phase,queue};
    GSMUpdateServices services;
    MainMenuHost host;
    MainMenu menu{host};
    GSMCallbacks callbacks{link};

    Native() {
        gpg::GetLogBuffer()->AddTarget(this);
        callbacks.BindMenu(menu,host,services);
        callbacks.BindWorld(receiver,frames,ui);
    }
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        Logged(text.c_str());
    }
    void Show() { Requests(callbacks.NoConnector(),callbacks.CanAcceptRequest()); }
    void Menu(Trial t) {
        auto& result=link->Adapter().hooks.joinResult;
        host.joinRequests(true);
        host.joinResults(true);
        Check(services.invitationStarted && result);
        unsigned dialogs=0;
        host.localize=[](auto,auto key) { return std::string(key); };
        host.dialog=[&](auto&) { ++dialogs; };
        services.invitationStarted();
        result(false,0x200,nullptr);
        Check(dialogs==2);
        host.dialog={};

        host.acceptRequests(t.Accept());
        Show();
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        auto factory=std::make_shared<Factory>();
        lobby->factory=factory;
        lobby->mode=2;
        lobby->udpProvider=true;
        link->SetLobby(lobby);
        GSMGameData game;
        game.mUnknownD1=true;
        Check(link->Start(game,0));
        if (!t.ActiveConnector()) factory->connector.reset();
        Show();
        link->Reset();
        Show();
        if (t.External()) {
            services.invitationStarted=[] {};
            result=[](bool,U,GameSessionManager*) {};
        }
        host.joinRequests(false);
        host.joinResults(false);
        Check(bool(services.invitationStarted)==t.External() && bool(result)==t.External());
        result={};
        services.invitationStarted={};
        host.acceptRequests(false);
        factory->connector.reset();
        Show();
    }
    void World(Trial t) {
        auto child=t.Child()?std::make_shared<Child>():nullptr;
        auto manager=child?std::shared_ptr<GameSessionManager>(child):GameSessionManager::Create();
        Check(manager->AddListener(0,[](const auto& event) { Host(event.success,event.value); return true; }));
        if (t.Attached()) Check(link->Attach(manager.get()));
        callbacks.HostResult(t.Accept(),t.Id());
        if (t.Child() && t.Accept()) {
            child->blocked=true;
            auto& h=callbacks.handlers;
            h.pendingPlayer=[](auto&,U id){ Event(id); };
            h.payload=[](auto&,U id,const auto& bytes) { Payload(id,bytes.mBegin,U(bytes.Size())); };
            h.desync=[](auto&,int tick,GSMCallbacks::Names names) { Names(U(tick),names); };
            h.detected=[](auto&) { Event(1); };
            h.cleared=[](auto&) { Event(2); };
            h.dismissed=[](auto&) { Event(3); };
            h.quit=[](auto&) { Event(4); };
        }
        services.pendingPlayer(t.Id());
        auto bytes=t.Bytes();
        CClientManagerImpl clients(1,0,true);
        CNullClient client(clients,"offline",0,t.Id(),{},0);
        receiver.OnPayload(client,{{},bytes.data(),bytes.data()+bytes.size()});
        frames.desync(int(t.Tick()),t.Names());
        ui.showTimeout();
        ui.hideTimeout();
        callbacks.DisconnectDismissed();
        callbacks.DisconnectQuit();
        if (t.Attached()) Check(link->Detach(manager.get()));
    }
};

void Restore() {
    auto link=std::make_shared<GSMConnection>();
    GSMUpdateServices services;
    MainMenuHost host;
    MainMenu menu(host);
    SessionPhase phase;
    SessionLaunchQueue queue(phase);
    WldSessionUI ui(phase,queue);
    CWldUiInterface client;
    UserFrameServices frames;
    U called=0;
    host.joinRequests=[&](bool) { called|=1; };
    services.invitationStarted=[&] { called|=2; };
    ui.showTimeout=[&] { called|=4; };
    std::function<void()> stale;
    {
        GSMCallbacks callbacks(link);
        callbacks.BindWorld(client,frames,ui);
        callbacks.BindMenu(menu,host,services);
        auto child=std::make_shared<Child>();
        Check(link->Attach(child.get()));
        frames.requestStart({4,9,3,12});
        frames.requestEnd({6,12,5,9});
        Check(link->Detach(child.get()));
        frames.requestEnd({7,42,17,9});
        Check(child->starts==1 && child->ends==1);
        host.joinRequests(true);
        stale=ui.showTimeout;
        ui.hideTimeout=[&] { called|=8; };
        Check(!called);
    }
    Check(!host.joinResults && !host.acceptRequests && !services.pendingPlayer);
    Check(!frames.desync && !client.Hooks().payload);
    Check(!frames.requestStart && !frames.requestEnd);
    host.joinRequests(false);
    services.invitationStarted();
    stale();
    ui.hideTimeout();
    Check(called==15);
}

} // namespace gsmcallbacks
int main(int argc,char** argv) {
    gsmcallbacks::Restore();
    return gsmcallbacks::Run<gsmcallbacks::Native>(argc,argv);
}
