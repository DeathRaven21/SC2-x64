#pragma once
#include "strategy_archive.h"
#include "strategy_maps.h"
#include "../strategydefense_fixture.h"

namespace strategy32 {
using strategydefense::Sample;
inline U query,queries,defense,ptr,links;
inline void RegisterDefenses() {
    RegisterMaps();
    VerifyHelper(0x18e9d04,0x95e640,0x95e680,0x95e6c0,0x9683d0,0x95e6f0,0x95e720);
    VerifyHelper(0x18e9d7c,0x95edd0,0x96c0f0,0x95ed40,0x968430,0x95ed70,0x95eda0);
    VerifyHelper(0x18e9df4,0x95ee60,0x95ee70,0x95ee90,0x968490,0x95eec0,0x95eef0);
    for (U f:{0x1083fa0,0x1085480,0x10854a0,0x10854e0,0x1085500,0x1085540,0x10856e0,0xb661b0}) Call(f);
    query=Lookup(0x1564320);
    queries=Lookup(0x1564370);
    defense=Lookup(0x1567454);
    ptr=Call(0x969dc0);
    links=Lookup(0x1567500);
    Require(query && queries && defense && ptr && links);
}
inline void FinishDefenses() {
    for (U f:{0x10b8f00,0x10b8d50,0x10b8a80,0x10b8a50,0x10b89f0,0x10b89c0,0x10b8960,0x10b6c30}) Call(f);
    FinishMaps();
}

struct Point { float x,y,z; };
struct SlotData { int jumps,step; U index; };
struct Defense {
    U vtable,counts[3];
    Point pos;
    U occupied;
    Vector<SlotData> slots;
    void Fill(Sample d) {
        auto* file=std::tmpfile();
        Require(file);
        d.Counts(file);
        {
            Reader input(file);
            Call(0x9227a0,{},{P(&input),P(counts),1,0});
        }
        std::fclose(file);
        pos=d.Position<Point>();
        occupied=d.Occupied();
        slots.Resize(queries,d.Count()+3);
        slots.Resize(queries,d.Count());
        for (U j=0;j<d.Count();++j) slots.At(queries,query,j)=d.Slot<SlotData>(j);
    }
    void Check(Sample d) {
        bptest::CheckObject(P(this),defense);
        auto other=d.Position<Point>();
        Require(pos.x==other.x && pos.y==other.y && pos.z==other.z && (occupied&255)==U(d.Occupied()));
        Tree values{{counts[0],counts[1],counts[2]},Lookup(0x1564508),0x923fa0,0x9243c0};
        values.Check(d.Counts());
        slots.CheckSize(queries,d.Count());
        for (U j=0;j<d.Count();++j) d.CheckSlot(slots.At(queries,query,j),j);
        bptest::Lexical(queries,slots.Addr());
    }
};
static_assert(sizeof(Defense)==0x30);
inline Defense* Create(bool direct=false) {
    U out[6]{};
    if (direct) Call(0x95ede0,{0,0,0,0,P(out)});
    else Call(0x95edd0,{},{0,0,0,P(out)});
    Require(out[0] && out[1]==defense && out[4]==1);
    return reinterpret_cast<Defense*>(out[0]);
}
inline void Delete(Defense* p) { Call(0x96c0f0,{},{P(p)}); }
} // namespace strategy32
