#include "script_state.h"
#include "bvser.h"
#include "../iconsets_fixture.h"

namespace iconsets {
using bvser32::Word;
static U __cdecl File(U out,const char* name,U border) {
    if (border || !name || *name!='i') std::abort();
    Word(out)=Label(name);
    Word(out+4)=0;
    return out;
}
} // namespace iconsets
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace iconsets;
    script32::Runtime runtime;
    bvser32::Redirect();
    HookJump(0x44e090,reinterpret_cast<void*>(File));
    for (U f:{0xb5d550,0x108c4a0,0xb661b0}) Call(f);
    U type=bvser32::Lookup(0x156efa8);
    if (type!=0x18eff00 || Word(type+8)!=4 || Call(bvser32::Slot(type,8),{0,type})!=type)
        std::abort();
    std::printf("%s %s",reinterpret_cast<const char*>(Call(bvser32::Slot(type,3),{0,type})),
                reinterpret_cast<const char*>(Word(type+0x64)));
    for (U p=Word(type+0x6c);p<Word(type+0x70);p+=8)
        std::printf(" %u %s",Word(p),reinterpret_cast<const char*>(Word(p+4)));
    std::puts("");
    U ref[2]{},item=3;
    for (U obj:{P(&item),0u}) {
        if (Call(0xa638c0,{},{P(ref),obj})!=P(ref) || ref[0]!=obj || ref[1]!=type)
            std::abort();
        U copy[2]{};
        if (Call(0xa63450,{obj,0,0,0,P(copy)})!=P(copy) || copy[0]!=obj || copy[1]!=type)
            std::abort();
    }
    for (U flags:{0u,1u}) {
        U storage[0x78/4]{};
        U obj=flags ? P(std::malloc(sizeof(storage))):P(storage);
        if (!obj || Call(0x41f430,{},{obj})!=obj) std::abort();
        Word(obj)=Word(type);
        Call(0xa5e470,{},{obj});
        if (Word(obj+0x70)-Word(obj+0x6c)!=8*8) std::abort();
        if (Call(0xa5e440,{0,obj},{flags})!=obj) std::abort();
        if (!flags && (Word(obj+0x6c) || Word(obj+0x70) || Word(obj+0x74))) std::abort();
    }
    script32::State vm;
    U root[12]{},state[0xac/4]{};
    root[10]=P(vm.wrapper);
    int result=Run(argc,argv,[&](const std::string& code) {
        if (vm.Run(code.c_str(),"@strategic")) std::abort();
        Call(0xa61ca0,{},{P(root),P(state+0x28/4)});
        Call(0xa61f20,{},{P(root),P(state)});
        if (vm.Top() || vm.Run("assert(imports==3)")) std::abort();
        U begin=state[0x2c/4],end=state[0x30/4];
        if (end-begin!=64) std::abort();
        for (U p=begin;p<end;p+=8) Print(Word(p));
        Print(state[0x38/4]);
        Print(state[0x40/4]);
    });
    Call(0xa622e0,{0,0,0,0,P(state+0x28/4)});
    Call(0x10bd620);
    return result;
}
