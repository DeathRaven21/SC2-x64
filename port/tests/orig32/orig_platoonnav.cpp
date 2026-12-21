#include "platoon.h"
#include "command_queue.h"
#include "../platoon_nav_fixture.h"

namespace pnav {
using namespace platoon32;
static void __thiscall Abort(void*,bool flag) { Require(!flag);std::printf("N"); }
static void __thiscall Clear(void*,U* target) { Require(!target[0] && !target[1]);std::printf("A"); }

struct Original {
    World world;
    cmdqueue32::Queue queues[n];
    unit32::Unit units[n];
    Platoon p;
    void Run(const Trial& t) {
        p.Init(world,"p","AI","pattern");
        U squad=p.Add(4,"None");
        U navTable[9]{},attackTable[10]{},nav=P(navTable),attacker=P(attackTable);
        navTable[8]=P(reinterpret_cast<void*>(Abort));
        attackTable[9]=P(reinterpret_cast<void*>(Clear));
        U agent[0xd8/4]{},grid[4]{8+8*65536,64,0,P(t.grid)},ref[2]{P(grid),1};
        agent[0xb0/4]=t.regions?P(ref):0;
        Word(P(agent)+0x19)=t.start;
        for (U j=0;j<n;++j) {
            auto u=units[j].Obj();
            Word(u+0x198)=101+j;
            Word(u+0x358)=t.moves[j];
            Word(u+0x18c)=((t.dead>>j)&1)<<8;
            Word(u+0x75c)=P(queues+j);
            queues[j].dirty=false;
            Word(u+0x848)=(t.attacks>>j)&1?P(&attacker):0;
            Word(u+0x858)=(t.navs>>j)&1?P(&nav):0;
            if (j<t.size) Call(0x8421d0,{0,0,0,0,0,4},{p.Obj(),u});
        }
        auto first=units[0].Obj();
        *reinterpret_cast<unsigned char*>(first+0x9af)=t.flying;
        Word(first+0x768)=t.agent?P(agent):0;
        stats32::Text layer{};
        Call(0x842e00,{0,p.Obj()},{P(&layer)});
        Require(!std::strcmp(layer.c_str(),Text(p.Obj()+0xd8)));
        std::printf("%s %d ",layer.c_str(),int(Call(0x83b0f0,{first,U(t.z)},{U(t.x)})&255));
        Call(0x4034a0,{0,P(&layer)});
        Call(0x840ac0,{},{squad});
        for (auto& q:queues) std::printf("%d",q.dirty);
    }
};
} // namespace pnav

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    int status=pnav::Cases<pnav::Original>(argc>1?std::atoi(argv[1]):1024);
    Call(0x10b1060);Call(0x10b0fa0);
    return status;
}
