#include "bvser.h"
#include <cstring>
#include <string>

namespace {
using namespace bvser32;
struct Ref { U object,type; };
struct Descriptor { U vt,spare; char name[32]; };
struct Control { U* vt; U strong,weak,disposed,destroyed; };
void __thiscall Dispose(Control* c) { ++c->disposed; }
void __thiscall Destroy(Control* c) { ++c->destroyed; }
const char* __thiscall Name(void*) { return "Probe"; }
Descriptor descriptor{0,0,".?AVProbe@@"};
U provider,weakType,dynamicType;

#include "../netnat_script.inc"

void Setup() {
    Redirect();
    for (U fn:{0x4a86e0u,0x4a8f90u}) {
        for (U flag:{0u,1u}) {
            U t=P(std::calloc(1,0x64));
            Call(0xb5cb00,{0,t});
            Word(t+0x2c)=P(std::malloc(20));
            Word(t+0x3c)=P(std::malloc(20));
            if (Call(fn,{0,t},{flag})!=t) std::abort();
            if (!flag) {
                if (Word(t)!=0x131f4a4 || Word(t+0x2c) || Word(t+0x3c)) std::abort();
                std::free(reinterpret_cast<void*>(t));
            }
        }
    }
    Call(0x4a8660);
    Call(0x4a8f30);
    provider=Lookup(0x152e634);
    weakType=Lookup(0x152e660);
    for (U t:{provider,weakType}) {
        U mask=0;
        for (int i=0;i<6;++i) if (Word(t+0x48+4*i)) mask|=1u<<i;
        U name=Call(Slot(t,3),{0,t});
        std::printf("%s %u %d %x %d %d %d\n",reinterpret_cast<const char*>(name),Word(t+8)/4,
                    Word(t+12),mask,Call(Slot(t,6),{0,t})!=0,Call(Slot(t,7),{0,t})!=0,
                    Call(0xb5c9c0,{},{name})==t);
    }
    static U dynamic[25]{},table[11]{};
    std::memcpy(table,reinterpret_cast<void*>(0x1342b6c),sizeof(table));
    table[3]=P(reinterpret_cast<void*>(&Name));
    Call(0xb5cb00,{0,P(dynamic)});
    dynamic[0]=P(table);
    U base[]={0,provider,4,0,0};
    Call(0xb5c720,{0,0,0,0,P(base)},{P(dynamic)});
    Call(0xb5c470,{},{P(&descriptor),P(dynamic)});
    dynamicType=Lookup(P(&descriptor));
    Ref out{};
    Call(0x4a8ff0,{},{P(&out),0});
    if (out.object || out.type!=provider) std::abort();
    Call(0x4a8ca0,{},{0});
    Call(0x4a8cd0,{},{P(&out),0});
    if (out.object || out.type!=weakType) std::abort();
    Call(0x4a8d20,{},{P(&out),0,0});
    if (out.object || out.type!=weakType) std::abort();
}

void Lex(Ref& ref,U expected) {
    U text[7]{};
    if (Call(0x4a8880,{0,weakType},{P(text),P(&ref)})!=P(text)) std::abort();
    const char* p=reinterpret_cast<const char*>(text[6]<16?P(text+1):text[1]);
    CheckLexical(std::string(p,text[5]),expected);
    Call(0x4034a0,{0,P(text)});
}

void Exercise(unsigned mode,bool dropEarly,bool releaseHeapFirst) {
    U hooks[]={0,P(reinterpret_cast<void*>(&Dispose)),P(reinterpret_cast<void*>(&Destroy))};
    Control c{hooks,1,2,0,0};
    U locator[]={0,4,0,P(&descriptor),0};
    U table[]={P(locator),0,0};
    U object[]={0,P(table+1)};
    U weak[]={mode && mode!=2?P(object+1):0,mode?P(&c):0};
    U owner[]={weak[0],weak[1]};
    U live=mode==3?P(object):0;
    if (mode==1) { Call(0x4a8a90,{P(owner)}); owner[1]=0; }
    if (mode==3) {
        Ref dyn{};
        Call(0x4a8e50,{weak[0],0,0,0,P(&dyn)});
        if (dyn.object!=live || dyn.type!=dynamicType) std::abort();
    }
    Ref src{};
    Call(0x4a91a0,{},{P(&src),P(weak)});
    if (Call(0x4a9340,{},{P(&src)})!=P(weak) || src.type!=weakType) std::abort();
    U locked[2]{};
    Call(0x4a8af0,{0,0,0,0,P(locked),P(weak)});
    std::printf("%u %d %u ",mode,locked[0]!=0,locked[1]?c.strong:0);
    Call(0x4a8a90,{P(locked)});
    Lex(src,live);
    Ref fresh{},local{},heap{};
    U storage[]={~0u,~0u};
    Call(0x4a8bb0,{},{P(&fresh)});
    Lex(fresh,0);
    Call(0x4a8ca0,{},{fresh.object});
    Call(0x4a8cd0,{},{P(&local),P(storage)});
    if (local.object!=P(storage) || local.type!=weakType) std::abort();
    Lex(local,0);
    Call(0x4a8da0,{},{P(storage)});
    U before=c.weak;
    Call(0x4a8d20,{},{P(&local),P(storage),P(&src)});
    Call(0x4a8c00,{},{P(&heap),P(&src)});
    if (!heap.object || local.object!=P(storage) || heap.type!=weakType || local.type!=weakType ||
        c.weak!=before+(mode?2:0)) std::abort();
    if (dropEarly) { Call(0x4a8a90,{P(owner)}); owner[1]=0; live=0; }
    Lex(local,live);
    Lex(heap,live);
    if (releaseHeapFirst) Call(0x4a8ca0,{},{heap.object});
    Call(0x4a8da0,{},{P(storage)});
    if (!releaseHeapFirst) Call(0x4a8ca0,{},{heap.object});
    std::printf("%u %u ",weak[1]?c.strong:0,c.disposed);
    Call(0x4a8a90,{P(owner)});
    Lex(src,0);
    Call(0x4a8e10,{P(weak)});
    if (mode && (c.strong || c.weak || c.destroyed!=1)) std::abort();
    std::printf("%u\n",c.disposed);
}
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x4a9500);
    RunNAT(argc>1?std::atoi(argv[1]):256);
}
