#include "fresh_script.h"
#include "../entitystate_fixture.h"

namespace entitystate {
static void Play(U sim,const Trial& d) {
    U entity[5]{};
    Call(0x500cb0,{0,0,0,0,attached},{0x1577d0c,P(entity)});
    blueprint32::Set(State(attached),entity,"entity_methods");
    blueprint32::Release(entity);
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    auto factory=Call(0x5b6f60,{0,rules},{U(d.Tank())});
    Verify(factory);
    spawn32::Creation data{};
    data.army=army;data.bp=factory;
    data.pose[0]=1;data.pose[4]=d.x;data.pose[5]=d.spawnHeight;data.pose[6]=d.z;
    data.flag24=1;data.flag25=1;data.mode=d.layer;data.flag30=1;
    auto builder=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
    Verify(builder);
    Run(d.probe);
    using armycreate::Show;
    auto e=builder+8;
    for (auto off:{0x238,0x23c,0x240,0x244,0x148,0x8c,0x90}) Show(Word(e+off));
    auto transforms=[&] {
        for (auto off:{0x98,0xb4,0x1ac})
            for (U j=0;j<7;++j) Show(Word(e+off+4*j));
        auto nav=Word(builder+0x768);
        Show(bool(nav));
        if (nav) for (auto off:{0xc,0x14,0x10,0x58,0x5c,0x38}) Show(Word(nav+off));
    };
    transforms();
    Run(d.warp);
    transforms();
}
} // namespace entitystate

int main(int argc,char** argv) {
    return freshscript::Cases<entitystate::Trial>(argc,argv,
        {0x1067b70,0x1067b90,0xb661b0,
        0x7775d0,0x777b50,0x777c90,0x778000,0x7778f0,0x777dd0,0x778690,0x778800,
        0x778970,0x778ae0,0x77c760,0x77c8e0,0x77aea0,0x77a3f0,0x107b1d0,0x107b1e0,0x1080220},entitystate::Play);
}
