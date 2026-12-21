#pragma once
#include "strategy_archive.h"
#include "../strategybudget_fixture.h"

namespace strategy32::budgets {
using strategybudget::Bits;
using strategybudget::Sample;
inline U budget,ptr,values,links,reservation;
inline void Register() {
    for (U f:{0x1084fe0,0x1085000,0x1085040,0x1085080,0x10850a0,0x10851b0,0x10851d0,0xb661b0}) Call(f);
    budget=Lookup(0x1566c38);
    ptr=Call(0x958d00);
    values=Lookup(0x1566cc0);
    links=Lookup(0x1566d68);
    reservation=Lookup(0x1566c64);
    Require(budget && ptr && values && links && reservation);
}
inline void Finish() {
    for (U f:{0x10b8560,0x10b8590,0x10b8620,0x10b85c0,0x10b8650,0x10b86b0,
              0x10b8440,0x10b83e0,0x10b83b0,0x10b8380,0x10b8320}) Call(f);
}
struct Tree {
    U pad,head,count;
    U Addr() { return P(this); }
    void Insert(U k,U v) {
        U result[2]{},pair[]{k,v};
        Call(0x958e40,{Addr()},{P(result),P(pair)});
        Require(result[1]==1 && Word(result[0]+16)==v);
    }
    U& Budget(U k) { return Word(Call(0x956ec0,{Addr(),P(&k)})); }
    void Check(Sample d,U n) {
        auto expected=d.Map(n);
        Require(count==expected.size());
        U node=Word(head);
        for (auto& pair:expected) {
            Require(node!=head && Word(node+12)==U(pair.first) && Word(node+16)==pair.second);
            Call(0x959b30,{0,0,P(&node)});
        }
        Require(node==head);
        bptest::Lexical(values,Addr());
    }
};
struct Budget {
    U vt,type;
    Tree lists[3];
    U demand,production;
    U Addr() { return P(this); }
    void Fill(Sample d) {
        type=d.Resource();
        U n=0;
        for (auto& list:lists) {
            for (U k=0;k<d.Length(n);++k) list.Insert((d.i+7*k)%10,Bits(d.Value(n*11+k)));
            ++n;
        }
        demand=Bits(d.Value(40));
        production=Bits(d.Value(41));
    }
    void Check(Sample d) {
        bptest::CheckObject(Addr(),budget);
        Require(type==d.Resource() && demand==Bits(d.Value(40)) && production==Bits(d.Value(41)));
        U n=0;
        for (auto& list:lists) list.Check(d,n++);
    }
};
static_assert(sizeof(Budget)==0x34);
inline Budget* Create() {
    U ref[5]{};
    Call(0x95b7e0,{0,0,0,0,P(ref)});
    Require(ref[0] && ref[1]==budget && ref[4]==1);
    return reinterpret_cast<Budget*>(ref[0]);
}
inline void Destroy(Budget* p) { Call(0x95b7c0,{},{P(p)}); }
} // namespace strategy32::budgets
