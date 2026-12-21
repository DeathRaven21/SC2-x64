#pragma once
#include "simload_fixture.h"
#include "scm_fixture.h"

namespace refuel {
using namespace simload;
// Keep the playable rectangle at 42 by 36 while giving the flight controller
// a complete quadtree of surface ranges.
constexpr int terrainSize=64;
inline void GeneratePad() {
    scmtest::Generate(14);
    auto* header=scmtest::file.data();
    auto* base=header+scmtest::Get(header+8);
    // Give the landing joint a usable transform in this 42 by 36 map.
    for (U i=0;i<2;++i) {
        float y=i?2.f:0;
        float pose[]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,-y,0,1, 0,y,0,1,0,0,0};
        std::memcpy(base+i*108,pose,sizeof pose);
    }
}
enum Service : U { Pad,PadWaiting,PadDive,PadBusy,PadGuard,Carrier,CarrierWait,
                   CarrierFull,CarrierPatrol,CarrierRise,Underwater,Stale,CountServices };
inline bool Deck(Service kind) { return kind>=Carrier && kind<=CarrierRise; }
template<class Client> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        simbeat::Trial t(i);
        t.flags=1;t.tick=t.beat=0;t.armies=1;
        t.dead=t.retire=t.changed=t.destroyed=t.listen=0;
        t.ids[0]=1037;t.ids[1]=1038;t.ids[2]=1039;
        Map map(i);map.count=2;map.start[1]=Point(14+i%15,5+i%6);
        auto kind=Service((i+i/CountServices)%CountServices);
        Client world(t,map,map.start[1],Manual,3.f,true,Client::flying);
        world.Start(kind,i);
        U serviceTicks=0;
        bool done=false;
        for (U frame=0;frame<1024;++frame) {
            std::printf("%u.%u ",i,frame);
            if (world.Loaded()) ++serviceTicks;
            if constexpr (Client::flying) Check(frame<512);
            else if (frame==512) world.Abort();
            world.Update(kind,frame,serviceTicks);
            if (!world.Tick(frame)) { done=true;break; }
        }
        Check(done);
        Show(serviceTicks);
        if constexpr (Client::flying) {
            bool serviced=kind==Pad || kind==PadWaiting || kind==PadBusy ||
                          kind==Carrier || kind==CarrierWait || kind==CarrierFull;
            Check(serviceTicks==(serviced ? (Deck(kind)?27u:28u) : (kind==PadDive?1u:0u)));
            if (serviced) {
                Check(!world.Loaded());
                for (U j=0;j<24;++j) {
                    world.TraceFlight();
                    Check(!world.Tick(j));
                }
                world.CheckLaunch();
            }
        }
        world.Finish();
        world.End();
    }
    return 0;
}
} // namespace refuel
