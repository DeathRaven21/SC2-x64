#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "batchtex.h"
#include "../underlay_fixture.h"

namespace underlay {
using namespace aibrain32;
struct File {
    batch32::Raw raw;
    stats32::Text name;
    U border;
};
static_assert(sizeof(File)==0x48);

static batch32::Shared<batch32::Data>* __cdecl GetData(batch32::Shared<batch32::Data>* result,
                                                      const char* path) {
    unsigned char pixels[256];
    *result={};
    if (Load(path,pixels)) {
        batch32::Shared<batch32::Raw> raw{};
        Call(0x44dc10,{0,16},{P(&raw),16,P(pixels)});
        *result=raw.ptr->data;
        ++result->control->strong;
        Call(0x44e880,{P(&raw)});
    }
    return result;
}
static void __cdecl Warning(const char*,const char*) {}

struct Original {
    script32::State vm;
    unit32::Unit units[2];
    U sim[0xb70/4]{},previous=0,head=P(sim)+0xae8;
    Original() {
        U f=0x18dfc70;
        Check(Word(f+20)==0x7c3960);
        Info(reinterpret_cast<const char*>(Word(f+4)),reinterpret_cast<const char*>(Word(f+8)),
             reinterpret_cast<const char*>(Word(f+12)));
        previous=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),P(sim)});
        aibrain32::Apply(vm);
        U table[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(table)});
        blueprint32::Set(vm.Get(),table,"methods");
        blueprint32::Release(table);
        blueprint32::Run(vm,init);
        Word(head)=Word(head+4)=head;
        for (U i=0;i<2;++i) {
            U e=units[i].Entity();
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,true);
            scripttask32::Attach(vm,e,i?"two":"one");
            Word(e+0x1a4)=P(sim);
        }
    }
    ~Original() {
        for (auto& u:units) {
            U e=u.Entity();
            Call(0x401eb0,{e+0x60});
            Call(0x44e050,{e+0x150});
            Call(0x4fb400,{},{e});
        }
        Call(0xecd720,{},{vm.Get(),previous});
    }
    void Apply(const std::string& code,bool reset) {
        if (reset) for (auto& u:units) Call(0x401eb0,{u.Entity()+0x60});
        blueprint32::Run(vm,code);
        for (auto& u:units) {
            U slot=u.Entity()+0x150;
            auto* t=reinterpret_cast<File*>(Word(slot));
            if (!t) std::printf(" none");
            else Icon(t->name.c_str(),Word(Word(slot+4)+4),t->raw.width,t->raw.height,t->raw.border);
        }
        std::printf(" dirty");
        for (U p=Word(head+4);p!=head;p=Word(p+4)) {
            Check(p==units[0].Entity()+0x60 || p==units[1].Entity()+0x60);
            std::printf("%d",p==units[1].Entity()+0x60);
        }
    }
};
} // namespace underlay
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    HookJump(0x4538c0,reinterpret_cast<void*>(underlay::GetData));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(underlay::Warning));
    for (unsigned f:{0x1063ec0,0x1063f00,0x107b2a0,0xb661b0}) Call(f);
    auto result=underlay::Run<underlay::Original>(argc,argv);
    for (unsigned f:{0x1099ce0,0x1099ca0,0x1099c60}) Call(f);
    return result;
}
