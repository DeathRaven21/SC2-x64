#include "unit_runtime.h"
#include "../reconsnapshot_fixture.h"

namespace snapshot {
using bvser32::Word;
void Test(Case c) {
    unit32::Unit unit;
    U refs[7][3]{};
    for (auto& r:refs) r[1]=1;
    auto share=[&](U p,U id) { Word(p)=id;Word(p+4)=P(refs[id]);++refs[id][1]; };
    U u=unit.Obj(),actor[4]{};
    Word(u+0x758)=c.mobile?u:0;
    Word(u+0x1a8)=U(c.destroyed)<<8;
    Word(u+0x18c)=U(c.dead)<<8;
    if (c.actor) { Word(u+0x82c)=P(actor);share(P(actor),6);share(P(actor)+8,5); }
    Word(u+0x80)=1;
    share(u+0x78,1);
    Word(u+0x94)=c.Health(0);Word(u+0x98)=c.Health(1);Word(u+0xdc)=c.Health(2);
    U blip[0x768/4]{},data[3][13]{},army[4]{},head[8]{},node[8]{},db[0xfc/4]{};
    U b=P(blip),info=P(data[c.viewer]);
    Word(b+0x2f0)=U(c.fake);
    Word(b+0x2cc)=c.missing?0:u+4;
    Word(b+0x75c)=P(data);
    Word(info)=1;Word(info+4)=c.flags;Word(info+8)=2;
    share(info+0x0c,2);share(info+0x14,3);share(info+0x1c,4);
    Word(info+0x30)=U(!c.dead);
    army[2]=c.viewer;
    head[0]=head[1]=head[2]=P(node);head[7]=0x100;
    node[0]=node[1]=node[2]=P(head);node[6]=b;
    db[2]=P(head);db[3]=1;db[12]=P(army);
    Call(0x67e460,{0,P(db)});
    std::printf("%u",c.trial);
    for (const auto& i:data) {
        for (U k:{0u,1u,2u,3u,5u,7u,9u,10u,11u,12u}) Show(i[k]);
    }
    for (U j=1;j<=6;++j) Show(refs[j][1]);
    std::puts("");
}
} // namespace snapshot
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace snapshot;
    bvser32::Redirect();
    for (U i=0;i<U(argc>1?std::atoi(argv[1]):768);++i) Test({i});
}
