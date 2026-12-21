#include "unitfire.h"
#include "../shieldlua_fixture.h"

namespace shieldlua {
// Keep the temporary LuaPlus value outside the erroring call so a
// nonlocal script exit can release it without an x86 exception unwinder.
static U argument[5]{},wrapper;
static int __cdecl Probe(U) {
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(0x8ac1d0,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}

struct Original : unitfire::Driver {
    Original() {
        Word(sim+0xac0)=Call(0x8679b0);
        Call(0x1080f40);
        Call(0x1080f00);Call(0x1080f20);
        for (U f=0x1081070;f<=0x1081100;f+=16) Call(f);
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        wrapper=P(vm.wrapper);
        U fn[7]{0x133b3ac,P("probe"),P(""),P(""),0,P(reinterpret_cast<void*>(Probe)),0};
        Call(0x501450,{0,P(fn)},{wrapper});
        blueprint32::Run(vm,callbacks);
    }
    ~Original() { Call(0x867770,{sim+0xabc}); }
    U Field() {
        Check(Word(sim+0xac4)==1);
        return Word(Word(Word(sim+0xac0))+8);
    }
    void Trace(U s,U victim) {
        Check(Word(s+0x2f8)==victim+12);
        Show(Word(s+0x190));
        for (U off:{0x36c,0x36d,0x36e}) Show(Byte(s+off));
        Show(Word(s+0x30c));Show(Word(s+0x308));Show((Word(s+0x324)-Word(s+0x320))/32);
        Show(Word(s+0x1d4)!=0);
        for (U p=Word(s+0x320);p!=Word(s+0x324);p+=32) {
            Show(Word(p+16)!=0);Show(Byte(p+28));Show(Word(p+24));Show(Word(p+20));
        }
        for (U off:{0x8c,0x90,0x94,0x300,0x304,0x7c,0x20c,0x210,0x214,0x310,0x314,0x318})
            Show(Word(s+off));
        Show(Word(victim+0x328));
    }
    void Test(const Sample&) {
        Battle([&](U,U victim) {
            blueprint32::Set(vm.Get(),reinterpret_cast<U*>(victim+8+0x20),"protected_unit");
            blueprint32::Run(vm,("prepare("+std::to_string(index)+")").c_str());
            Trace(Field(),victim);
        },[&](U,U victim,U p,const unitfire::Shot& q) {
            U s=Field();
            Trace(s,victim);
            Show(Call(0x8a8b60,{0,0,0,0,0,s},{p})&255);
            Call(0x760110,{0,s});Call(0x76ce40,{},{db});
            Check(!Word(sim+0xac4));
            Word(Word(vm.Get())+0x130)=previous;
            for (auto text:{"assert(not pcall(probe,{}))","assert(not pcall(probe,protected_unit))",
                           "assert(not pcall(probe,field))"}) {
                blueprint32::Run(vm,text);
                blueprint32::Release(argument);
            }
            Word(Word(vm.Get())+0x130)=P(luaHost);
            return Expected(q);
        });
    }
};
} // namespace shieldlua
int main(int argc,char** argv) { return RunSpawnFixture<shieldlua::Original>(argc,argv); }
