#pragma once
#include "blueprint_types.h"
#include "script_task.h"
#include "../aniresource_fixture.h"

namespace fxinstance {
using namespace bvser32;
using anires::Check;

inline void Setup() {
    scripttask32::Setup();
    for (auto f:{0x10776e0,0x1077700,0x1077730,0x1077770,0x107fdd0,0x1080960,
                 0x1080980,0x10809a0}) Call(f);
}
inline void Finish() {
    for (auto f:{0x10b2860,0x10ac3b0,0x10ac350,0x10b2800,0x10b27a0,0x10ac2b0,
                 0x10ac280,0x10ac250,0x10ac1f0}) Call(f);
    scripttask32::Finish();
}

struct Script {
    script32::State state;
    U L=state.Get();
    U root[2]{P(state.wrapper),Lookup(0x1530854)};
    U manager=Call(0x74e200,{},{0});
    U slot[2]{manager,Lookup(0x154cdc4)};
    Script() {
        // As in kore_runtime.h the isolated image has no beat-driven GC.
        // Schedule full collections only between independent archives.
        Check(!state.Run("collectgarbage('stop')"));
        auto binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(state.wrapper)});
    }
    ~Script() { Call(0x74f250,{},{manager}); }
    void Collect() {
        if (!(anires::sequence%64))
            Check(!state.Run("collectgarbage('collect') collectgarbage('stop')"));
    }
    void Bind(Writer& a) {
        Collect();
        for (auto* p:{root,slot}) Call(0xb67050,{P(p),0,0,0,0,P(&a)});
    }
    void Bind(Reader& a) {
        Collect();
        for (auto* p:{root,slot}) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(p)});
    }
    void Attach(U p,U id) {
        auto code="current={"+std::to_string(id)+"}";
        Check(!state.Run(code.c_str()));
        scripttask32::Attach(state,p,"current");
        Check(!state.Run("__serialize_name_for_object={[current._c_object]='fx'} "
                         "__serialize_object_for_name={fx=current._c_object}"));
    }
    void CheckTable(U p,U id,bool attached) {
        if (!attached) {
            Check(!Word(p+12) && !Word(p+32));
            return;
        }
        Check(Word(p+12)==root[0] && Word(p+32)==root[0]);
        Call(0xecf870,{},{L,P("current")});
        Call(0x4267e0,{0,p+32});
        Call(0x4709a0,{},{L,U(-10002)});
        auto code="assert(current[1]=="+std::to_string(id)+" and current._c_object==__serialize_object_for_name.fx)";
        Check(!state.Run(code.c_str()) && !state.Top());
    }
};
} // namespace fxinstance
