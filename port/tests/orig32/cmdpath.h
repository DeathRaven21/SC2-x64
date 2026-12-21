#pragma once
#include "unit_runtime.h"
#include "../cmdpath_fixture.h"

namespace cmdpath {
using bvser32::Word;
struct Grid {
    H w=width,h=height;
    U spare=0;
    std::int16_t x,z;
    B* data;
};
struct Test32 {
    unit32::Unit actor;
    U sim[0x940/4]{},map[0x1540/4]{},heights[3]{0,width,height};
    Grid regions[layers],costs[layers];
    U pointers[2][layers]{},holders[2][layers]{},catalog[5]{},owner=P(catalog);
    Test32() {
        Word(0x18ca52c)=P(sim);Word(P(sim)+0x8d0)=P(map);map[0]=P(heights);
        Word(P(sim)+0x92c)=P(&owner);
        for (U i=0;i<2;++i) {
            catalog[i*2+1]=P(holders[i]);catalog[i*2+2]=P(holders[i]+layers);
            for (U j=0;j<layers;++j) {
                pointers[i][j]=P((i?costs:regions)+j);
                holders[i][j]=P(&pointers[i][j]);
            }
        }
    }
    ~Test32() { Word(0x18ca52c)=0; }
    void Query(Data& d) {
        for (U j=0;j<layers;++j) {
            regions[j]={width,height,0,std::int16_t(d.originX),std::int16_t(d.originZ),d.regions[j]};
            costs[j]={width,height,0,std::int16_t(d.originX),std::int16_t(d.originZ),d.costs[j]};
        }
        heights[0]=P(d.heights);
        *reinterpret_cast<B*>(0x18ca50d)=d.check;
        Word(P(map)+0x1534)=d.water;
        *reinterpret_cast<float*>(P(map)+0x1538)=d.level;
        U u=actor.Obj(),x=d.x,z=d.z;
        Word(u+0x358)=d.mode;Word(u+0x35c)=d.type;
        for (U f:{0xb4c790,0xb4c610}) Show(Word(Call(f,{P(catalog),d.lookup}))!=0);
        Show(Call(0x83b180,{x,0,0,0,0,z})&255);
        Show(Call(0x83af50,{x,z},{d.type,d.limit})&255);
        Show(Call(0x83aff0,{z,0,0,0,x},{u,d.limit})&255);
    }
};
} // namespace cmdpath
