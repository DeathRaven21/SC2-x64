#include "fresh_script.h"
#include "../reclaimlua_fixture.h"

namespace reclaimlua {
static void Play(U sim,const Trial& d) {
    using armycreate::Show;
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    auto factory=Call(0x5b6f60,{0,rules},{0});
    Verify(factory);
    spawn32::Creation data{};
    data.army=army;data.bp=factory;
    data.pose[0]=1;data.pose[4]=d.x;data.pose[5]=d.spawnHeight;data.pose[6]=d.z;
    data.flag24=1;data.flag25=1;data.mode=d.layer;data.flag30=1;
    auto builder=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
    Verify(builder);
    if (d.WithBuilder()) {
        for (U j=0;j<3;++j) Word(builder+0x714+4*j)=mapcosts::Bits(d.Modifier(j));
        data.builder=builder;
        data.bp=Call(0x5b6f60,{0,rules},{1});
        data.pose[4]+=16;
        Verify(data.bp && Call(0x87bd40,{0,0,0,0,P(&data)},{1}));
    }
    Run(d.probe);
    auto p=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0x2ff00000});
    Verify(p && Word(p)==0x137bf74 && taskcounts32::Count(0x807da0)==1);
    Show(bool(Word(p+0x1a8)));Show(Word(p+0x19c)&255);
    for (U off:{0x2cc,0x2d0,0x2d4,0xa8,0xac,0xb0}) Show(Word(p+off));
}
} // namespace reclaimlua

int main(int argc,char** argv) {
    return freshscript::Cases<reclaimlua::Trial>(argc,argv,
        {0x107c050,0x107c060,0x107c070,0x107b920,0x809aa0},reclaimlua::Play);
}
