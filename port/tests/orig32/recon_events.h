#pragma once
#include "recon_create.h"
#include "economy.h"
#include "entity_catch.h"
#include "influence_map.h"
#include "../recon_events.h"

namespace reconevents {
using bvser32::Word;
static int __cdecl Log(std::string* out,const char* fmt,va_list args) {
    char data[512];
    int n=std::vsnprintf(data,sizeof data,fmt,args);
    Check(n>=0 && n<int(sizeof data));
    out->append(data,n);
    return n;
}
inline void Prepare() {
    spawn32::Prepare();
    econ32::Register();
    Call(0xb661b0);
    HookJump(0xf04455,reinterpret_cast<void*>(Log));
    entitycatch32::CheckHandler(0x145b6c8,0x6866a2,0x6866b2);
}
struct Rules {
    U* vt=methods;
    U methods[51]{},empty[10]{};
    static U __thiscall Lookup(Rules* self,const char*) { return P(self->empty); }
    Rules() {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        Call(0x402ec0,{0,P(empty+2)});
    }
    ~Rules() { Call(0x402df0,{0,P(empty+2)}); }
};
struct Events : Original {
    Rules rules;
    U dims[3]{0,33,33},terrain[0x1550/4]{P(dims),0,0,0,32,32};
    U brain[0x100/4]{},a=armies[0],r=P(recon[0]),links=0;
    U blip=0,passes=0,carrier[2]{},intel[12]{};
    influence32::Map influence;
    U strategy[0xfc/4]{},manager[0x5c/4]{},event[0xb8/4]{};
    U eventAddress=P(event),bits=1,bucket=0;
    std::string trace;
    explicit Events(Case c) : Original(c) {
        Check(!vm.Run(callbacks));
        Word(sim+0x8cc)=P(&rules);
        Word(sim+0x8d0)=P(terrain);
        Word(sim+0x24)=(c.i&2) ? P(&trace):0;
        Call(0xb7f3f0,{sim+0x58});
        Word(a)=Word(armies[1])=0x137c9bc;
        Word(a+0x268)=sim;Word(a+0x270)=r;Word(a+0x26c)=P(brain);
        Word(a+0x108)=P(&links);Word(a+0x10c)=P(&links)+4;
        links=c.i%5==0 ? 2:0;
        Call(0x4fb060,{},{P(brain)});
        brain[0]=0x1362c30;
        brain[0x34/4]=a;brain[0xcc/4]=sim;
        if (c.i%4!=0) {
            brain[0xd4/4]=P(strategy);
            strategy[0x60/4]=P(manager);
            Check(Call(0x9355c0,{},{P(manager)})==P(manager));
            manager[6]=P(brain);
            U key=8;
            bucket=Call(0x936b50,{0,0,P(&key),0,0,P(manager)+0x24});
            Word(bucket+4)=P(&eventAddress);
            Word(bucket+8)=Word(bucket+12)=P(&eventAddress)+4;
            event[0x20/4]=P(&bits);event[0x24/4]=P(&bits)+4;
            event[0xa0/4]=1000;
        }
        scripttask32::Attach(vm,P(brain),"brain");
        Call(0x4fb060,{},{u+8});
        Word(u+8)=0x1375a6c;
        scripttask32::Attach(vm,u+8,"source");
        if (c.i%13==0) Check(!vm.Run("brain.OnIntelChange=false"));
        influence.Init(sim,a);
        Check(Call(0x67cb40,{},{r,a,U(c.i%3==1)})==r);
        Word(u+0x23c)=P(intel);
        Word(bp+0xdc)=0x201;
        Word(bp+0x650)=Bits(c.i%7 ? 1.f:0.f);
        spawn32::SetText(u+0x370,"");
    }
    void Update(U prior,U flags,bool attached) {
        if (!blip) blip=Acquire(0,prior&8);
        U info=Word(blip+0x75c);
        if (!passes++) Word(info+4)=prior;
        Word(u+0x1f4)=attached ? P(carrier+1):0;
        Call(0x67ecc0,{0,r},{blip,u,flags});
        Print(Word(info+4));Print(Byte(info+48));Print(Byte(blip+0x372));
        Print(influence.raw[7]);
    }
    void Clear() {
        Call(0x67f220,{r,blip});
        U info=Word(blip+0x75c);
        Print(Word(info+4));Print(Byte(info));Print(Byte(blip+0x1a1));
    }
    void Results() {
        Print(event[0x38/4]);
        Check(vm.Top()==0);
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        Snapshot(reinterpret_cast<void*>(sim+0x58),
            reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})),trace);
        Call(0x426690,{},{vm.Get(),1});
    }
    ~Events() { if (a) FinishEvents(); }
    void FinishEvents() {
        a=0;
        Word(u+0x1f4)=0;
        Call(0x67f330,{0,r},{0});
        influence.Reset();
        for (U b:created) if (b) Call(0x67b5f0,{0,b},{1});
        Word(proxy+28)=0;
        Call(0x4fb400,{},{u+8});
        if (bucket) {
            Word(bucket+4)=Word(bucket+8)=Word(bucket+12)=0;
            Call(0x935650,{0,P(manager)},{0});
            brain[0xd4/4]=0;
        }
        Call(0x4fb400,{},{P(brain)});
        if (Word(u+0x990)!=P(sourceLinks)) Call(0xbbc8a0,{},{Word(u+0x990)});
        Call(0x408ec0,{0,stage});
    }
};
} // namespace reconevents
