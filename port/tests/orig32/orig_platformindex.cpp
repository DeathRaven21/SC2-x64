#include "orig32.h"
#include <initializer_list>
#include "../platformindex_fixture.h"
#include <vector>

namespace platformindex {
inline U& Word(U addr) { return *reinterpret_cast<U*>(addr); }
struct Original {
    std::vector<U> space=std::vector<U>(0x50180/4);
    U units[Count+1][0x800/4]{},bp[0x800/4]{},army[Count][4]{},motion[0x130/4]{},agent[0xd0/4]{},config[0x38/4]{};
    Original() {
        Call(0xb58b20,{0,P(space.data())+0x38});
        for (auto& unit:units) {
            unit[0]=0x13759e4;
            unit[0x19c/4]=P(bp);
            unit[0x758/4]=P(motion);
        }
        agent[2]=P(config);
        config[0x30/4]=Bits(42);
    }
    ~Original() {
        for (U i=0;i<Count;++i) {
            auto* p=units[i];
            Check(!p[1] && !p[0x76c/4]);
            Call(0x798f10,{0,0,0,0,P(p)});
            Check(p[0x76c/4]!=0);
            Call(0x798fb0,{0,P(p)});
            Check(!p[0x76c/4]);
            Call(0xbbc8a0,{},{p[0x770/4]});
        }
    }
    void Add(U i,const Shape& b,bool active) {
        auto* p=units[i];
        p[0x1b0/4]=P(army[i]);army[i][2]=b.army;
        p[0xb0/4]=Bits(b.x);p[0xb4/4]=Bits(b.y);p[0xb8/4]=Bits(b.z);
        bp[0x7d8/4]=P(b.v);bp[0x7dc/4]=bp[0x7e0/4]=P(b.v)+(active ? sizeof(b.v):0);
        bool ok=Call(0x83c250,{P(p)},{P(space.data())})&255;
        Emit(ok);
        if (!ok) return;
        auto entry=p[0x76c/4],bounds=p[0x770/4];
        Check(Word(entry+0x1c)==P(p));
        Emit(Word(entry+12));Emit(Word(entry+0x18));
        for (U j=0;j<6;++j) Emit(Word(bounds+4*j));
    }
    void Query(bool self,float x,float z,float r,U mask,bool live) {
        auto* u=units[self ? 0:Count];
        u[0x768/4]=live ? P(agent):0;
        config[0]=Bits(r);
        agent[3]=Bits(x);agent[4]=Bits(z);agent[0xcc/4]=mask;
        Call(0x83c450,{0,0,P(u)},{P(space.data())});
        auto owner=motion[0x120/4];
        U selected=0;
        for (U i=0;i<Count;++i)
            if (owner==P(units[i])+4) selected=i+1;
        Check(!owner || selected!=0);
        Emit(selected);
    }
    void Remove(U i) {
        for (int j=0;j<2;++j) Emit(Call(0x83c300,{0,0,P(space.data()),0,P(units[i])})&255);
    }
};
} // namespace platformindex
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return platformindex::Cases<platformindex::Original>(argc,argv);
}
