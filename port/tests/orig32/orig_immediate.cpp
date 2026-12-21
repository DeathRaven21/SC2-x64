#include "unit_runtime.h"
#include "script_state.h"
#include "unit_command.h"
#include "command_list.h"
#include "taskcounts.h"
#include "../immediate_fixture.h"
#include <cstdarg>

namespace immediate {
using bvser32::Word;
static int __cdecl Output(FILE* f,const char* fmt,va_list args) {
    return std::vfprintf(f,fmt,args);
}

struct Members {
    U prev=P(this),next=P(this),first=P(units),end=first,cap=first+limit*4,original=first;
    U units[limit]{};
};
struct Wake {
    U* table;
    U index=0;
    Members* change=nullptr;
    static void __thiscall Report(Wake* w) {
        Show(w->index+0x70);
        if (w->change) w->change->end=w->change->first;
    }
    Wake() {
        static U functions[]{0,P(reinterpret_cast<void*>(Report))};
        table=functions;
    }
};
struct Original {
    script32::State vm;
    alignas(8) U raw[0xaf0/4]{},commands[0xcd0/4]{};
    unit32::Unit actors[limit];
    cmdlist32::Immediate queues[limit];
    Wake wakes[limit];
    Members members;
    U sim=P(raw),db=P(commands);
    U cells[8]{};
    cmd32::Command order{0};
    U round;
    Original(U n,FILE* log) : round(n) {
        Word(sim+0x24)=P(log);
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x9d0)=db;
        Word(sim+0x9d8)=n;
        Call(0xb7f3f0,{sim+0x58});
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Check(Call(0x7eb8f0,{},{db,sim})==db);
    }
    void Order(U n) {
        auto* x=order.values;
        for (U i=0;i<20;++i) x[i]=Sample(n,i);
        for (U i=28;i<32;++i) x[i]=Sample(n,i);
        if (n%2) {
            blueprint32::Run(vm,"payload={false,3,'abc'}");
            blueprint32::Get(P(vm.wrapper),x+32,"payload");
        }
        x[22]=x[25]=P(cells); x[23]=P(cells+n%8); x[24]=P(cells+8);
        for (U i=0;i<n%8;++i) cells[i]=Cell(n,i);
        alignas(8) U copy[38]{};
        Check(Call(0x7efff0,{0,0,0,0,P(x),P(copy)})==P(copy));
        for (U i=0;i<20;++i) Show(copy[i]);
        for (U i=28;i<32;++i) Show(copy[i]);
        Check(copy[22]!=x[22] && (copy[23]-copy[22])/4==n%8);
        for (U it=copy[22];it<copy[23];it+=4) Show(Word(it));
        Show(copy[32]!=0);
        Call(0x62c810,{0,0,0,0,P(copy)});
    }
    void Add(U i,U id,U slots,bool missing,bool dead,bool destroyed) {
        U u=actors[i].Obj();
        Word(u+0x198)=id;
        Word(u+0x1ac)=sim;
        Word(u+0x18c)=U(dead)<<8;
        Word(u+0x1a8)=U(destroyed)<<8;
        Word(u+0x364)=1u<<8; // reject factory orders before economy queries
        queues[i].unit=u;
        if (!missing) Word(u+0x764)=P(queues+i);
        for (U j=0;j<slots;++j) queues[i].Push(0);
        Word(u+0x854)=P(wakes+i);
        wakes[i].index=i;
        if (round%3==0) wakes[i].change=&members;
        Word(members.end)=u+8; members.end+=4;
    }
    void Issue() {
        U c=Call(0x7f9fc0,{0,0,P(&members)},{sim,P(&order)});
        Show(c!=0); Show(Word(db+12)); Show(Word(sim+0x9d8));
        for (auto& q:queues) {
            U n=q.values.Size();
            Show(n);
            Show(n && c && q.values.At(n-1)==c);
        }
        if (c) {
            Show(Word(c+0x40));Show(Word(c+0x98));
            for (U it=Word(c+0x100);it!=Word(c+0x104);it+=4) Show(Word(Word(it)+0x190));
            for (U it=Word(c+0xc8);it!=Word(c+0xcc);it+=4) Show(Word(it));
            Call(0x7f3070,{0,c},{1});
        }
        Check(!Word(db+12));
        for (U it=Word(db+0xcc4);it!=Word(db+0xcc8);it+=4) Show(Word(it));
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (auto x:digest) Show(x);
        Call(0x7eb9a0,{},{db});
    }
};
} // namespace immediate

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (unsigned fn:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0,0x107cb20,0x107cb40,
                      0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0xb661b0}) Call(fn);
    HookJump(0xf04455,reinterpret_cast<void*>(immediate::Output));
    int result=immediate::Cases<immediate::Original>(argc>1?std::atoi(argv[1]):256,"immediate32.tmp");
    Call(0x109bca0); Call(0x109bc40); Call(0x109bbb0);
    return result;
}
