#include "session_storage.h"
#include "gsm_adapter.h"
#include "../gsmdeferred_fixture.h"

namespace gsmtrees {
using gsmadapter32::Word;
struct OriginalDeferred {
    U queue[8]{},peers[maxPeers]{};
    bool alt=anires::sequence%2;
    OriginalDeferred() {
        for (U i=0;i<maxPeers;++i) peers[i]=i;
        Check(Call(alt?0xaf24d0:0xaf3af0,{0,0,0,0,P(queue)})==P(queue));
        Check(Word(queue[0])==P(queue) && Empty());
    }
    bool Empty() {
        return Call(alt?0xaf2510:0xaf3b30,{0,P(queue)})&255;
    }
    void Push(U n) {
        U peer=P(peers+n);
        if (alt) Call(0xaf2540,{P(&peer)},{P(queue)});
        else Call(0xaf3ba0,{P(queue)},{P(&peer)});
    }
    U Front() {
        U at=Call(alt?0xaf2520:0xaf3b40,{P(queue)});
        return Word(Word(at));
    }
    void Pop() { Call(alt?0xaf2550:0xaf3b60,{P(queue)}); }
    void Clear() { Call(0xaf3c20,{0,0,0,0,P(queue)}); }
    void State() {
        Check(Empty()==!queue[7]);
        std::printf(" |%u.%u.%u",queue[5],queue[6],queue[7]);
    }
    void Test(Trial t) { Deferred(*this,t); }
    ~OriginalDeferred() {
        Call(alt?0xaf2590:0xaf0020,{P(queue)});
        Check(!queue[4] && !queue[5] && !queue[6] && !queue[7]);
    }
};
} // namespace gsmtrees
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    storage32::Blocks(0xaf60b0,4,4,{0xaf3be5});
    storage32::Blocks(0xaf63c0,4,0,{0xaf4ebd});
    vector32::Expect(vector32::Read(0xaf4e68)==0x0fffffff);
    gsmadapter32::Prepare();
    return gsmtrees::Run<gsmtrees::OriginalDeferred>(argc,argv);
}
