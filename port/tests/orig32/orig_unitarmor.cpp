#include "script_task.h"
#include "unit_runtime.h"
#include "ref_view.h"
#include "../unitarmor_fixture.h"
#include <new>
namespace unitarmor {
using bvser32::Word;
struct Original {
    script32::State vm;
    unit32::Unit unit;
    U host[32]{},bp[0x900/4]{0x135aef0},u=unit.Obj(),e=unit.Entity(),root=Call(0x5167b0);
    U previous=Word(Word(vm.Get())+0x130);
    reftest::Text* armor=new (bp+0x424/4) reftest::Text();
    Original() {
        Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
        Run(script);
        scripttask32::Attach(vm,e,"actor");
        host[31]=P(vm.wrapper);Word(Word(vm.Get())+0x130)=P(host);
        Word(u+0x19c)=P(bp);Word(u+0x870)=root;
        *reinterpret_cast<unsigned char*>(root+0x2d)=1;
        Word(root)=Word(root+4)=Word(root+8)=root;
    }
    ~Original() {
        Word(Word(vm.Get())+0x130)=previous;
        Call(0x5182b0,{0,u+0x86c},{Word(root+4)});Call(0xbbc8a0,{},{root});
        armor->~Text();Call(0x4fb400,{},{e});
    }
    void Run(const char* source) { Check(!vm.Run(source)); }
    U EmitEntries(U p) {
        if (p==root) return 0;
        U count=EmitEntries(Word(p));
        Emit(reftest::Data(*reinterpret_cast<reftest::Text*>(p+12)),Word(p+0x28));
        return count+1+EmitEntries(Word(p+8));
    }
    void Apply(const char* name) {
        armor->assign(name,std::strlen(name));
        Call(0x79a3e0,{0,0,0,0,0,u});
        Check(vm.Top()==0 && EmitEntries(Word(root+4))==Word(u+0x874));
        std::putchar('|');
    }
};
} // namespace unitarmor
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=unitarmor::Cases<unitarmor::Original>(argc,argv);
    scripttask32::Finish();
    return result;
}
