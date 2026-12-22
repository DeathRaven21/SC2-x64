#include "blueprint.h"
#include "../scgameowner_fixture.h"
#include <windows.h>

namespace scgameowner {
using bvser32::Word;
inline auto& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static void __stdcall Prompt(const char* message,U a,U b,U c,U d,U e,U f,U g,U waiting,U pause) {
    Check(!a && !b && !c && !d && !e && !f && !g);
    Show(message,waiting,pause);
    Byte(0x18cae00)=visible;
}
static void __stdcall Hide(U value) {
    Toggle(value);
    Byte(0x18cae00)=visible;
}
struct Original {
    script32::State vm;
    U manager=0;
    Original() {
        Word(0x18ca654)=P(vm.wrapper);
        blueprint32::Run(vm,setup);
    }
    ~Original() { Word(0x18ca654)=0;Byte(0x18cae00)=0; }
    void Start(U i) {
        blueprint32::Run(vm,i&16?"compact=true":"compact=false");
        Byte(0x18cae00)=visible;
        manager=Call(0xc942f0);
        Check(manager && Word(manager)==0x13b4cbc && !Byte(manager+0x298));
        Check(Call(bvser32::Slot(manager,3),{0,manager})==1);
        Check(Word(manager+0x2b0)==U(ticks) && Word(manager+0x2b4)==U(ticks>>32));
        Check(!Word(manager+0x2a8) && !Byte(manager+0x2ac) && !Byte(manager+0x2ad) && !Byte(manager+0x2ae));
        Word(manager+0x1b8)=i%6;
    }
    void Stop(U i) {
        if (i&1) Call(bvser32::Slot(manager,2),{0,manager},{1});
        else {
            Call(0xc94440,{},{manager});
            Call(0xbbc8a0,{},{manager});
        }
        Check(!vm.Top());
    }
    std::string Options(bool empty) {
        U value[5]{};
        Check(Call(empty?0xc90fc0:0xc90ef0,{},{P(value)})==P(value));
        Check(!vm.Top());
        blueprint32::Set(vm.Get(),value,"probe");
        blueprint32::Release(value);
        blueprint32::Run(vm,gsmoptions::inspect);
        return blueprint32::Result(vm);
    }
    bool Less(U a,U b) {
        U first[9]{},second[9]{};
        first[8]=a;
        second[8]=b;
        return Call(0xc91020,{},{P(first),P(second)})!=0;
    }
    void Begin() { Call(0xc91920,{},{manager}); }
    void ShowLaunching() {
        Byte(0x18cae00)=visible;
        Call(0xc91a20,{},{manager});
    }
    void Cancel() { Call(0xc91b00,{manager}); }
    void Dump() {
        float countdown;
        std::memcpy(&countdown,reinterpret_cast<void*>(manager+0x2a0),4);
        State(Byte(manager+0x2a4),countdown);
    }
};
} // namespace scgameowner

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb81330,reinterpret_cast<void*>(scgameowner::Ticks));
    HookJump(0xc88080,reinterpret_cast<void*>(scgameowner::Prompt));
    HookJump(0xc87f20,reinterpret_cast<void*>(scgameowner::Hide));
    return scgameowner::Run<scgameowner::Original>(argc,argv);
}
