#pragma once
#include "ai_placement.h"
#include "../skirmgrid_fixture.h"

namespace skirmgrid {
using namespace aibrain32;
struct Original : aiplacement::Original {
    U storage[0xb0/4]{},db[0x24/4]{},base[0xc4/4]{},g=0;
    U out[4]{};
    void Open(V center,bool allocated) {
        world.terrain.map[4]=world.terrain.map[5]=placement::dim;
        db[6]=db[7]=P(db)+0x18;
        sim.data[0x9cc/4]=P(db);
        g=allocated ? Call(0x93f610,{},{P(&sim)}):Call(0x93e100,{},{P(storage),P(&sim)});
        sim.data[0x8f8/4]=g;
        Check(g && Word(g)==0x138ad94 && Word(g+8)==P(&sim) && !(Word(g+12)&255));
        Check(Word(g+0xa8)==0x01010101 && db[6]==g+16 && db[7]==g+16);
        base[0x34/4]=P(&self);
        std::memcpy(base+0xa0/4,&center,12);
        sim.rules.finds=0;
        sim.rules.lookup.clear();
    }
    void Close() {
        Call(0x713cf0,{0,0,0,0,P(out)});
        Call(0x713cf0,{0,0,0,0,P(base)+0xb4});
        Call(0x93e2c0,{g});
        Check(db[6]==P(db)+0x18 && db[7]==db[6]);
        if (g!=P(storage)) Call(0xefe003,{},{g});
        sim.data[0x8f8/4]=0;
        sim.data[0x9cc/4]=0;
        g=0;
    }
    void Store(V p,int jumps,int step,bool water) {
        U idx=Call(0x93ec90,{},{g,P(&p),U(jumps),U(step),U(water)});
        std::printf(" %u.%d.%s",idx,sim.rules.finds,sim.rules.lookup.c_str());
    }
    void Index(int jumps,int step) {
        std::printf(" %u",Call(0x91e8c0,{P(base)},{U(jumps),U(step)}));
    }
    void Grant(U k,U tick) {
        sim.data[0x920/4]=tick;
        U ok=Call(0x93e420,{0,0,0,0,0,g},{units[k].Obj()})&255;
        std::printf(".%u.%u.%u",ok,(Word(g+0x1c)-Word(g+0x18))/4,Word(g+0x38));
    }
    void Show(U i) {
        Points(reinterpret_cast<const V*>(Word(g+0x68)),(Word(g+0x6c)-Word(g+0x68))/12);
        for (U item=base[0xb8/4];item!=base[0xbc/4];item+=12)
            std::printf(" %d.%d.%u",int(Word(item)),int(Word(item+4)),Word(item+8));
        U count=(Word(g+0x5c)-Word(g+0x58))/36;
        for (U j=0;j<=count;++j) {
            bool ok=Call(0x93ec30,{P(out),0,0,0,g},{j})&255;
            Check(ok==(j<count));
            Points(reinterpret_cast<const V*>(out[1]),(out[2]-out[1])/12);
        }
        if (i%2) {
            Word(g+0x50)=sim.data[0x920/4];
            Call(0x93e580,{},{g,units[2].Obj()});
        }
    }
};
} // namespace skirmgrid
