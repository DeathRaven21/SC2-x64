#include "script_task.h"
#include "unit_runtime.h"
#include "blueprint.h"
#include "../ornamentlua_fixture.h"

namespace ornamentlua {
using bvser32::Word;
struct Original {
    static inline U mesh;
    U methods[18]{},rules=P(methods);
    static U __thiscall Find(void*,const reftest::Text* id) {
        return Resolve(std::string(reftest::Data(*id),id->size))?P(&mesh):0;
    }
    static void Setup() {
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        scripttask32::Setup();
        unit32::RegisterUnits(false,false);
        Call(0xb661b0);
        for (U f:{0x106f500,0x107fdf0,0x10783e0}) Call(f);
        U prior=Word(0x152933c);
        for (U f=0x1078590;f<=0x10785a0;f+=16) Call(f);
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
        methods[17]=P(reinterpret_cast<void*>(Find));
        Word(P(sim)+0x8cc)=P(&rules);
        Word(P(sim)+0xae8)=Word(P(sim)+0xaec)=P(sim)+0xae8;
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
        Check(Word(actor+0xfc)==Word(actor+0x100));
        if (Word(actor+0xfc)) Call(0xbbc8a0,{},{Word(actor+0xfc)});
        Call(0x4fb400,{},{actor});
    }
    void Script(const std::string& text) { blueprint32::Run(vm,text); }
    void Show() {
        U link=actor+0x60,head=P(sim)+0xae8;
        std::printf("dirty%u ",Word(link)!=link);
        Check(Word(link)==Word(link+4) && Word(Word(link))==link);
        Word(head)=Word(head+4)=head;
        Word(link)=Word(link+4)=link;
        for (U it=Word(actor+0xfc);it!=Word(actor+0x100);it+=52) {
            Check(Word(it)==P(&mesh));
            Describe(Word(it+32),Word(it+36),Word(it+40),Word(it+44),Word(it+48)&65535);
        }
    }
    std::string Result() { return blueprint32::Result(vm); }
};
} // namespace ornamentlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return ornamentlua::Run<ornamentlua::Original>(argc,argv);
}
