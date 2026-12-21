#pragma once
#include "ai_brain_lua.h"
#include "unit_runtime.h"

namespace unitmethods32 {
using namespace aibrain32;

inline void Prepare() {
    aibrain32::Setup();
    unit32::RegisterUnits(false);
}
inline void Register(std::initializer_list<U> methods) {
    for (U f:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,
              0xb661b0,0x5046e0,0x1066630,0x10783e0,0x1070280}) Call(f);
    for (U f:methods) Call(f);
}

struct Scene {
    script32::State vm;
    unit32::Unit actor;
    U u=actor.Obj();
    explicit Scene(const char* init) {
        Describe();
        Apply(vm);
        U table[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(table)});
        blueprint32::Set(vm.Get(),table,"unit_methods");
        blueprint32::Release(table);
        blueprint32::Run(vm,init);
        Attach(actor,"actor");
    }
    void Attach(unit32::Unit& obj,const char* name) {
        Call(0x4fb060,{},{obj.Entity()});
        unit32::SetupEntity(obj.Entity(),true);
        scripttask32::Attach(vm,obj.Entity(),name);
    }
    ~Scene() { Call(0x4fb400,{},{actor.Entity()}); }
    void Sample(const char* script="sample()") {
        blueprint32::Run(vm,script);
        std::puts(Result(vm).c_str());
    }
};
} // namespace unitmethods32
