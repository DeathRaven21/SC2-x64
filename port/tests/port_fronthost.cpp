#include "FrontendSession.h"
#include "GSMConnection.h"
#include "GameSessionManager.h"
#include "fronthost_fixture.h"

namespace fronthost {
using namespace Moho;
struct Native {
    std::shared_ptr<FrontendSession> menu=std::make_shared<FrontendSession>();
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    std::shared_ptr<GameSessionManager::Transport> transport=std::make_shared<GameSessionManager::Transport>();
    std::shared_ptr<GameSessionManager> other;
    Native() {
        menu->connection=link;
        link->close=[this](bool mode) { ShowClose(mode,link->HasSession(),menu->Stored()!=nullptr); };
        link->reset=[this] { std::printf(" r%d",link->HasSession()); };
        transport->connection=link;
    }
    void Create() {
        auto manager=GameSessionManager::Create();
        manager->SetTransport(transport);
        menu->Set(std::move(manager));
    }
    void Attach() { Check(link->Attach(menu->Stored())); }
    void Other() {
        other=GameSessionManager::Create();
        other->SetTransport(transport);
        Check(link->Attach(other.get()));
    }
    void RemoveOther() { other.reset(); }
    void Close() { menu->Close(); }
    bool Reset() { return menu->Reset(); }
    void Host(bool value) { menu->HostResult(value); }
    void Cancel() { menu->CancelHost(); }
    void Listen() { menu->ListenForHost(); }
    void Notify(bool result,U reason) { Check(menu->Stored()->NotifyHost(result,reason)); }
    void Show() {
        Check(!menu->Current() || menu->Current()==menu->Stored());
        std::printf(" %d%d%d.%d",menu->Stored()!=nullptr,menu->Current()!=nullptr,
                    link->HasSession(),menu->sessionResult);
    }
};
void LateHostResult() {
    auto manager=GameSessionManager::Create();
    auto menu=std::make_shared<FrontendSession>();
    menu->Set(manager);
    menu->ListenForHost();
    std::weak_ptr<FrontendSession> lifetime=menu;
    menu.reset();
    Check(lifetime.expired() && manager->NotifyHost(true,0));
}
} // namespace fronthost
int main(int argc,char** argv) {
    fronthost::LateHostResult();
    return fronthost::Run<fronthost::Native>(argc,argv);
}
