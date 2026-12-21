#include "fresh_script.h"
#include "../unitmelee_fixture.h"

namespace unitmelee {
static void Play(U sim,const Trial& d) {
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    auto create=[&](U ordinal,float x,float z) {
        spawn32::Creation data{};
        data.army=army;data.bp=Call(0x5b6f60,{0,rules},{ordinal});
        data.pose[0]=1;data.pose[4]=x;data.pose[5]=d.spawnHeight;data.pose[6]=z;
        data.flag24=1;data.flag25=1;data.mode=d.layer;data.flag30=1;
        auto unit=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
        Verify(unit);
        return unit;
    };
    auto actor=create(1,d.x,d.z);
    auto target=create(!d.stationary,d.targetX,d.targetZ);
    using armycreate::Show;
    Show(Word(target+0x758)!=0);
    Show(Word(Word(target+0x19c)+0xdc)&0xffff);
    auto e=actor+8;
    auto* caps=reinterpret_cast<unsigned char*>(Word(actor+0x19c)+0xde);
    auto saved=*caps;
    if (d.order%5==0) *caps=0;
    Run(d.probe);
    *caps=saved;
    for (auto off:{0x98,0xb4,0x1ac})
        for (U j=0;j<7;++j) Show(Word(e+off+4*j));
    auto nav=Word(actor+0x768);
    Show(bool(nav));
    if (nav) for (auto off:{0xc,0x14,0x10,0x58,0x5c,0x38}) Show(Word(nav+off));
}
} // namespace unitmelee

int main(int argc,char** argv) {
    return freshscript::Cases<unitmelee::Trial>(argc,argv,{0x107bab0,0x107bac0},unitmelee::Play);
}
