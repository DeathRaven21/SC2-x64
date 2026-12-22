#include "gsmtrees_native.h"
#include "gsmpendingtree_fixture.h"

namespace gsmtrees {
struct NativePending {
    Peer peers[maxPeers];
    Moho::GSMConnection link;
    Moho::GSMConnectionAdapter& adapter=link.Adapter();
    void Add(U n,std::uint64_t time,bool hasId,U id) {
        adapter.AddPending(peers[n],time,hasId?std::optional<U>(id):std::nullopt);
    }
    void Remove(U n,bool eraseId) {
        if (eraseId) {
            adapter.BeginJoin(GSMPlayerData{},false);
            adapter.Disconnected(peers[n]);
        } else {
            Moho::CMessage message(0x83,4);
            std::memcpy(message.Payload(),&n,4);
            Check(adapter.Receive(message,peers+n));
        }
    }
    void Show() {
        std::printf(" |");
        for (auto* p:adapter.Pending())
            std::printf(" p%u",U(static_cast<Peer*>(p)-peers));
        for (U n=0;n<maxPeers;++n) {
            if (auto ts=adapter.PendingSince(peers[n]))
                std::printf(" t%u.%x.%x",n,U(*ts>>32),U(*ts));
        }
        for (U n=0;n<maxPeers;++n) {
            if (auto id=adapter.PendingId(peers[n]))
                std::printf(" i%u.%x",n,*id);
        }
    }
    void Clear() { adapter.Reset(); }
    void Test(Trial t) { PendingTest(*this,t); }
};
} // namespace gsmtrees
int main(int argc,char** argv) { return gsmtrees::Run<gsmtrees::NativePending>(argc,argv); }
