#include "bvser.h"
#include "../army_economy_fixture.h"

namespace armyecon {
using bvser32::Word;
static void __stdcall Income(const U* v) { Show(0xf0);for (U i=0;i<3;++i) Show(v[i]); }
static void Set(U* dest,const Value& v) { std::memcpy(dest,v.v,12); }
struct Army {
    U* table;
    U data[0x350/4]{};
    U econ[33]{};
    U stats[11]{},brain[0xe0/4]{};
    static U __thiscall GetStats(Army* a) { Show(0xc0);return P(a->stats); }
    static U __thiscall GetBrain(Army* a) { Show(0xb0);return P(a->brain); }
    static U __thiscall GetEconomy(Army* a) { Show(0xe0+Word(P(a)+8));return P(a->econ); }
    Army() {
        static U vt[42]{};
        vt[7]=P(reinterpret_cast<void*>(GetBrain));
        vt[9]=P(reinterpret_cast<void*>(GetEconomy));
        vt[21]=P(reinterpret_cast<void*>(GetStats));
        vt[41]=0x80ba20;
        table=vt;
        Call(0x402ec0,{0,P(this)+0x100});
        Call(0x8a2f60,{P(econ)});
    }
    void Add(U i) {
        U result[3]{};
        Call(0x404650,{0,0,0,0,i,P(result)},{P(this)+0x100});
    }
    ~Army() {
        Call(0x402df0,{0,P(this)+0x100});
        Call(0x8a31b0,{0,P(econ)});
    }
};
struct Original {
    U sim[0xb70/4]{},ptr[armies];
    Army army[armies];
    U req[requests][8]{},count;
    U* stats;
    Original(const Case& c) : count(c.count),stats(army[c.owner].stats) {
        sim[0x938/4]=P(ptr);sim[0x93c/4]=P(ptr+armies);
        Check(Call(0x80ae40,{},{P(stats),0})==P(stats));
        for (U i=0;i<armies;++i) {
            auto& a=army[i];
            ptr[i]=P(&a);
            Word(ptr[i]+8)=i;Word(ptr[i]+0x268)=P(sim);
            a.econ[0]=P(sim);a.econ[1]=i;
            auto& t=c.initial[i];
            Set(a.econ+2,t.given);Set(a.econ+5,t.recorded);
            std::memcpy(a.econ+8,t.limits,24);
            Set(a.econ+14,t.stored);Set(a.econ+20,t.reclaimed);
            if (c.members&(1u<<i)) army[c.owner].Add(i);
        }
        auto& a=army[c.owner];
        Word(P(&a)+0x204)=Bits(c.bonus[0]);Word(P(&a)+0x208)=Bits(c.bonus[1]);
        if (c.record) a.brain[0xd4/4]=P(this);
        a.econ[30]=c.sharing;
        for (U i=0;i<count;++i) {
            Check(Call(0x8a5240,{P(req+i),P(&c.demand[i])},{P(a.econ)})==P(req+i));
            Set(req[i]+5,c.funds[i]);
        }
    }
    void Members(const Case& c) {
        U v[4]{};
        Check(Call(0x80ba20,{0,ptr[c.owner]},{P(v)})==P(v));
        Show((v[2]-v[1])/4);
        for (U p=v[1];p<v[2];p+=4) Show(Word(p) ? Word(Word(p)+8) : ~0u);
        if (v[1]) Call(0xbbc8a0,{},{v[1]});
    }
    void Tick(const Case& c,U tick) {
        auto* e=army[c.owner].econ;
        if (tick) { Set(e+2,c.nextGiven);Set(e+5,c.nextRecorded); }
        Call(0x8a3530,{},{P(e)});
        for (U i=14;i<29;++i) Show(e[i]);
        for (U i=0;i<count;++i) for (U j=5;j<8;++j) Show(req[i][j]);
        for (auto& a:army) {
            for (U i=2;i<8;++i) Show(a.econ[i]);
            for (U i=14;i<17;++i) Show(a.econ[i]);
        }
        for (auto name:keys) {
            U item=Call(0x64f9a0,{},{P(stats),P(name),0});
            Check(item!=0);
            Show(Word(item+0x90));Show(Word(item+0x24));
        }
    }
    void Extra(const Case& c) {
        army[c.owner].Add(94);Members(c);
        // Exercise insert with and without enough tail elements to shift.
        U values[8]{ptr[0],ptr[1],ptr[2]};
        U v[4]{0,P(values),P(values+3),P(values+8)};
        Call(0x814780,{1},{P(v),P(values+1),P(ptr+3)});
        Call(0x814780,{3},{P(v),P(values+3),P(ptr+4)});
        Check(v[2]==P(values+7));
        for (U i=0;i<7;++i) Show(Word(values[i]+8));
        U shifted[8]{};
        std::memcpy(shifted,values,7*sizeof(U));
        Check(Call(0x818220,{P(shifted+7),P(shifted+8),0,0,0,P(shifted)})==P(shifted+1));
        Check(!std::memcmp(shifted+1,values,7*sizeof(U)));
        U w[6]{P(w+4),P(w+4),P(w+6),P(w+4)};
        U targets[]{P(army[2].econ),P(army[4].econ)};
        for (U i=0;i<2;++i) Call(0x8a5b50,{P(w)},{w[0],P(targets+i),P(targets+i+1)});
        Check(w[1]==P(w+6));
        Show(Word(w[4]+4));Show(Word(w[5]+4));
        Call(0x8a5840,{0,0,0,0,P(w)});
        Check(w[0]==w[1] && w[0]==P(w+4) && w[2]==P(w+6));
        for (U target:{P(army[1].econ),P(army[2].econ),P(army[3].econ)})
            Call(0x8a5b50,{P(w)},{w[0],P(&target),P(&target+1)});
        Check(w[0]!=P(w+4) && w[1]-w[0]==12);
        for (U p=w[0];p!=w[1];p+=4) Show(Word(Word(p)+4));
        Call(0x8a5840,{0,0,0,0,P(w)});
        Check(w[0]==w[1] && w[0]==P(w+4) && w[2]==P(w+6));
    }
    ~Original() {
        for (U i=0;i<count;++i) Call(0x401eb0,{P(req+i)});
        Call(0x8119a0,{0,0,0,0,P(stats)+0x20});
        Call(0x80af00,{P(stats)+0x14});
        Call(0x80aed0,{0,0,0,0,P(stats)});
    }
};
} // namespace armyecon
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x965e90,reinterpret_cast<void*>(armyecon::Income));
    return armyecon::Cases<armyecon::Original>(argc,argv);
}
