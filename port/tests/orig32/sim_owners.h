#pragma once
#include "script_task.h"
#include "entity_db_archive.h"
#include "../simowners_fixture.h"

namespace simowners {
using namespace bvser32;

inline void RegisterOwners() {
    scripttask32::Setup();
    bvser32::Register();
    unit32::RegisterUnits(false,false,false);
    dbarchive32::RegisterCollections();
    for (U fn:{0xb5d550,0xb5e800,0xb6fe20,0xb703a0,0x51c3f0,0x51c5f0,
               0x411680,0x411a70,0x4117f0,0x411bf0,
               0x10671c0,0x10671e0,0x1064720,0x10646c0,0x1064700,0x10646e0,
               0x106a8c0,0x106a8e0,0x106a920,0x106a940,0x106a980,0x106a9a0,
               0x106aa80,0x106aaa0,0x106aad0,0x106b3a0,0x106b3c0,
               0x107fdd0,0x1079100,0x1079120,0x107eac0,0x107eae0,
               0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,
               0x107ca30,0x107ca50,0x107ca80,0x107cac0,
               0x1081460,0x1081480,0x10814c0,0x1081560,0x1081580,0x10815a0,0x10815c0,
               0x10815f0,0x1081610,0x1081640,0x1081680,
               0x1078a80,0x1078aa0,0x1078ae0,0x1078b00,0x1078b40,0x1078b60,0x1078ba0,
               0x107c0f0,0x107c110,0x107c150,0x107c170,0x107db10,
               0x10782c0,0x10782e0,0xb661b0}) Call(fn);
}
inline void FinishOwners() {
    for (U f:{0x10acd40,0x10acce0,0x10b3820,0x10b37f0,0x10b37c0,0x10b3760,
              0x10b0ec0,0x10b0e60,0x10ad6e0,0x10ad680}) Call(f);
    dbarchive32::FinishCollections();
    scripttask32::Finish();
}

inline void Release(U shared) {
    U count=Word(shared+4);
    if (count) Call(0x429250,{0,count});
    Word(shared)=Word(shared+4)=0;
}
inline U Deposit(Record r,U j) {
    return 1+((r.i+j)&1);
}

struct World {
    alignas(8) U data[0xb70/4]{0x1381b24};
    U sim=P(data);
    World()=default;
    World(const World&)=delete;
    U& Field(U offset) { return Word(sim+offset); }
    void Create(Record r) {
        if (r.Present(0)) {
            U p=Call(0xefe00e,{},{0x9cc});
            Field(0x924)=Call(0x411510,{r.Seed(),0,p});
            Word(p+0x9c4)=0x3f800000u+r.i;
            Word(p+0x9c8)=(r.i>>5)&1;
        }
        if (r.Present(1)) {
            U out[2]{};
            Call(Word(Lookup(0x153bf5c)+0x48),{},{P(out)});
            Field(0x8d4)=out[0];
            for (U j=0;j<r.Count();++j) {
                int x=r.Edge(j),rect[]{x,-x,7+x,14-x};
                Call(Slot(out[0],1),{0,out[0]},{Deposit(r,j),P(rect)});
            }
        }
        if (r.Present(2))
            Field(0x9d0)=Call(0x7eb8f0,{},{Call(0xefe00e,{},{0xcd0}),sim});
        if (r.Present(3))
            Field(0x9d4)=Call(0x8bc170,{},{Call(0xefe00e,{},{0xcd0}),sim});
        if (r.Present(4))
            Field(0x9cc)=Call(0x76cb10,{},{Call(0xefe00e,{},{80})});
    }
    void Verify(Record r) {
        U index=0;
        for (U offset:{0x924,0x8d4,0x9d0,0x9d4,0x9cc}) Check(bool(Field(offset))==r.Present(index++));
        if (auto p=Field(0x924))
            Check(Word(p+0x9c4)==0x3f800000u+r.i && (Word(p+0x9c8)&255)==((r.i>>5)&1));
        if (auto p=Field(0x8d4)) {
            Check((Word(p+12)-Word(p+8))==20*r.Count() && Field(0x8d8));
            for (U j=0;j<r.Count();++j) {
                auto* item=reinterpret_cast<int*>(Word(p+8)+20*j);
                Check(item[0]==r.Edge(j) && item[4]==int(Deposit(r,j)));
            }
        }
        for (U off:{0x9d0,0x9d4}) if (auto p=Field(off)) Check(Word(p)==sim && !Word(p+12));
    }
    ~World() {
        if (Field(0x924)) Call(0xbbc8a0,{},{Field(0x924)});
        if (Field(0x8d8)) Release(sim+0x8d4);
        else if (Field(0x8d4)) Call(Slot(Field(0x8d4),0),{0,Field(0x8d4)},{1});
        if (Field(0x9d0)) Call(0x7ed700,{},{Field(0x9d0)});
        if (Field(0x9d4)) Call(0x8bda20,{},{Field(0x9d4)});
        if (Field(0x9cc)) Call(0x7704e0,{},{Field(0x9cc)});
    }
};
} // namespace simowners
