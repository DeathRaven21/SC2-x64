#include "unit_runtime.h"
#include "statvalues.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../vendorscene_fixture.h"

namespace vendorscene {
using bvser32::Word;
struct Record {
    U kind;
    char* name;
    unsigned char flag;
    char* argument;
};
static_assert(sizeof(Record)==16);
struct Pair { U from,to; };
struct Sim {
    U before[0xa28/4]{};
    stats32::Vector<Pair> upgrades{};
    U space[0x40/4]{};
    stats32::Vector<Record> requests{};
};
struct Original {
    Sim sim;
    unit32::Unit unit;
    U bp[0x8b0/4]{},catalog[0xb8/4]{},vendor[2]{},users[10]{};
    stats32::Vector<Record>& v=sim.requests;
    Original() {
        Check(P(&v)==P(&sim)+0xa78);
        Word(unit.Obj()+0x1ac)=P(&sim);
        Word(unit.Obj()+0x19c)=P(bp);
        bp[0x8a0/4]=0x100; // KillWhenUsed, manual scene
        vendor[0]=unit.Obj();vendor[1]=P(catalog);
    }
    void Open(const Trial& t) {
        Check(!v.begin && !sim.upgrades.begin);
        if (auto n=t.Reserve()) {
            v.begin=v.end=reinterpret_cast<Record*>(Call(0x7db3e0,{0,n}));
            v.cap=v.begin+n;
        }
        auto& id=*reinterpret_cast<stats32::Text*>(catalog+2);
        stats32::Init(id,t.id.c_str());
        for (U i=0;i<t.Uses();++i) {
            Check(!(Call(0x7da780,{P(vendor),0,0,0,0,P(users)})&255));
            Check(U(v.end-v.begin)==2*(i+1));
        }
        Check(stats32::Take(id)==t.id);
        for (U f:{0x7db630,0x7db680}) {
            Record copy{};
            Check(!Call(f,{0,P(v.begin)},{0}));
            Call(f,{0,P(v.begin)},{P(&copy)});
            Check(copy.name!=v.begin->name && (!copy.argument || copy.argument!=v.begin->argument));
            Show(copy.kind,copy.name,copy.flag,copy.argument);
            Call(0x7db720,{0,0,0,0,P(&copy)});
        }
    }
    void Duplicate(U at,U source) {
        U result{};
        Check(Call(0x7dbeb0,{0,0,P(v.begin+source),0,0,P(&v)},
                   {P(&result),P(v.begin+at)})==P(&result));
        Check(result==P(v.begin+at));
    }
    void Publish(const Trial& t) {
        Pair change{t.i,~t.i};
        Call(0x7d9f80,{P(&sim),0,P(&change)});
        stats32::Vector<Pair> dest{};
        Call(0x887030,{0,P(&sim.upgrades),P(&dest)});
        Check(!sim.upgrades.begin && dest.end==dest.begin+1);
        std::printf(" %u/%u %u",dest.begin->from,dest.begin->to,U(v.cap-v.begin));
        Call(0xbbc8a0,{},{P(dest.begin)});
        // The publisher at 0x87ad05 exchanges the three pointers inline.
        // Inspect its source, then consume the queue into the empty frame.
        auto messages=v;
        v={};
        for (auto* it=messages.begin;it!=messages.end;++it)
            Show(it->kind,it->name,it->flag,it->argument);
        Call(0x7db550,{P(messages.begin),0,0,0,0,P(messages.end)});
        Call(0xbbc8a0,{},{P(messages.begin)});
    }
    static void Finish() {
        vector32::Cleanup(0x7db470,{0x7db4c8});
        vector32::Cleanup(0x7db740,{0x7db798});
        vector32::Cleanup(0x7dbba0,{0x7dbd24,0x7dbdec});
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x7db350);
        Check(vector32::captured);
    }
};
} // namespace vendorscene
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return vendorscene::Run<vendorscene::Original>(argc,argv);
}
