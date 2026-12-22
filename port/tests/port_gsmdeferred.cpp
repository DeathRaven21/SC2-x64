#include "GSMDeferredPeers.h"
#include "gsmtrees_native.h"
#include "gsmdeferred_fixture.h"

namespace gsmtrees {
struct NativeDeferred {
    Peer peers[maxPeers];
    Moho::GSMDeferredPeers queue;
    bool Empty() { return queue.empty(); }
    void Push(U n) { queue.push_back(peers+n); }
    U Front() { return U(static_cast<Peer*>(queue.front())-peers); }
    void Pop() { queue.pop_front(); }
    void Clear() { queue.clear(); }
    void State() {
        std::printf(" |%u.%u.%u",queue.BlockCount(),queue.FirstOffset(),U(queue.size()));
    }
    void Test(Trial t) { Deferred(*this,t); }
};
} // namespace gsmtrees
int main(int argc,char** argv) {
    using Moho::GSMDeferredPeers;
    using gsmtrees::Check;
    // Verify the x86 growth limit without constructing a large container.
    Check(GSMDeferredPeers::Grow(0x0ffffffe)==0x0fffffff);
    bool threw=false;
    try { GSMDeferredPeers::Grow(0x0fffffff); }
    catch (const std::length_error& e) { threw=std::strcmp(e.what(),"deque<T> too long")==0; }
    Check(threw);
    return gsmtrees::Run<gsmtrees::NativeDeferred>(argc,argv);
}
