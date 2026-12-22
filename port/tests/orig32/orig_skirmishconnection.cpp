#include "gsm_adapter.h"
#include "frontend_scene.h"
#include "../skirmishconnection_fixture.h"

namespace skirmishconnection {
using gsmadapter32::link;
using gsmadapter32::Field;
using bvser32::Word;
static void __thiscall Send(U* peer,U message) {
    Sent(peer[1],reinterpret_cast<const void*>(Word(message)),Word(message+4)-Word(message));
}
static float __thiscall LatencyOf(U* peer) { return Ping(peer[1]); }
struct Original {
    U slots[9]{},peers[8][2]{};
    gsmadapter32::Adapter adapter;
    frontend32::Control source;
    explicit Original(Trial t) {
        slots[2]=P(reinterpret_cast<void*>(LatencyOf));
        slots[4]=P(reinterpret_cast<void*>(Send));
        for (U j=0;j<t.Count();++j) {
            peers[j][0]=P(slots);
            peers[j][1]=t.Start()+j;
            adapter.SetPeer(peers[j][1],P(peers[j]));
        }
        Call(0xaf0d20,{0,0,0,0,link},{Bits(9.5f),Bits(65.f)});
    }
    U Latency(U id) { return CallSSE(0xaec750,{},{id}); }
    void Press(U key) {
        U event[16]{};
        event[6]=key;
        Check(frontend32::Dispatch(0xc807e0,source,event,"ping"));
        Result(Field(0x21c),Field(0x220));
    }
};
} // namespace skirmishconnection
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    return skirmishconnection::Run<skirmishconnection::Original>(argc,argv);
}
