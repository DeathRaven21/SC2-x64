#include "gsmtrees_native.h"
#include "gsmgame_native.h"
#include "GameSessionManager.h"

namespace gsmtrees {
struct NativePeers {
    Peer peers[maxPeers];
    Moho::GSMConnection link;
    void ReadGame(U i) {
        GSMGameData game,copy;
        gsmgame::Fill(game,i);
        gsmgame::Runtime(game,false);
        gsmgame::Fill(copy,i+1);
        Check(!link.ReadGame(copy));
        gsmgame::Verify(copy,i+1);
        auto manager=GameSessionManager::Create(game,i);
        Check(link.Attach(manager.get()));
        Check(link.ReadGame(copy));
        gsmgame::Verify(copy,i);
        gsmgame::Runtime(copy,true);
        Check(link.Detach(manager.get()));
        manager.reset();
        Check(!link.ReadGame(copy));
        gsmgame::Verify(copy,i);
    }
    void Show(const Moho::GSMConnection::Peers& tree) {
        std::printf(" |");
        for (const auto& [key,p]:tree)
            std::printf("%x.%u,",key,U(static_cast<Peer*>(p)-peers));
    }
    void Test(Trial t) {
        ReadGame(t.i);
        for (auto n:t.Order()) {
            link.SetPeer(t.Key(n),peers+n);
            Check(link.Peer(t.Key(n))==peers+n);
        }
        Show(link.PeerSnapshot());
        {
            auto copy=link.PeerSnapshot();
            std::vector<decltype(copy.begin())> nodes;
            for (auto it=copy.begin();it!=copy.end();++it) nodes.push_back(it);
            for (U j:t.Order(5)) {
                if (j%3!=0) continue;
                auto out=copy.erase(nodes[j]);
                Check(out==(j+1==nodes.size()?copy.end():nodes[j+1]));
            }
            Show(copy);
            auto range=copy;
            auto a=std::next(range.begin(),range.size()/3);
            auto b=std::next(range.begin(),(range.size()+1)*2/3);
            Check(range.erase(a,b)==b);
            Show(range);
        }
        Show(link.PeerSnapshot());
        link.Reset();
        Show(link.PeerSnapshot());
    }
};
} // namespace gsmtrees
int main(int argc,char** argv) { return gsmtrees::Run<gsmtrees::NativePeers>(argc,argv); }
