#include "script_state.h"
#include <cstdio>
#include <cstdlib>
#include "../luafactory_script.inc"

namespace factorytest {
using namespace script32;
static U type[25]{};
static U* __cdecl Place(U* ref,U* dst) {
    *dst=Construct();
    ref[0]=P(dst);
    ref[1]=P(type);
    return ref;
}
static void __cdecl Release(U* dst) { Destruct(dst); }
static void Test(unsigned n) {
    State vm;
    U state=vm.Get();
    U generic[2]{0x13462dc,5};
    U* factory[]{reinterpret_cast<U*>(0x1577d94),reinterpret_cast<U*>(0x1577d9c),
                 reinterpret_cast<U*>(0x1577da4),reinterpret_cast<U*>(0x1577dcc),generic};
    Check(factory[1][0]==0x1371c94 && factory[1][1]==2 && *reinterpret_cast<U*>(0x1371c94)==0x767590);
    Check(factory[2][0]==0x1371c9c && factory[2][1]==3 && *reinterpret_cast<U*>(0x1371c9c)==0x7675c0);
    Check(factory[0][0]==0x13714d8 && factory[0][1]==1);
    Check(factory[3][0]==0x137ed74 && factory[3][1]==4 && *reinterpret_cast<U*>(0x137ed74)==0x84a480);
    for (auto& f:factory) {
        U meta[5]{};
        Check(Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{P(f),P(meta)})==P(meta));
        Call(0x41f710,{0,P(meta)});
    }
    Check(vm.Top()==1 && *reinterpret_cast<U*>(*reinterpret_cast<U*>(state+0x24))==0);
    Check(!vm.Run(verify));
    for (unsigned i=0;i<Count(n);++i) {
        auto& f=factory[(n+i)%5];
        U meta[5]{},value[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{P(f),P(meta)});
        Call(0x509240,{0,P(type)},{state});
        Call(0x46f450,{0,P(value)},{P(vm.wrapper),U(-1)});
        auto* ptr=reinterpret_cast<U*>(Call(0xecc410,{0,P(value)}));
        Check(ptr[0]==P(type) && ptr[1]==made*7919u && vm.Top()==2);
        Call(0xecc510,{0,P(value)},{P(meta)});
        Call(0x426690,{},{state,1});
        Call(0x41f710,{0,P(value)});
        Call(0x41f710,{0,P(meta)});
    }
    Check(!vm.Run(again) && vm.Top()==1);
}
} // namespace factorytest
int main(int argc,char** argv) {
    using namespace factorytest;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Runtime runtime;
    Check(*reinterpret_cast<U*>(0x18ca4c4)==0);
    Call(0x1077f00);
    Call(0x1078270);
    Call(0x1078290);
    Check(Call(0x84a9a0)==0x1577dcc);
    type[2]=sizeof(U);
    type[0x54/4]=P(reinterpret_cast<void*>(Place));
    type[0x5c/4]=P(reinterpret_cast<void*>(Release));
    int n=argc>1 ? std::atoi(argv[1]) : 256;
    for (int i=0;i<n;++i) { Test(i); Emit(i); }
}
