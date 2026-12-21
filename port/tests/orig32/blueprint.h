#pragma once
#include "bvser.h"
#include "engine_stats.h"
#include "ref_view.h"
#include "script_state.h"

namespace blueprint32 {
using U=uint32_t;
using bvser32::Word;
using bvser32::Lookup;
using bvser32::Slot;
inline void Check(bool ok) { if (!ok) std::abort(); }

inline const char* __thiscall TypeName(void* type,void*) {
    Check(P(type)==0x1534e9c);
    return "class Moho::RBlueprint";
}
inline void __cdecl Once(void*,void*) {}
inline void Register() {
    bvser32::Redirect();
    HookJump(0xefdd2e,reinterpret_cast<void*>(TypeName));
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    reftest::Register();
    Call(0xb5edb0);
    Call(0x1068810);
}
inline void Get(U wrapper,U* out,const char* key) {
    const U state=Word(wrapper+28);
    Call(0x46f8c0,{},{state,P(key)});
    Call(0x46f450,{0,P(out)},{wrapper,U(-1)});
    Call(0x426690,{},{state,1});
}
inline void Set(U state,U* object,const char* key) {
    Call(0xecf870,{},{state,P(key)});
    Call(0x4267e0,{0,P(object)});
    Call(0x4709a0,{},{state,U(-10002)});
}
inline void Release(U* object) { Call(0x41f710,{0,P(object)}); }
inline void Run(script32::State& vm,const std::string& source) {
    if (!vm.Run(source.c_str()) && !vm.Top()) return;
    auto p=Call(0x41b060,{},{vm.Get(),U(-1)});
    std::fprintf(stderr,"blueprint: %s\n",p ? reinterpret_cast<char*>(p) : "stack mismatch");
    std::abort();
}
inline std::string Result(script32::State& vm) {
    Call(0x46f8c0,{},{vm.Get(),P("result")});
    std::string value=reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)}));
    Call(0x426690,{},{vm.Get(),1});
    return value;
}

struct Spec {
    U* vt;
    int ordinal=0,calls=0,last=0;
    static int __thiscall Next(Spec* self) { return ++self->ordinal; }
    static U* __thiscall Fetch(Spec* self,U* out,U wrapper,int index) {
        ++self->calls;
        self->last=index;
        Get(wrapper,out,"generated");
        return out;
    }
    Spec() {
        static U methods[55]{};
        methods[6]=P(reinterpret_cast<void*>(Next));
        methods[54]=P(reinterpret_cast<void*>(Fetch));
        vt=methods;
    }
};

struct Blueprint {
    U* vt;
    Spec* spec;
    stats32::Text id,description,source;
    int ordinal;
    void Init(Spec& factory,const std::string& name) {
        reftest::Text text;
        text.assign(name.c_str(),name.size());
        Check(Call(0x55b380,{0,P(&text)},{P(this),P(&factory)})==P(this));
    }
    void Load(script32::State& vm) {
        U table[5]{};
        Get(P(vm.wrapper),table,"input");
        Call(0x55b480,{0,0,0,0,0,P(table)},{P(this)});
        Release(table);
        Check(vm.Top()==0);
    }
};
static_assert(sizeof(Blueprint)==0x60);
} // namespace blueprint32
