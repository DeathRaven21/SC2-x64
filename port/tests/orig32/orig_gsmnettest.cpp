#include "gsm_adapter.h"
#include "../gsmnettest_fixture.h"

namespace gsmnettest {
using namespace gsmadapter32;
static void __thiscall Send(void* peer,U msg) {
    std::printf(" to%u.%x.%u",Word(P(peer)+4),Field(0x21c),Field(0x220));
    gsmreceive::Sent(reinterpret_cast<const char*>(Word(msg)),Word(msg+4)-Word(msg));
}
struct Original {
    U slots[9]{},peers[64][2]{};
    Adapter adapter;
    explicit Original(Trial t) {
        slots[4]=P(reinterpret_cast<void*>(Send));
        for (U n=0;n<t.Count();++n) {
            peers[n][0]=P(slots);
            peers[n][1]=t.Id(n);
            adapter.SetPeer(t.Id(n),P(peers[n]));
        }
    }
    void Broadcast() {
        Call(0xaf0d20,{0,0,0,0,link},{0x41180000,0x42820000});
        Call(0xaf0ae0);
        std::printf(" test%x.%u",Field(0x21c),Field(0x220));
    }
};
} // namespace gsmnettest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    return gsmnettest::Run<gsmnettest::Original>(argc,argv);
}
