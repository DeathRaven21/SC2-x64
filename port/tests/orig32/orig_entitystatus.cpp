#include "fresh_script.h"
#include "../entitystatus_fixture.h"

namespace entitystatus {
static void Play(U sim,const Trial& d) {
    U entity[5]{};
    Call(0x500cb0,{0,0,0,0,attached},{0x1577d0c,P(entity)});
    blueprint32::Set(State(attached),entity,"entity_methods");
    blueprint32::Release(entity);
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    spawn32::Creation data{};
    data.army=army;data.bp=Call(0x5b6f60,{0,rules},{U(d.tank)});
    data.pose[0]=1;data.pose[4]=d.x;data.pose[5]=d.spawnHeight;data.pose[6]=d.z;
    data.flag24=1;data.flag25=1;data.mode=d.layer;data.flag30=1;
    auto unit=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
    Verify(unit);
    auto e=unit+8;
    Word(e+0x88)=d.flags;
    if (d.dead) {
        Word(e+0x8c)=0;
        auto* bytes=reinterpret_cast<unsigned char*>(e);
        bytes[0x185]=1;bytes[0x186]=0;
        *reinterpret_cast<unsigned char*>(unit+0x9b1)=1;
    }
    Run(d.prepare);
    U prop=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0x2ff00000});
    Verify(prop && Word(prop)==0x137bf74);
    auto* flags=reinterpret_cast<unsigned char*>(prop);
    flags[0x185]=1;flags[0x186]=0;
    Word(prop+0x8c)=0;
    Run(d.probe);
    using armycreate::Show;
    for (U item:{e,prop}) {
        for (U i:{0x88,0x8c,0x90}) Show(Word(item+i));
        Show((Word(item+0x184)>>8)&0xffff);
    }
    for (U i:{0x758,0x75c,0x760,0x764,0x768}) Show(bool(Word(unit+i)));
}
} // namespace entitystatus
int main(int argc,char** argv) {
    return freshscript::Cases<entitystatus::Trial>(argc,argv,
        {0x106b400,0x106b420,0xb661b0,0x7d7400,0x7d7540,0x7d7680,0x7cda90,0x809aa0,
         0x77f490,0x77f730,0x77f8d0},entitystatus::Play);
}
