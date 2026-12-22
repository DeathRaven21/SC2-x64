#include "rules_states.h"
#include "../wldowners_fixture.h"

namespace wldowners {
using bvser32::Word;
struct Original {
    U pass=0;
    void Begin() {
        ++pass;
        Require(Call(0xa7ecf0)==0x18f967c && Word(0x18f967c)==0x139d1fc);
        Require(watch32::Empty());
    }
    void Rules(bool present) {
        U rules=present?runtime32::Make("__blueprints={}"):0;
        std::printf("R%d%u",!watch32::Empty(),Word(Call(0x5d62d0)+0x24));
        Call((pass&16)?0xa8f8b0:0xa80260,{P(&rules)});
        Require(watch32::Empty() && !Word(Call(0x5d62d0)+0x24));
    }
    void Map(bool present) {
        U map=0;
        if (present) {
            map=Call(0xefe00e,{},{0x120});
            Require(Call(0xa84d90,{},{map})==map);
        }
        std::printf("M%d",!watch32::Empty());
        Call((pass&16)?0xa8f8e0:0xa802f0,{P(&map)});
        Require(watch32::Empty());
    }
    void Task(bool present,bool bind) {
        U task=0;
        U data[2]{},callback=0xa7f820;
        Require(Call(0xa808c0,{0,0,0,0,bind?P(data):0},{callback,P(this)})&255);
        Require(data[0]==(bind?callback:0) && data[1]==(bind?P(this):0));
        if (present) {
            task=Call(0xefe00e,{},{8});
            Require(Call(0xa80b50,{0,0,0,0,task},{P("pending"),0,0,0,0,0,0,0,0})==task);
            Require(Word(task) && !Call(0xa80c10,{task}));
        }
        std::printf("T%d%d",!!task,!!data[0]);
        Call(0xa80390,{P(&task)});
    }
    void Unlink(U first,U second) {
        U ring[6][2]{};
        for (U i=0;i<6;++i) {
            ring[i][0]=P(ring[(i+5)%6]);
            ring[i][1]=P(ring[(i+1)%6]);
        }
        Call((pass&16)?0xa8f720:0xa7ed30,{P(ring[first])});
        Call((pass&16)?0xa8f880:0xa80360,{P(ring[second])});
        for (auto& node:ring) {
            Require(Word(node[0]+4)==P(node) && Word(node[1])==P(node));
            std::printf("%u",(node[1]-P(ring))/8);
        }
    }
    void End() {
        Call(0xa7ec00);
        Require(Word(0x18f967c)==0x139d1dc);
        std::puts("");
    }
};
} // namespace wldowners

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    states32::Install();
    return wldowners::Run<wldowners::Original>(argc,argv);
}
