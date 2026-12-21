#include "entity_spawn.h"
#include "blueprint_types.h"
#include "../damagetype_fixture.h"

namespace damage {
using namespace spawn32;
// Keep the arguments outside pcall so failing casts need no x86 C++ unwinder.
static U wrapper,argument[5]{};
static int __cdecl Require(U) {
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(0x8683f0,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}
struct Original : World {
    U type;
    Original() {
        reftest::Register();
        Check(Call(0x8685f0)==0x1577dd4);
        U range[2]{1,2};
        Call(0x8677b0,{P(range)});
        Check(!range[0] && !range[1]);
        unit32::RegisterUnits(false,true,false);
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        for (U fn:{0x51c3f0,0x51c5f0,0x1067040,0x10670a0,0x1067310,0x10671e0,
                   0x406860,0x10663a0,0x410810,0x107f810,0x107f830,0x107f850,
                   0x107f870,0x107f880,0x107f890,0x107f8a0,0x107f910,0x107f940,0x107fdf0,0xb661b0}) Call(fn);
        type=bptest::Describe(0x154c0dc,0x8c);
        U method=bptest::Describe(0x155ca80,4);
        Check(Call(0x8642d0)==type && Call(0x8677c0)==type && Call(0x868610)==method);
        Check(Call(0x868630)==bvser32::Lookup(0x151d824));
        std::puts(reinterpret_cast<const char*>(Word(method+0x64)));
        for (U p=Word(method+0x6c);p<Word(method+0x70);p+=8)
            std::printf("%u %s\n",Word(p),reinterpret_cast<const char*>(Word(p+4)));
        for (U p=Word(0x152933c);p;p=Word(p+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        wrapper=P(vm.wrapper);
        U callback[7]{0x133b3ac,P("probe"),P(""),P(""),0,P(reinterpret_cast<void*>(Require)),0};
        Call(0x501450,{0,P(callback)},{wrapper});
    }
    ~Original() {
        bptest::ReleaseType(type);
        U spare[30]{};
        Call(0x41f430,{},{P(spare)});
        spare[0]=Word(Call(0x868610));
        Call(0x865960,{0,P(spare)});
        Call(0x865990,{0,P(spare)},{0});
        Call(0x41f430,{},{P(spare)});
        spare[0]=Word(Call(0x868610));
        Call(0x865960,{0,P(spare)});
        Call(0x8659b0,{0,0,0,0,P(spare)});
        Call(0xb5cb00,{0,P(spare)});
        spare[0]=Word(type);
        Call(0x8657b0,{0,P(spare)});
        Call(0x865850,{0,0,0,0,P(spare)});
        Call(0x10b1940);
        Call(0x10b18e0);
    }
    void Step(U i,const Sample& s) {
        U data[0x8c/4]{},copy[0x8c/4]{},p=P(data),q=P(copy);
        unit32::Entity entity;
        U e=entity.Obj();
        blueprint32::Run(vm,"entity={}");
        Call(0x4fb060,{},{e});unit32::SetupEntity(e);
        scripttask32::Attach(vm,e,"entity");
        Check(Call(0x865b10,{},{p,sim})==p);
        bptest::CheckObject(p,type);
        U ref[]{p,type};
        Check(Call(0x8689d0,{},{P(ref)})==p);
        Check(taskcounts32::Count(0x72b770)==1 && !Word(p+0x38) && !Word(p+0x40));
        Check(!Word(p+0x48) && !Word(p+0x4c) && Word(p+0x5c)==0x7fc00000 && !Word(p+0x74));
        Check(Word(p+0x7c)==0x100 && !Word(p+0x80) && !Word(p+0x84) && !Word(p+0x88));
        blueprint32::Set(vm.Get(),data+8,"hit");
        blueprint32::Run(vm,assign);
        if (i<2) {
            blueprint32::Run(vm,i ? "assert(not pcall(probe,entity))":"assert(not pcall(probe,{}))");
            blueprint32::Release(argument);
        }
        Check(Word(e+4)==p+0x38 && Word(p+0x3c)==p+0x40);
        Word(p+0x34)=i%3;
        Word(p+0x7c)=(i&1)|((i&2)<<7)|((i&4)<<14);
        std::memcpy(data+18,s.range,8);std::memcpy(data+20,s.origin,12);
        Word(p+0x5c)=s.amount;
        SetText(p+0x60,s.type.c_str());std::memcpy(data+32,s.vector,12);
        Check(Call(0x864330,{0,0,0,0,0,p},{q})==q);
        Check(taskcounts32::Count(0x72b770)==2 && !Word(q+32));
        Check(Word(e+4)==q+0x40 && Word(q+0x44)==q+0x38 && Word(q+0x3c)==p+0x38);
        std::printf("%u %s %x ",Word(q+0x34),Text(q+0x60),Word(q+0x7c));
        for (U o:{18,19,20,21,22,23,32,33,34}) floats::Print(copy[o]);
        std::puts("");
        if (i&1) {
            Call(0x4fb400,{},{e});
            Check(!Word(q+0x38) && !Word(p+0x40));
        } else Word(e+0x184)=0x100;
        blueprint32::Run(vm,empty);
        Call(0x72a840,{},{q});
        Call(0x864440,{0,p},{0});
        if (!(i&1)) { Check(!Word(e+4));Call(0x4fb400,{},{e}); }
        if (i<2) {
            blueprint32::Run(vm,"assert(not pcall(probe,hit))");
            blueprint32::Release(argument);
        }
        Check(!taskcounts32::Count(0x72b770));
    }
};
} // namespace damage
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    int rc=damage::Run<damage::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
