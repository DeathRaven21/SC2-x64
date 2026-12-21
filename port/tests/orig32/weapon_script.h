#pragma once
#include "script_task.h"
#include "unit_weapon.h"

namespace weaponvm {
using U=std::uint32_t;
inline void Prepare() {
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (U f:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0}) Call(f);
}
inline void Finish() {
    for (U f:{0x109bca0,0x109bc40,0x109bbb0}) Call(f);
}
struct Script {
    script32::State state;
    weaponunit32::Weapon weapon;
    U w=weapon.Obj();
    explicit Script(const char* script) {
        if (state.Run(script)) std::abort();
        Call(0x4fb060,{},{w+0x10});
        bvser32::Word(w+0x10)=0x137b050;
        scripttask32::Attach(state,w+0x10,"weapon");
    }
    ~Script() { Call(0x4fb400,{},{w+0x10}); }
    void Events() {
        if (state.Top()) std::abort();
        U L=state.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::printf("[%s]",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        if (state.Run("result=''")) std::abort();
    }
};
} // namespace weaponvm
