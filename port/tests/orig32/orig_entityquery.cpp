#include "fresh_script.h"
#include "../entityquery_fixture.h"

namespace entityquery {
static void Play(U sim,const Trial& d) {
    U entity[5]{};
    Call(0x500cb0,{0,0,0,0,attached},{0x1577d0c,P(entity)});
    blueprint32::Set(State(attached),entity,"entity_methods");
    blueprint32::Release(entity);
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    auto factory=Call(0x5b6f60,{0,rules},{0});
    Verify(factory);
    spawn32::Creation data{};
    data.army=army;data.bp=factory;
    data.pose[d.Rotated()?2:0]=1;data.pose[4]=d.x;data.pose[5]=d.spawnHeight;data.pose[6]=d.z;
    data.flag24=1;data.flag25=1;data.mode=d.layer;data.flag30=1;
    auto builder=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
    Verify(builder);
    Run(d.probe);
}
} // namespace entityquery

int main(int argc,char** argv) {
    return freshscript::Cases<entityquery::Trial>(argc,argv,
        {0x5046e0,0x1066630,0x7737f0,0x77b110,0x77a250,0x10787f0,0x7739a0},entityquery::Play);
}
