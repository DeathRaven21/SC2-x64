#include "script_task.h"
#include "unit_runtime.h"
#include "blueprint.h"
#include "../entityanim_fixture.h"

namespace entityanim {
using bvser32::Word;
struct Original {
    static inline U clip[12]{};
    static U __cdecl Clip(U out,const char* name) {
        Word(out)=std::strcmp(name,"clip.sca")?0:P(clip);
        Word(out+4)=0;
        return out;
    }
    static void Setup() {
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        scripttask32::Setup();
        unit32::RegisterUnits(false,false);
        Call(0xb661b0);
        HookJump(0x5dabf0,reinterpret_cast<void*>(Clip));
        for (U f:{0x106f500,0x107fdf0,0x10783e0}) Call(f);
        U prior=Word(0x152933c);
        for (U f=0x10785d0;f<=0x1078600;f+=16) Call(f);
        for (U f=Word(0x152933c);f!=prior;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
    }
    static void Done() { scripttask32::Finish(); }
    script32::State vm;
    U sim[0xb70/4]{},data[0x2c0/4]{},actor=P(data),previous=0;
    Original() {
        Call(0x4fb060,{},{actor});
        unit32::SetupEntity(actor);
        Word(P(sim)+0x8dc)=P(vm.wrapper);
        Word(actor+0x1a4)=P(sim);
        previous=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),P(sim)});
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Script("actor={}");
        scripttask32::Attach(vm,actor,"actor");
        Script(script);
    }
    ~Original() {
        Call(0xecd720,{},{vm.Get(),previous});
        Check(Word(actor+0x13c)==Word(actor+0x140));
        if (Word(actor+0x13c)) Call(0xbbc8a0,{},{Word(actor+0x13c)});
        Call(0x4fb400,{},{actor});
    }
    void Script(const std::string& text) { blueprint32::Run(vm,text); }
    void Tick(int tick) { Word(P(sim)+0x920)=U(tick); }
    void Show() {
        U first=Word(actor+0x13c),last=Word(actor+0x140);
        std::printf("%u ",(last-first)/24);
        for (U p=first;p!=last;p+=24) {
            Check(Word(p)==P(clip));
            std::printf("%u.%u.%x.%d ",Word(p+8),Word(p+12),Word(p+16),int(Word(p+20)&255));
        }
    }
    void Modify(bool found) {
        U id=found?Word(Word(actor+0x140)-16):0;
        Check((Call(0x75fad0,{0,0,actor,0,id},{0xbfa00000})&255)==U(found));
        Check((Call(0x75fb10,{0,0,actor,0,id},{0})&255)==U(found));
        Check((Call(0x75fb40,{found?Word(Word(actor+0x13c)+8):0,actor})&255)==U(found));
    }
    std::string Result() { return blueprint32::Result(vm); }
};
} // namespace entityanim

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return entityanim::Run<entityanim::Original>(argc,argv);
}
