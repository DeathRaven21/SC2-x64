#include "GSMConnection.h"
#include "GameSessionManager.h"
#include "gsmlink_fixture.h"

namespace gsmlink {
struct Native {
    std::shared_ptr<Moho::GSMConnection> link=std::make_shared<Moho::GSMConnection>();
    std::shared_ptr<GameSessionManager> managers[2];
    explicit Native(U i) {
        link->close=[this](bool v) { std::printf(" c%u%u",v,link->HasSession()); };
        link->reset=[this] { std::printf(" r%u",link->HasSession()); };
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        for (U j=0;j<2;++j) {
            GSMGameData g;
            auto& p=g.mPlayers.emplace(0,GSMPlayerData{})->second;
            p.mUnknown10=32+j;
            p.mUnknown2B=bool(i&(1u<<j));
            g.mUnknown25=1;
            managers[j]=GameSessionManager::Create(g,32+j);
            managers[j]->SetTransport(transport);
        }
    }
    ~Native() { managers[1].reset();managers[0].reset();Check(!link->HasSession()); }
    bool Act(U action,U slot) {
        auto* s=managers[slot].get();
        switch (action) {
            case 0: case 1: case 2: return link->Attach(s);
            case 3: return link->Detach(s);
            case 4: return s->Disconnect();
            case 5: return s->MarkClosedOnce();
            case 6: s->MarkClosed();return true;
            case 7: s->NotifyState5();return true;
            case 8: return link->IsCurrent(nullptr);
            case 9: return link->Attach(nullptr);
            default: return link->Detach(nullptr);
        }
    }
    void Show() {
        std::printf(" %u",link->HasSession());
        for (auto& s:managers) {
            auto g=s->CopyGame();
            std::printf(" %u.%d.%u%u%u.%zu.%u",link->IsCurrent(s.get()),s->SessionState(),
                        s->Active(),s->IsParticipant(),g->mUnknown1B5,g->mPlayers.size(),g->mUnknown25);
        }
    }
};
} // namespace gsmlink
int main(int argc,char** argv) { return gsmlink::Run<gsmlink::Native>(argc,argv); }
