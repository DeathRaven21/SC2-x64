#include "script_state.h"
#include "bvser.h"
#include "engine_stats.h"
#include "../econparams_fixture.h"

namespace econparams {
using bvser32::Word;
struct Control {
    U table,strong=1,weak=1;
    static void __thiscall Dispose(Control* r) { Check(!r->strong && r->weak==1); }
    static void __thiscall Destroy(Control* r) { Check(!r->strong && !r->weak);delete r; }
};
static U __cdecl Texture(U out,const char* path,U border) {
    static U ops[3]{0,P(reinterpret_cast<void*>(Control::Dispose)),P(reinterpret_cast<void*>(Control::Destroy))};
    Check(path && *path=='t' && border==1);
    Word(out)=Label(path);
    Word(out+4)=P(new Control{P(ops)});
    return out;
}
static U cleanup;
static int __cdecl Register(U fn) { cleanup=fn;return 0; }
} // namespace econparams

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace econparams;
    script32::Runtime runtime;
    bvser32::Redirect();
    HookJump(0x44e090,reinterpret_cast<void*>(Texture));
    HookJump(0xefdfec,reinterpret_cast<void*>(Register));
    Call(0x1065f10);
    const U exits[]={0x10bcd50,0x10bcd90,0x10bcdd0,0x10bce10,0x10bce40};
    for (U j=0;j<5;++j) {
        Call(0x108bab0+16*j);
        Check(cleanup==exits[j]);
    }
    script32::State vm;
    U manager[13]{};
    manager[12]=P(vm.wrapper);
    Word(0x18ca5d0)=P(manager);
    auto& name=*reinterpret_cast<stats32::Text*>(0x152a964);
    int result=Run(argc,argv,[&](const std::string& script) {
        Check(!vm.Run(script.c_str(),"@economy"));
        Call(0xa5a440);
        Check(!vm.Top() && !vm.Run("assert(imports==1)"));
        Print(Word(0x1526774));Print(Word(0x1526770));
        for (U p:{0x18efeac,0x18efeb4,0x18efebc}) {
            Print(Word(p));
            Check(!Word(p+4) || Word(Word(p+4)+4)==1);
        }
        std::printf(" %s ",name.c_str());
        Print(Word(0x1526778));Print(Word(0x18ca5e0));Print(Word(0x152677c));
    });
    U font[2]{0,2};
    Word(0x18efec4)=P(font);
    for (int j=4;j>=0;--j) Call(exits[j]);
    Check(!Word(0x18efec4) && font[1]==1 && !name.size && !*name.c_str());
    Word(0x18ca5d0)=0;
    Call(0x109b920);
    return result;
}
