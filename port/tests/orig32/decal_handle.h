#pragma once
#include "decal_info.h"
#include "script_task.h"

namespace decalinfo {
inline void RegisterHandles() {
    scripttask32::Setup();
    for (U f:{0xb5d550,0xb5e800,0xb5ea60,0x1066fe0,0x1067000}) Call(f);
    RegisterInfo();
    Call(0x10813b0);
    Call(0x10813d0);
}
struct Script {
    script32::State state;
    U L=state.Get();
    U root[2]{P(state.wrapper),Lookup(0x1530854)};
    Script() {
        auto binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(state.wrapper)});
    }
    void Bind(Writer& a) { Call(0xb67050,{P(root),0,0,0,0,P(&a)}); }
    void Bind(Reader& a) { Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(root)}); }
    void Attach(U p,U id) {
        auto code="current={"+std::to_string(id)+"}";
        Check(!state.Run(code.c_str()));
        scripttask32::Attach(state,p,"current");
        Check(!state.Run("__serialize_name_for_object={[current._c_object]='decal'} "
                         "__serialize_object_for_name={decal=current._c_object}"));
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
        auto code="assert(current[1]=="+std::to_string(id)+")";
        Check(!state.Run(code.c_str()) && !state.Top());
    }
};
} // namespace decalinfo
