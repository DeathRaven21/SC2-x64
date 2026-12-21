#pragma once
#include "sim_owners.h"
#include "../simfields_fixture.h"

namespace simfields {
using namespace bvser32;
struct World : simowners::World {
    U heights[3]{0,65,33},map[6]{P(heights)};
    U rules[0x1f8/4]{0x135e86c};
    std::vector<U> grid=std::vector<U>(0x50178/4);
    script32::State state;
    explicit World(Record d,bool read) {
        Field(0x8cc)=P(rules);
        Field(0x8d0)=P(map);
        Field(0x8dc)=P(state.wrapper);
        Field(0x928)=P(grid.data());
        for (U offset:{0x958,0x96c,0x980,0x994}) Call(0x408d00,{sim+offset});
        Field(0xac0)=Call(0x8679b0);
        Field(0xae8)=Field(0xaec)=sim+0xae8;
        Check(!state.Run(d.Script(read).c_str()));
    }
    void Populate(Record d) {
        Create(d.Owners());
        map[2]=d.Low();map[3]=2;map[4]=54;map[5]=29;
        Call(0x87f860,{sim+0xa58,d.Count()});
        Check(!d.Count() || Field(0xa5c));
        for (U j=0;j<d.Count()*4;++j)
            Word(Field(0xa5c)+4*j)=d.Tick()+j;
        Field(0x920)=d.Tick();
        Field(0x9d8)=d.Sequence();
        *reinterpret_cast<unsigned char*>(sim+0x906)=d.Cheats();
        *reinterpret_cast<unsigned char*>(sim+0x8fd)=d.Stopped();
        U constants=Field(0xab8)=Call(0xefe00e,{},{20});
        Word(constants)=0x3f800000u+d.i;
        Word(constants+4)=0xc1200000;
        Word(constants+8)=0;
        Field(0x8c8)=Call(0x74e200,{},{sim});
        auto decals=Field(0x9ec)=Call(0xefe00e,{},{0xcf0});
        Call(0x8b0bb0,{},{decals,sim});
    }
    void Validate(Record d) {
        Verify(d.Owners());
        Check(map[2]==d.Low() && map[3]==2 && map[4]==54 && map[5]==29);
        for (U offset:{0xa48,0xa58}) {
            Check(Field(offset+8)-Field(offset+4)==16*d.Count());
            for (U j=0;j<d.Count()*4;++j) Check(Word(Field(offset+4)+4*j)==d.Tick()+j);
        }
        U first=Field(0xa5c),last=Field(0xa60),copy[20]{},end=0;
        Check(Call(0x885af0,{0,0,0,0,P(&end)},{first,last,P(copy)})==P(&end));
        Check(end==P(copy)+16*d.Count());
        for (U j=0;j<d.Count()*4;++j) Check(copy[j]==d.Tick()+j);
        Check(Field(0x920)==d.Tick() && Field(0x9d8)==d.Sequence());
        Check(*reinterpret_cast<unsigned char*>(sim+0x906)==d.Cheats());
        Check(*reinterpret_cast<unsigned char*>(sim+0x8fd)==d.Stopped());
        Check(Word(Field(0xab8))==0x3f800000u+d.i);
        Check(Word(Field(0x8c8)+4)==sim && Word(Field(0x9ec))==sim);
        U decal[]{Field(0x9ec),Lookup(0x155d334)},effect[]{Field(0x8c8),Lookup(0x154cdc4)};
        Check(Call(0x890770,{},{P(decal)})==decal[0]);
        Check(Call(0x890950,{},{P(effect)})==effect[0]);
        Check(!state.Top() && !state.Run(d.Verify().c_str()));
    }
    ~World() {
        if (Field(0x9ec)) Call(0x8b3c90,{},{Field(0x9ec)});
        if (Field(0x8c8)) Call(0x74f250,{},{Field(0x8c8)});
        if (Field(0xab8)) Call(0xbbc8a0,{},{Field(0xab8)});
        for (U offset:{0xa4c,0xa5c}) if (Field(offset)) Call(0xefe003,{},{Field(offset)});
        Call(0x867770,{sim+0xabc});
        for (U offset:{0x958,0x96c,0x980,0x994}) Call(0x408d40,{},{sim+offset});
    }
};

inline void Register() {
    simowners::RegisterOwners();
    Check(Call(0x881410)==0x18e4e3c);
    Call(0x881440,{0,0x18e4e3c});
    Call(0x8776c0);
    for (auto unlink:{0x8776c0,0x8776f0}) {
        Check(Call(0x877690)==0x18e4e3c);
        Call(unlink);
        Check(Word(0x18e4e40)==0x18e4e40 && Word(0x18e4e44)==0x18e4e40);
    }
    for (auto f:{0x1067ff0,0x1068010,0x1068c00,0x1068c10,0x1068c30,0x1068c50,0x1068c70,
                 0x106a310,0x106a330,0x106c080,0x1080f40,0x1080f60,0x1080f80,0x1081120,0x107ffe0,
                 0x10776e0,0x1077700,0x1077730,0x1077770,0x1080960,0x1080980,
                 0xb5ea60,0x1066fe0,0x1067000,0x10812f0,0x1081310,0x1081430,
                 0x10813b0,0x10813d0,0x4034e0,0x403c10,0x1081350,0x1081370,
                 0x107fe10,0xb661b0}) Call(f);
}
inline void Finish() {
    Call(0x10b1d30);
    simowners::FinishOwners();
}
} // namespace simfields
