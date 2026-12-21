#include "wreck_session.h"

namespace wreckage {
static void Play(U sim,const Trial& d) {
    using armycreate::Show;
    Install(d);
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    spawn32::Creation data{};
    data.army=army;data.bp=Call(0x5b6f60,{0,rules},{0});
    Verify(data.bp);
    data.pose[0]=1;data.pose[4]=d.x;data.pose[5]=d.spawnHeight;data.pose[6]=d.z;
    data.flag24=1;data.flag25=1;data.mode=d.Layer();data.flag30=1;
    auto actor=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
    Verify(actor);
    freshscript::Model mesh(actor,"/test/mesh.scm");
    Run(d.probe);
    auto p=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0x2ff00000});
    Verify(bool(p)!=d.NoWreck());
    Show(taskcounts32::Count(0x807da0));
    if (!p) return;
    Verify(Word(p)==0x137bf74 && Word(p+0x1a8)==army);
    for (auto off:{0x190,0x2d8,0x2dc,0x2e0,0x14c,0x244,0x148,
                   0x2cc,0x2d0,0x2d4,0x8c,0x90,0x7c,0x80,0x84}) Show(Word(p+off));
    for (U i=0;i<7;++i) Show(Word(p+0x98+4*i));
    for (U i=0;i<6;++i) Show(Word(p+0x24c+4*i));
}
} // namespace wreckage

int main(int argc,char** argv) {
    wreckage::Source(argc,argv);
    return wreckage::Cases<wreckage::Trial>(argc,argv,wreckage::Play);
}
