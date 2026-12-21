#pragma once
#include "position_archive.h"
#include "skirmish_types.h"
#include "../conditionitem_fixture.h"

namespace condition32 {
using namespace bvser32;
using conditionitem::Entry;
using simarmy::Require;
inline U item,ptr,links,indexed,blueprint;

inline void RegisterItems() {
    position32archive::Register();
    squad32::CheckHelper(0x18e8c2c,0x92b320,0x92b330,0x92b340,0x92b910,0x92b370,0x92b3a0);
    for (U f:{0x1084120,0x1084140,0x1084240,0x1084260,
              0x10692e0,0x1069300,0x1069850,0x1069870,0x1069340,0x1069360,0x1069390,0x10693d0,
              0x1084090,0x10840b0,0x10840f0,0xb661b0}) Call(f);
    item=Lookup(0x1564850);
    ptr=Call(0x92be10);
    links=Lookup(0x1564898);
    indexed=Call(Slot(links,6),{0,links});
    blueprint=Lookup(0x1538920);
    Require(blueprint && item && ptr && indexed);
}
inline void FinishItems() {
    for (U f:{0x10b6dd0,0x10b6e60,0x10b6e00,0x10b6e90,0x10b6da0,0x10b6d40,
              0x109fd50,0x109fd20,0x109fcf0,0x109fc90,0x10a07d0,0x10a0830,0x109fc60,0x109fc00,
              0x10b6fe0,0x10b6fd0,0x10b6f20,0x10b6f10}) Call(f);
    position32archive::Finish();
}

inline U MakeItem() {
    U ref[2]{};
    Call(0x92c450,{},{P(ref)});
    Require(ref[0] && ref[1]==item);
    return ref[0];
}
struct Item {
    U p=MakeItem();
    ~Item() { Call(0x92c500,{},{p}); }
};
struct Catalog {
    // Only the dynamic class is consulted for this preregistered link.
    alignas(8) U bp[0xb4/4]{0x135512c};
    template<class A> void Bind(A& a,bool read) {
        cmdlist32::Bind(a,read,P(bp),blueprint);
    }
    void Fill(U p,Entry d) {
        Word(p+0xe8)=d.Type();
        Word(p+0xec)=d.Result();
        squad32::Text(p+0xf0,d.Text(1));
        Word(p+0x10c)=d.Linked()?P(bp):0;
        Word(p+0x110)=d.Demand();
        auto& r=*reinterpret_cast<skirmish32::Condition*>(p+8);
        r.kind=d.Rule();
        squad32::Text(P(&r.one),d.Text(2));
        squad32::Text(P(&r.two),d.Text(3));
        r.i=-int(d.i*17); r.j=int(d.i*3);
        r.number=float(d.i)/8;
        r.flag=d.i&2;
        squad32::Text(P(&r.category1),d.Text(4));
        squad32::Text(P(&r.category2),d.Text(5));
        r.set1.Add(d.Ordinal());
        r.set2.Add(d.Ordinal()+101);
    }
    void Check(U p,Entry d) {
        bptest::CheckObject(p,item);
        Require(Call(0x927850,{p})==U(d.Type()));
        Require(bool(Word(p+0xec)&255)==d.Result() && bool(Word(p+0x110)&255)==d.Demand());
        Require(squad32::Text(p+0xf0)==d.Text(1) && Word(p+0x10c)==(d.Linked()?P(bp):0));
        auto& r=*reinterpret_cast<skirmish32::Condition*>(p+8);
        Require(r.kind==d.Rule() && r.one.c_str()==d.Text(2) && r.two.c_str()==d.Text(3));
        Require(r.i==-int(d.i*17) && r.j==int(d.i*3) && r.number==float(d.i)/8 && r.flag==bool(d.i&2));
        Require(r.category1.c_str()==d.Text(4) && r.category2.c_str()==d.Text(5));
        Require((Call(0x4045a0,{0,U(d.Ordinal()),P(&r.set1.first)})&255)!=0);
        Require((Call(0x4045a0,{0,U(d.Ordinal()+101),P(&r.set2.first)})&255)!=0);
    }
};
} // namespace condition32
