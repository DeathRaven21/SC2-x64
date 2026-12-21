#include "script_state.h"
#include "console_output.h"
#include "bvser.h"
#include "../luautil_fixture.h"

namespace util {
using namespace bvser32;
static U disk[23],obj,vt[6];
static void __cdecl Once() {}
static bool __thiscall GetInfo(U self,const char* name,U meta) {
    Check(self==P(&obj) && !meta);
    return Info(name);
}
// Supply the original exception handler's EBP arguments without unwinding
// an MSVC SEH frame across the MinGW boundary.
__declspec(naked) static void CatchFrame() {
    asm volatile("pushl %ebp\nmovl %eax,%ebp\ncall *%edx\npopl %ebp\nret");
}
struct Original {
    script32::State vm;
    U L=vm.Get();
    console32::Handler output{0,[](U,const char* line){ std::puts(line); }};
    Original() {
        output.Add();
        U result[5]{},frame[4]={0,0,P(result),P(vm.wrapper)};
        Check(Call(P(reinterpret_cast<void*>(CatchFrame)),{P(frame),0,0x50a270})==0x50a282);
        Check(result[0]==P(vm.wrapper) && !result[1] && !result[2]);
        Call(0x422870,{0,P(result)});
        Call(0xecf870,{},{L,P("1a")});
        Check(Call(0x50a470,{0,0,0,0,P(vm.wrapper)})==1 && vm.Top()==2);
        Check(Word(Word(L+32)-4)==0x41d00000);
        Call(0x426690,{},{L,2});
        for (U init=0x1066830;init<=0x1066890;init+=16) {
            U form=Call(init);
            Check(form==Word(0x1528288));
            Metadata(reinterpret_cast<char*>(Word(form+4)),reinterpret_cast<char*>(Word(form+8)),
                     reinterpret_cast<char*>(Word(form+12)));
            Call(Slot(form,0),{0,form},{P(vm.wrapper)});
        }
    }
    void Console() {
        Metadata(reinterpret_cast<char*>(Word(0x15282c0)),"console",reinterpret_cast<char*>(Word(0x15282c4)));
        Call(0x420030);
        Call(0x10668a0);
        Check(Call(0x4212a0,{0,0,P("getversion")})==0x15282bc);
        Call(0x420dc0,{0,P("GetVersion")});
        Call(0x109bfa0);
        Check(!Call(0x4212a0,{0,0,P("getversion")}));
    }
    bool Exists(const char* key) { return Call(0x50a2b0,{},{P(key)})&255; }
    void Output() {
        Call(0x46f8c0,{},{L,P("out")});
        std::puts(reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
    }
    void Import(const char* key) {
        U obj[5]{};
        Call(0xecf870,{},{L,P("marker")});
        Check(Call(0x50a1a0,{},{P(obj),P(vm.wrapper),P(key)})==P(obj));
        Check(vm.Top()==1 && !std::strcmp(reinterpret_cast<char*>(Call(0x41b060,{},{L,1})),"marker"));
        Call(0x46f8c0,{},{L,P("record")});
        Call(0x4267e0,{0,P(obj)});
        Call(0x422870,{0,P(obj)});
        Check(!Call(0xececf0,{},{L,1,0,0}));
        Call(0x426690,{},{L,1});
    }
    void Run(const std::string& text) {
        if (!vm.Run(text.c_str()) && vm.Top()==0) return;
        std::fprintf(stderr,"script: %s\n",reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
        std::abort();
    }
};
} // namespace util
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    console32::PrepareOutput();
    Call(0x417a30);
    HookJump(0x47b920,reinterpret_cast<void*>(util::Once));
    bvser32::Word(0x18ca488)=P(util::disk);
    util::disk[22]=P(&util::obj);
    util::obj=P(util::vt);
    util::vt[5]=P(reinterpret_cast<void*>(util::GetInfo));
    return util::Run<util::Original>(argc>1 ? std::atoi(argv[1]) : 512);
}
