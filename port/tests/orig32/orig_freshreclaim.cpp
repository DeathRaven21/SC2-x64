#include "local_client.h"
#include "wreck_session.h"
#include "../freshreclaim_fixture.h"

namespace freshreclaim {
static void Play(U sim,const Scene& d) {
    using armycreate::Show;
    Install(d);
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    auto spawn=[&](U ordinal,float x,float y) {
        spawn32::Creation data{};
        data.army=army;data.bp=Call(0x5b6f60,{0,rules},{ordinal});
        Verify(data.bp);
        data.pose[0]=1;data.pose[4]=x;data.pose[5]=y;data.pose[6]=d.z;
        data.flag24=1;data.flag25=1;data.mode=1;data.flag30=1;
        U unit=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
        Verify(unit);
        return unit;
    };
    U target=spawn(0,d.x,d.spawnHeight),id=Word(target+0x198);
    freshscript::Model mesh(target,"/test/mesh.scm");
    U builder=spawn(1,d.x+d.distance,0);
    Verify(Word(builder+0x85c) && (Word(target+0x744)&255));
    Run(d.probe);
    LocalClient client(sim);
    U ids[10]{},output[3]{};
    Call(0x402ec0,{0,P(ids+2)});
    Call(0x404650,{0,0,0,0,Word(builder+0x198),P(output)},{P(ids+2)});
    cmd32::Command order(21);
    order.values[0]=d.order;
    order.values[4]=1;order.values[5]=id;
    Call(0x7f1480,{0,P(client.send)},{P(ids),P(&order),1,0});
    Call(0x402df0,{0,P(ids+2)});
    U queue=Word(builder+0x75c),cash=Word(army+0x274)+56;
    for (U tick=0;tick<d.TickLimit();++tick) {
        client.Advance();
        client.ShowState();
        U actor=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{id});
        U prop=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0x2ff00000});
        bool queued=Word(queue+16)!=Word(queue+20);
        Show(queued);Show(Word(cash));Show(Word(cash+4));
        Show(actor ? Word(actor+0x8c):U(-1));
        Show(prop ? Word(prop+0xd4):U(-1));
        auto byte=[](U p) { return *reinterpret_cast<const unsigned char*>(p); };
        Show(actor ? U(byte(actor+0x185))+2*byte(actor+0x1a1)+4*byte(actor+0x1a2):U(-1));
        Show(Word(builder+0xb0));Show(Word(builder+0xb8));
        Run(sample);
        if (!queued) {
            Verify(bool(actor) && bool(byte(actor+0x185))!=d.rejected);
            Verify(bool(prop)==d.ExpectWreck());
            return;
        }
    }
    std::fprintf(stderr,"reclaim timeout at %u\n",(d.order-123)/2);
    Verify(false);
}
} // namespace freshreclaim

int main(int argc,char** argv) {
    freshreclaim::Inputs(argc,argv);
    return wreckage::Cases<freshreclaim::Scene>(argc,argv,freshreclaim::Play);
}
