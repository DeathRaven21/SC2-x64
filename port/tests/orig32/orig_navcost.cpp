#include "navigation_agent.h"
#include "../navcost_fixture.h"

namespace navcost {
struct Original : nav32::Route {
    void Add(U key,Cell p,U cost) { Call(0xb4ad00,{0,0,0,0,0,P(path)},{key,Pack(p),cost}); }
    U DropLast() {
        while (Size()) {
            U id=nav32::Read(head[5]);
            if (!(Call(0xb4af70,{0,0,0,0,id,P(path)})&255)) std::abort();
        }
        return Size();
    }
    U Get(U key,Cell p) { return Call(0xb4e6e0,{P(&link)},{key,Pack(p)})&0xffff; }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return navcost::Run<navcost::Original>(argc,argv);
}
