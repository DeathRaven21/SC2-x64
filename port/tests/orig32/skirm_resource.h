#pragma once
#include "bvser.h"
#include "sim_unit_map.h"
#include "../skirmres_fixture.h"

namespace skirmres {
using bvser32::Word;
inline void __cdecl Log(const char* format,...) {
    va_list args;
    va_start(args,format);
    std::vprintf(format,args);
    va_end(args);
    std::puts("");
}
inline void Register() {
    bvser32::Redirect();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    for (U f:{0xb5d550,0x1084240,0x1084260,0xb661b0}) Call(f);
}
struct Original {
    unitmap32::DB<3> map;
    U sim[0xb70/4]{},db[12]{},manager[0x78/4]{},units[4][0x1b0/4]{};
    U m=P(manager);
    Original() {
        sim[0x9cc/4]=P(db);
        db[1]=P(map.head); db[2]=map.size;
        db[6]=db[7]=P(db)+24;
        for (U j=0;j<4;++j) {
            units[j][0]=0x13759e4;
            units[j][0x198/4]=Id(j);
            if (j<3) {
                map.nodes[j].key=Id(j);
                map.nodes[j].value=P(units[j])+8;
            }
        }
        reinterpret_cast<unsigned char*>(units[1])[8+0x185]=1;
        Check(Call(0x953500,{},{m,P(sim)})==m);
        Check(db[6]==m+0x50 && db[7]==m+0x28);
    }
    ~Original() {
        Call(0x953670,{},{m});
        Check(db[6]==P(db)+24 && db[7]==db[6]);
    }
    void AddResource(U r) { Call(0x9538a0,{0,m},{r}); }
    void Add(U key,U r,float pct,float cap) { Call(0x953920,{},{m,key,r,Bits(pct),Bits(cap)}); }
    void Cap(U key,U r,float v) { Call(0x953ca0,{m},{key,r,Bits(v)}); }
    void Percent(U key,U r,float v) { Call(0x9539d0,{},{m,key,r,Bits(v)}); }
    void Adjust(U key,U r,float v) { Call(0x953c60,{0,0,0,0,m},{key,r,Bits(v)}); }
    void FromCap(U key,U r,float v) { Call(0x953de0,{0,0,0,0,m},{key,r,Bits(v)}); }
    void Credit(float value,U key,U r) { Call(0x953e20,{0,0,0,0,0,m},{Bits(value),key,r}); }
    void Debit(float value,U r) { Call(0x953e90,{r,0,0,0,0,m,Bits(value)}); }
    void Distribute(float value,U r) { Call(0x953eb0,{m},{Bits(value),r}); }
    void Fill(U r) { Call(0x954a70,{m},{r}); }
    void Spend(float value,U key,U r) {
        U a=~0u,b=~0u;
        Value(CallSSE(0x9541b0,{0,P(&a)},{m,Bits(value),key,r,P(&b)}));
        Value(a); Value(b);
    }
    void SpendSimple(float value,U key,U r) {
        Value(CallSSE(0x954180,{0,r,key},{m,Bits(value)}));
    }
    void Reserve(U i,float mass,float energy,U key) {
        Call(0x954ce0,{0,0,0,0,P(units[i]),m},{Bits(mass),Bits(energy),key});
    }
    void ShowReservation(U i) {
        Value(manager[7]);
        for (U r:{Energy,Mass}) {
            Value(CallSSE(0x954f00,{0,P(units[i]),0,0,m},{r}));
            Value(CallSSE(0x955d00,{m,0,0,0,0,r}));
        }
    }
    void Release(U i) { Call(0x954dd0,{m,P(units[i])}); }
    void ReleaseId(U i) { Call(0x954e70,{m},{Id(i)}); }
    void Prune() { Call(0x954f60,{},{m}); }
    void Reconcile(float value,U r) { Call(0x954910,{m},{Bits(value),r}); }
    void Print() { Call(0x955100,{},{m}); }
    U Budget(U r) { return Word(Call(0x956ec0,{m+8,P(&r)})); }
    void Show(U key,U r) {
        Value(CallSSE(0x9548a0,{0,0,0,0,0,m},{key,r}));
        Value(CallSSE(0x955bd0,{m},{key,r}));
        Value(CallSSE(0x955bd0,{m},{All,r}));
        if (manager[4]==2 && r==Research) return;
        U b=Budget(r);
        Value(Word(b+4));
        U data=b+8,slush=Slush;
        Value(Call(0x953360,{P(&data),P(&key)},{P(&slush)})&255);
        for (U offset:{8,20,32}) {
            U start=Word(b+offset+4);
            Value(Word(b+offset+8));
            for (U p=Word(start);p!=start;Call(0x959b30,{0,0,P(&p)})) {
                Value(Word(p+12)); Value(Word(p+16));
            }
        }
    }
};
} // namespace skirmres
